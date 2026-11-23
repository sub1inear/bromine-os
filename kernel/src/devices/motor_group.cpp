/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <type_traits>

#include "pros/error.h"
#include "pros/motor_group.hpp"

namespace pros
{
inline namespace v5
{
using namespace pros::c;

namespace
{

using Ports = std::vector<std::int8_t>;

bool group_valid(const Ports &ports)
{
    if (ports.empty())
    {
        errno = EDOM;
        return false;
    }
    return true;
}

bool index_valid(const Ports &ports, std::uint8_t index)
{
    if (!group_valid(ports))
    {
        return false;
    }
    if (index >= ports.size())
    {
        errno = EOVERFLOW;
        return false;
    }
    return true;
}

template <typename Get>
using Value = std::invoke_result_t<Get, std::int8_t>;

template <typename Get>
Value<Get> get_one(const Ports &ports, std::uint8_t index, Value<Get> error,
                   Get get)
{
    return index_valid(ports, index) ? get(ports[index]) : error;
}

template <typename Get>
std::vector<Value<Get>> get_each(const Ports &ports, Value<Get> error, Get get)
{
    if (!group_valid(ports))
    {
        return {error};
    }
    std::vector<Value<Get>> values;
    values.reserve(ports.size());
    for (std::int8_t port : ports)
    {
        values.push_back(get(port));
    }
    return values;
}

template <typename Apply>
std::int32_t apply_one(const Ports &ports, std::uint8_t index, Apply apply)
{
    return index_valid(ports, index) ? apply(ports[index]) : PROS_ERR;
}

template <typename Apply>
std::int32_t apply_all(const Ports &ports, Apply apply)
{
    if (!group_valid(ports))
    {
        return PROS_ERR;
    }
    for (auto port = ports.begin() + 1; port != ports.end(); port++)
    {
        apply(*port);
    }
    return apply(ports.front());
}

template <typename Gearset>
std::int32_t apply_gearsets(const Ports &ports,
                            const std::vector<Gearset> &gearsets)
{
    if (!group_valid(ports))
    {
        return PROS_ERR;
    }
    std::size_t count = std::min(ports.size(), gearsets.size());
    for (std::size_t i = 0; i < count; i++)
    {
        motor_set_gearing(ports[i],
                          static_cast<pros::motor_gearset_e_t>(gearsets[i]));
    }
    if (gearsets.size() != ports.size())
    {
        errno = E2BIG;
    }
    return PROS_SUCCESS;
}

std::int8_t with_direction(std::int8_t port, bool reverse)
{
    std::int8_t magnitude = static_cast<std::int8_t>(std::abs(port));
    return reverse ? static_cast<std::int8_t>(-magnitude) : magnitude;
}

std::int32_t is_reversed_port(std::int8_t port) { return port < 0; }

} // namespace

MotorGroup::MotorGroup(AbstractMotor &motor_group)
    : MotorGroup(motor_group.get_port_all())
{
}

MotorGroup::MotorGroup(const std::initializer_list<std::int8_t> ports,
                       const pros::v5::MotorGears gearset,
                       const pros::v5::MotorUnits encoder_units)
    : MotorGroup(Ports(ports), gearset, encoder_units)
{
}

MotorGroup::MotorGroup(const std::vector<std::int8_t> &ports,
                       const pros::v5::MotorGears gearset,
                       const pros::v5::MotorUnits encoder_units)
    : _ports(ports)
{
    if (gearset != MotorGears::invalid)
    {
        set_gearing_all(gearset);
    }
    if (encoder_units != MotorUnits::invalid)
    {
        set_encoder_units_all(encoder_units);
    }
}

std::int32_t MotorGroup::move(std::int32_t voltage) const
{
    return apply_all(_ports, [=](std::int8_t port)
                     { return motor_move(port, voltage); });
}

std::int32_t MotorGroup::move_absolute(const double position,
                                       const std::int32_t velocity) const
{
    return apply_all(_ports, [=](std::int8_t port)
                     { return motor_move_absolute(port, position, velocity); });
}

std::int32_t MotorGroup::move_relative(const double position,
                                       const std::int32_t velocity) const
{
    return apply_all(_ports, [=](std::int8_t port)
                     { return motor_move_relative(port, position, velocity); });
}

std::int32_t MotorGroup::move_velocity(const std::int32_t velocity) const
{
    return apply_all(_ports, [=](std::int8_t port)
                     { return motor_move_velocity(port, velocity); });
}

std::int32_t MotorGroup::move_voltage(const std::int32_t voltage) const
{
    return apply_all(_ports, [=](std::int8_t port)
                     { return motor_move_voltage(port, voltage); });
}

std::int32_t MotorGroup::brake(void) const
{
    return apply_all(_ports, motor_brake);
}

std::int32_t
MotorGroup::modify_profiled_velocity(const std::int32_t velocity) const
{
    return apply_all(
        _ports, [=](std::int8_t port)
        { return motor_modify_profiled_velocity(port, velocity); });
}

double MotorGroup::get_target_position(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR_F, motor_get_target_position);
}

std::vector<double> MotorGroup::get_target_position_all(void) const
{
    return get_each(_ports, PROS_ERR_F, motor_get_target_position);
}

std::int32_t MotorGroup::get_target_velocity(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR, motor_get_target_velocity);
}

