/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>
#include <stdio.h>

#include "devices/port.h"
#include "devices/registry.h"
#include "kapi.h"
#include "system/messages.h"
#include "v5_api.h"

struct binding
{
    v5_device_e_t type;
    V5_DeviceT device;
};

static struct binding bindings[SMART_PORT_COUNT];
static V5_DeviceType plugged_types[V5_MAX_DEVICE_PORTS];
static uint32_t reported_ports;

static bool in_range(uint8_t index, uint8_t count)
{
    if (index >= count)
    {
        errno = ENXIO;
        return false;
    }
    return true;
}

static bool is_user_port(uint8_t index)
{
    return in_range(index, SMART_PORT_USER_COUNT);
}

static v5_device_e_t plugged_type(uint8_t index)
{
    return (v5_device_e_t)plugged_types[index];
}

static void bind(uint8_t index, v5_device_e_t type)
{
    bindings[index] = (struct binding){
        .type = type,
        .device = vexDeviceGetByIndex(index),
    };
}

static void report_once(uint8_t index, const char *problem)
{
    uint32_t bit = 1u << index;
    if (!(reported_ports & bit))
    {
        reported_ports |= bit;
        dprintf(KDBG_FILENO, MESSAGE_ERROR "%s in port %d\n", problem,
                index + 1);
    }
}

void registry_initialize(void)
{
    registry_update();
    for (uint8_t index = 0; index < SMART_PORT_COUNT; index++)
    {
        bind(index, plugged_type(index));
    }
}

void registry_update(void) { vexDeviceGetStatus(plugged_types); }

int registry_bind_port(uint8_t port, v5_device_e_t device_type)
{
    if (!is_user_port(port))
    {
        return PROS_ERR;
    }
    v5_device_e_t plugged = plugged_type(port);
    if (bindings[port].type != E_DEVICE_NONE ||
        (plugged != E_DEVICE_NONE && plugged != device_type))
    {
        errno = EADDRINUSE;
        return PROS_ERR;
    }
    bind(port, device_type);
    return PROS_SUCCESS;
}

int registry_unbind_port(uint8_t port)
{
    if (!is_user_port(port))
    {
        return PROS_ERR;
    }
    bindings[port] = (struct binding){.type = E_DEVICE_NONE};
    return PROS_SUCCESS;
}

v5_device_e_t registry_get_bound_type(uint8_t port)
{
    if (!is_user_port(port))
    {
        return E_DEVICE_UNDEFINED;
    }
    return bindings[port].type;
}

v5_device_e_t registry_get_plugged_type(uint8_t port)
{
    if (!is_user_port(port))
    {
        return E_DEVICE_UNDEFINED;
    }
    return plugged_type(port);
}

bool registry_check_binding(uint8_t index, v5_device_e_t expected)
{
    if (!in_range(index, SMART_PORT_COUNT))
    {
        return false;
    }

    struct binding *binding = &bindings[index];
    v5_device_e_t plugged = plugged_type(index);
    if (binding->type == E_DEVICE_NONE && plugged != E_DEVICE_NONE)
    {
        bind(index, plugged);
    }

    if (binding->type == plugged &&
        (expected == E_DEVICE_NONE || expected == binding->type))
    {
        reported_ports &= ~(1u << index);
        return true;
    }

    if (plugged == E_DEVICE_NONE)
    {
        report_once(index, "no device");
        errno = ENODEV;
    }
    else
    {
        report_once(index, "device mismatch");
        errno = EADDRINUSE;
    }
    return false;
}

V5_DeviceT registry_get_device(uint8_t index) { return bindings[index].device; }

v5_device_e_t registry_get_plugged(uint8_t index)
{
    return in_range(index, SMART_PORT_COUNT) ? plugged_type(index)
                                             : E_DEVICE_UNDEFINED;
}
