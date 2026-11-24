/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <cstdlib>

#include "devices/device_list.hpp"
#include "pros/rotation.hpp"

namespace pros
{
inline namespace v5
{
using namespace pros::c;

Rotation::Rotation(const std::int8_t port)
    : Device(static_cast<std::uint8_t>(std::abs(port)), DeviceType::rotation)
{
    rotation_set_reversed(_port, port < 0);
}

std::int32_t Rotation::reset() { return rotation_reset(_port); }

std::int32_t Rotation::set_data_rate(std::uint32_t rate) const
{
    return rotation_set_data_rate(_port, rate);
}

std::int32_t Rotation::set_position(std::int32_t position) const
{
    return rotation_set_position(_port, position);
}

std::int32_t Rotation::reset_position(void) const
{
    return rotation_reset_position(_port);
}

std::vector<Rotation> Rotation::get_all_devices()
{
    return devices::all_of_type<Rotation>(DeviceType::rotation);
}

std::int32_t Rotation::get_position(void) const
{
    return rotation_get_position(_port);
}

std::int32_t Rotation::get_velocity(void) const
{
    return rotation_get_velocity(_port);
}

std::int32_t Rotation::get_angle(void) const
{
    return rotation_get_angle(_port);
}

std::int32_t Rotation::set_reversed(bool value) const
{
    return rotation_set_reversed(_port, value);
}

std::int32_t Rotation::reverse(void) const { return rotation_reverse(_port); }

std::int32_t Rotation::get_reversed(void) const
{
    return rotation_get_reversed(_port);
}

std::ostream &operator<<(std::ostream &os, const pros::Rotation &rotation)
{
    os << "Rotation [";
    os << "port: " << static_cast<int>(rotation._port);
    os << ", position: " << rotation.get_position();
    os << ", velocity: " << rotation.get_velocity();
    os << ", angle: " << rotation.get_angle();
    os << ", reversed: " << rotation.get_reversed();
    os << "]";
    return os;
}

namespace literals
{

const pros::Rotation operator""_rot(const unsigned long long int r)
{
    return pros::Rotation(static_cast<std::int8_t>(r));
}

} // namespace literals

} // namespace v5
} // namespace pros
