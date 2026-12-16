// CBM2 Keyboard – Bluetooth LE link to a Pico64 Keyboard (or BT-64 / Blue-64)
// Copyright (c) 2026 Martin Oswald (1mhz.de) - SPDX-License-Identifier: MIT
#ifndef CBM2_BLE_LINK_H
#define CBM2_BLE_LINK_H

#include <stdbool.h>
#include "kb.h"

#define PARTNERS 4                  // coupled Pico64 (one settings profile each)

/** Before hci_power_control(HCI_POWER_ON). pair_new = search for one more Pico64 close by
 *  (C= + CTRL held while switching on). */
void ble_link_init(bool pair_new);
bool ble_link_ready(void);           // connected and characteristic found
bool ble_link_scanning(void);
void ble_link_send(const kb_state_t *s);   // new state (sent as soon as possible)
void ble_link_tick(void);            // call every 2 ms: retries pending writes
void ble_link_status(void);
void ble_link_reconnect(void);       // disconnect and search again
void ble_link_enable(bool on);       // off: disconnect, stop searching (cable in use)
bool ble_link_pairing(void);         // searching for a Pico64 close by (not coupled yet)
bool ble_link_take_coupled(void);    // true once after a new coupling
const char *ble_link_partner_short(void);   // last 4 hex digits of the current / last Pico64, "" = none
const char *ble_link_place_short(int i);    // the same for place 0..PARTNERS-1, "" = free
int  ble_link_place(void);           // place of the connected Pico64, -1 = not connected
int  ble_link_last_place(void);      // place connected last (also before connecting), -1 = none
void ble_link_forget(int i);         // forget the coupled Pico64 on place i
bool ble_link_switch(int dir);       // C= + Prev / Next: to the next coupled Pico64 in reach (false: < 2 coupled)
int  ble_link_count(void);           // coupled Pico64
void ble_link_pair_new(void);        // search close by and add (or refresh) a Pico64

#endif
