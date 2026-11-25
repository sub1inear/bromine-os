/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef DEVICES_PORT_H
#define DEVICES_PORT_H

#include <stdbool.h>
#include <stdint.h>

#include "v5_apitypes.h"

#pragma GCC visibility push(hidden)

#ifdef __cplusplus
extern "C"
{
#endif

#define SMART_PORT_USER_COUNT 21
#define SMART_PORT_COUNT 22
#define INTERNAL_ADI_PORT 22
#define PORT_INDEX_COUNT V5_MAX_DEVICE_PORTS
#define PORT_INDEX_BATTERY 24
#define PORT_INDEX_CONTROLLER_MASTER 25
#define PORT_INDEX_CONTROLLER_PARTNER 26

void port_lock_initialize(void);
bool port_lock(uint8_t index);
void port_unlock(uint8_t index);
void port_lock_all(void);
void port_unlock_all(void);

#ifdef __cplusplus
}
#endif

#pragma GCC visibility pop

#endif
