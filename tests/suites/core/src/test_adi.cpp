/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "suite.hpp"

#include "pros/apix.h"

#include <cerrno>
#include <cmath>
#include <cstring>

#define ADI_PORTS 8
#define INTERNAL_ADI 22
#define ADI_MAX 4095
#define LED_LENGTH 8
#define MOTOR_SPEED 50
#define SETTLE_MS 20

using namespace pros;
using namespace pros::c;

namespace suite
{

static const adi_port_config_e_t configs[] = {
    E_ADI_ANALOG_IN,   E_ADI_ANALOG_OUT, E_ADI_DIGITAL_IN,
    E_ADI_DIGITAL_OUT, E_ADI_LEGACY_PWM, E_ADI_LEGACY_SERVO,
};

static void unconfigure_all()
{
    for (std::uint8_t port = 'A'; port <= 'H'; port++)
    {
        adi_port_set_config(port, E_ADI_TYPE_UNDEFINED);
    }
}

void test_adi()
{
    begin("adi");
    unconfigure_all();

    bool roundtrip = true;
    for (std::uint8_t port = 'A'; port <= 'H'; port++)
    {
        for (adi_port_config_e_t config : configs)
        {
            adi_port_set_config(port, config);
            if (adi_port_get_config(port) != config)
            {
                roundtrip = false;
                check(false, "config_roundtrip",
                      "(port %c, config %d read back %d)", port, (int)config,
                      (int)adi_port_get_config(port));
            }
        }
    }
    check(roundtrip, "config_roundtrip_all_ports", "(8 ports x 6 types)");
    unconfigure_all();

    check(adi_port_set_config('a', E_ADI_DIGITAL_IN) == 1 &&
              adi_port_get_config(1) == E_ADI_DIGITAL_IN,
          "port_letter_case_and_number");
    errno = 0;
    check_error(adi_port_set_config('I', E_ADI_DIGITAL_IN), ENXIO,
                "port_I_enxio");
    errno = 0;
    check_error(adi_port_set_config(9, E_ADI_DIGITAL_IN), ENXIO,
                "port_9_enxio");
    errno = 0;
    check_error(adi_port_set_config(0, E_ADI_DIGITAL_IN), ENXIO,
                "port_0_enxio");

    adi_port_set_config('A', E_ADI_DIGITAL_IN);
    pros::delay(SETTLE_MS);
    std::int32_t floating = adi_digital_read('A');
    info("digital_in_floating", "(%ld with nothing plugged in)",
         (long)floating);
    check(floating == 0 || floating == 1, "digital_read_is_boolean");
    std::int32_t press = adi_digital_get_new_press('A');
    check(press == 0 || press == 1, "digital_get_new_press", "(%ld)",
          (long)press);
    errno = 0;
    check_error(adi_analog_read('A'), EADDRINUSE,
                "analog_read_on_digital_port_eaddrinuse");

    adi_port_set_config('B', E_ADI_ANALOG_IN);
    pros::delay(SETTLE_MS);
    std::int32_t analog = adi_analog_read('B');
    check(analog >= 0 && analog <= ADI_MAX, "analog_read_range", "(%ld)",
          (long)analog);
    std::uint32_t start = pros::millis();
    std::int32_t calibration = adi_analog_calibrate('B');
    std::uint32_t took = pros::millis() - start;
    check(calibration >= 0 && calibration <= ADI_MAX, "analog_calibrate",
          "(%ld in %lu ms)", (long)calibration, (unsigned long)took);
    std::int32_t calibrated = adi_analog_read_calibrated('B');
    std::int32_t calibrated_hr = adi_analog_read_calibrated_HR('B');
    info("analog_read_calibrated",
         "(%ld, HR %ld; both near 0 for a floating input)", (long)calibrated,
         (long)calibrated_hr);
    errno = 0;
    check_error(adi_digital_read('B'), EADDRINUSE,
                "digital_read_on_analog_port_eaddrinuse");

    adi_port_set_config('C', E_ADI_DIGITAL_OUT);
    check(adi_digital_write('C', true) == 1, "digital_write_high");
    std::int32_t high_now = adi_port_get_value('C');
    pros::delay(SETTLE_MS);
    std::int32_t high_later = adi_port_get_value('C');
    check(adi_digital_write('C', false) == 1, "digital_write_low");
    std::int32_t low_now = adi_port_get_value('C');
    pros::delay(SETTLE_MS);
    std::int32_t low_later = adi_port_get_value('C');
    note("output_readback",
         "(digital out high reads %ld, %ld after %d ms; low reads %ld, then "
         "%ld)",
         (long)high_now, (long)high_later, SETTLE_MS, (long)low_now,
         (long)low_later);
    errno = 0;
    check_error(adi_digital_write('A', true), EADDRINUSE,
                "digital_write_on_input_eaddrinuse");

    check(adi_pin_mode('D', INPUT) == 1 &&
              adi_port_get_config('D') == E_ADI_DIGITAL_IN,
          "pin_mode_input");
    check(adi_pin_mode('D', OUTPUT) == 1 &&
              adi_port_get_config('D') == E_ADI_DIGITAL_OUT,
          "pin_mode_output");
    check(adi_pin_mode('D', INPUT_ANALOG) == 1 &&
              adi_port_get_config('D') == E_ADI_ANALOG_IN,
          "pin_mode_analog");
    errno = 0;
    check_error(adi_pin_mode('D', 99), EINVAL, "pin_mode_invalid");

    adi_port_set_config('E', E_ADI_LEGACY_PWM);
    check(adi_motor_set('E', MOTOR_SPEED) == 1, "motor_set");
    std::int32_t raw_now = adi_port_get_value('E');
    std::int32_t speed_now = adi_motor_get('E');
    pros::delay(SETTLE_MS);
    std::int32_t raw = adi_port_get_value('E');
    std::int32_t speed = adi_motor_get('E');
    note("motor_get_offset",
         "(set %d: right away raw %ld, adi_motor_get %ld; after %d ms raw %ld, "
         "adi_motor_get %ld. PROS subtracts 127)",
         MOTOR_SPEED, (long)raw_now, (long)speed_now, SETTLE_MS, (long)raw,
         (long)speed);
    adi_motor_set('E', -128);
    info("motor_set_minus_128", "(raw %ld; clamped to -127)",
         (long)adi_port_get_value('E'));
    check(adi_motor_stop('E') == 1, "motor_stop");
    errno = 0;
    check_error(adi_motor_set('A', 10), EADDRINUSE,
                "motor_set_on_digital_eaddrinuse");
    adi_port_set_config('E', E_ADI_LEGACY_SERVO);
    check(adi_motor_set('E', 0) == 1, "motor_set_on_servo_config");
    unconfigure_all();

    adi_encoder_t enc = adi_encoder_init('A', 'B', false);
    check(enc != PROS_ERR, "encoder_init_ab");
    check(adi_port_get_config('A') == E_ADI_LEGACY_ENCODER, "encoder_config",
          "(%d)", (int)adi_port_get_config('A'));
    info("encoder_get_unplugged", "(%ld)", (long)adi_encoder_get(enc));
    check(adi_encoder_reset(enc) == 1, "encoder_reset");
    check(adi_encoder_shutdown(enc) == 1, "encoder_shutdown");
    adi_port_config_e_t after_shutdown = adi_port_get_config('A');
    if (after_shutdown != E_ADI_TYPE_UNDEFINED)
    {
        note("undefined_config_ignored",
             "(config after shutdown reads %d, not E_ADI_TYPE_UNDEFINED %d)",
             (int)after_shutdown, (int)E_ADI_TYPE_UNDEFINED);
    }
    else
    {
        check(true, "shutdown_unconfigures");
    }
    enc = adi_encoder_init('D', 'C', true);
    check(enc != PROS_ERR, "encoder_init_reversed_order_dc");
    adi_encoder_shutdown(enc);
    errno = 0;
    check_error(adi_encoder_init('B', 'C', false), EINVAL,
                "encoder_odd_base_einval");
    errno = 0;
    check_error(adi_encoder_init('A', 'C', false), ENXIO,
                "encoder_not_adjacent_enxio");
    errno = 0;
    check_error(adi_encoder_init('A', 'A', false), EINVAL,
                "encoder_same_port_einval");
    adi_port_set_config('C', E_ADI_DIGITAL_IN);
    errno = 0;
    check_error(adi_encoder_get(enc), EADDRINUSE,
                "encoder_get_after_reconfigure");

    adi_ultrasonic_t ult = adi_ultrasonic_init('E', 'F');
    check(ult != PROS_ERR, "ultrasonic_init_ef");
    pros::delay(SETTLE_MS);
    std::int32_t distance = adi_ultrasonic_get(ult);
    info("ultrasonic_get_unplugged", "(%ld)", (long)distance);
    check(adi_ultrasonic_shutdown(ult) == 1, "ultrasonic_shutdown");
    errno = 0;
    check_error(adi_ultrasonic_init('F', 'E'), EINVAL,
                "ultrasonic_ping_must_be_base");

    start = pros::millis();
    adi_gyro_t gyro = adi_gyro_init('G', 0);
    took = pros::millis() - start;
    check(gyro != PROS_ERR && took >= 1300 && took <= 1400,
          "gyro_init_calibration_delay", "(%lu ms)", (unsigned long)took);
    double heading = adi_gyro_get(gyro);
    info("gyro_get_unplugged", "(%g)", heading);
    check(adi_gyro_reset(gyro) == 1, "gyro_reset");
    start = pros::millis();
    adi_gyro_t again = adi_gyro_init('G', 2);
    check(again == gyro && pros::millis() - start < 50,
          "gyro_reinit_skips_calibration", "(%lu ms)",
          (unsigned long)(pros::millis() - start));
    check(adi_gyro_shutdown(gyro) == 1, "gyro_shutdown");

    adi_potentiometer_t pot = adi_potentiometer_type_init('H', E_ADI_POT_V2);
    check(pot != PROS_ERR, "potentiometer_init");
    double angle = adi_potentiometer_get_angle(pot);
    check(angle >= 0 && angle <= 330, "potentiometer_angle_range_v2", "(%g)",
          angle);

    adi_led_t led = adi_led_init('A');
    check(led != PROS_ERR, "led_init");
    std::uint32_t pixels[LED_LENGTH] = {};
    check(adi_led_set_all(led, pixels, LED_LENGTH, 0x102030) == 1 &&
              pixels[LED_LENGTH - 1] == 0x102030,
          "led_set_all");
    check(adi_led_set_pixel(led, pixels, LED_LENGTH, 0xff0000, 3) == 1 &&
              pixels[3] == 0xff0000,
          "led_set_pixel");
    check(adi_led_clear_pixel(led, pixels, LED_LENGTH, 3) == 1 &&
              pixels[3] == 0,
          "led_clear_pixel");
    check(adi_led_clear_all(led, pixels, LED_LENGTH) == 1 && pixels[0] == 0,
          "led_clear_all");
    check(adi_led_set(led, pixels, LED_LENGTH) == 1, "led_set");
    errno = 0;
    check_error(adi_led_set_pixel(led, pixels, LED_LENGTH, 1, LED_LENGTH),
                EINVAL, "led_pixel_out_of_range");
    errno = 0;
    check_error(adi_led_set(led, nullptr, LED_LENGTH), EINVAL,
                "led_null_buffer");
    errno = 0;
    check_error(adi_led_set(led, pixels, 0), EINVAL, "led_zero_length");

    unconfigure_all();

    check(ext_adi_port_set_config(INTERNAL_ADI, 'A', E_ADI_DIGITAL_OUT) == 1 &&
              adi_port_get_config('A') == E_ADI_DIGITAL_OUT,
          "ext_adi_port_22_is_builtin");
    unconfigure_all();

    std::uint32_t empty = first_empty_port();
    if (empty)
    {
        errno = 0;
        check_error(ext_adi_port_set_config(empty, 'A', E_ADI_DIGITAL_OUT),
                    ENODEV, "ext_adi_empty_port_enodev");
        errno = 0;
        check_error(ext_adi_encoder_init(empty, 'A', 'B', false), ENODEV,
                    "ext_adi_encoder_empty_port");
        errno = 0;
        check_error(ext_adi_led_init(empty, 'A'), ENODEV,
                    "ext_adi_led_empty_port");
    }
    errno = 0;
    check_error(ext_adi_port_set_config(0, 'A', E_ADI_DIGITAL_OUT), ENXIO,
                "ext_adi_port_0_enxio");

    ext_adi_encoder_t ext_enc =
        ext_adi_encoder_init(INTERNAL_ADI, 'C', 'D', false);
    errno = 0;
    std::int32_t ext_value = ext_adi_encoder_get(ext_enc);
    check(ext_enc != PROS_ERR && ext_value != PROS_ERR &&
              adi_port_get_config('C') == E_ADI_LEGACY_ENCODER,
          "ext_adi_encoder_on_builtin", "(value %ld, errno %d)",
          (long)ext_value, errno);
    ext_adi_encoder_shutdown(ext_enc);
}

void test_adi_cpp()
{
    begin("adi_cpp");
    unconfigure_all();

    pros::adi::DigitalOut out('A', true);
    check(adi_port_get_config('A') == E_ADI_DIGITAL_OUT, "digital_out_config");
    info("digital_out_init_readback", "(%ld right after DigitalOut('A', true))",
         (long)adi_port_get_value('A'));
    check(out.set_value(false) == 1, "digital_out_set_value");

    pros::adi::DigitalIn in('B');
    check(adi_port_get_config('B') == E_ADI_DIGITAL_IN, "digital_in_config");
    std::int32_t v = in.get_value();
    check(v == 0 || v == 1, "digital_in_get_value", "(%ld)", (long)v);

    pros::adi::AnalogIn analog('C');
    check(adi_port_get_config('C') == E_ADI_ANALOG_IN, "analog_in_config");
    errno = 0;
    std::int32_t analog_value = analog.get_value();
    check(analog_value >= 0 && analog_value <= ADI_MAX, "analog_in_value",
          "(%ld, errno %d, config %d)", (long)analog_value, errno,
          (int)adi_port_get_config('C'));

    pros::adi::AnalogOut aout('D');
    check(aout.set_value(2000) == 1, "analog_out_set_value");

    pros::adi::Motor motor('E');
    check(motor.set_value(30) == 1, "motor_set_value");
    info("motor_get_value", "(%ld after set_value(30))",
         (long)motor.get_value());
    motor.stop();

    pros::adi::Pneumatics piston('F', false);
    check(piston.extend() == 1 && piston.is_extended(), "pneumatics_extend");
    check(piston.retract() == 1 && !piston.is_extended(), "pneumatics_retract");
    check(piston.toggle() == 1 && piston.is_extended(), "pneumatics_toggle");
    pros::adi::Pneumatics inverted('H', false, true);
    check(!inverted.is_extended(),
          "pneumatics_extended_is_low_starts_retracted");
    info("pneumatics_extended_is_low_readback",
         "(%ld; retracted should drive the pin high)",
         (long)adi_port_get_value('H'));

    pros::adi::Led strip('G', LED_LENGTH);
    check(strip.length() == LED_LENGTH, "led_length", "(%ld)",
          (long)strip.length());
    check(strip.set_all(0x00ff00) == 1 && strip[0] == 0x00ff00,
          "led_set_all_and_index");
    strip[2] = 0x0000ff;
    check(strip.update() == 1, "led_update");
    check(strip.clear() == 1 && strip[2] == 0, "led_clear");

    unconfigure_all();
    pros::adi::Encoder encoder('A', 'B');
    errno = 0;
    std::int32_t encoder_value = encoder.get_value();
    check(encoder_value != PROS_ERR && encoder.reset() == 1, "encoder_class",
          "(value %ld, errno %d)", (long)encoder_value, errno);
    pros::adi::Encoder tuple_encoder({INTERNAL_ADI, 'C', 'D'});
    errno = 0;
    std::int32_t tuple_value = tuple_encoder.get_value();
    check(tuple_value != PROS_ERR, "encoder_port_tuple",
          "(value %ld, errno %d)", (long)tuple_value, errno);
    pros::adi::Port port('E', E_ADI_ANALOG_IN);
    check(port.get_config() == E_ADI_ANALOG_IN, "port_get_config");
    check(port.set_config(E_ADI_DIGITAL_OUT) == 1 &&
              port.get_config() == E_ADI_DIGITAL_OUT,
          "port_set_config");
    info("port_get_port", "(%ld)", (long)std::get<1>(port.get_port()));

    std::uint32_t empty = first_empty_port();
    if (empty)
    {
        errno = 0;
        pros::adi::DigitalOut missing({(std::uint8_t)empty, 'A'});
        check_error(missing.set_value(true), ENODEV,
                    "pair_on_empty_port_enodev");
    }
    unconfigure_all();
}

} // namespace suite
