/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "pros/device.h"
#include "devices/port.h"
#include "devices/registry.h"

v5_device_e_t get_plugged_type(uint8_t port)
{
    uint8_t index = port - 1;
    if (!port_lock(index))
    {
        return E_DEVICE_UNDEFINED;
    }
    v5_device_e_t type = registry_get_plugged(index);
    port_unlock(index);
    return type;
}
