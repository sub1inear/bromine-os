/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "probe.hpp"

#include <sstream>

#define REGISTRY_SETTLE_MS 10
#define DISTANCE_READY 0x82
#define IMU_CALIBRATING 19
#define CALIBRATION_MS 300

unsigned char scratch[SCRATCH_BYTES];

using namespace pros::literals;

namespace pros
{
inline namespace v5
{
std::ostream &operator<<(std::ostream &os, pros::Motor &motor);
}
} // namespace pros

template <typename T>
static std::string streamed(T device)
{
    std::ostringstream text;
    text << device;
    return text.str();
}

template <typename T>
static std::string streamed_lvalue(T &device)
{
    std::ostringstream text;
    text << device;
    return text.str();
}

static std::vector<std::int8_t> reversed_group(std::vector<std::int8_t> ports,
                                               bool reversed)
{
    pros::MotorGroup group(ports);
    group.set_reversed_all(reversed);
    return group.get_port_all();
}

static void reverse_all()
{
    const char *pass = "reading";
    probe(pass, "extras.reverse_none", [] { return reversed_group({}, true); });
    if (report::supported("classes.reverse_all"))
    {
        report::check(reversed_group({1, -13}, true) ==
                              std::vector<std::int8_t>{-1, -13} &&
                          reversed_group({-1, 13}, false) ==
                              std::vector<std::int8_t>{1, 13},
                      "classes.reverse_all");
    }
}

static void extras(const char *pass)
{
    probe(pass, "extras.stream_rotation", [] { return streamed(2_rot); });
    probe(pass, "extras.stream_imu", [] { return streamed(3_imu); });
    probe(pass, "extras.stream_distance",
          [] { return streamed(pros::Distance(4)); });
    probe(pass, "extras.stream_gps",
          []
          {
              pros::Gps device(6);
              return streamed_lvalue(device);
          });
    probe(pass, "extras.stream_motor",
          []
          {
              pros::Motor device(1);
              return streamed_lvalue(device);
          });
    probe(pass, "extras.stream_optical",
          []
          {
              pros::Optical device(5);
              return streamed_lvalue(device);
          });
    probe(pass, "extras.stream_analog_in",
          []
          {
              pros::adi::AnalogIn device('a');
              return streamed_lvalue(device);
          });
    probe(pass, "extras.stream_analog_out",
          []
          {
              pros::adi::AnalogOut device(2);
              return streamed_lvalue(device);
          });
    probe(pass, "extras.stream_digital_in",
          []
          {
              pros::adi::DigitalIn device('c');
              return streamed_lvalue(device);
          });
    probe(pass, "extras.stream_digital_out",
          []
          {
              pros::adi::DigitalOut device(4);
              return streamed_lvalue(device);
          });
    probe(pass, "extras.stream_encoder",
          []
          {
              pros::adi::Encoder device(5, 6);
              return streamed_lvalue(device);
          });
    probe(pass, "extras.stream_potentiometer",
          []
          {
              pros::adi::Potentiometer device('g');
              return streamed_lvalue(device);
          });
    probe(pass, "extras.competition",
          []
          {
              return std::vector<int>{
                  pros::competition::get_status(),
                  pros::competition::is_autonomous(),
                  pros::competition::is_connected(),
                  pros::competition::is_disabled(),
                  pros::competition::is_field_control(),
                  pros::competition::is_competition_switch()};
          });
    probe(pass, "extras.usd_list",
          []
          {
              char names[64] = {};
              return pros::usd::list_files("/", names, sizeof names);
          });
    probe(pass, "extras.literal_motor", [] { return 1_mtr; });
    probe(pass, "extras.literal_reversed", [] { return 1_rmtr; });
    probe(pass, "extras.literal_distance", [] { return 4_dist; });
    probe(pass, "extras.literal_optical", [] { return 5_opt; });
    probe(pass, "extras.literal_gps", [] { return 6_gps; });
    probe(pass, "extras.literal_vision", [] { return 7_vis; });
    probe(pass, "extras.literal_serial", [] { return 10_ser; });
    probe(pass, "extras.motor_gearset",
          []
          {
              pros::Motor motor(1, pros::MotorGears::blue,
                                pros::MotorUnits::rotations);
              return motor.get_gearing();
          });
    probe(pass, "extras.group_initializer",
          []
          {
              pros::MotorGroup group({1, -13}, pros::MotorGears::red,
                                     pros::MotorUnits::degrees);
              return group.get_gearing_all();
          });
    probe(pass, "extras.group_from_motor",
          []
          {
              pros::Motor motor(-1);
              pros::MotorGroup group(motor);
              group += motor;
              return group.get_port_all();
          });
    probe(pass, "extras.gps_position",
          [] { return pros::Gps(6, 1.0, 2.0, 90.0); });
    probe(pass, "extras.gps_offset", [] { return pros::Gps(6, 0.5, 0.25); });
    probe(pass, "extras.gps_full",
          [] { return pros::Gps(6, 1.0, 2.0, 90.0, 0.5, 0.25); });
    probe(pass, "extras.link_override",
          []
          {
              pros::Link link(9, "test", pros::E_LINK_RX, false);
              return link.connected();
          });
    probe(pass, "extras.aivision_modes",
          []
          {
              pros::AIVision sensor(8);
              return sensor.enable_detection_types(
                  pros::AivisionModeType::colors,
                  pros::AivisionModeType::objects);
          });
    probe(pass, "extras.led_index",
          []
          {
              pros::adi::Led led('d', 4);
              led[2] = 0x123456;
              return led.update();
          });
    pros::delay(TEXT_PERIOD_MS);
    probe(pass, "extras.controller_print",
          []
          {
              pros::Controller controller(pros::E_CONTROLLER_MASTER);
              return controller.print(0, 1, "%d %s", 42, std::string("ab"));
          });
    probe(pass, "extras.battery_capacity",
          [] { return pros::battery::get_capacity(); });
    probe(pass, "extras.battery_current",
          [] { return pros::battery::get_current(); });
    probe(pass, "extras.battery_temperature",
          [] { return pros::battery::get_temperature(); });
    probe(pass, "extras.battery_voltage",
          [] { return pros::battery::get_voltage(); });
    probe(pass, "extras.usd_installed",
          [] { return pros::usd::is_installed(); });
}

