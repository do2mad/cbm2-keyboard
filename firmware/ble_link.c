// CBM2 Keyboard – Bluetooth LE link to a Pico64 Keyboard (or BT-64 / Blue-64)
// Copyright (c) 2026 Martin Oswald (1mhz.de) - SPDX-License-Identifier: MIT
//
// We are the central: scan for a device that advertises the BT-64 keyboard
// service C64B0001-..., connect, find the characteristics and send key states
// like the Blue-64 Keyboard app does:
//   Pico64 (info caps bit 0): full matrix C64B0005  [flags, col0..col7]
//   BT-64 / Blue-64:          one key      C64B0002  [flags, PA*8+PB]
// After a disconnect the search starts again.
//
// Coupling ("gekoppelt", no Bluetooth pairing / encryption - only against mix-ups when several
// Pico64 are in the room): the keyboard remembers up to PARTNERS Pico64 by their address (flash,
// BTstack TLV, CBM2 0.5.3 / C64 Keyboard 0.2.3) and only connects to those - at
// any distance. Several of them in reach: the strongest signal within SELECT_MS wins.
//   - no Pico64 remembered yet, or C= + CTRL held while switching on (ble_link_init(true)) or
//     ble_link_pair_new(): search by proximity and ADD the one found (a known one keeps its place,
//     all places taken: the one not used longest is replaced). For PAIR_WINDOW_MS all adapters with the
//     keyboard service are listed with their mean signal strength; the strongest one at or
//     above PAIR_RSSI (about 10..40 cm, closer when the C64 is closed) is taken. Nothing that
//     close: next window, the search goes on.
//   - as soon as the coupled Pico64 is connected its address is stored, ble_link_take_coupled()
//     reports it once (the firmware then types "gekoppelt ..." on the C64).

#include "ble_link.h"

#include <stdio.h>
#include <string.h>
#include "btstack.h"
#include "btstack_tlv.h"
#include "pico/time.h"

#define FLAG_SHIFT   0x01
#define FLAG_CMDR    0x02
#define FLAG_CTRL    0x04
#define FLAG_RESTORE 0x08

// big endian (as written)
static const uint8_t uuid_service[16] = { 0xC6,0x4B,0x00,0x01, 0xB1,0xE6, 0x4A,0x64, 0x9C,0x64, 0x6B,0x7E,0x3F,0x1A,0x2D,0x00 };
static const uint8_t uuid_key[16]     = { 0xC6,0x4B,0x00,0x02, 0xB1,0xE6, 0x4A,0x64, 0x9C,0x64, 0x6B,0x7E,0x3F,0x1A,0x2D,0x00 };
static const uint8_t uuid_info[16]    = { 0xC6,0x4B,0x00,0x04, 0xB1,0xE6, 0x4A,0x64, 0x9C,0x64, 0x6B,0x7E,0x3F,0x1A,0x2D,0x00 };
static const uint8_t uuid_matrix[16]  = { 0xC6,0x4B,0x00,0x05, 0xB1,0xE6, 0x4A,0x64, 0x9C,0x64, 0x6B,0x7E,0x3F,0x1A,0x2D,0x00 };

#define PAIR_WINDOW_MS 2000
#define PAIR_RSSI      (-50)          // dBm, mean over the window
#define PAIR_MIN_SEEN  3              // reports needed in a window
#define PAIR_MAX       8              // adapters listed per window
#define TLV_PARTNER    0x50363450u    // 'P64P' + place: address (6) + type (1) + last use (4); up to
                                      // 0.2.14 only 'P64P' with 7 bytes (= place 0, last use 0)
#define SELECT_MS      800            // several coupled Pico64 in reach: collect, then the strongest
#define SWITCH_MS      1500           // C= + Prev / Next: collect a little longer, then the next one

typedef enum { L_OFF, L_SCAN, L_CONNECT, L_SERVICE, L_CHARS, L_INFO, L_READY } link_state_t;

static link_state_t state = L_OFF;
static bool enabled = true;        // false while the cable to the Pico64 is plugged in
static bool hci_up;
static btstack_packet_callback_registration_t hci_cb;
static hci_con_handle_t con = HCI_CON_HANDLE_INVALID;
static bd_addr_t peer;
static bd_addr_type_t peer_type;
static char peer_name[24];
static gatt_client_service_t service;
static bool have_service;
static uint16_t h_key, h_info, h_matrix;
static uint8_t caps;

