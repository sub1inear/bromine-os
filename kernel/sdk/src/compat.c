/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "v5_aivision.h"
#include "v5_api.h"

void vexDeviceAiVisionReset(V5_DeviceT device)
{
    vexDeviceAiVisionModeSet(device, AIVISION_MODE_RESET);
}

uint8_t vexDeviceAiVisionEnableGet(V5_DeviceT device)
{
    uint32_t flags =
        vexDeviceAiVisionStatusGet(device) & AIVISION_STATUS_FLAGS_MASK;
    return (flags ^ AIVISION_FLAGS_DISABLE) & AIVISION_FLAGS_DETECTION;
}

void vexDeviceAiVisionEnableSet(V5_DeviceT device, uint8_t bits,
                                uint8_t bitmask)
{
    uint32_t status = vexDeviceAiVisionStatusGet(device);
    uint32_t mask = bitmask & AIVISION_FLAGS_DETECTION;
    uint32_t enabled =
        ((status ^ AIVISION_FLAGS_DISABLE) & AIVISION_FLAGS_DETECTION & ~mask) |
        (bits & mask);
    uint32_t flags =
        (status & AIVISION_STATUS_FLAGS_MASK & ~AIVISION_FLAGS_DETECTION) |
        ((enabled ^ AIVISION_FLAGS_DISABLE) & AIVISION_FLAGS_DETECTION);
    uint32_t tag_family =
        (status << AIVISION_MODE_STATUS_SHIFT) & AIVISION_MODE_PARAMETER_MASK;
    vexDeviceAiVisionModeSet(device, tag_family |
                                         (flags << AIVISION_MODE_FLAGS_SHIFT) |
                                         AIVISION_MODE_FLAGS_SET);
}

void vexAbsEncReverseFlagSet(uint32_t index, bool value)
{
    V5_DeviceT device = vexDeviceGetByIndex(index);
    if (device != NULL)
    {
        vexDeviceAbsEncReverseFlagSet(device, value);
    }
}
