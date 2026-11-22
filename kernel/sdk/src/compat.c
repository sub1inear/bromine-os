/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "v5_api.h"

#define AIVISION_FLAGS_SET (1u << 25)
#define AIVISION_RESET (1u << 30)
#define AIVISION_DETECTION 0x17u
#define AIVISION_DISABLE_BITS 0x07u

void vexDeviceAiVisionReset(V5_DeviceT device)
{
    vexDeviceAiVisionModeSet(device, AIVISION_RESET);
}

uint8_t vexDeviceAiVisionEnableGet(V5_DeviceT device)
{
    uint32_t flags = vexDeviceAiVisionStatusGet(device) & 0xff;
    return (flags ^ AIVISION_DISABLE_BITS) & AIVISION_DETECTION;
}

void vexDeviceAiVisionEnableSet(V5_DeviceT device, uint8_t bits,
                                uint8_t bitmask)
{
    uint32_t status = vexDeviceAiVisionStatusGet(device);
    uint32_t mask = bitmask & AIVISION_DETECTION;
    uint32_t enabled =
        ((status ^ AIVISION_DISABLE_BITS) & AIVISION_DETECTION & ~mask) |
        (bits & mask);
    uint32_t flags = (status & 0xff & ~AIVISION_DETECTION) |
                     ((enabled ^ AIVISION_DISABLE_BITS) & AIVISION_DETECTION);
    uint32_t tag_family = (status << 8) & 0x00ff0000;
    vexDeviceAiVisionModeSet(device,
                             tag_family | (flags << 8) | AIVISION_FLAGS_SET);
}

void vexAbsEncReverseFlagSet(uint32_t index, bool value)
{
    V5_DeviceT device = vexDeviceGetByIndex(index);
    if (device != NULL)
    {
        vexDeviceAbsEncReverseFlagSet(device, value);
    }
}