static kb_state_t want;
static bool dirty;
static absolute_time_t connect_deadline;

static absolute_time_t scan_slow_at;
static bool scan_slow;

// coupling
typedef struct { bool used; bd_addr_t addr; bd_addr_type_t type; uint32_t seq; int8_t rssi; bool seen; } partner_t;
static partner_t partners[PARTNERS];
static bool pairing, coupled_news;
static int cur = -1;                      // place of the Pico64 connected now / last (-1 = none)
static bool selecting;
static int switch_dir, switch_from = -1;  // C= held + "+" / "-" (pswitch.c): -1 / +1, from that place
static absolute_time_t select_end;
typedef struct { bd_addr_t addr; bd_addr_type_t type; int32_t sum; uint16_t n; char name[24]; } cand_t;
static cand_t cand[PAIR_MAX];
static int n_cand;
static absolute_time_t window_end;

static int partner_count(void) {
    int n = 0;
    for (int i = 0; i < PARTNERS; i++) n += partners[i].used;
    return n;
}

static int partner_find(const bd_addr_t a) {
    for (int i = 0; i < PARTNERS; i++) if (partners[i].used && bd_addr_cmp(partners[i].addr, a) == 0) return i;
    return -1;
}

static void load_partners(void) {
    const btstack_tlv_t *tlv; void *ctx;
    btstack_tlv_get_instance(&tlv, &ctx);
    memset(partners, 0, sizeof(partners));
    if (!tlv) return;
    for (int i = 0; i < PARTNERS; i++) {
        uint8_t buf[11] = {0};
        if (tlv->get_tag(ctx, TLV_PARTNER + (uint32_t)i, buf, sizeof(buf)) < 7) continue;
        partners[i].used = true;
        memcpy(partners[i].addr, buf, 6);
        partners[i].type = (bd_addr_type_t)buf[6];
        memcpy(&partners[i].seq, &buf[7], 4);
    }
    int best = -1;                                 // the one used last
    for (int i = 0; i < PARTNERS; i++)
        if (partners[i].used && (best < 0 || partners[i].seq > partners[best].seq)) best = i;
    cur = best;
}

static void store_partner(int i) {
    const btstack_tlv_t *tlv; void *ctx;
    btstack_tlv_get_instance(&tlv, &ctx);
    uint8_t buf[11];
    memcpy(buf, partners[i].addr, 6);
    buf[6] = (uint8_t)partners[i].type;
    memcpy(&buf[7], &partners[i].seq, 4);
    if (tlv) tlv->store_tag(ctx, TLV_PARTNER + (uint32_t)i, buf, sizeof(buf));
}

static void mark_used(int i) {               // i is the newest now
    uint32_t m = 0;
    for (int k = 0; k < PARTNERS; k++) if (partners[k].used && partners[k].seq > m) m = partners[k].seq;
    if (partners[i].seq != m || m == 0) { partners[i].seq = m + 1; store_partner(i); }
}

static void new_window(void) {
    n_cand = 0;
    window_end = make_timeout_time_ms(PAIR_WINDOW_MS);
}

static void start_scan(void) {
    con = HCI_CON_HANDLE_INVALID;
    if (!enabled || !hci_up) { state = L_OFF; return; }
    state = L_SCAN;
    scan_slow = false;
    scan_slow_at = make_timeout_time_ms(60000);
    con = HCI_CON_HANDLE_INVALID;
    have_service = false;
    h_key = h_info = h_matrix = 0;
    caps = 0;
    gap_set_scan_parameters(1, 0x30, 0x30);     // active scan (for the name), 30 ms of 30 ms
    gap_set_scan_duplicate_filter(!pairing);    // coupling: every advertisement counts (signal strength)
    gap_start_scan();
    if (pairing) {
        new_window();
        printf("coupling: searching for a Pico64 close by (10..40 cm) ...\n");
    } else {
        selecting = false;
        for (int i = 0; i < PARTNERS; i++) partners[i].seen = false;
        printf("searching for the coupled Pico64 (%d) ...\n", partner_count());
    }
}