static void calibrate(void *)
{
    respond("vexDeviceImuStatusGet", IMU_CALIBRATING);
    pros::delay(CALIBRATION_MS);
    respond("vexDeviceImuStatusGet", 0);
}

static void ready_sensors()
{
    const char *pass = "ready";
    answer(false, false);
    respond("vexDeviceDistanceStatusGet", DISTANCE_READY);
    respond("vexDeviceDistanceDistanceGet", 321);
    respond("vexDeviceDistanceConfidenceGet", 45);
    respond("vexDeviceDistanceObjectSizeGet", 67);
    respond("vexDeviceDistanceObjectVelocityGet", 1.25);
    probe(pass, "extras.distance", [] { return pros::Distance(4).get(); });
    probe(pass, "extras.distance_confidence",
          [] { return pros::Distance(4).get_confidence(); });
    probe(pass, "extras.distance_size",
          [] { return pros::Distance(4).get_object_size(); });
    probe(pass, "extras.distance_velocity",
          [] { return pros::Distance(4).get_object_velocity(); });
    probe(pass, "extras.screen_pen",
          [] { return pros::screen::set_pen(0x123456u); });
    probe(pass, "extras.screen_eraser",
          [] { return pros::screen::set_eraser(0x654321u); });
    probe(pass, "extras.screen_touches",
          [] { return pros::screen::touch_status().press_count; });

    respond("vexDeviceVisionObjectCountGet", 2);
    respond("vexDeviceVisionObjectGet", 0);
    probe(pass, "extras.vision_read_fails",
          []
          {
              pros::vision_object_s_t objects[2];
              return pros::Vision(7).read_by_size(0, 2, objects);
          });
    respond("vexDeviceGenericSerialTransmit", -1);
    respond("vexDeviceGenericSerialWriteChar", -1);
    probe(pass, "extras.serial_write_fails",
          []
          {
              std::uint8_t byte = 1;
              return pros::Serial(10).write(&byte, 1);
          });
    probe(pass, "extras.serial_write_byte_fails",
          [] { return pros::Serial(10).write_byte(1); });

    pros::Controller controller(pros::E_CONTROLLER_MASTER);
    emulator()->controller_value(0, Button6U, 1);
    controller.get_digital_new_release(pros::E_CONTROLLER_DIGITAL_R1);
    controller.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_R1);
    emulator()->controller_value(0, Button6U, 0);
    report::check(
        controller.get_digital_new_release(pros::E_CONTROLLER_DIGITAL_R1) == 1,
        "extras.new_release");
    report::check(
        controller.get_digital_new_release(pros::E_CONTROLLER_DIGITAL_R1) == 0,
        "extras.release_reported_once");

    respond("vexDeviceImuStatusGet", 0);
    pros::c::task_create(calibrate, nullptr, TASK_PRIORITY_DEFAULT - 1,
                         TASK_STACK_DEPTH_DEFAULT, "calibration");
    std::uint32_t before = pros::millis();
    std::int32_t result = pros::Imu(3).reset(true);
    report::check(result == 1 && pros::millis() - before >= CALIBRATION_MS - 2,
                  "extras.blocking_reset", "(%ld after %lu ms)", (long)result,
                  (unsigned long)(pros::millis() - before));
}

void initialize()
{
    plug_devices();
    emulator()->controller(0, 1);
    pros::delay(REGISTRY_SETTLE_MS);
    for (int step = 0; step < 3; step++)
    {
        const char *const passes[] = {"reading", "zero", "busy"};
        answer(step == 1, step == 2);
        for (std::size_t i = 0; i < sweep_count; i++)
        {
            if (report::selected(sweeps[i].name))
            {
                sweeps[i].run(passes[step]);
            }
        }
        if (report::selected("extras"))
        {
            extras(passes[step]);
        }
    }
    if (report::selected("extras"))
    {
        ready_sensors();
        reverse_all();
    }
    report::finish();
}

void disabled() {}

void competition_initialize() {}

void autonomous() {}

void opcontrol() {}
