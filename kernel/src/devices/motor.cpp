/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <cerrno>
#include <cmath>
#include <cstdlib>

#include "pros/error.h"
#include "pros/motors.hpp"

namespace pros
{
inline namespace v5
{
using namespace pros::c;

namespace
{

bool index_valid(std::uint8_t index)
{
    if (index != 0)
    {
        errno = EOVERFLOW;
        return false;
    }
    return true;
}

std::int8_t with_direction(std::int8_t port, bool reverse)
{
    std::int8_t magnitude = static_cast<std::int8_t>(std::abs(port));
    return reverse ? static_cast<std::int8_t>(-magnitude) : magnitude;
}

} // namespace

Motor::Motor(const std::int8_t port, const pros::v5::MotorGears gearset,
             const pros::v5::MotorUnits encoder_units)
    : Device(static_cast<std::uint8_t>(std::abs(port)), DeviceType::motor),
      _port(port)
{
    if (gearset != MotorGears::invalid)
    {
        set_gearing(gearset);
    }
    if (encoder_units != MotorUnits::invalid)
    {
        set_encoder_units(encoder_units);
    }
}

std::int32_t Motor::move(std::int32_t voltage) const
{
    return motor_move(_port, voltage);
}

std::int32_t Motor::move_absolute(const double position,
                                  const std::int32_t velocity) const
{
    return motor_move_absolute(_port, position, velocity);
}

std::int32_t Motor::move_relative(const double position,
                                  const std::int32_t velocity) const
{
    return motor_move_relative(_port, position, velocity);
}

std::int32_t Motor::move_velocity(const std::int32_t velocity) const
{
    return motor_move_velocity(_port, velocity);
}

std::int32_t Motor::move_voltage(const std::int32_t voltage) const
{
    return motor_move_voltage(_port, voltage);
}

std::int32_t Motor::brake(void) const { return motor_brake(_port); }

std::int32_t Motor::modify_profiled_velocity(const std::int32_t velocity) const
{
    return motor_modify_profiled_velocity(_port, velocity);
}

double Motor::get_target_position(const std::uint8_t index) const
{
    return index_valid(index) ? motor_get_target_position(_port) : PROS_ERR_F;
}

std::vector<double> Motor::get_target_position_all(void) const
{
    return {motor_get_target_position(_port)};
}

std::int32_t Motor::get_target_velocity(const std::uint8_t index) const
{
    return index_valid(index) ? motor_get_target_velocity(_port) : PROS_ERR;
}

std::vector<std::int32_t> Motor::get_target_velocity_all(void) const
{
    return {motor_get_target_velocity(_port)};
}

double Motor::get_actual_velocity(const std::uint8_t index) const
{
    return index_valid(index) ? motor_get_actual_velocity(_port) : PROS_ERR_F;
}

std::vector<double> Motor::get_actual_velocity_all(void) const
{
    return {motor_get_actual_velocity(_port)};
}

std::int32_t Motor::get_current_draw(const std::uint8_t index) const
{
    return index_valid(index) ? motor_get_current_draw(_port) : PROS_ERR;
}

std::vector<std::int32_t> Motor::get_current_draw_all(void) const
{
    return {motor_get_current_draw(_port)};
}

std::int32_t Motor::get_direction(const std::uint8_t index) const
{
    return index_valid(index) ? motor_get_direction(_port) : PROS_ERR;
}

std::vector<std::int32_t> Motor::get_direction_all(void) const
{
    return {motor_get_direction(_port)};
}

double Motor::get_efficiency(const std::uint8_t index) const
{
    return index_valid(index) ? motor_get_efficiency(_port) : PROS_ERR_F;
}

std::vector<double> Motor::get_efficiency_all(void) const
{
    return {motor_get_efficiency(_port)};
}

std::uint32_t Motor::get_faults(const std::uint8_t index) const
{
    return index_valid(index) ? motor_get_faults(_port) : PROS_ERR;
}

std::vector<std::uint32_t> Motor::get_faults_all(void) const
{
    return {motor_get_faults(_port)};
}

std::uint32_t Motor::get_flags(const std::uint8_t index) const
{
    return index_valid(index) ? motor_get_flags(_port) : PROS_ERR;
}

std::vector<std::uint32_t> Motor::get_flags_all(void) const
{
    return {motor_get_flags(_port)};
}

double Motor::get_position(const std::uint8_t index) const
{
    return index_valid(index) ? motor_get_position(_port) : PROS_ERR_F;
}

std::vector<double> Motor::get_position_all(void) const
{
    return {motor_get_position(_port)};
}

double Motor::get_power(const std::uint8_t index) const
{
    return index_valid(index) ? motor_get_power(_port) : PROS_ERR_F;
}

std::vector<double> Motor::get_power_all(void) const
{
    return {motor_get_power(_port)};
}

std::int32_t Motor::get_raw_position(std::uint32_t *const timestamp,
                                     const std::uint8_t index) const
{
    return index_valid(index) ? motor_get_raw_position(_port, timestamp)
                              : PROS_ERR;
}

std::vector<std::int32_t>
Motor::get_raw_position_all(std::uint32_t *const timestamp) const
{
    return {motor_get_raw_position(_port, timestamp)};
}

double Motor::get_temperature(const std::uint8_t index) const
{
    return index_valid(index) ? motor_get_temperature(_port) : PROS_ERR_F;
}

std::vector<double> Motor::get_temperature_all(void) const
{
    return {motor_get_temperature(_port)};
}

double Motor::get_torque(const std::uint8_t index) const
{
    return index_valid(index) ? motor_get_torque(_port) : PROS_ERR_F;
}

std::vector<double> Motor::get_torque_all(void) const
{
    return {motor_get_torque(_port)};
}

std::int32_t Motor::get_voltage(const std::uint8_t index) const
{
    return index_valid(index) ? motor_get_voltage(_port) : PROS_ERR;
}

std::vector<std::int32_t> Motor::get_voltage_all(void) const
{
    return {motor_get_voltage(_port)};
}

std::int32_t Motor::is_over_current(const std::uint8_t index) const
{
    return index_valid(index) ? motor_is_over_current(_port) : PROS_ERR;
}

std::vector<std::int32_t> Motor::is_over_current_all(void) const
{
    return {motor_is_over_current(_port)};
}

std::int32_t Motor::is_over_temp(const std::uint8_t index) const
{
    return index_valid(index) ? motor_is_over_temp(_port) : PROS_ERR;
}

std::vector<std::int32_t> Motor::is_over_temp_all(void) const
{
    return {motor_is_over_temp(_port)};
}

MotorBrake Motor::get_brake_mode(const std::uint8_t index) const
{
    return index_valid(index)
               ? static_cast<MotorBrake>(motor_get_brake_mode(_port))
               : MotorBrake::invalid;
}

std::vector<MotorBrake> Motor::get_brake_mode_all(void) const
{
    return {static_cast<MotorBrake>(motor_get_brake_mode(_port))};
}

std::int32_t Motor::get_current_limit(const std::uint8_t index) const
{
    return index_valid(index) ? motor_get_current_limit(_port) : PROS_ERR;
}

std::vector<std::int32_t> Motor::get_current_limit_all(void) const
{
    return {motor_get_current_limit(_port)};
}

MotorUnits Motor::get_encoder_units(const std::uint8_t index) const
{
    return index_valid(index)
               ? static_cast<MotorUnits>(motor_get_encoder_units(_port))
               : MotorUnits::invalid;
}

std::vector<MotorUnits> Motor::get_encoder_units_all(void) const
{
    return {static_cast<MotorUnits>(motor_get_encoder_units(_port))};
}

MotorGears Motor::get_gearing(const std::uint8_t index) const
{
    return index_valid(index)
               ? static_cast<MotorGears>(motor_get_gearing(_port))
               : MotorGears::invalid;
}

std::vector<MotorGears> Motor::get_gearing_all(void) const
{
    return {static_cast<MotorGears>(motor_get_gearing(_port))};
}

std::int32_t Motor::get_voltage_limit(const std::uint8_t index) const
{
    return index_valid(index) ? motor_get_voltage_limit(_port) : PROS_ERR;
}

std::vector<std::int32_t> Motor::get_voltage_limit_all(void) const
{
    return {motor_get_voltage_limit(_port)};
}

std::int32_t Motor::is_reversed(const std::uint8_t index) const
{
    return index_valid(index) ? _port < 0 : PROS_ERR;
}

std::vector<std::int32_t> Motor::is_reversed_all(void) const
{
    return {_port < 0};
}

MotorType Motor::get_type(const std::uint8_t index) const
{
    return index_valid(index) ? static_cast<MotorType>(motor_get_type(_port))
                              : MotorType::invalid;
}

std::vector<MotorType> Motor::get_type_all(void) const
{
    return {static_cast<MotorType>(motor_get_type(_port))};
}

std::int32_t Motor::set_brake_mode(const MotorBrake mode,
                                   const std::uint8_t index) const
{
    return set_brake_mode(static_cast<pros::motor_brake_mode_e_t>(mode), index);
}

std::int32_t Motor::set_brake_mode(const pros::motor_brake_mode_e_t mode,
                                   const std::uint8_t index) const
{
    return index_valid(index) ? motor_set_brake_mode(_port, mode) : PROS_ERR;
}

std::int32_t Motor::set_brake_mode_all(const MotorBrake mode) const
{
    return set_brake_mode_all(static_cast<pros::motor_brake_mode_e_t>(mode));
}

std::int32_t
Motor::set_brake_mode_all(const pros::motor_brake_mode_e_t mode) const
{
    return motor_set_brake_mode(_port, mode);
}

std::int32_t Motor::set_current_limit(const std::int32_t limit,
                                      const std::uint8_t index) const
{
    return index_valid(index) ? motor_set_current_limit(_port, limit)
                              : PROS_ERR;
}

std::int32_t Motor::set_current_limit_all(const std::int32_t limit) const
{
    return motor_set_current_limit(_port, limit);
}

std::int32_t Motor::set_encoder_units(const MotorUnits units,
                                      const std::uint8_t index) const
{
    return set_encoder_units(static_cast<pros::motor_encoder_units_e_t>(units),
                             index);
}

std::int32_t Motor::set_encoder_units(const pros::motor_encoder_units_e_t units,
                                      const std::uint8_t index) const
{
    return index_valid(index) ? motor_set_encoder_units(_port, units)
                              : PROS_ERR;
}

std::int32_t Motor::set_encoder_units_all(const MotorUnits units) const
{
    return set_encoder_units_all(
        static_cast<pros::motor_encoder_units_e_t>(units));
}

std::int32_t
Motor::set_encoder_units_all(const pros::motor_encoder_units_e_t units) const
{
    return motor_set_encoder_units(_port, units);
}

std::int32_t Motor::set_gearing(const MotorGears gearset,
                                const std::uint8_t index) const
{
    return set_gearing(static_cast<pros::motor_gearset_e_t>(gearset), index);
}

std::int32_t Motor::set_gearing(const pros::motor_gearset_e_t gearset,
                                const std::uint8_t index) const
{
    return index_valid(index) ? motor_set_gearing(_port, gearset) : PROS_ERR;
}

std::int32_t Motor::set_gearing_all(const MotorGears gearset) const
{
    return set_gearing_all(static_cast<pros::motor_gearset_e_t>(gearset));
}

std::int32_t Motor::set_gearing_all(const pros::motor_gearset_e_t gearset) const
{
    return motor_set_gearing(_port, gearset);
}

std::int32_t Motor::set_reversed(const bool reverse, const std::uint8_t index)
{
    if (!index_valid(index))
    {
        return PROS_ERR;
    }
    return set_reversed_all(reverse);
}

std::int32_t Motor::set_reversed_all(const bool reverse)
{
    _port = with_direction(_port, reverse);
    return PROS_SUCCESS;
}

std::int32_t Motor::set_voltage_limit(const std::int32_t limit,
                                      const std::uint8_t index) const
{
    return index_valid(index) ? motor_set_voltage_limit(_port, limit)
                              : PROS_ERR;
}

std::int32_t Motor::set_voltage_limit_all(const std::int32_t limit) const
{
    return motor_set_voltage_limit(_port, limit);
}

std::int32_t Motor::set_zero_position(const double position,
                                      const std::uint8_t index) const
{
    return index_valid(index) ? motor_set_zero_position(_port, position)
                              : PROS_ERR;
}

std::int32_t Motor::set_zero_position_all(const double position) const
{
    return motor_set_zero_position(_port, position);
}

std::int32_t Motor::tare_position(const std::uint8_t index) const
{
    return index_valid(index) ? motor_tare_position(_port) : PROS_ERR;
}

std::int32_t Motor::tare_position_all(void) const
{
    return motor_tare_position(_port);
}

std::int8_t Motor::size(void) const { return 1; }

std::vector<Motor> Motor::get_all_devices()
{
    std::vector<Motor> motors;
    for (const Device &device : Device::get_all_devices(DeviceType::motor))
    {
        motors.push_back(device);
    }
    return motors;
}

std::int8_t Motor::get_port(const std::uint8_t index) const
{
    return index_valid(index) ? _port : PROS_ERR_BYTE;
}

std::vector<std::int8_t> Motor::get_port_all(void) const { return {_port}; }

std::ostream &operator<<(std::ostream &os, pros::Motor &motor)
{
    os << "Motor [";
    os << "port: " << static_cast<int>(motor.get_port());
    os << ", brake mode: " << static_cast<int>(motor.get_brake_mode());
    os << ", current draw: " << motor.get_current_draw();
    os << ", current limit: " << motor.get_current_limit();
    os << ", direction: " << motor.get_direction();
    os << ", efficiency: " << motor.get_efficiency();
    os << ", encoder units: " << static_cast<int>(motor.get_encoder_units());
    os << ", gearing: " << static_cast<int>(motor.get_gearing());
    os << ", over temp: " << motor.is_over_temp();
    os << ", position: " << motor.get_position();
    os << ", reversed: " << motor.is_reversed();
    os << ", temperature: " << motor.get_temperature();
    os << ", torque: " << motor.get_torque();
    os << ", voltage: " << motor.get_voltage();
    os << "]";
    return os;
}

namespace literals
{

const pros::Motor operator""_mtr(const unsigned long long int m)
{
    return pros::Motor(static_cast<std::int8_t>(m));
}

const pros::Motor operator""_rmtr(const unsigned long long int m)
{
    return pros::Motor(static_cast<std::int8_t>(-static_cast<long long>(m)));
}

} // namespace literals

} // namespace v5
} // namespace pros
