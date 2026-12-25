/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>
#include <stdio.h>

#include "devices/registry.h"
#include "devices/smart_port.h"
#include "kapi.h"
#include "pros/error.h"
#include "pros/link.h"
#include "system/messages.h"
#include "v5_api.h"

#define LINK_START_BYTE 0x33
#define LINK_HEADER_SIZE 3
#define LINK_CHECKSUM_SIZE 1
#define LINK_FRAME_OVERHEAD (LINK_HEADER_SIZE + LINK_CHECKSUM_SIZE)
#define LINK_START_SIZE 1
#define LINK_HEADER_START 0
#define LINK_HEADER_SIZE_LOW 1
#define LINK_HEADER_SIZE_HIGH 2
#define BYTE_BITS 8
#define BYTE_MASK 0xff

typedef int32_t (*link_space_fn_t)(V5_DeviceT device);

static V5_DeviceT link_claim(uint8_t port)
{
    return smart_port_claim(port - 1, E_DEVICE_SERIAL);
}

static void link_release(uint8_t port) { smart_port_release(port - 1); }

static void link_report(uint8_t port, const char *problem)
{
    dprintf(KDBG_FILENO, MESSAGE_ERROR "%s in port %d\n", problem, port);
}

static V5_DeviceT link_claim_transfer(uint8_t port, const void *buffer,
                                      int32_t size, link_space_fn_t space)
{
    if (buffer == NULL)
    {
        errno = EINVAL;
        return NULL;
    }
    V5_DeviceT device = link_claim(port);
    if (device == NULL)
    {
        return NULL;
    }
    if (!vexDeviceGenericRadioLinkStatus(device))
    {
        link_release(port);
        errno = ENXIO;
        return NULL;
    }
    if (size > space(device))
    {
        link_release(port);
        errno = EBUSY;
        return NULL;
    }
    return device;
}

static uint32_t link_clear(V5_DeviceT device)
{
    uint8_t discarded[LINK_BUFFER_SIZE];
    uint32_t cleared = 0;
    int32_t pending = vexDeviceGenericRadioReceiveAvail(device);
    while (pending > 0)
    {
        uint32_t chunk =
            pending < LINK_BUFFER_SIZE ? (uint32_t)pending : LINK_BUFFER_SIZE;
        int32_t received =
            vexDeviceGenericRadioReceive(device, discarded, chunk);
        if (received <= 0)
        {
            break;
        }
        cleared += received;
        pending -= received;
    }
    return cleared;
}

static void link_header(uint8_t header[LINK_HEADER_SIZE], uint16_t size)
{
    header[LINK_HEADER_START] = LINK_START_BYTE;
    header[LINK_HEADER_SIZE_LOW] = size & BYTE_MASK;
    header[LINK_HEADER_SIZE_HIGH] = (size >> BYTE_BITS) & BYTE_MASK;
}

static uint16_t link_header_size(const uint8_t header[LINK_HEADER_SIZE])
{
    return header[LINK_HEADER_SIZE_LOW] |
           (uint16_t)(header[LINK_HEADER_SIZE_HIGH] << BYTE_BITS);
}

static uint8_t link_checksum(const uint8_t header[LINK_HEADER_SIZE],
                             const uint8_t *data, uint16_t size)
{
    uint8_t checksum = 0;
    for (uint32_t i = 0; i < LINK_HEADER_SIZE; i++)
    {
        checksum ^= header[i];
    }
    for (uint32_t i = 0; i < size; i++)
    {
        checksum ^= data[i];
    }
    return checksum;
}

static uint32_t link_connect(uint8_t port, const char *link_id,
                             link_type_e_t type, bool override)
{
    uint8_t index = port - 1;
    V5_DeviceT device = smart_port_claim_unchecked(index);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    v5_device_e_t plugged = registry_get_plugged_type(index);
    if (plugged != E_DEVICE_RADIO && plugged != E_DEVICE_NONE)
    {
        smart_port_release(index);
        errno = ENODEV;
        return PROS_ERR;
    }
    vexDeviceGenericRadioConnection(device, (char *)link_id, type, override);
    registry_unbind_port(index);
    smart_port_release(index);
    return PROS_SUCCESS;
}

uint32_t link_init(uint8_t port, const char *link_id, link_type_e_t type)
{
    return link_connect(port, link_id, type, false);
}

