// CBM2 Keyboard / C64 Keyboard – macros on the function keys (CTRL + F1..F8), recorded on the keyboard
// Copyright (c) 2026 Martin Oswald (1MHz.de) - SPDX-License-Identifier: MIT
#ifndef CBM2_FTEXT_H
#define CBM2_FTEXT_H

#include <stdbool.h>
#include <stdint.h>
#include "kb.h"

#if KB_C64
#define FTEXT_SLOTS 8            // F1..F8
#else
#define FTEXT_SLOTS 10           // CBM-II keyboard: F1..F10
#endif
#define FTEXT_MAX   500          // key presses per slot
#define FTEXT_SETS  3            // sets of texts (0.5.4 / 0.2.4)
#define FTEXT_PLACES 5           // the set of coupled Pico64 1..4 and the cable
#define FTEXT_SET_NAME_LEN 10

void ftext_init(void);                              // reads the flash sector
uint16_t ftext_len(int slot);                       // slot 0..3 = F1 / F3 / F5 / F7, 4..7 = F2 / F4 / F6 / F8, 8 / 9 = F9 / F10
const char *ftext_slot_name(int slot);              // "F1".."F10"

/** Recording: from now on every key press is stored (the keys still go to the C64). */
void ftext_record_start(int slot);
int  ftext_recording(void);                         // slot being recorded, -1 = none
uint16_t ftext_record_count(void);
/** Called with every new debounced key state while recording. */
void ftext_record_keys(const kb_state_t *now, const kb_state_t *before);
/** End the recording and store it in flash (0 key presses = slot empty). Returns the count,
 *  -2 = flash error. */
int  ftext_record_stop(void);

/** CTRL + F-key (no C=), called every scan: short press (on release) = play, held FTEXT_HOLD_MS =
 *  record into this key; while recording a new CTRL + F-key ends the recording. *slot = the key. */
#define FTEXT_HOLD_MS 2000
/** F9 (bit 0) and F10 (bit 1) of the CBM-II keyboard: no C64 keys, set before every ftext_combo. */
void ftext_set_extra(uint8_t f9_f10);
typedef enum { FT_NONE, FT_PLAY, FT_RECORD, FT_STOP } ft_event_t;
ft_event_t ftext_combo(const kb_state_t *now, const kb_state_t *before, int *slot);
/** True while CTRL (without C=) is held or a CTRL + F-key is going on: the F-keys do not go out. */
bool ftext_fkeys_masked(const kb_state_t *s);

bool ftext_play(int slot);                          // false: empty or busy
bool ftext_busy(void);
void ftext_tick(kb_state_t *out);                   // every scan while busy: the keys to send

bool ftext_clear(int slot);                         // and store
/** Console: set a slot from text (macro.c characters, | = RETURN), and store. */
int  ftext_set_text(int slot, const char *text, bool append);   // text as ftext_print_text writes it
void ftext_print(int slot);                         // console: the slot as text
void ftext_print_text(int slot);                    // only the text (| = RETURN, {..} = other keys)
void ftext_print_set_text(int set, int slot);       // the same from any set (0..FTEXT_SETS-1)

/** Sets: every place (coupled Pico64 0..3, cable 4) has its own set. */
int  ftext_set(void);                               // set in use, 0..FTEXT_SETS-1
bool ftext_use_place(int place);                    // the link changed: load its set (true = another set)
bool ftext_select_set(int set);                     // for the place in use, stored; false = busy
const char *ftext_set_name(int set);
void ftext_name_set(int set, const char *name);     // not stored yet:
bool ftext_save_names(void);

#endif