static void get_name(const uint8_t *adv, uint8_t len) {
    peer_name[0] = 0;
    ad_context_t ctx;
    for (ad_iterator_init(&ctx, len, adv); ad_iterator_has_more(&ctx); ad_iterator_next(&ctx)) {
        uint8_t t = ad_iterator_get_data_type(&ctx);
        if (t != BLUETOOTH_DATA_TYPE_COMPLETE_LOCAL_NAME && t != BLUETOOTH_DATA_TYPE_SHORTENED_LOCAL_NAME) continue;
        uint8_t n = ad_iterator_get_data_len(&ctx);
        if (n >= sizeof(peer_name)) n = sizeof(peer_name) - 1;
        memcpy(peer_name, ad_iterator_get_data(&ctx), n);
        peer_name[n] = 0;
    }
}

static void on_ready(void) {
    state = L_READY;
    bool matrix = h_matrix && (caps & 1);
    printf("connected to %s (%s) - %s\n", peer_name[0] ? peer_name : "?", bd_addr_to_str(peer),
           matrix ? "full matrix" : "single key (BT-64 protocol)");
    dirty = true;                               // send the current state
    int i = partner_find(peer);
    if (pairing) {
        if (i < 0) for (int k = 0; k < PARTNERS && i < 0; k++) if (!partners[k].used) i = k;   // free place
        if (i < 0) {                                       // all taken: the one not used longest
            i = 0;
            for (int k = 1; k < PARTNERS; k++) if (partners[k].seq < partners[i].seq) i = k;
            printf("coupling: place %d (%s) replaced\n", i + 1, bd_addr_to_str(partners[i].addr));
        }
        memcpy(partners[i].addr, peer, 6);
        partners[i].type = peer_type;
        partners[i].used = true;
        partners[i].seq = 0;
        pairing = false;
        coupled_news = true;
        printf("coupled with %s - place %d\n", bd_addr_to_str(peer), i + 1);
    }
    if (i >= 0) { cur = i; mark_used(i); }
}

static void connect_to(const bd_addr_t addr, bd_addr_type_t type) {
    memcpy(peer, addr, 6);
    peer_type = type;
    state = L_CONNECT;
    connect_deadline = make_timeout_time_ms(5000);
    gap_stop_scan();
    printf("found %s (%s), connecting\n", peer_name[0] ? peer_name : "?", bd_addr_to_str(peer));
    gap_connect(peer, peer_type);
}

static void gatt_handler(uint8_t type, uint16_t channel, uint8_t *packet, uint16_t size) {
    (void)type; (void)channel; (void)size;
    uint8_t ev = hci_event_packet_get_type(packet);
    switch (state) {
    case L_SERVICE:
        if (ev == GATT_EVENT_SERVICE_QUERY_RESULT) {
            gatt_event_service_query_result_get_service(packet, &service);
            have_service = true;
        } else if (ev == GATT_EVENT_QUERY_COMPLETE) {
            if (!have_service) { printf("keyboard service not found\n"); gap_disconnect(con); break; }
            state = L_CHARS;
            gatt_client_discover_characteristics_for_service(gatt_handler, con, &service);
        }
        break;
    case L_CHARS:
        if (ev == GATT_EVENT_CHARACTERISTIC_QUERY_RESULT) {
            gatt_client_characteristic_t c;
            gatt_event_characteristic_query_result_get_characteristic(packet, &c);
            if (memcmp(c.uuid128, uuid_key, 16) == 0)    h_key = c.value_handle;
            if (memcmp(c.uuid128, uuid_info, 16) == 0)   h_info = c.value_handle;
            if (memcmp(c.uuid128, uuid_matrix, 16) == 0) h_matrix = c.value_handle;
        } else if (ev == GATT_EVENT_QUERY_COMPLETE) {
            if (!h_key && !h_matrix) { printf("key characteristic not found\n"); gap_disconnect(con); break; }
            if (h_info) {
                state = L_INFO;
                gatt_client_read_value_of_characteristic_using_value_handle(gatt_handler, con, h_info);
            } else {
                on_ready();
            }
        }
        break;
    case L_INFO:
        if (ev == GATT_EVENT_CHARACTERISTIC_VALUE_QUERY_RESULT) {
            uint16_t n = gatt_event_characteristic_value_query_result_get_value_length(packet);
            const uint8_t *v = gatt_event_characteristic_value_query_result_get_value(packet);
            if (n >= 3) caps = v[2];
        } else if (ev == GATT_EVENT_QUERY_COMPLETE) {
            on_ready();
        }
        break;
    default:
        break;
    }
}