std::vector<std::int32_t> MotorGroup::get_target_velocity_all(void) const
{
    return get_each(_ports, PROS_ERR, motor_get_target_velocity);
}

double MotorGroup::get_actual_velocity(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR_F, motor_get_actual_velocity);
}

std::vector<double> MotorGroup::get_actual_velocity_all(void) const
{
    return get_each(_ports, PROS_ERR_F, motor_get_actual_velocity);
}

std::int32_t MotorGroup::get_current_draw(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR, motor_get_current_draw);
}

std::vector<std::int32_t> MotorGroup::get_current_draw_all(void) const
{
    return get_each(_ports, PROS_ERR, motor_get_current_draw);
}

std::int32_t MotorGroup::get_direction(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR, motor_get_direction);
}

std::vector<std::int32_t> MotorGroup::get_direction_all(void) const
{
    return get_each(_ports, PROS_ERR, motor_get_direction);
}

double MotorGroup::get_efficiency(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR_F, motor_get_efficiency);
}

std::vector<double> MotorGroup::get_efficiency_all(void) const
{
    return get_each(_ports, PROS_ERR_F, motor_get_efficiency);
}

std::uint32_t MotorGroup::get_faults(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR, motor_get_faults);
}

std::vector<std::uint32_t> MotorGroup::get_faults_all(void) const
{
    return get_each(_ports, PROS_ERR, motor_get_faults);
}

std::uint32_t MotorGroup::get_flags(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR, motor_get_flags);
}

std::vector<std::uint32_t> MotorGroup::get_flags_all(void) const
{
    return get_each(_ports, PROS_ERR, motor_get_flags);
}

double MotorGroup::get_position(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR_F, motor_get_position);
}

std::vector<double> MotorGroup::get_position_all(void) const
{
    return get_each(_ports, PROS_ERR_F, motor_get_position);
}

double MotorGroup::get_power(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR_F, motor_get_power);
}

std::vector<double> MotorGroup::get_power_all(void) const
{
    return get_each(_ports, PROS_ERR_F, motor_get_power);
}

std::int32_t MotorGroup::get_raw_position(std::uint32_t *const timestamp,
                                          const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR, [=](std::int8_t port)
                   { return motor_get_raw_position(port, timestamp); });
}

std::vector<std::int32_t>
MotorGroup::get_raw_position_all(std::uint32_t *const timestamp) const
{
    return get_each(_ports, PROS_ERR, [=](std::int8_t port)
                    { return motor_get_raw_position(port, timestamp); });
}

double MotorGroup::get_temperature(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR_F, motor_get_temperature);
}

std::vector<double> MotorGroup::get_temperature_all(void) const
{
    return get_each(_ports, PROS_ERR_F, motor_get_temperature);
}

double MotorGroup::get_torque(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR_F, motor_get_torque);
}

std::vector<double> MotorGroup::get_torque_all(void) const
{
    return get_each(_ports, PROS_ERR_F, motor_get_torque);
}

std::int32_t MotorGroup::get_voltage(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR, motor_get_voltage);
}

std::vector<std::int32_t> MotorGroup::get_voltage_all(void) const
{
    return get_each(_ports, PROS_ERR, motor_get_voltage);
}

std::int32_t MotorGroup::is_over_current(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR, motor_is_over_current);
}

std::vector<std::int32_t> MotorGroup::is_over_current_all(void) const
{
    return get_each(_ports, PROS_ERR, motor_is_over_current);
}

std::int32_t MotorGroup::is_over_temp(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR, motor_is_over_temp);
}

