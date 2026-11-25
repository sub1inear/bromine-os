/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef DEVICES_DEVICE_LIST_HPP
#define DEVICES_DEVICE_LIST_HPP

#include <cerrno>
#include <cstdint>
#include <vector>

#include "devices/port.h"
#include "pros/apix.h"
#include "pros/device.hpp"
#include "pros/error.h"

#pragma GCC visibility push(hidden)

namespace devices
{

template <typename T>
std::vector<T> all_of_type(pros::DeviceType type)
{
    std::vector<T> matches;
    for (const pros::Device &device : pros::Device::get_all_devices(type))
    {
        matches.push_back(device);
    }
    return matches;
}

inline std::uint8_t next_bound_port(pros::c::v5_device_e_t type,
                                    std::uint8_t &cursor)
{
    for (std::uint8_t checked = 0; checked < SMART_PORT_USER_COUNT; checked++)
    {
        std::uint8_t index = cursor;
        cursor = (cursor + 1) % SMART_PORT_USER_COUNT;
        if (pros::c::registry_get_bound_type(index) == type)
        {
            return index + 1;
        }
    }
    errno = ENODEV;
    return PROS_ERR_BYTE;
}

} // namespace devices

#pragma GCC visibility pop

#endif
