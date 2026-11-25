/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef DEVICES_REGISTRY_H
#define DEVICES_REGISTRY_H

#include <stdbool.h>
#include <stdint.h>

#include "pros/apix.h"
#include "v5_apitypes.h"

#pragma GCC visibility push(hidden)

#ifdef __cplusplus
extern "C"
{
#define v5_device_e_t pros::c::v5_device_e_t
#endif

void registry_initialize(void);
void registry_update(void);
bool registry_check_binding(uint8_t index, v5_device_e_t expected);
V5_DeviceT registry_get_device(uint8_t index);
v5_device_e_t registry_get_plugged(uint8_t index);

#ifdef __cplusplus
#undef v5_device_e_t
}
#endif

#pragma GCC visibility pop

#endif