std::vector<std::int32_t> MotorGroup::is_over_temp_all(void) const
{
    return get_each(_ports, PROS_ERR, motor_is_over_temp);
}

MotorBrake MotorGroup::get_brake_mode(const std::uint8_t index) const
{
    return get_one(
        _ports, index, MotorBrake::invalid, [](std::int8_t port)
        { return static_cast<MotorBrake>(motor_get_brake_mode(port)); });
}

std::vector<MotorBrake> MotorGroup::get_brake_mode_all(void) const
{
    return get_each(
        _ports, MotorBrake::invalid, [](std::int8_t port)
        { return static_cast<MotorBrake>(motor_get_brake_mode(port)); });
}

std::int32_t MotorGroup::get_current_limit(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR, motor_get_current_limit);
}

std::vector<std::int32_t> MotorGroup::get_current_limit_all(void) const
{
    return get_each(_ports, PROS_ERR, motor_get_current_limit);
}

MotorUnits MotorGroup::get_encoder_units(const std::uint8_t index) const
{
    return get_one(
        _ports, index, MotorUnits::invalid, [](std::int8_t port)
        { return static_cast<MotorUnits>(motor_get_encoder_units(port)); });
}

std::vector<MotorUnits> MotorGroup::get_encoder_units_all(void) const
{
    return get_each(
        _ports, MotorUnits::invalid, [](std::int8_t port)
        { return static_cast<MotorUnits>(motor_get_encoder_units(port)); });
}

MotorGears MotorGroup::get_gearing(const std::uint8_t index) const
{
    return get_one(
        _ports, index, MotorGears::invalid, [](std::int8_t port)
        { return static_cast<MotorGears>(motor_get_gearing(port)); });
}

std::vector<MotorGears> MotorGroup::get_gearing_all(void) const
{
    return get_each(
        _ports, MotorGears::invalid, [](std::int8_t port)
        { return static_cast<MotorGears>(motor_get_gearing(port)); });
}

std::vector<std::int8_t> MotorGroup::get_port_all(void) const { return _ports; }

std::int32_t MotorGroup::get_voltage_limit(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR, motor_get_voltage_limit);
}

std::vector<std::int32_t> MotorGroup::get_voltage_limit_all(void) const
{
    return get_each(_ports, PROS_ERR, motor_get_voltage_limit);
}

std::int32_t MotorGroup::is_reversed(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR, is_reversed_port);
}

std::vector<std::int32_t> MotorGroup::is_reversed_all(void) const
{
    return get_each(_ports, PROS_ERR, is_reversed_port);
}

MotorType MotorGroup::get_type(const std::uint8_t index) const
{
    return get_one(_ports, index, MotorType::invalid, [](std::int8_t port)
                   { return static_cast<MotorType>(motor_get_type(port)); });
}

std::vector<MotorType> MotorGroup::get_type_all(void) const
{
    return get_each(_ports, MotorType::invalid, [](std::int8_t port)
                    { return static_cast<MotorType>(motor_get_type(port)); });
}

std::int32_t MotorGroup::set_brake_mode(const MotorBrake mode,
                                        const std::uint8_t index) const
{
    return set_brake_mode(static_cast<pros::motor_brake_mode_e_t>(mode), index);
}

std::int32_t MotorGroup::set_brake_mode(const pros::motor_brake_mode_e_t mode,
                                        const std::uint8_t index) const
{
    return apply_one(_ports, index, [=](std::int8_t port)
                     { return motor_set_brake_mode(port, mode); });
}

std::int32_t MotorGroup::set_brake_mode_all(const MotorBrake mode) const
{
    return set_brake_mode_all(static_cast<pros::motor_brake_mode_e_t>(mode));
}

std::int32_t
MotorGroup::set_brake_mode_all(const pros::motor_brake_mode_e_t mode) const
{
    return apply_all(_ports, [=](std::int8_t port)
                     { return motor_set_brake_mode(port, mode); });
}

std::int32_t MotorGroup::set_current_limit(const std::int32_t limit,
                                           const std::uint8_t index) const
{
    return apply_one(_ports, index, [=](std::int8_t port)
                     { return motor_set_current_limit(port, limit); });
}

std::int32_t MotorGroup::set_current_limit_all(const std::int32_t limit) const
{
    return apply_all(_ports, [=](std::int8_t port)
                     { return motor_set_current_limit(port, limit); });
}

std::int32_t MotorGroup::set_encoder_units(const MotorUnits units,
                                           const std::uint8_t index) const
{
    return set_encoder_units(static_cast<pros::motor_encoder_units_e_t>(units),
                             index);
}

