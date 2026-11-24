/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>

#include "devices/port.h"
#include "devices/registry.h"
#include "devices/smart_port.h"
#include "pros/rtos.h"
#include "v5_api.h"

V5_DeviceT smart_port_claim(uint8_t index, v5_device_e_t type)
{
    if (!port_lock(index))
    {
        return NULL;
    }
    if (!registry_check_binding(index, type))
    {
        port_unlock(index);
        return NULL;
    }
    return registry_get_device(index);
}

V5_DeviceT smart_port_claim_unchecked(uint8_t index)
{
    if (index >= SMART_PORT_COUNT)
    {
        errno = ENXIO;
        return NULL;
    }
    if (!port_lock(index))
    {
        return NULL;
    }
    return vexDeviceGetByIndex(index);
}

void smart_port_release(uint8_t index) { port_unlock(index); }

V5_DeviceT smart_port_wait(uint8_t index, v5_device_e_t type, V5_DeviceT device,
                           smart_port_ready_fn_t ready, uint32_t *elapsed_ms,
                           uint32_t timeout_ms)
{
    while (!ready(device))
    {
        smart_port_release(index);
        if (*elapsed_ms >= timeout_ms)
        {
            errno = EAGAIN;
            return NULL;
        }
        task_delay(SMART_PORT_POLL_MS);
        *elapsed_ms += SMART_PORT_POLL_MS;
        device = smart_port_claim(index, type);
        if (device == NULL)
        {
            return NULL;
        }
    }
    return device;
}
