/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>

#include "devices/smart_port.h"
#include "pros/distance.h"
#include "pros/error.h"
#include "v5_api.h"

#define DISTANCE_STATUS_READY 0x82
#define DISTANCE_STATUS_READY_ALTERNATE 0x86

static V5_DeviceT distance_claim(uint8_t port)
{
    V5_DeviceT device = smart_port_claim(port - 1, E_DEVICE_DISTANCE);
    if (device == NULL)
    {
        return NULL;
    }
    uint32_t status = vexDeviceDistanceStatusGet(device);
    if (status != DISTANCE_STATUS_READY &&
        status != DISTANCE_STATUS_READY_ALTERNATE)
    {
        smart_port_release(port - 1);
        errno = EAGAIN;
        return NULL;
    }
    return device;
}

static void distance_release(uint8_t port) { smart_port_release(port - 1); }

int32_t distance_get(uint8_t port)
{
    V5_DeviceT device = distance_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t distance = (int32_t)vexDeviceDistanceDistanceGet(device);
    distance_release(port);
    return distance;
}

int32_t distance_get_confidence(uint8_t port)
{
    V5_DeviceT device = distance_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t confidence = (int32_t)vexDeviceDistanceConfidenceGet(device);
    distance_release(port);
    return confidence;
}

int32_t distance_get_object_size(uint8_t port)
{
    V5_DeviceT device = distance_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t size = vexDeviceDistanceObjectSizeGet(device);
    distance_release(port);
    return size;
}

double distance_get_object_velocity(uint8_t port)
{
    V5_DeviceT device = distance_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    double velocity = vexDeviceDistanceObjectVelocityGet(device);
    distance_release(port);
    return velocity;
}
