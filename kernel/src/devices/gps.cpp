/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "pros/gps.hpp"
#include "devices/device_list.hpp"

namespace pros
{
inline namespace v5
{
using namespace pros::c;

std::int32_t Gps::initialize_full(double x_initial, double y_initial,
                                  double heading_initial, double x_offset,
                                  double y_offset) const
{
    return gps_initialize_full(_port, x_initial, y_initial, heading_initial,
                               x_offset, y_offset);
}

std::int32_t Gps::set_offset(double x_offset, double y_offset) const
{
    return gps_set_offset(_port, x_offset, y_offset);
}

pros::gps_position_s_t Gps::get_offset() const { return gps_get_offset(_port); }

std::int32_t Gps::set_position(double x_initial, double y_initial,
                               double heading_initial) const
{
    return gps_set_position(_port, x_initial, y_initial, heading_initial);
}

std::int32_t Gps::set_data_rate(std::uint32_t rate) const
{
    return gps_set_data_rate(_port, rate);
}

std::vector<Gps> Gps::get_all_devices()
{
    return devices::all_of_type<Gps>(DeviceType::gps);
}

Gps Gps::get_gps()
{
    static std::uint8_t cursor = 0;
    return Gps(devices::next_bound_port(E_DEVICE_GPS, cursor));
}

double Gps::get_error() const { return gps_get_error(_port); }

pros::gps_status_s_t Gps::get_position_and_orientation() const
{
    return gps_get_position_and_orientation(_port);
}

pros::gps_position_s_t Gps::get_position() const
{
    return gps_get_position(_port);
}

double Gps::get_position_x() const { return gps_get_position_x(_port); }

double Gps::get_position_y() const { return gps_get_position_y(_port); }

pros::gps_orientation_s_t Gps::get_orientation() const
{
    return gps_get_orientation(_port);
}

double Gps::get_pitch() const { return gps_get_pitch(_port); }

double Gps::get_roll() const { return gps_get_roll(_port); }

double Gps::get_yaw() const { return gps_get_yaw(_port); }

double Gps::get_heading() const { return gps_get_heading(_port); }

double Gps::get_heading_raw() const { return gps_get_heading_raw(_port); }

pros::gps_gyro_s_t Gps::get_gyro_rate() const
{
    return gps_get_gyro_rate(_port);
}

double Gps::get_gyro_rate_x() const { return gps_get_gyro_rate_x(_port); }

double Gps::get_gyro_rate_y() const { return gps_get_gyro_rate_y(_port); }

double Gps::get_gyro_rate_z() const { return gps_get_gyro_rate_z(_port); }

pros::gps_accel_s_t Gps::get_accel() const { return gps_get_accel(_port); }

double Gps::get_accel_x() const { return gps_get_accel_x(_port); }

double Gps::get_accel_y() const { return gps_get_accel_y(_port); }

double Gps::get_accel_z() const { return gps_get_accel_z(_port); }

std::ostream &operator<<(std::ostream &os, const pros::Gps &gps)
{
    pros::gps_status_s_t data = gps.get_position_and_orientation();
    os << "Gps [";
    os << "port: " << static_cast<int>(gps._port);
    os << ", x: " << data.x;
    os << ", y: " << data.y;
    os << ", heading: " << gps.get_heading();
    os << "]";
    return os;
}

namespace literals
{

const pros::Gps operator""_gps(const unsigned long long int g)
{
    return pros::Gps(static_cast<std::uint8_t>(g));
}

} // namespace literals

} // namespace v5
} // namespace pros
