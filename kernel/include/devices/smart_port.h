/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef DEVICES_SMART_PORT_H
#define DEVICES_SMART_PORT_H

#include <stdbool.h>
#include <stdint.h>

#include "pros/device.h"
#include "v5_apitypes.h"

#pragma GCC visibility push(hidden)

#ifdef __cplusplus
extern "C"
{
#define v5_device_e_t pros::c::v5_device_e_t
#endif

#define SMART_PORT_POLL_MS 5

typedef bool (*smart_port_ready_fn_t)(V5_DeviceT device);

V5_DeviceT smart_port_claim(uint8_t index, v5_device_e_t type);
V5_DeviceT smart_port_claim_unchecked(uint8_t index);
void smart_port_release(uint8_t index);
V5_DeviceT smart_port_wait(uint8_t index, v5_device_e_t type, V5_DeviceT device,
                           smart_port_ready_fn_t ready, uint32_t *elapsed_ms,
                           uint32_t timeout_ms);

static inline uint32_t smart_port_data_rate(uint32_t rate, uint32_t step)
{
    return rate < step ? step : rate - rate % step;
}

#ifdef __cplusplus
#undef v5_device_e_t
}
#endif

#pragma GCC visibility pop

#endif