uint32_t link_init_override(uint8_t port, const char *link_id,
                            link_type_e_t type)
{
    return link_connect(port, link_id, type, true);
}

bool link_connected(uint8_t port)
{
    V5_DeviceT device = link_claim(port);
    if (device == NULL)
    {
        return false;
    }
    bool connected = vexDeviceGenericRadioLinkStatus(device);
    link_release(port);
    return connected;
}

uint32_t link_raw_receivable_size(uint8_t port)
{
    V5_DeviceT device = link_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    uint32_t size = vexDeviceGenericRadioReceiveAvail(device);
    link_release(port);
    return size;
}

uint32_t link_raw_transmittable_size(uint8_t port)
{
    V5_DeviceT device = link_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    uint32_t size = vexDeviceGenericRadioWriteFree(device);
    link_release(port);
    return size;
}

uint32_t link_transmit_raw(uint8_t port, void *data, uint16_t data_size)
{
    V5_DeviceT device = link_claim_transfer(port, data, data_size,
                                            vexDeviceGenericRadioWriteFree);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    uint32_t sent = vexDeviceGenericRadioTransmit(device, data, data_size);
    link_release(port);
    return sent;
}

uint32_t link_receive_raw(uint8_t port, void *dest, uint16_t data_size)
{
    V5_DeviceT device = link_claim_transfer(port, dest, data_size,
                                            vexDeviceGenericRadioReceiveAvail);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    uint32_t received = vexDeviceGenericRadioReceive(device, dest, data_size);
    link_release(port);
    return received;
}

uint32_t link_transmit(uint8_t port, void *data, uint16_t data_size)
{
    V5_DeviceT device =
        link_claim_transfer(port, data, data_size + LINK_FRAME_OVERHEAD,
                            vexDeviceGenericRadioWriteFree);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    uint8_t header[LINK_HEADER_SIZE];
    link_header(header, data_size);
    uint8_t checksum = link_checksum(header, data, data_size);

    uint32_t sent = 0;
    sent += vexDeviceGenericRadioTransmit(device, header, LINK_HEADER_SIZE);
    sent += vexDeviceGenericRadioTransmit(device, data, data_size);
    sent +=
        vexDeviceGenericRadioTransmit(device, &checksum, LINK_CHECKSUM_SIZE);
    link_release(port);
    return sent;
}

static bool link_receive_frame(uint8_t port, V5_DeviceT device, uint8_t *dest,
                               uint16_t data_size)
{
    uint8_t header[LINK_HEADER_SIZE];
    int32_t received =
        vexDeviceGenericRadioReceive(device, header, LINK_START_SIZE);
    if (received != LINK_START_SIZE ||
        header[LINK_HEADER_START] != LINK_START_BYTE)
    {
        link_report(port, "invalid link header");
        return false;
    }
    received = vexDeviceGenericRadioReceive(device, header + LINK_START_SIZE,
                                            LINK_HEADER_SIZE - LINK_START_SIZE);
    if (received != LINK_HEADER_SIZE - LINK_START_SIZE ||
        link_header_size(header) != data_size)
    {
        link_report(port, "unexpected link frame size");
        link_clear(device);
        return false;
    }
    received = vexDeviceGenericRadioReceive(device, dest, data_size);
    if (received != data_size)
    {
        link_report(port, "incomplete link frame");
        link_clear(device);
        return false;
    }
    uint8_t checksum;
    received =
        vexDeviceGenericRadioReceive(device, &checksum, LINK_CHECKSUM_SIZE);
    if (received != LINK_CHECKSUM_SIZE ||
        checksum != link_checksum(header, dest, data_size))
    {
        link_report(port, "link checksum mismatch");
        return false;
    }
    return true;
}

uint32_t link_receive(uint8_t port, void *dest, uint16_t data_size)
{
    V5_DeviceT device =
        link_claim_transfer(port, dest, data_size + LINK_FRAME_OVERHEAD,
                            vexDeviceGenericRadioReceiveAvail);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    bool valid = link_receive_frame(port, device, dest, data_size);
    link_release(port);
    if (!valid)
    {
        errno = EBADMSG;
        return PROS_ERR;
    }
    return data_size;
}

uint32_t link_clear_receive_buf(uint8_t port)
{
    V5_DeviceT device = link_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    uint32_t cleared = link_clear(device);
    link_release(port);
    return cleared;
}
