// CBM2 Keyboard / C64 Keyboard – macros on the function keys (CTRL + F1..F8), recorded on the keyboard
// Copyright (c) 2026 Martin Oswald (1MHz.de) - SPDX-License-Identifier: MIT
//
// 8 slots (CBM-II keyboard 10, with F9 / F10): CTRL + F1 / F3 / F5 / F7 = slot 1..4, CTRL + SHIFT + F1 / F3 / F5 / F7 (F2 / F4 / F6 / F8)
// = slot 5..8; on a CBM-II keyboard F2 / F4 / F6 / F8 are keys of their own. From C64 Keyboard Pico. A slot holds up to FTEXT_MAX key presses - keys, not characters, so RETURN,
// cursor keys, colours (CTRL / C= + digit), graphic characters and SHIFT + C= work as well.
//
// Recording (CTRL + F-key held 2 s, or console !mr<n>): the keys still go
// to the C64, every newly pressed key is stored with the modifiers held at that moment (SHIFT, CTRL,
// C=). A modifier alone is stored only while another one is held (SHIFT + C= switches the character
// set). CTRL + any F-key ends the recording. Played back like macro.c: every key 70 ms pressed, 50 ms released.
//
// Stored in two (CBM-II: three) flash sectors of their own: Pico 2 W right below the Bluetooth flash bank, RP2040 right
// below the sector of the USB output mode (usb_out.c). A firmware update (UF2) does not touch them.

#include "ftext.h"
#include "macro.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/flash.h"
#include "hardware/sync.h"
#if CBM2_BT
#include "pico/flash.h"
#include "pico/btstack_flash_bank.h"
#endif

#if KB_C64
#define FTEXT_SIZE   (2 * FLASH_SECTOR_SIZE)
#else
#define FTEXT_SIZE   (3 * FLASH_SECTOR_SIZE)      // 10 slots
#endif
#if CBM2_BT
#define FTEXT_OFFSET (PICO_FLASH_BANK_STORAGE_OFFSET - FTEXT_SIZE)
#else
#define FTEXT_OFFSET (PICO_FLASH_SIZE_BYTES - FLASH_SECTOR_SIZE - FTEXT_SIZE)
#endif
#define FTEXT_MAGIC  0x54463643u                // 'C6FT'

#define PRESS_MS   70
#define RELEASE_MS 50
#define MOD_MS     25                      // modifiers alone before / after the key

// one key press: matrix code (bits 0..5) and the modifiers (bits 8..10)
#define MOD_SHIFT 0x100
#define MOD_CTRL  0x200
#define MOD_CMDR  0x400

typedef struct {
    uint32_t magic;
    uint16_t len[FTEXT_SLOTS];
    uint16_t keys[FTEXT_SLOTS][FTEXT_MAX];
} store_t;

static_assert(sizeof(store_t) <= FTEXT_SIZE, "F-key texts do not fit");
static_assert(FTEXT_OFFSET % FLASH_SECTOR_SIZE == 0, "F-key text sectors not aligned");

static union { store_t s; uint8_t raw[FTEXT_SIZE]; } st __attribute__((aligned(4)));

// Sets (0.5.4 / 0.2.4): FTEXT_SETS sets. Set 1 stays where the texts always were, sets 2 / 3 right
// below it, below them one sector with the set of every place (coupled Pico64 1..4, cable) and
// the set names. Only the set in use is in RAM.
#define SET_OFFSET(s) (FTEXT_OFFSET - (uint32_t)(s) * FTEXT_SIZE)
#define META_OFFSET   (SET_OFFSET(FTEXT_SETS - 1) - FLASH_SECTOR_SIZE)
#define META_MAGIC    0x53463643u               // 'C6FS'
typedef struct {
    uint32_t magic;
    uint8_t  sel[FTEXT_PLACES];                 // set (0..FTEXT_SETS-1) of place 1..4 / cable
    char     name[FTEXT_SETS][FTEXT_SET_NAME_LEN + 1];
} meta_t;
static_assert(sizeof(meta_t) <= FLASH_PAGE_SIZE, "set names do not fit");
static union { meta_t m; uint8_t raw[FLASH_PAGE_SIZE]; } meta __attribute__((aligned(4)));
static int cur_set, cur_place = FTEXT_PLACES - 1;

