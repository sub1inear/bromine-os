/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef DEVICES_SMART_PORT_H
#define DEVICES_SMART_PORT_H

#include <stdint.h>

#include "pros/device.h"
#include "v5_apitypes.h"

#ifdef __cplusplus
extern "C"
{
#define v5_device_e_t pros::c::v5_device_e_t
#endif

V5_DeviceT smart_port_claim(uint8_t index, v5_device_e_t type);
void smart_port_release(uint8_t index);

#ifdef __cplusplus
#undef v5_device_e_t
}
#endif

#endif