static void hci_handler(uint8_t type, uint16_t channel, uint8_t *packet, uint16_t size) {
    (void)channel; (void)size;
    if (type != HCI_EVENT_PACKET) return;
    switch (hci_event_packet_get_type(packet)) {
    case BTSTACK_EVENT_STATE:
        hci_up = btstack_event_state_get_state(packet) == HCI_STATE_WORKING;
        if (hci_up) start_scan();
        else state = L_OFF;
        break;
    case GAP_EVENT_ADVERTISING_REPORT: {
        if (state != L_SCAN) break;
        const uint8_t *adv = gap_event_advertising_report_get_data(packet);
        uint8_t len = gap_event_advertising_report_get_data_length(packet);
        if (!ad_data_contains_uuid128(len, adv, uuid_service)) break;
        bd_addr_t addr;
        gap_event_advertising_report_get_address(packet, addr);
        bd_addr_type_t type = (bd_addr_type_t)gap_event_advertising_report_get_address_type(packet);
        if (pairing) {                          // collect: strongest close-by adapter wins (ble_link_tick)
            int8_t rssi = (int8_t)gap_event_advertising_report_get_rssi(packet);
            int i;
            for (i = 0; i < n_cand; i++) if (bd_addr_cmp(cand[i].addr, addr) == 0) break;
            if (i == n_cand) {
                if (n_cand == PAIR_MAX) break;
                memset(&cand[i], 0, sizeof(cand[i]));
                memcpy(cand[i].addr, addr, 6);
                cand[i].type = type;
                get_name(adv, len);
                snprintf(cand[i].name, sizeof(cand[i].name), "%s", peer_name);
                n_cand++;
            }
            cand[i].sum += rssi;
            cand[i].n++;
            break;
        }
        int pi = partner_find(addr);
        if (pi < 0) break;                                  // not ours
        if (partner_count() > 1) {                          // several coupled: collect, then the strongest
            partners[pi].rssi = (int8_t)gap_event_advertising_report_get_rssi(packet);
            partners[pi].type = type;
            partners[pi].seen = true;
            if (!selecting) { selecting = true; select_end = make_timeout_time_ms(switch_dir ? SWITCH_MS : SELECT_MS); }
            break;
        }
        get_name(adv, len);
        connect_to(addr, type);
        break;
    }
    case HCI_EVENT_META_GAP:
        if (hci_event_gap_meta_get_subevent_code(packet) != GAP_SUBEVENT_LE_CONNECTION_COMPLETE) break;
        if (state != L_CONNECT) break;
        if (gap_subevent_le_connection_complete_get_status(packet) != ERROR_CODE_SUCCESS) {
            printf("connection failed\n");
            start_scan();
            break;
        }
        con = gap_subevent_le_connection_complete_get_connection_handle(packet);
        state = L_SERVICE;
        gatt_client_discover_primary_services_by_uuid128(gatt_handler, con, uuid_service);
        break;
    case HCI_EVENT_DISCONNECTION_COMPLETE:
        if (hci_event_disconnection_complete_get_connection_handle(packet) != con) break;
        printf("Bluetooth disconnected\n");
        start_scan();
        break;
    default:
        break;
    }
}

void ble_link_init(bool pair_new) {
    load_partners();
    if (pair_new && partner_count()) printf("C= + CTRL held: coupling one more Pico64 (%d known)\n", partner_count());
    pairing = pair_new || !partner_count();
    l2cap_init();
    sm_init();
    sm_set_io_capabilities(IO_CAPABILITY_NO_INPUT_NO_OUTPUT);
    att_server_init(NULL, NULL, NULL);
    gatt_client_init();
    // connection interval 15-30 ms (units of 1.25 ms), like the app asks for
    gap_set_connection_parameters(0x30, 0x30, 12, 24, 0, 400, 0, 0);
    hci_cb.callback = &hci_handler;
    hci_add_event_handler(&hci_cb);
}

bool ble_link_ready(void) { return state == L_READY; }
bool ble_link_scanning(void) { return state == L_SCAN; }
bool ble_link_pairing(void) { return pairing && enabled; }

bool ble_link_take_coupled(void) {
    bool n = coupled_news;
    coupled_news = false;
    return n;
}

const char *ble_link_partner_short(void) { return ble_link_place_short(cur); }

