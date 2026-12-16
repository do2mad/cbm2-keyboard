// CBM2 Keyboard – no Bluetooth (RP2040 boards without radio): stubs for ble_link.h
// Copyright (c) 2026 Martin Oswald (1mhz.de) - SPDX-License-Identifier: MIT
#include <stdio.h>
#include "ble_link.h"

void ble_link_init(bool pair_new) { (void)pair_new; }
bool ble_link_pairing(void) { return false; }
bool ble_link_take_coupled(void) { return false; }
const char *ble_link_partner_short(void) { return ""; }
void ble_link_pair_new(void) {}
const char *ble_link_place_short(int i) { (void)i; return ""; }
int  ble_link_place(void) { return -1; }
int  ble_link_last_place(void) { return -1; }
void ble_link_forget(int i) { (void)i; }
bool ble_link_switch(int dir) { (void)dir; return false; }
int  ble_link_count(void) { return 0; }
bool ble_link_ready(void) { return false; }
bool ble_link_scanning(void) { return false; }
void ble_link_send(const kb_state_t *s) { (void)s; }
void ble_link_tick(void) {}
void ble_link_status(void) { printf("Bluetooth: none (RP2040 board, cable only)\n"); }
void ble_link_reconnect(void) {}
void ble_link_enable(bool on) { (void)on; }
