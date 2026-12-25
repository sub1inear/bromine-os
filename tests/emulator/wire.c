/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <string.h>

#include "internal.h"

#define WIRE_CAPACITY 1024
#define NO_BYTE -1

struct wire
{
    uint8_t data[WIRE_CAPACITY];
    int32_t length;
    bool linked;
};

static struct wire wires[DEVICE_COUNT];
static bool looped;
static bool cable_crossed;

void wire_reset(bool enabled, bool crossed)
{
    memset(wires, 0, sizeof wires);
    looped = enabled;
    cable_crossed = crossed;
}

static struct wire *wire_of(V5_DeviceT device)
{
    int32_t port = device_index((uint32_t)device);
    return looped && port >= 0 ? &wires[port] : NULL;
}

static struct wire *wire_from(V5_DeviceT device)
{
    struct wire *wire = wire_of(device);
    return wire != NULL && cable_crossed ? &wires[(wire - wires) ^ 1] : wire;
}

static int32_t wire_free(V5_DeviceT device)
{
    const struct wire *wire = wire_from(device);
    return wire != NULL ? WIRE_CAPACITY - wire->length : 0;
}

static int32_t wire_pending(V5_DeviceT device)
{
    const struct wire *wire = wire_of(device);
    return wire != NULL ? wire->length : 0;
}

static int32_t wire_send(V5_DeviceT device, const uint8_t *data, int32_t size)
{
    struct wire *wire = wire_from(device);
    if (wire == NULL)
    {
        return 0;
    }
    uint32_t lock = interrupts_lock();
    int32_t space = WIRE_CAPACITY - wire->length;
    int32_t count = size < space ? size : space;
    memcpy(wire->data + wire->length, data, (size_t)count);
    wire->length += count;
    interrupts_unlock(lock);
    return count;
}

static int32_t wire_receive(V5_DeviceT device, uint8_t *data, int32_t size)
{
    struct wire *wire = wire_of(device);
    if (wire == NULL)
    {
        return 0;
    }
    uint32_t lock = interrupts_lock();
    int32_t count = size < wire->length ? size : wire->length;
    memcpy(data, wire->data, (size_t)count);
    wire->length -= count;
    memmove(wire->data, wire->data + count, (size_t)wire->length);
    interrupts_unlock(lock);
    return count;
}

void vexDeviceGenericRadioConnection(V5_DeviceT device, char *link_id, int type,
                                     bool ov)
{
    (void)link_id;
    (void)type;
    (void)ov;
    struct wire *wire = wire_of(device);
    if (wire != NULL)
    {
        wire->linked = true;
    }
}

bool vexDeviceGenericRadioLinkStatus(V5_DeviceT device)
{
    const struct wire *wire = wire_of(device);
    return wire != NULL && wire->linked;
}

int32_t vexDeviceGenericRadioWriteFree(V5_DeviceT device)
{
    return wire_free(device);
}

int32_t vexDeviceGenericRadioReceiveAvail(V5_DeviceT device)
{
    return wire_pending(device);
}

int32_t vexDeviceGenericRadioTransmit(V5_DeviceT device, const uint8_t *data,
                                      uint16_t size)
{
    return wire_send(device, data, size);
}

int32_t vexDeviceGenericRadioReceive(V5_DeviceT device, uint8_t *data,
                                     uint16_t size)
{
    return wire_receive(device, data, size);
}

int32_t vexDeviceGenericSerialWriteFree(V5_DeviceT device)
{
    return wire_free(device);
}

int32_t vexDeviceGenericSerialReceiveAvail(V5_DeviceT device)
{
    return wire_pending(device);
}

int32_t vexDeviceGenericSerialTransmit(V5_DeviceT device, const uint8_t *buffer,
                                       int32_t length)
{
    return wire_send(device, buffer, length);
}

int32_t vexDeviceGenericSerialReceive(V5_DeviceT device, uint8_t *buffer,
                                      int32_t length)
{
    return wire_receive(device, buffer, length);
}

int32_t vexDeviceGenericSerialWriteChar(V5_DeviceT device, uint8_t c)
{
    return wire_send(device, &c, 1);
}

int32_t vexDeviceGenericSerialPeekChar(V5_DeviceT device)
{
    const struct wire *wire = wire_of(device);
    if (wire == NULL)
    {
        return 0;
    }
    return wire->length > 0 ? wire->data[0] : NO_BYTE;
}

int32_t vexDeviceGenericSerialReadChar(V5_DeviceT device)
{
    if (wire_of(device) == NULL)
    {
        return 0;
    }
    uint8_t byte;
    return wire_receive(device, &byte, 1) == 1 ? byte : NO_BYTE;
}

void vexDeviceGenericSerialFlush(V5_DeviceT device)
{
    struct wire *wire = wire_of(device);
    if (wire != NULL)
    {
        wire->length = 0;
    }
}
