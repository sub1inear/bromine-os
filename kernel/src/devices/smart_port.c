/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "devices/smart_port.h"
#include "devices/port.h"
#include "devices/registry.h"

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

void smart_port_release(uint8_t index) { port_unlock(index); }
