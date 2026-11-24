/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "pros/imu.hpp"
#include "devices/device_list.hpp"

namespace pros
{
inline namespace v5
{
using namespace pros::c;

std::int32_t Imu::reset(bool blocking) const
{
    return blocking ? imu_reset_blocking(_port) : imu_reset(_port);
}

std::int32_t Imu::set_data_rate(std::uint32_t rate) const
{
    return imu_set_data_rate(_port, rate);
}

std::vector<Imu> Imu::get_all_devices()
{
    return devices::all_of_type<Imu>(DeviceType::imu);
}

Imu Imu::get_imu()
{
    static std::uint8_t cursor = 0;
    return Imu(devices::next_bound_port(E_DEVICE_IMU, cursor));
}

double Imu::get_rotation() const { return imu_get_rotation(_port); }

double Imu::get_heading() const { return imu_get_heading(_port); }

pros::quaternion_s_t Imu::get_quaternion() const
{
    return imu_get_quaternion(_port);
}

pros::euler_s_t Imu::get_euler() const { return imu_get_euler(_port); }

double Imu::get_pitch() const { return imu_get_pitch(_port); }

double Imu::get_roll() const { return imu_get_roll(_port); }

double Imu::get_yaw() const { return imu_get_yaw(_port); }

pros::imu_gyro_s_t Imu::get_gyro_rate() const
{
    return imu_get_gyro_rate(_port);
}

pros::imu_accel_s_t Imu::get_accel() const { return imu_get_accel(_port); }

pros::ImuStatus Imu::get_status() const
{
    return static_cast<pros::ImuStatus>(imu_get_status(_port));
}

bool Imu::is_calibrating() const
{
    imu_status_e_t status = imu_get_status(_port);
    return status != E_IMU_STATUS_ERROR && (status & E_IMU_STATUS_CALIBRATING);
}

std::int32_t Imu::tare_heading() const { return imu_tare_heading(_port); }

std::int32_t Imu::tare_rotation() const { return imu_tare_rotation(_port); }

std::int32_t Imu::tare_pitch() const { return imu_tare_pitch(_port); }

std::int32_t Imu::tare_yaw() const { return imu_tare_yaw(_port); }

std::int32_t Imu::tare_roll() const { return imu_tare_roll(_port); }

std::int32_t Imu::tare_euler() const { return imu_tare_euler(_port); }

std::int32_t Imu::tare() const { return imu_tare(_port); }

std::int32_t Imu::set_heading(const double target) const
{
    return imu_set_heading(_port, target);
}

std::int32_t Imu::set_rotation(const double target) const
{
    return imu_set_rotation(_port, target);
}

std::int32_t Imu::set_pitch(const double target) const
{
    return imu_set_pitch(_port, target);
}

std::int32_t Imu::set_yaw(const double target) const
{
    return imu_set_yaw(_port, target);
}

std::int32_t Imu::set_roll(const double target) const
{
    return imu_set_roll(_port, target);
}

std::int32_t Imu::set_euler(const pros::euler_s_t target) const
{
    return imu_set_euler(_port, target);
}

imu_orientation_e_t Imu::get_physical_orientation() const
{
    return imu_get_physical_orientation(_port);
}

std::ostream &operator<<(std::ostream &os, const pros::Imu &imu)
{
    pros::imu_gyro_s_t gyro = imu.get_gyro_rate();
    pros::imu_accel_s_t accel = imu.get_accel();
    os << "Imu [";
    os << "port: " << static_cast<int>(imu._port);
    os << ", rotation: " << imu.get_rotation();
    os << ", heading: " << imu.get_heading();
    os << ", pitch: " << imu.get_pitch();
    os << ", roll: " << imu.get_roll();
    os << ", yaw: " << imu.get_yaw();
    os << ", gyro rate: " << "{" << gyro.x << "," << gyro.y << "," << gyro.z
       << "}";
    os << ", get accel: " << "{" << accel.x << "," << accel.y << "," << accel.z
       << "}";
    os << ", calibrating: " << imu.is_calibrating();
    os << "]";
    return os;
}

namespace literals
{

const pros::Imu operator""_imu(const unsigned long long int i)
{
    return pros::Imu(static_cast<std::uint8_t>(i));
}

} // namespace literals

} // namespace v5
} // namespace pros
