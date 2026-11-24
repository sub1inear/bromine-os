/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "pros/rotation.h"
#include "devices/smart_port.h"
#include "pros/error.h"
#include "v5_api.h"

#define ROTATION_STATUS_TIMEOUT_MS 1000

static V5_DeviceT rotation_claim(uint8_t port)
{
    return smart_port_claim(port - 1, E_DEVICE_ROTATION);
}

static void rotation_release(uint8_t port) { smart_port_release(port - 1); }

static bool rotation_ready(V5_DeviceT device)
{
    return vexDeviceAbsEncStatusGet(device) != 0;
}

int32_t rotation_reset(uint8_t port)
{
    V5_DeviceT device = rotation_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceAbsEncReset(device);
    rotation_release(port);
    return PROS_SUCCESS;
}

int32_t rotation_set_data_rate(uint8_t port, uint32_t rate)
{
    V5_DeviceT device = rotation_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceAbsEncDataRateSet(
        device, smart_port_data_rate(rate, ROTATION_MINIMUM_DATA_RATE));
    rotation_release(port);
    return PROS_SUCCESS;
}

int32_t rotation_set_position(uint8_t port, int32_t position)
{
    V5_DeviceT device = rotation_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceAbsEncPositionSet(device, position);
    rotation_release(port);
    return PROS_SUCCESS;
}

int32_t rotation_reset_position(uint8_t port)
{
    return rotation_set_position(port, 0);
}

int32_t rotation_get_position(uint8_t port)
{
    V5_DeviceT device = rotation_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t position = vexDeviceAbsEncPositionGet(device);
    rotation_release(port);
    return position;
}

int32_t rotation_get_velocity(uint8_t port)
{
    V5_DeviceT device = rotation_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t velocity = vexDeviceAbsEncVelocityGet(device);
    rotation_release(port);
    return velocity;
}

int32_t rotation_get_angle(uint8_t port)
{
    V5_DeviceT device = rotation_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t angle = vexDeviceAbsEncAngleGet(device);
    rotation_release(port);
    return angle;
}

int32_t rotation_set_reversed(uint8_t port, bool value)
{
    V5_DeviceT device = rotation_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceAbsEncReverseFlagSet(device, value);
    rotation_release(port);
    return PROS_SUCCESS;
}

int32_t rotation_init_reverse(uint8_t port, bool reverse_flag)
{
    V5_DeviceT device = rotation_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    uint32_t elapsed_ms = 0;
    if (smart_port_wait(port - 1, E_DEVICE_ROTATION, device, rotation_ready,
                        &elapsed_ms, ROTATION_STATUS_TIMEOUT_MS) == NULL)
    {
        return PROS_ERR;
    }
    vexAbsEncReverseFlagSet(port - 1, reverse_flag);
    rotation_release(port);
    return PROS_SUCCESS;
}

int32_t rotation_reverse(uint8_t port)
{
    V5_DeviceT device = rotation_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceAbsEncReverseFlagSet(device,
                                  !vexDeviceAbsEncReverseFlagGet(device));
    rotation_release(port);
    return PROS_SUCCESS;
}

int32_t rotation_get_reversed(uint8_t port)
{
    V5_DeviceT device = rotation_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t reversed = vexDeviceAbsEncReverseFlagGet(device);
    rotation_release(port);
    return reversed;
}
