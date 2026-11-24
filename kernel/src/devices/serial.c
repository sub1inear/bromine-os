/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>

#include "devices/port.h"
#include "devices/smart_port.h"
#include "pros/error.h"
#include "pros/serial.h"
#include "v5_api.h"

#define SERIAL_ENABLE_OPTIONS 0
#define SERIAL_WRITE_FAILED -1

static V5_DeviceT serial_claim(uint8_t port)
{
    return smart_port_claim(port - 1, E_DEVICE_SERIAL);
}

static void serial_release(uint8_t port) { smart_port_release(port - 1); }

static int32_t serial_write_result(int32_t written)
{
    if (written == SERIAL_WRITE_FAILED)
    {
        errno = EIO;
        return PROS_ERR;
    }
    return written;
}

int32_t serial_enable(uint8_t port)
{
    if (port == 0 || port > SMART_PORT_COUNT)
    {
        errno = EINVAL;
        return PROS_ERR;
    }
    V5_DeviceT device = smart_port_claim_unchecked(port - 1);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceGenericSerialEnable(device, SERIAL_ENABLE_OPTIONS);
    serial_release(port);
    return PROS_SUCCESS;
}

int32_t serial_set_baudrate(uint8_t port, int32_t baudrate)
{
    V5_DeviceT device = serial_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceGenericSerialBaudrate(device, baudrate);
    serial_release(port);
    return PROS_SUCCESS;
}

int32_t serial_flush(uint8_t port)
{
    V5_DeviceT device = serial_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceGenericSerialFlush(device);
    serial_release(port);
    return PROS_SUCCESS;
}

int32_t serial_get_read_avail(uint8_t port)
{
    V5_DeviceT device = serial_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t available = vexDeviceGenericSerialReceiveAvail(device);
    serial_release(port);
    return available;
}

int32_t serial_get_write_free(uint8_t port)
{
    V5_DeviceT device = serial_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t space = vexDeviceGenericSerialWriteFree(device);
    serial_release(port);
    return space;
}

int32_t serial_peek_byte(uint8_t port)
{
    V5_DeviceT device = serial_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t byte = vexDeviceGenericSerialPeekChar(device);
    serial_release(port);
    return byte;
}

int32_t serial_read_byte(uint8_t port)
{
    V5_DeviceT device = serial_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t byte = vexDeviceGenericSerialReadChar(device);
    serial_release(port);
    return byte;
}

int32_t serial_read(uint8_t port, uint8_t *buffer, int32_t length)
{
    V5_DeviceT device = serial_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t read = vexDeviceGenericSerialReceive(device, buffer, length);
    serial_release(port);
    return read;
}

int32_t serial_write_byte(uint8_t port, uint8_t buffer)
{
    V5_DeviceT device = serial_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t written = vexDeviceGenericSerialWriteChar(device, buffer);
    serial_release(port);
    return serial_write_result(written);
}

int32_t serial_write(uint8_t port, uint8_t *buffer, int32_t length)
{
    V5_DeviceT device = serial_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t written = vexDeviceGenericSerialTransmit(device, buffer, length);
    serial_release(port);
    return serial_write_result(written);
}
