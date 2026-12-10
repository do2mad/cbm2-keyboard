// CBM2 Keyboard – types short texts (macros) on the C64 keyboard
// Copyright (c) 2026 Martin Oswald (1MHz.de) - SPDX-License-Identifier: MIT
#ifndef CBM2_MACRO_H
#define CBM2_MACRO_H

#include <stdbool.h>
#include "kb.h"

/** Start typing text: lower case = key without SHIFT, \r = RETURN, digits,
 *  space and " * , . : ; / = + - @ ! $ % ( ) # & ' < > ? [ ] ^. At most 63 characters. */
bool macro_start(const char *text);
bool macro_busy(void);
/** The C64 key (matrix code) and SHIFT for a character as above; false = no key for it. */
bool macro_char_key(char c, uint8_t *code, bool *shift);
/** The other way round (for the console): character or 0 (then the caller writes the key name). */
char macro_key_char(uint8_t code, bool shift);
/** Call every 2 ms: fills *out with the key state to show now. */
void macro_tick(kb_state_t *out);

/** Name of a C64 key (matrix code 0..63). */
const char *c64_key_name(uint8_t code);

#endif