const char *ble_link_place_short(int i) {
    static char buf[2][8];
    static int b;
    if (i < 0 || i >= PARTNERS || !partners[i].used) return "";
    b ^= 1;
    snprintf(buf[b], sizeof(buf[b]), "%02x%02x", partners[i].addr[4], partners[i].addr[5]);
    return buf[b];
}

int ble_link_place(void) { return state == L_READY ? cur : -1; }
int ble_link_last_place(void) { return cur; }

void ble_link_forget(int i) {
    if (i < 0 || i >= PARTNERS || !partners[i].used) return;
    const btstack_tlv_t *tlv; void *ctx;
    btstack_tlv_get_instance(&tlv, &ctx);
    if (tlv) tlv->delete_tag(ctx, TLV_PARTNER + (uint32_t)i);
    printf("coupled Pico64 %d (%s) forgotten\n", i + 1, bd_addr_to_str(partners[i].addr));
    partners[i].used = false;
    bool was = i == cur;
    if (was) {
        cur = -1;
        if (!partner_count()) pairing = true;
        ble_link_reconnect();                       // connected to it: search the others
    }
}

void ble_link_send(const kb_state_t *s) {
    if (memcmp(s, &want, sizeof(want)) == 0) return;
    want = *s;
    dirty = true;
}

static bool write_matrix(void) {
    uint8_t buf[9];
    buf[0] = want.restore ? FLAG_RESTORE : 0;
    memcpy(&buf[1], want.cols, 8);
    return gatt_client_write_value_of_characteristic_without_response(con, h_matrix, sizeof(buf), buf) == ERROR_CODE_SUCCESS;
}

static bool write_key(void) {
    // BT-64 protocol: modifiers as flags + one key (the last one in matrix order)
    kb_state_t s = want;
    uint8_t flags = s.restore ? FLAG_RESTORE : 0;
    if (kb_held(&s, C_LSHIFT) || kb_held(&s, C_RSHIFT)) flags |= FLAG_SHIFT;
    if (kb_held(&s, C_CMDR)) flags |= FLAG_CMDR;
    if (kb_held(&s, C_CTRL)) flags |= FLAG_CTRL;
    uint8_t key = 0xFF;
    for (uint8_t c = 0; c < 64; c++) {
        if (c == C_LSHIFT || c == C_RSHIFT || c == C_CMDR || c == C_CTRL) continue;
        if (kb_held(&s, c)) key = c;
    }
    uint8_t buf[2] = { flags, key };
    return gatt_client_write_value_of_characteristic_without_response(con, h_key, sizeof(buf), buf) == ERROR_CODE_SUCCESS;
}

static void pair_choose(void) {
    int best = -1;
    int32_t best_mean = -128;
    for (int i = 0; i < n_cand; i++) {
        int32_t mean = cand[i].sum / (int32_t)cand[i].n;
        printf("  %s %-12s %4ld dBm (%u x)\n", bd_addr_to_str(cand[i].addr), cand[i].name[0] ? cand[i].name : "?",
               (long)mean, cand[i].n);
        if (cand[i].n >= PAIR_MIN_SEEN && mean >= PAIR_RSSI && mean > best_mean) { best = i; best_mean = mean; }
    }
    if (best < 0) { new_window(); return; }     // nothing close enough: keep searching
    memcpy(peer, cand[best].addr, 6);
    peer_type = cand[best].type;
    snprintf(peer_name, sizeof(peer_name), "%s", cand[best].name);
    state = L_CONNECT;
    connect_deadline = make_timeout_time_ms(5000);
    gap_stop_scan();
    printf("coupling: %s (%ld dBm), connecting\n", bd_addr_to_str(peer), (long)best_mean);
    gap_connect(peer, peer_type);
}

