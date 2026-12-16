// CBM2 Keyboard – C= held 1.5 s, then + / - : to the next / previous coupled Pico64
// Copyright (c) 2026 Martin Oswald (1MHz.de) - SPDX-License-Identifier: MIT
#ifndef PSWITCH_H
#define PSWITCH_H

#include <stdbool.h>
#include "kb.h"

enum { PS_NONE = 0, PS_READY, PS_NEXT, PS_PREV, PS_SET1, PS_SET2, PS_SET3 };
/** Every scan with the keys about to go out: masks + / - / 1 / 2 / 3 while armed, returns PS_... */
int  pswitch_filter(kb_state_t *s);
bool pswitch_armed(void);

#endif
