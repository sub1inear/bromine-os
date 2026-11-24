/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <algorithm>

#include "devices/adi.h"
#include "devices/port.h"
#include "pros/adi.hpp"
#include "pros/error.h"
#include "pros/ext_adi.h"

namespace pros
{
namespace adi
{
using namespace pros::c;

namespace
{
void assign_ports(std::int32_t handle, std::uint8_t &smart_port,
                  std::uint8_t &adi_port)
{
    smart_port = adi_handle_smart_port(handle);
    adi_port = adi_handle_adi_port(handle);
}

std::ostream &begin_print(std::ostream &os, const char *name,
                          std::uint8_t smart_port, std::uint8_t adi_port)
{
    os << name << " [smart_port: " << +smart_port << ", adi_port: ";
    if (adi_port > ADI_PORT_COUNT)
    {
        os << static_cast<char>(adi_port);
    }
    else
    {
        os << +adi_port;
    }
    return os;
}

std::uint32_t led_length(std::uint32_t length)
{
    return std::min<std::uint32_t>(length, ADI_LED_COUNT_MAX);
}
} // namespace

Port::Port(std::uint8_t adi_port, adi_port_config_e_t type)
    : Port({INTERNAL_ADI_PORT, adi_port}, type)
{
}

Port::Port(ext_adi_port_pair_t port_pair, adi_port_config_e_t type)
    : _smart_port(port_pair.first), _adi_port(port_pair.second)
{
    ext_adi_port_set_config(_smart_port, _adi_port, type);
}

std::int32_t Port::set_config(adi_port_config_e_t type) const
{
    return ext_adi_port_set_config(_smart_port, _adi_port, type);
}

std::int32_t Port::get_config() const
{
    return ext_adi_port_get_config(_smart_port, _adi_port);
}

std::int32_t Port::set_value(std::int32_t value) const
{
    return ext_adi_port_set_value(_smart_port, _adi_port, value);
}

std::int32_t Port::get_value() const
{
    return ext_adi_port_get_value(_smart_port, _adi_port);
}

ext_adi_port_tuple_t Port::get_port() const
{
    return {_smart_port, _adi_port, PROS_ERR_BYTE};
}

AnalogIn::AnalogIn(std::uint8_t adi_port) : Port(adi_port, E_ADI_ANALOG_IN) {}

AnalogIn::AnalogIn(ext_adi_port_pair_t port_pair)
    : Port(port_pair, E_ADI_ANALOG_IN)
{
}

std::int32_t AnalogIn::calibrate() const
{
    return ext_adi_analog_calibrate(_smart_port, _adi_port);
}

std::int32_t AnalogIn::get_value_calibrated() const
{
    return ext_adi_analog_read_calibrated(_smart_port, _adi_port);
}

std::int32_t AnalogIn::get_value_calibrated_HR() const
{
    return ext_adi_analog_read_calibrated_HR(_smart_port, _adi_port);
}

std::ostream &operator<<(std::ostream &os, AnalogIn &analog_in)
{
    begin_print(os, "AnalogIn", analog_in._smart_port, analog_in._adi_port)
        << ", value calibrated: " << analog_in.get_value_calibrated()
        << ", value calibrated HR: " << analog_in.get_value_calibrated_HR()
        << ", value: " << analog_in.get_value() << "]";
    return os;
}

AnalogOut::AnalogOut(std::uint8_t adi_port) : Port(adi_port, E_ADI_ANALOG_OUT)
{
}

AnalogOut::AnalogOut(ext_adi_port_pair_t port_pair)
    : Port(port_pair, E_ADI_ANALOG_OUT)
{
}

std::ostream &operator<<(std::ostream &os, AnalogOut &analog_out)
{
    begin_print(os, "AnalogOut", analog_out._smart_port, analog_out._adi_port)
        << ", value: " << analog_out.get_value() << "]";
    return os;
}

DigitalIn::DigitalIn(std::uint8_t adi_port) : Port(adi_port, E_ADI_DIGITAL_IN)
{
}

DigitalIn::DigitalIn(ext_adi_port_pair_t port_pair)
    : Port(port_pair, E_ADI_DIGITAL_IN)
{
}

std::int32_t DigitalIn::get_new_press() const
{
    return ext_adi_digital_get_new_press(_smart_port, _adi_port);
}

std::ostream &operator<<(std::ostream &os, DigitalIn &digital_in)
{
    begin_print(os, "DigitalIn", digital_in._smart_port, digital_in._adi_port)
        << ", value: " << digital_in.get_value() << "]";
    return os;
}

DigitalOut::DigitalOut(std::uint8_t adi_port, bool init_state)
    : Port(adi_port, E_ADI_DIGITAL_OUT)
{
    set_value(init_state);
}

DigitalOut::DigitalOut(ext_adi_port_pair_t port_pair, bool init_state)
    : Port(port_pair, E_ADI_DIGITAL_OUT)
{
    set_value(init_state);
}

std::ostream &operator<<(std::ostream &os, DigitalOut &digital_out)
{
    begin_print(os, "DigitalOut", digital_out._smart_port,
                digital_out._adi_port)
        << ", value: " << digital_out.get_value() << "]";
    return os;
}

Motor::Motor(std::uint8_t adi_port) : Port(adi_port, E_ADI_LEGACY_PWM)
{
    stop();
}

Motor::Motor(ext_adi_port_pair_t port_pair) : Port(port_pair, E_ADI_LEGACY_PWM)
{
    stop();
}

std::int32_t Motor::stop() const
{
    return ext_adi_motor_stop(_smart_port, _adi_port);
}

Encoder::Encoder(std::uint8_t adi_port_top, std::uint8_t adi_port_bottom,
                 bool reversed)
    : Encoder({INTERNAL_ADI_PORT, adi_port_top, adi_port_bottom}, reversed)
{
}

Encoder::Encoder(ext_adi_port_tuple_t port_tuple, bool reversed)
    : Port({std::get<0>(port_tuple), std::get<1>(port_tuple)}),
      _port_pair(std::get<1>(port_tuple), std::get<2>(port_tuple))
{
    assign_ports(ext_adi_encoder_init(std::get<0>(port_tuple),
                                      std::get<1>(port_tuple),
                                      std::get<2>(port_tuple), reversed),
                 _smart_port, _adi_port);
}

std::int32_t Encoder::reset() const
{
    return ext_adi_encoder_reset(adi_handle_make(_smart_port, _adi_port));
}

std::int32_t Encoder::get_value() const
{
    return ext_adi_encoder_get(adi_handle_make(_smart_port, _adi_port));
}

ext_adi_port_tuple_t Encoder::get_port() const
{
    return {_smart_port, _port_pair.first, _port_pair.second};
}

std::ostream &operator<<(std::ostream &os, Encoder &encoder)
{
    begin_print(os, "Encoder", encoder._smart_port, encoder._adi_port)
        << ", value: " << encoder.get_value() << "]";
    return os;
}

Ultrasonic::Ultrasonic(std::uint8_t adi_port_ping, std::uint8_t adi_port_echo)
    : Ultrasonic({INTERNAL_ADI_PORT, adi_port_ping, adi_port_echo})
{
}

Ultrasonic::Ultrasonic(ext_adi_port_tuple_t port_tuple)
    : Port({std::get<0>(port_tuple), std::get<1>(port_tuple)})
{
    assign_ports(ext_adi_ultrasonic_init(std::get<0>(port_tuple),
                                         std::get<1>(port_tuple),
                                         std::get<2>(port_tuple)),
                 _smart_port, _adi_port);
}

std::int32_t Ultrasonic::get_value() const
{
    return ext_adi_ultrasonic_get(adi_handle_make(_smart_port, _adi_port));
}

Gyro::Gyro(std::uint8_t adi_port, double multiplier)
    : Gyro({INTERNAL_ADI_PORT, adi_port}, multiplier)
{
}

Gyro::Gyro(ext_adi_port_pair_t port_pair, double multiplier) : Port(port_pair)
{
    assign_ports(
        ext_adi_gyro_init(port_pair.first, port_pair.second, multiplier),
        _smart_port, _adi_port);
}

double Gyro::get_value() const
{
    return ext_adi_gyro_get(adi_handle_make(_smart_port, _adi_port));
}

std::int32_t Gyro::reset() const
{
    return ext_adi_gyro_reset(adi_handle_make(_smart_port, _adi_port));
}

Potentiometer::Potentiometer(std::uint8_t adi_port,
                             adi_potentiometer_type_e_t potentiometer_type)
    : Potentiometer({INTERNAL_ADI_PORT, adi_port}, potentiometer_type)
{
}

Potentiometer::Potentiometer(ext_adi_port_pair_t port_pair,
                             adi_potentiometer_type_e_t potentiometer_type)
    : AnalogIn(port_pair)
{
    assign_ports(ext_adi_potentiometer_init(port_pair.first, port_pair.second,
                                            potentiometer_type),
                 _smart_port, _adi_port);
}

double Potentiometer::get_angle() const
{
    return ext_adi_potentiometer_get_angle(
        adi_handle_make(_smart_port, _adi_port));
}

std::ostream &operator<<(std::ostream &os, Potentiometer &potentiometer)
{
    begin_print(os, "Potentiometer", potentiometer._smart_port,
                potentiometer._adi_port)
        << ", value: " << potentiometer.get_value()
        << ", value calibrated: " << potentiometer.get_value_calibrated()
        << ", angle: " << potentiometer.get_angle() << "]";
    return os;
}

Led::Led(std::uint8_t adi_port, std::uint32_t length)
    : Led({INTERNAL_ADI_PORT, adi_port}, length)
{
}

Led::Led(ext_adi_port_pair_t port_pair, std::uint32_t length)
    : Port(port_pair), _buffer(led_length(length), 0)
{
    assign_ports(ext_adi_led_init(port_pair.first, port_pair.second),
                 _smart_port, _adi_port);
}

std::uint32_t &Led::operator[](size_t i) { return _buffer[i]; }

std::int32_t Led::update() const
{
    return ext_adi_led_set(adi_handle_make(_smart_port, _adi_port),
                           const_cast<std::uint32_t *>(_buffer.data()),
                           _buffer.size());
}

std::int32_t Led::length() { return _buffer.size(); }

std::int32_t Led::set_all(uint32_t color)
{
    return ext_adi_led_set_all(adi_handle_make(_smart_port, _adi_port),
                               _buffer.data(), _buffer.size(), color);
}

std::int32_t Led::set_pixel(uint32_t color, uint32_t pixel_position)
{
    return ext_adi_led_set_pixel(adi_handle_make(_smart_port, _adi_port),
                                 _buffer.data(), _buffer.size(), color,
                                 pixel_position);
}

std::int32_t Led::clear_all()
{
    return ext_adi_led_clear_all(adi_handle_make(_smart_port, _adi_port),
                                 _buffer.data(), _buffer.size());
}

std::int32_t Led::clear() { return clear_all(); }

std::int32_t Led::clear_pixel(uint32_t pixel_position)
{
    return ext_adi_led_clear_pixel(adi_handle_make(_smart_port, _adi_port),
                                   _buffer.data(), _buffer.size(),
                                   pixel_position);
}

Pneumatics::Pneumatics(std::uint8_t adi_port, bool start_extended,
                       bool extended_is_low)
    : Pneumatics({INTERNAL_ADI_PORT, adi_port}, start_extended, extended_is_low)
{
}

Pneumatics::Pneumatics(ext_adi_port_pair_t port_pair, bool start_extended,
                       bool extended_is_low)
    : DigitalOut(port_pair), state(start_extended ^ extended_is_low),
      extended_is_low(extended_is_low)
{
    set_value(state);
}

std::int32_t Pneumatics::extend()
{
    bool old_state = state;
    state = !extended_is_low;
    if (set_value(state) == PROS_ERR)
    {
        return PROS_ERR;
    }
    return state != old_state;
}

std::int32_t Pneumatics::retract()
{
    bool old_state = state;
    state = extended_is_low;
    if (set_value(state) == PROS_ERR)
    {
        return PROS_ERR;
    }
    return state != old_state;
}

std::int32_t Pneumatics::toggle()
{
    state = !state;
    return set_value(state);
}

bool Pneumatics::is_extended() const { return state ^ extended_is_low; }
} // namespace adi
} // namespace pros
