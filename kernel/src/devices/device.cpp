/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "pros/device.h"
#include "devices/port.h"
#include "pros/device.hpp"

namespace pros
{
inline namespace v5
{

Device::Device(const std::uint8_t port) : _port(port) {}

std::uint8_t Device::get_port(void) const { return _port; }

bool Device::is_installed() { return get_plugged_type(_port) == _deviceType; }

pros::DeviceType Device::get_plugged_type() const
{
    return get_plugged_type(_port);
}

pros::DeviceType Device::get_plugged_type(std::uint8_t port)
{
    return static_cast<DeviceType>(c::get_plugged_type(port));
}

std::vector<Device> Device::get_all_devices(pros::DeviceType device_type)
{
    std::vector<Device> devices;
    for (std::uint8_t port = 1; port <= SMART_PORT_USER_COUNT; port++)
    {
        if (get_plugged_type(port) == device_type)
        {
            devices.push_back(Device{port});
        }
    }
    return devices;
}

} // namespace v5
} // namespace pros
