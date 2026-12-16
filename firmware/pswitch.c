// CBM2 Keyboard – C= held 1.5 s, then + / - : to the next / previous coupled Pico64 (0.2.15 / 0.5.3)
// Copyright (c) 2026 Martin Oswald (1MHz.de) - SPDX-License-Identifier: MIT
//
// Works on the C64 key state that goes out (C64 keyboard, CBM-II keyboard mapped to C64 keys,
// Sven's keyboard), so it is the same everywhere:
//   - C= alone (no other key, no RESTORE) held for PS_HOLD_MS: "armed" (C= itself goes out as
//     usual - alone it does nothing on the C64)
//   - while armed and C= still held: + = next, - = previous coupled Pico64, 1 / 2 / 3 = F-key set
//     (0.2.16 / 0.5.4). These keys do not go out (also not until they are released), so no C=
//     graphics characters or colours appear.
//   - another key before the time: nothing, until C= is released.

#include "pswitch.h"

#include "pico/time.h"

#define PS_HOLD_MS 1500

static enum { PS_IDLE, PS_ARMING, PS_ARMED, PS_BLOCKED } st;
static absolute_time_t since;
// the keys used while armed and their events
static const uint8_t keys[] = { C_PLUS, C_MINUS, C_1, C_2, C_3 };
static const int     evs[]  = { PS_NEXT, PS_PREV, PS_SET1, PS_SET2, PS_SET3 };
#define NKEYS (sizeof(keys) / sizeof(keys[0]))
static bool was[NKEYS], mask[NKEYS];

static int others(const kb_state_t *s) {
    int n = s->restore ? 1 : 0;
    for (uint8_t c = 0; c < 64; c++)
        if (c != C_CMDR && kb_held(s, c)) n++;
    return n;
}

int pswitch_filter(kb_state_t *s) {
    int ev = PS_NONE;
    bool cmdr = kb_held(s, C_CMDR);
    if (!cmdr) {
        st = PS_IDLE;
    } else if (st == PS_IDLE) {
        st = others(s) ? PS_BLOCKED : PS_ARMING;
        since = get_absolute_time();
    } else if (st == PS_ARMING) {
        if (others(s)) st = PS_BLOCKED;
        else if (absolute_time_diff_us(since, get_absolute_time()) >= PS_HOLD_MS * 1000) { st = PS_ARMED; ev = PS_READY; }
    }
    for (unsigned i = 0; i < NKEYS; i++) {
        bool held = kb_held(s, keys[i]);
        if (st == PS_ARMED && held && !was[i]) ev = evs[i];
        was[i] = held;
        if (!held) mask[i] = false;
        else if (st == PS_ARMED) mask[i] = true;
        if (mask[i]) s->cols[keys[i] >> 3] &= (uint8_t)~(1u << (keys[i] & 7));
    }
    return ev;
}

bool pswitch_armed(void) { return st == PS_ARMED; }