void ble_link_tick(void) {
    if (state == L_SCAN && pairing && time_reached(window_end)) { pair_choose(); return; }
    if (state == L_SCAN && !pairing && selecting && time_reached(select_end)) {
        int best = -1;
        for (int i = 0; i < PARTNERS; i++)
            if (partners[i].used && partners[i].seen && (best < 0 || partners[i].rssi > partners[best].rssi)) best = i;
        if (switch_dir && switch_from >= 0) {             // the next one in reach after the old place
            for (int n = 1; n < PARTNERS; n++) {
                int i = (switch_from + switch_dir * n + PARTNERS) % PARTNERS;
                if (partners[i].used && partners[i].seen) { best = i; break; }
            }
            if (best >= 0 && best != switch_from) printf("C= + Prev / Next: place %d -> %d\n", switch_from + 1, best + 1);
            else printf("C= + Prev / Next: no other coupled Pico64 in reach\n");
            if (best < 0 && partners[switch_from].seen) best = switch_from;
            switch_dir = 0;
        }
        selecting = false;
        if (best >= 0) {
            printf("coupled Pico64 in reach: strongest place %d (%d dBm)\n", best + 1, partners[best].rssi);
            peer_name[0] = 0;
            connect_to(partners[best].addr, partners[best].type);
            return;
        }
    }
    if (state == L_SCAN && !pairing && !scan_slow && time_reached(scan_slow_at)) {
        // nothing found for a minute: keep searching, but only 10 % of the time (battery)
        scan_slow = true;
        gap_stop_scan();
        gap_set_scan_parameters(1, 0x1E0, 0x30);    // 30 ms every 300 ms
        gap_start_scan();
        printf("still searching (power saving)\n");
    }
    if (state == L_CONNECT && time_reached(connect_deadline)) {   // device gone meanwhile
        printf("no answer - searching again\n");
        gap_connect_cancel();
        start_scan();
        return;
    }
    if (state != L_READY || !dirty) return;
    bool ok = (h_matrix && (caps & 1)) ? write_matrix() : write_key();
    if (ok) dirty = false;                       // otherwise: buffer full, try again next tick
}

void ble_link_status(void) {
    static const char *const names[] = { "off", "searching", "connecting", "services", "characteristics", "info", "connected" };
    printf("Bluetooth: %s", (!enabled && state == L_OFF) ? "off (cable to the Pico64)" : names[state]);
    if (state >= L_CONNECT) printf(" - %s (%s)", peer_name[0] ? peer_name : "?", bd_addr_to_str(peer));
    if (pairing) printf(", coupling (hold close to the C64)");
    if (state == L_READY) printf(", %s", (h_matrix && (caps & 1)) ? "full matrix" : "single key");
    printf("\n");
    for (int i = 0; i < PARTNERS; i++)
        if (partners[i].used) printf("  coupled %d: %s%s\n", i + 1, bd_addr_to_str(partners[i].addr), i == cur ? " (current)" : "");
}

void ble_link_enable(bool on) {
    if (on == enabled) return;
    enabled = on;
    if (on) {
        printf("Bluetooth on\n");
        if (state == L_OFF) start_scan();
        return;
    }
    printf("Bluetooth off (cable)\n");
    if (state == L_SCAN)         { gap_stop_scan(); state = L_OFF; }
    else if (state == L_CONNECT) { gap_connect_cancel(); state = L_OFF; }
    else if (con != HCI_CON_HANDLE_INVALID) gap_disconnect(con);   // -> L_OFF when done
}

void ble_link_pair_new(void) {
    pairing = true;
    printf("coupling: searching close by (one more Pico64)\n");
    if (!enabled) return;                       // cable: starts when unplugged
    if (con != HCI_CON_HANDLE_INVALID) gap_disconnect(con);   // DISCONNECTION_COMPLETE starts the scan
    else if (state == L_CONNECT) { gap_connect_cancel(); start_scan(); }
    else if (state == L_SCAN) { gap_stop_scan(); start_scan(); }
    else if (hci_up) start_scan();
}

bool ble_link_switch(int dir) {
    if (!enabled || pairing || partner_count() < 2) return false;
    switch_dir = dir < 0 ? -1 : 1;
    switch_from = cur;
    printf("C= + %s: searching the other coupled Pico64 ...\n", dir < 0 ? "Prev" : "Next");
    if (con != HCI_CON_HANDLE_INVALID) gap_disconnect(con);   // DISCONNECTION_COMPLETE starts the scan
    else if (state == L_CONNECT) { gap_connect_cancel(); start_scan(); }
    else if (state == L_SCAN) { gap_stop_scan(); start_scan(); }
    else if (hci_up) start_scan();
    return true;
}

int ble_link_count(void) { return partner_count(); }

void ble_link_reconnect(void) {
    if (!enabled || state == L_SCAN) return;
    if (con != HCI_CON_HANDLE_INVALID) gap_disconnect(con);   // DISCONNECTION_COMPLETE starts the scan
    else if (state == L_CONNECT) { gap_connect_cancel(); start_scan(); }
    else if (state != L_OFF) start_scan();
}