std::int32_t
MotorGroup::set_encoder_units(const pros::motor_encoder_units_e_t units,
                              const std::uint8_t index) const
{
    return apply_one(_ports, index, [=](std::int8_t port)
                     { return motor_set_encoder_units(port, units); });
}

std::int32_t MotorGroup::set_encoder_units_all(const MotorUnits units) const
{
    return set_encoder_units_all(
        static_cast<pros::motor_encoder_units_e_t>(units));
}

std::int32_t MotorGroup::set_encoder_units_all(
    const pros::motor_encoder_units_e_t units) const
{
    return apply_all(_ports, [=](std::int8_t port)
                     { return motor_set_encoder_units(port, units); });
}

std::int32_t
MotorGroup::set_gearing(std::vector<pros::motor_gearset_e_t> gearsets) const
{
    return apply_gearsets(_ports, gearsets);
}

std::int32_t MotorGroup::set_gearing(const pros::motor_gearset_e_t gearset,
                                     const std::uint8_t index) const
{
    return apply_one(_ports, index, [=](std::int8_t port)
                     { return motor_set_gearing(port, gearset); });
}

std::int32_t MotorGroup::set_gearing(std::vector<MotorGears> gearsets) const
{
    return apply_gearsets(_ports, gearsets);
}

std::int32_t MotorGroup::set_gearing(const MotorGears gearset,
                                     const std::uint8_t index) const
{
    return set_gearing(static_cast<pros::motor_gearset_e_t>(gearset), index);
}

std::int32_t MotorGroup::set_gearing_all(const MotorGears gearset) const
{
    return set_gearing_all(static_cast<pros::motor_gearset_e_t>(gearset));
}

std::int32_t
MotorGroup::set_gearing_all(const pros::motor_gearset_e_t gearset) const
{
    return apply_all(_ports, [=](std::int8_t port)
                     { return motor_set_gearing(port, gearset); });
}

std::int32_t MotorGroup::set_reversed(const bool reverse,
                                      const std::uint8_t index)
{
    if (!index_valid(_ports, index))
    {
        return PROS_ERR;
    }
    _ports[index] = with_direction(_ports[index], reverse);
    return PROS_SUCCESS;
}

std::int32_t MotorGroup::set_reversed_all(const bool reverse)
{
    if (!group_valid(_ports))
    {
        return PROS_ERR;
    }
    for (std::int8_t &port : _ports)
    {
        port = with_direction(port, reverse);
    }
    return PROS_SUCCESS;
}

std::int32_t MotorGroup::set_voltage_limit(const std::int32_t limit,
                                           const std::uint8_t index) const
{
    return apply_one(_ports, index, [=](std::int8_t port)
                     { return motor_set_voltage_limit(port, limit); });
}

std::int32_t MotorGroup::set_voltage_limit_all(const std::int32_t limit) const
{
    return apply_all(_ports, [=](std::int8_t port)
                     { return motor_set_voltage_limit(port, limit); });
}

std::int32_t MotorGroup::set_zero_position(const double position,
                                           const std::uint8_t index) const
{
    return apply_one(_ports, index, [=](std::int8_t port)
                     { return motor_set_zero_position(port, position); });
}

std::int32_t MotorGroup::set_zero_position_all(const double position) const
{
    return apply_all(_ports, [=](std::int8_t port)
                     { return motor_set_zero_position(port, position); });
}

std::int32_t MotorGroup::tare_position(const std::uint8_t index) const
{
    return apply_one(_ports, index, motor_tare_position);
}

std::int32_t MotorGroup::tare_position_all(void) const
{
    return apply_all(_ports, motor_tare_position);
}

std::int8_t MotorGroup::size(void) const
{
    return static_cast<std::int8_t>(_ports.size());
}

std::int8_t MotorGroup::get_port(const std::uint8_t index) const
{
    return get_one(_ports, index, PROS_ERR_BYTE,
                   [](std::int8_t port) { return port; });
}

void MotorGroup::operator+=(AbstractMotor &other)
{
    Ports ports = other.get_port_all();
    _ports.insert(_ports.end(), ports.begin(), ports.end());
}

void MotorGroup::append(AbstractMotor &other) { *this += other; }

void MotorGroup::erase_port(std::int8_t port)
{
    std::erase_if(_ports, [=](std::int8_t member)
                  { return std::abs(member) == std::abs(port); });
}

} // namespace v5
} // namespace pros