static int      rec_slot = -1;
static uint16_t rec[FTEXT_MAX];
static uint16_t rec_n;

static int      play_slot = -1;
static uint16_t play_pos;
static uint8_t  play_phase;                     // 0 up, 1 modifiers only, 2 key down, 3 modifiers only after
static uint16_t play_key;
static absolute_time_t play_next;
static kb_state_t play_out;

static const uint8_t fkeys[4] = { C_F1, C_F3, C_F5, C_F7 };

// a set in flash, NULL = never stored (empty)
static const store_t *set_flash(int set) {
    const store_t *p = (const store_t *)(XIP_BASE + SET_OFFSET(set));
    return p->magic == FTEXT_MAGIC ? p : NULL;
}

static void load_set(int set) {
    const store_t *p = set_flash(set);
    memset(&st, 0xFF, sizeof(st));
    if (p) memcpy(&st.s, p, sizeof(store_t));
    else memset(&st.s, 0, sizeof(store_t));
    st.s.magic = FTEXT_MAGIC;
    for (int i = 0; i < FTEXT_SLOTS; i++) if (st.s.len[i] > FTEXT_MAX) st.s.len[i] = 0;
    cur_set = set;
}

void ftext_init(void) {
    const meta_t *m = (const meta_t *)(XIP_BASE + META_OFFSET);
    memset(&meta, 0xFF, sizeof(meta));
    if (m->magic == META_MAGIC) memcpy(&meta.m, m, sizeof(meta_t));
    else memset(&meta.m, 0, sizeof(meta_t));
    meta.m.magic = META_MAGIC;
    for (int i = 0; i < FTEXT_PLACES; i++) if (meta.m.sel[i] >= FTEXT_SETS) meta.m.sel[i] = 0;
    for (int i = 0; i < FTEXT_SETS; i++) meta.m.name[i][FTEXT_SET_NAME_LEN] = 0;
    load_set(meta.m.sel[cur_place]);
}

uint16_t ftext_len(int slot) { return (slot >= 0 && slot < FTEXT_SLOTS) ? st.s.len[slot] : 0; }

const char *ftext_slot_name(int slot) {
    static const char *const n[10] = { "F1", "F3", "F5", "F7", "F2", "F4", "F6", "F8", "F9", "F10" };
    return (slot >= 0 && slot < FTEXT_SLOTS) ? n[slot] : "?";
}

// ---------------------------------------------------------------------------
// flash

static uint32_t wr_off, wr_len;
static const uint8_t *wr_src;

static void do_write(void *param) {
    (void)param;
    flash_range_erase(wr_off, FLASH_SECTOR_SIZE);
    flash_range_program(wr_off, wr_src, wr_len);
}

// one sector per call: the interrupts are off for ~50 ms each, not ~100 ms at once
static bool write_sector(uint32_t off, const uint8_t *src, uint32_t len) {
    wr_off = off; wr_src = src; wr_len = len;
#if CBM2_BT
    int r = flash_safe_execute(do_write, NULL, 500);
    if (r != PICO_OK) { printf("F-key texts: flash write error %d\n", r); return false; }
#else
    uint32_t irq = save_and_disable_interrupts();          // only core 0 runs
    do_write(NULL);
    restore_interrupts(irq);
#endif
    return true;
}

