/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef DEVICES_ADI_H
#define DEVICES_ADI_H

#include <stdint.h>

#define ADI_PORT_COUNT 8
#define ADI_LED_COUNT_MAX 64
#define ADI_HANDLE_SMART_PORT_BITS 16
#define ADI_HANDLE_SMART_PORT_MASK ((1u << ADI_HANDLE_SMART_PORT_BITS) - 1)

static inline int32_t adi_handle_make(uint8_t smart_port, uint8_t adi_port)
{
    return (int32_t)(((uint32_t)adi_port << ADI_HANDLE_SMART_PORT_BITS) |
                     smart_port);
}

static inline uint8_t adi_handle_smart_port(int32_t handle)
{
    return (uint8_t)((uint32_t)handle & ADI_HANDLE_SMART_PORT_MASK);
}

static inline uint8_t adi_handle_adi_port(int32_t handle)
{
    return (uint8_t)((uint32_t)handle >> ADI_HANDLE_SMART_PORT_BITS);
}

#endif
