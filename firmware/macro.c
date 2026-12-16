// CBM2 Keyboard – types short texts (macros) on the C64 keyboard
// Copyright (c) 2026 Martin Oswald (1MHz.de) - SPDX-License-Identifier: MIT
//
// Every character: key pressed for PRESS_MS, released for RELEASE_MS (SHIFT MOD_MS before and after) - long
// enough for the KERNAL (scans every 1/60 s), also over Bluetooth.

#include "macro.h"

#include <stdio.h>
#include <string.h>
#include "pico/time.h"

#define PRESS_MS   70
#define RELEASE_MS 50

static const uint8_t letters[26] = {
    C_A, C_B, C_C, C_D, C_E, C_F, C_G, C_H, C_I, C_J, C_K, C_L, C_M,
    C_N, C_O, C_P, C_Q, C_R, C_S, C_T, C_U, C_V, C_W, C_X, C_Y, C_Z,
};
static const uint8_t digits[10] = { C_0, C_1, C_2, C_3, C_4, C_5, C_6, C_7, C_8, C_9 };

static const struct { char c; uint8_t code; bool shift; } symbols[] = {
    {' ', C_SPACE, false}, {'\r', C_RETURN, false},
    {'\n', C_RETURN, true},                   // \n = SHIFT + RETURN: next line, not executed
    {'"', C_2, true}, {'*', C_STAR, false},   // (up to 0.5.1 these two were inside the comment above)
    {',', C_COMMA, false}, {'.', C_PERIOD, false}, {':', C_COLON, false}, {';', C_SEMI, false},
    {'/', C_SLASH, false}, {'=', C_EQUAL, false}, {'+', C_PLUS, false}, {'-', C_MINUS, false},
    {'@', C_AT, false}, {'!', C_1, true}, {'$', C_4, true}, {'%', C_5, true}, {'(', C_8, true}, {')', C_9, true},
    {'#', C_3, true}, {'&', C_6, true}, {'\'', C_7, true}, {'<', C_COMMA, true}, {'>', C_PERIOD, true},
    {'?', C_SLASH, true}, {'[', C_COLON, true}, {']', C_SEMI, true}, {'^', C_UPARROW, false},
};

static char text_buf[64];       // up to 63 characters (the "gekoppelt ..." message with a long test version)
static const char *text;
static size_t pos;
#define MOD_MS 25
static uint8_t key_code;
static bool    key_shift;
static uint8_t phase;            // 0 up, 1 SHIFT only, 2 key down, 3 SHIFT only after
static absolute_time_t next;
static kb_state_t current;

bool macro_start(const char *t) {
    if (text || !t) return false;
    snprintf(text_buf, sizeof(text_buf), "%s", t);      // the caller's buffer may change
    text = text_buf;
    pos = 0;
    phase = 0;
    next = get_absolute_time();
    memset(&current, 0, sizeof(current));
    return true;
}

bool macro_busy(void) { return text != 0; }

bool macro_char_key(char c, uint8_t *code_out, bool *shift_out) {
    uint8_t code = C_NONE;
    bool shift = false;
    if (c >= 'a' && c <= 'z') code = letters[c - 'a'];
    else if (c >= 'A' && c <= 'Z') { code = letters[c - 'A']; shift = true; }
    else if (c >= '0' && c <= '9') code = digits[c - '0'];
    else {
        for (size_t i = 0; i < sizeof(symbols) / sizeof(symbols[0]); i++)
            if (symbols[i].c == c) { code = symbols[i].code; shift = symbols[i].shift; break; }
    }
    if (code == C_NONE) return false;
    *code_out = code;
    *shift_out = shift;
    return true;
}

char macro_key_char(uint8_t code, bool shift) {
    if (code == C_RETURN) return shift ? 0 : '\r';
    for (int i = 0; i < 26; i++) if (letters[i] == code) return (char)((shift ? 'A' : 'a') + i);
    if (!shift) for (int i = 0; i < 10; i++) if (digits[i] == code) return (char)('0' + i);
    for (size_t i = 0; i < sizeof(symbols) / sizeof(symbols[0]); i++)
        if (symbols[i].code == code && symbols[i].shift == shift && symbols[i].c != '\r' && symbols[i].c != '\n')
            return symbols[i].c;
    return 0;
}

// SHIFT goes down MOD_MS before the key and up MOD_MS after it (pressed in the same moment the
// C64U sometimes scanned the key without SHIFT)

void macro_tick(kb_state_t *out) {
    if (text && time_reached(next)) {
        memset(&current, 0, sizeof(current));
        if (phase == 1) {
            kb_press(&current, KB_LSHIFT_COL, KB_LSHIFT_ROW);
            kb_press_code(&current, key_code);
            phase = 2;
            next = make_timeout_time_ms(PRESS_MS);
        } else if (phase == 2 && key_shift) {
            kb_press(&current, KB_LSHIFT_COL, KB_LSHIFT_ROW);
            phase = 3;
            next = make_timeout_time_ms(MOD_MS);
        } else if (phase >= 2) {                       // release
            phase = 0;
            next = make_timeout_time_ms(RELEASE_MS);
        } else {
            while (text[pos] && !macro_char_key(text[pos], &key_code, &key_shift)) pos++;   // skip unknown
            if (text[pos]) {
                pos++;
                if (key_shift) { kb_press(&current, KB_LSHIFT_COL, KB_LSHIFT_ROW); phase = 1; next = make_timeout_time_ms(MOD_MS); }
                else           { kb_press_code(&current, key_code); phase = 2; next = make_timeout_time_ms(PRESS_MS); }
            } else {
                text = 0;                              // done
                memset(&current, 0, sizeof(current));
            }
        }
    }
    *out = current;
}

// names of the C64 keys (key log, !m)
static const char *const names[64] = {
    "INST/DEL", "RETURN", "CRSR LR", "F7", "F1", "F3", "F5", "CRSR UD",
    "3", "W", "A", "4", "Z", "S", "E", "LSHIFT",
    "5", "R", "D", "6", "C", "F", "T", "X",
    "7", "Y", "G", "8", "B", "H", "U", "V",
    "9", "I", "J", "0", "M", "K", "O", "N",
    "+", "P", "L", "-", ".", ":", "@", ",",
    "POUND", "*", ";", "CLR/HOME", "RSHIFT", "=", "UP ARROW", "/",
    "1", "LEFT ARROW", "CTRL", "2", "SPACE", "C=", "Q", "RUN/STOP",
};

const char *c64_key_name(uint8_t code) { return code < 64 ? names[code] : "?"; }