static bool save(void) {
    uint32_t off = SET_OFFSET(cur_set);
    for (uint32_t sec = 0; sec < FTEXT_SIZE / FLASH_SECTOR_SIZE; sec++)
        if (!write_sector(off + sec * FLASH_SECTOR_SIZE, st.raw + sec * FLASH_SECTOR_SIZE, FLASH_SECTOR_SIZE)) return false;
    if (memcmp((const void *)(XIP_BASE + off), &st.s, sizeof(store_t)) != 0) {
        printf("F-key texts: flash read back differs\n");
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// recording

static bool is_mod(uint8_t code) {
    return code == C_LSHIFT || code == C_RSHIFT || code == C_CTRL || code == C_CMDR;
}

static uint16_t mods_of(const kb_state_t *s, uint8_t except) {
    uint16_t m = 0;
    bool shift_key = except == C_LSHIFT || except == C_RSHIFT;
    if (!shift_key && (kb_held(s, C_LSHIFT) || kb_held(s, C_RSHIFT))) m |= MOD_SHIFT;
    if (except != C_CTRL && kb_held(s, C_CTRL)) m |= MOD_CTRL;
    if (except != C_CMDR && kb_held(s, C_CMDR)) m |= MOD_CMDR;
    return m;
}

void ftext_record_start(int slot) {
    if (slot < 0 || slot >= FTEXT_SLOTS) return;
    rec_slot = slot;
    rec_n = 0;
}

int ftext_recording(void) { return rec_slot; }
uint16_t ftext_record_count(void) { return rec_n; }

void ftext_record_keys(const kb_state_t *now, const kb_state_t *before) {
    if (rec_slot < 0) return;
    for (uint8_t code = 0; code < 64; code++) {
        if (!kb_held(now, code) || kb_held(before, code)) continue;        // newly pressed only
        uint16_t m = mods_of(now, code);
        // NORM/GRAPH of the CBM-II: SHIFT and C= come together, stored once (with C=)
        if (code == C_LSHIFT && kb_held(now, C_CMDR) && !kb_held(before, C_CMDR)) continue;
        if (is_mod(code) && !m) continue;                                  // SHIFT / CTRL / C= alone
        if (ftext_fkeys_masked(now) && (code == C_F1 || code == C_F3 || code == C_F5 || code == C_F7))
            continue;                                                      // CTRL + F-key: the end
        if (rec_n < FTEXT_MAX) rec[rec_n++] = (uint16_t)(code | m);
    }
}

int ftext_record_stop(void) {
    if (rec_slot < 0) return -1;
    int slot = rec_slot;
    rec_slot = -1;
    // ended with CTRL + SHIFT + F-key: the SHIFT + CTRL stored on the way there is not part of the text
    while (rec_n > 0 && is_mod((uint8_t)(rec[rec_n - 1] & 0x3F))) rec_n--;
    st.s.len[slot] = rec_n;
    memset(st.s.keys[slot], 0, sizeof(st.s.keys[slot]));
    memcpy(st.s.keys[slot], rec, rec_n * sizeof(rec[0]));
    if (!save()) return -2;
    printf("F-key text %s: %u key presses stored\n", ftext_slot_name(slot), rec_n);
    return rec_n;
}

// ---------------------------------------------------------------------------
// CTRL + F-key

static int  combo_slot = -1;             // CTRL + F-key going on (until the F-key is released)
static bool combo_done;                  // recording started / ended with it: no playing on release
static absolute_time_t combo_since;

static uint8_t extra, extra_prev;        // F9 / F10 of the CBM-II keyboard
void ftext_set_extra(uint8_t f9_f10) { extra_prev = extra; extra = f9_f10; }

static bool slot_held(const kb_state_t *s, int slot) {
    return slot < 8 ? kb_held(s, fkeys[slot & 3]) : (extra & (1u << (slot - 8))) != 0;
}

bool ftext_fkeys_masked(const kb_state_t *s) {
    return (kb_held(s, C_CTRL) && !kb_held(s, C_CMDR)) || combo_slot >= 0;
}

ft_event_t ftext_combo(const kb_state_t *now, const kb_state_t *before, int *slot) {
    bool ctrl = kb_held(now, C_CTRL) && !kb_held(now, C_CMDR);
    if (combo_slot >= 0) {
        *slot = combo_slot;
        if (slot_held(now, combo_slot)) {                 // still held
            if (!combo_done && absolute_time_diff_us(combo_since, get_absolute_time()) >= FTEXT_HOLD_MS * 1000ll) {
                combo_done = true;
                return FT_RECORD;
            }
            return FT_NONE;
        }
        combo_slot = -1;                                           // released
        return combo_done ? FT_NONE : FT_PLAY;
    }
    if (!ctrl) return FT_NONE;
    bool shift = kb_held(now, C_LSHIFT) || kb_held(now, C_RSHIFT);
    for (int i = 0; i < 4 + FTEXT_SLOTS - 8; i++)
        if (i < 4 ? kb_held(now, fkeys[i]) && !kb_held(before, fkeys[i])
                  : (extra & ~extra_prev & (1u << (i - 4))) != 0) {
            combo_slot = *slot = i < 4 ? i + (shift ? 4 : 0) : i + 4;
            combo_since = get_absolute_time();
            combo_done = rec_slot >= 0;
            return combo_done ? FT_STOP : FT_NONE;
        }
    return FT_NONE;
}

// ---------------------------------------------------------------------------
// playback

bool ftext_play(int slot) {
    if (play_slot >= 0 || ftext_len(slot) == 0) return false;
    play_slot = slot;
    play_pos = 0;
    play_phase = 0;
    play_next = get_absolute_time();
    memset(&play_out, 0, sizeof(play_out));
    return true;
}

bool ftext_busy(void) { return play_slot >= 0; }

static void press_mods(kb_state_t *s, uint16_t k) {
    if (k & MOD_SHIFT) kb_press(s, KB_LSHIFT_COL, KB_LSHIFT_ROW);
    if (k & MOD_CTRL)  kb_press(s, KB_CTRL_COL, KB_CTRL_ROW);
    if (k & MOD_CMDR)  kb_press(s, KB_CMDR_COL, KB_CMDR_ROW);
}

// SHIFT / CTRL / C= go down MOD_MS before the key and up MOD_MS after it, like real typing: pressed
// in the same moment the C64 (seen on the C64U) sometimes scanned the key without SHIFT - "lo" for "lO"
void ftext_tick(kb_state_t *out) {
    if (play_slot >= 0 && time_reached(play_next)) {
        bool mods = (play_key & (MOD_SHIFT | MOD_CTRL | MOD_CMDR)) != 0;
        memset(&play_out, 0, sizeof(play_out));
        if (play_phase == 1) {                                 // modifiers are down: now the key
            press_mods(&play_out, play_key);
            kb_press_code(&play_out, (uint8_t)(play_key & 0x3F));
            play_phase = 2;
            play_next = make_timeout_time_ms(PRESS_MS);
        } else if (play_phase == 2 && mods) {                  // key up, modifiers still down
            press_mods(&play_out, play_key);
            play_phase = 3;
            play_next = make_timeout_time_ms(MOD_MS);
        } else if (play_phase >= 2) {                          // all up
            play_phase = 0;
            play_next = make_timeout_time_ms(RELEASE_MS);
        } else if (play_pos < st.s.len[play_slot]) {
            play_key = st.s.keys[play_slot][play_pos++];
            if (play_key & (MOD_SHIFT | MOD_CTRL | MOD_CMDR)) {
                press_mods(&play_out, play_key);
                play_phase = 1;
                play_next = make_timeout_time_ms(MOD_MS);
            } else {
                kb_press_code(&play_out, (uint8_t)(play_key & 0x3F));
                play_phase = 2;
                play_next = make_timeout_time_ms(PRESS_MS);
            }
        } else {
            play_slot = -1;                                // done
            memset(&play_out, 0, sizeof(play_out));
        }
    }
    *out = play_out;
}

// ---------------------------------------------------------------------------
// console

bool ftext_clear(int slot) {
    if (slot < 0 || slot >= FTEXT_SLOTS || slot == play_slot) return false;
    st.s.len[slot] = 0;
    memset(st.s.keys[slot], 0, sizeof(st.s.keys[slot]));
    return save();
}

// {SHIFT+CTRL+C=+NAME} as ftext_print_text writes recorded keys (0.2.15 / 0.5.3: backup in the web console)
static bool brace_key(const char **pp, uint16_t *out) {
    const char *p = *pp + 1, *end = strchr(p, '}');
    if (!end) return false;
    uint16_t m = 0;
    for (;;) {
        if (!strncmp(p, "SHIFT+", 6))                   { m |= MOD_SHIFT; p += 6; }
        else if (!strncmp(p, "CTRL+", 5))               { m |= MOD_CTRL;  p += 5; }
        else if (!strncmp(p, "C=+", 3) && p + 3 < end)  { m |= MOD_CMDR;  p += 3; }
        else break;
    }
    size_t len = (size_t)(end - p);
    for (uint8_t code = 0; code < 64; code++) {
        const char *nm = c64_key_name(code);
        if (strlen(nm) == len && !strncmp(nm, p, len)) { *out = (uint16_t)(code | m); *pp = end; return true; }
    }
    return false;
}

// append = add to the slot (long texts come in pieces: console !m<n>+<text>)
int ftext_set_text(int slot, const char *text, bool append) {
    if (slot < 0 || slot >= FTEXT_SLOTS || slot == play_slot) return -1;
    uint16_t n = append ? st.s.len[slot] : 0;
    for (const char *p = text; *p && n < FTEXT_MAX; p++) {
        uint8_t code;
        bool shift;
        uint16_t k;
        if (*p == '{' && brace_key(&p, &k)) { st.s.keys[slot][n++] = k; continue; }
        if (*p == '|') { code = C_RETURN; shift = false; }
        else if (!macro_char_key(*p, &code, &shift)) continue;
        st.s.keys[slot][n++] = (uint16_t)(code | (shift ? MOD_SHIFT : 0));
    }
    st.s.len[slot] = n;
    return save() ? n : -1;
}

void ftext_print(int slot) {
    printf("CTRL + %s (%u key presses): ", ftext_slot_name(slot), ftext_len(slot));
    ftext_print_text(slot);
    printf("\n");
}

static void print_keys(const uint16_t *keys, uint16_t n) {
    for (uint16_t i = 0; i < n; i++) {
        uint16_t k = keys[i];
        uint8_t code = (uint8_t)(k & 0x3F);
        char c = (k & (MOD_CTRL | MOD_CMDR)) ? 0 : macro_key_char(code, (k & MOD_SHIFT) != 0);
        if (c == '\r') printf("|");
        else if (c) printf("%c", c);
        else printf("{%s%s%s%s}", (k & MOD_SHIFT) ? "SHIFT+" : "", (k & MOD_CTRL) ? "CTRL+" : "",
                    (k & MOD_CMDR) ? "C=+" : "", c64_key_name(code));
    }
}

void ftext_print_text(int slot) {
    if (slot >= 0 && slot < FTEXT_SLOTS) print_keys(st.s.keys[slot], st.s.len[slot]);
}

void ftext_print_set_text(int set, int slot) {
    if (set < 0 || set >= FTEXT_SETS || slot < 0 || slot >= FTEXT_SLOTS) return;
    if (set == cur_set) { ftext_print_text(slot); return; }
    const store_t *p = set_flash(set);
    if (p && p->len[slot] <= FTEXT_MAX) print_keys(p->keys[slot], p->len[slot]);
}

// ---------------------------------------------------------------------------
// sets

static bool meta_save(void) {
    if (!write_sector(META_OFFSET, meta.raw, FLASH_PAGE_SIZE)) return false;
    return memcmp((const void *)(XIP_BASE + META_OFFSET), &meta.m, sizeof(meta_t)) == 0;
}

int ftext_set(void) { return cur_set; }

const char *ftext_set_name(int set) { return (set >= 0 && set < FTEXT_SETS) ? meta.m.name[set] : ""; }

bool ftext_use_place(int place) {
    if (place < 0 || place >= FTEXT_PLACES) return false;
    cur_place = place;
    if (meta.m.sel[place] == cur_set) return false;
    if (rec_slot >= 0) ftext_record_stop();      // stored in the set it was recorded for
    play_slot = -1;
    load_set(meta.m.sel[place]);
    printf("F-key set %d%s%s\n", cur_set + 1, meta.m.name[cur_set][0] ? " " : "", meta.m.name[cur_set]);
    return true;
}

bool ftext_select_set(int set) {
    if (set < 0 || set >= FTEXT_SETS || rec_slot >= 0 || play_slot >= 0) return false;
    if (meta.m.sel[cur_place] != set) { meta.m.sel[cur_place] = (uint8_t)set; meta_save(); }
    if (set != cur_set) load_set(set);
    return true;
}

void ftext_name_set(int set, const char *name) {
    if (set < 0 || set >= FTEXT_SETS) return;
    snprintf(meta.m.name[set], sizeof(meta.m.name[set]), "%s", name);
}

bool ftext_save_names(void) { return meta_save(); }
