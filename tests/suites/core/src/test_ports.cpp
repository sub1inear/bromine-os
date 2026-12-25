/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "control.h"
#include "smart_calls.hpp"
#include "suite.hpp"
#include "v5_apitypes.h"

#include "pros/apix.h"

#include <cerrno>
#include <cmath>
#include <cstring>
#include <sstream>
#include <string>

#define FIRST_PORT 1
#define LAST_PORT 21
#define BATTERY_PORT 22

using namespace pros;
using namespace pros::c;

#define PLUG_SETTLE_MS 20

namespace suite
{

static const char *device_name(v5_device_e_t type)
{
    switch (type)
    {
    case E_DEVICE_NONE:
        return "none";
    case E_DEVICE_MOTOR:
        return "motor";
    case E_DEVICE_ROTATION:
        return "rotation";
    case E_DEVICE_IMU:
        return "imu";
    case E_DEVICE_DISTANCE:
        return "distance";
    case E_DEVICE_RADIO:
        return "radio";
    case E_DEVICE_VISION:
        return "vision";
    case E_DEVICE_ADI:
        return "adi";
    case E_DEVICE_OPTICAL:
        return "optical";
    case E_DEVICE_GPS:
        return "gps";
    case E_DEVICE_AIVISION:
        return "aivision";
    case E_DEVICE_SERIAL:
        return "serial";
    case E_DEVICE_UNDEFINED:
        return "undefined";
    default:
        return "other";
    }
}

static bool is_error(double value, bool returns_double)
{
    return (returns_double && std::isinf(value)) || value == (double)PROS_ERR;
}

void test_registry()
{
    begin("registry");

    int plugged = 0;
    for (std::uint8_t port = FIRST_PORT; port <= LAST_PORT; port++)
    {
        v5_device_e_t type = registry_get_plugged_type(port - 1);
        v5_device_e_t c_type = get_plugged_type(port);
        if (type != E_DEVICE_NONE)
        {
            plugged++;
            info("plugged", "(port %d: %s, %d)", port, device_name(type),
                 (int)type);
            if (type == E_DEVICE_SERIAL)
            {
                note("serial_mode_left_on",
                     "(port %d is in generic serial mode from an earlier "
                     "program; a power "
                     "cycle of the brain clears it)",
                     port);
            }
        }
        if (type != c_type)
        {
            check(false, "get_plugged_type_matches_registry",
                  "(port %d: %d vs %d)", port, (int)c_type, (int)type);
        }
    }
    info("plugged_count", "(%d of 21 ports; radio counts)", plugged);
    check(registry_get_plugged_type(LAST_PORT) == E_DEVICE_UNDEFINED,
          "plugged_type_index_21_undefined");
    errno = 0;
    check(registry_get_bound_type(200) == E_DEVICE_UNDEFINED && errno == ENXIO,
          "bound_type_out_of_range");

    std::uint32_t port = first_empty_port();
    if (!port)
    {
        skip("binding", "(no empty port)");
        return;
    }
    std::uint8_t index = port - 1;
    check(registry_bind_port(index, E_DEVICE_MOTOR) == 1, "bind_empty_port",
          "(port %lu)", (unsigned long)port);
    check(registry_get_bound_type(index) == E_DEVICE_MOTOR, "bound_type");
    errno = 0;
    check(registry_bind_port(index, E_DEVICE_IMU) == PROS_ERR &&
              errno == EADDRINUSE,
          "bind_twice_eaddrinuse", "(errno %d)", errno);
    errno = 0;
    std::int32_t moved = motor_move(port, 0);
    check_error(moved, ENODEV, "bound_but_unplugged_enodev");
    check(registry_unbind_port(index) == 1 &&
              registry_get_bound_type(index) == E_DEVICE_NONE,
          "unbind");

    emulator()->plug(index, kDeviceTypeMotorSensor);
    task_delay(PLUG_SETTLE_MS);
    registry_unbind_port(index);
    errno = 0;
    check(registry_bind_port(index, E_DEVICE_IMU) == PROS_ERR &&
              errno == EADDRINUSE,
          "bind_over_other_device", "(errno %d)", errno);
    check(registry_bind_port(index, E_DEVICE_MOTOR) == 1,
          "bind_plugged_device");
    emulator()->plug(index, kDeviceTypeNoSensor);
    task_delay(PLUG_SETTLE_MS);
    registry_unbind_port(index);

    errno = 0;
    std::int32_t r = registry_bind_port(LAST_PORT, E_DEVICE_MOTOR);
    if (supported("bind_index_21_rejected"))
    {
        check(r == PROS_ERR && errno == ENXIO, "bind_index_21_rejected",
              "(PROS issue 623; return %ld, errno %d)", (long)r, errno);
    }
    else
    {
        info("bind_index_21",
             "(return %ld, errno %d; PROS accepts it, see issue 623)", (long)r,
             errno);
    }
    errno = 0;
    check(registry_unbind_port(200) == PROS_ERR && errno == ENXIO,
          "unbind_out_of_range");
}

void test_smart_ports()
{
    begin("smart");
    std::uint32_t port = first_empty_port();
    if (!port)
    {
        skip("empty_port_calls", "(no empty port)");
        return;
    }
    info("empty_port", "(%lu; %u functions)", (unsigned long)port,
         (unsigned)smart_call_count);

    int empty_pass = 0;
    int invalid_pass = 0;
    int high_pass = 0;
    for (std::size_t k = 0; k < smart_call_count; k++)
    {
        const smart_call &entry = smart_calls[k];
        errno = 0;
        double value = entry.call((int)port);
        int err = errno;
        bool ok = is_error(value, entry.returns_double) &&
                  (err == ENODEV || err == EINVAL);
        if (ok)
        {
            empty_pass++;
        }
        else
        {
            check(false, "empty_port", "(%s returned %g, errno %d %s)",
                  entry.name, value, err, strerror(err));
        }

        errno = 0;
        value = entry.call(0);
        err = errno;
        ok = is_error(value, entry.returns_double) &&
             (err == ENXIO || err == EINVAL);
        if (ok)
        {
            invalid_pass++;
        }
        else
        {
            check(false, "port_0", "(%s returned %g, errno %d %s)", entry.name,
                  value, err, strerror(err));
        }

        errno = 0;
        value = entry.call(30);
        err = errno;
        ok = is_error(value, entry.returns_double) &&
             (err == ENXIO || err == EINVAL);
        if (ok)
        {
            high_pass++;
        }
        else
        {
            check(false, "port_30", "(%s returned %g, errno %d %s)", entry.name,
                  value, err, strerror(err));
        }
        if (k % 16 == 15)
        {
            pros::delay(1);
        }
    }
    check(empty_pass == (int)smart_call_count, "every_call_on_empty_port",
          "(%d of %u return PROS_ERR with ENODEV)", empty_pass,
          (unsigned)smart_call_count);
    check(invalid_pass == (int)smart_call_count, "every_call_on_port_0",
          "(%d of %u give ENXIO)", invalid_pass, (unsigned)smart_call_count);
    check(high_pass == (int)smart_call_count, "every_call_on_port_30",
          "(%d of %u give ENXIO)", high_pass, (unsigned)smart_call_count);

    errno = 0;
    check_error(motor_move(-(int)port, 10), ENODEV, "reversed_port_empty");
    errno = 0;
    std::int32_t battery = motor_move(BATTERY_PORT, 0);
    info("motor_on_port_22",
         "(return %ld, errno %d %s; port 22 is the built-in ADI)",
         (long)battery, errno, strerror(errno));

    errno = 0;
    check_error(serial_enable(0), EINVAL, "serial_enable_port_0_einval");
    errno = 0;
    check_error(serial_enable(30), EINVAL, "serial_enable_port_30_einval");

    errno = 0;
    std::uint32_t faults = motor_get_faults(port);
    info("motor_get_faults_empty", "(0x%lx, errno %d; PROS_ERR as uint32)",
         (unsigned long)faults, errno);
    errno = 0;
    imu_status_e_t imu_status = imu_get_status(port);
    info("imu_get_status_empty", "(%d, errno %d)", (int)imu_status, errno);
    errno = 0;
    gps_status_s_t gps = gps_get_position_and_orientation(port);
    check(std::isinf(gps.x) && errno == ENODEV, "gps_struct_on_empty_port",
          "(x %g, errno %d)", gps.x, errno);
    errno = 0;
    euler_s_t euler = imu_get_euler(port);
    check(std::isinf(euler.pitch) && errno == ENODEV,
          "imu_struct_on_empty_port", "(pitch %g, errno %d)", euler.pitch,
          errno);
    errno = 0;
    vision_object_s_t object = vision_get_by_size(port, 0);
    check(object.signature == VISION_OBJECT_ERR_SIG && errno == ENODEV,
          "vision_struct_on_empty_port", "(sig %u, errno %d)",
          (unsigned)object.signature, errno);
    errno = 0;
    optical_rgb_s_t rgb = optical_get_rgb(port);
    check(std::isinf(rgb.red) && errno == ENODEV,
          "optical_struct_on_empty_port", "(red %g, errno %d)", rgb.red, errno);
}

void test_devices_cpp()
{
    begin("devices_cpp");
    std::uint8_t a = 0, b = 0;
    if (!second_empty_port(&a, &b))
    {
        skip("cpp_devices", "(fewer than two empty ports)");
        return;
    }

    pros::Motor motor(a);
    check(motor.get_port() == a, "motor_get_port");
    errno = 0;
    check_error_f(motor.get_position(), ENODEV, "motor_get_position_empty");
    errno = 0;
    check_error(motor.move(50), ENODEV, "motor_move_empty");
    pros::Motor reversed(-(int)a);
    check(reversed.get_port() == -(int)a, "reversed_motor_get_port", "(%d)",
          reversed.get_port());
    std::int32_t is_rev = reversed.is_reversed();
    info("reversed_motor_is_reversed_empty", "(%ld, errno %d)", (long)is_rev,
         errno);

    pros::Motor literal = (std::uint8_t)a;
    check(literal.get_port() == a, "motor_from_port_number");
    using namespace pros::literals;
    pros::Motor from_literal = 5_mtr;
    pros::Motor from_rliteral = 5_rmtr;
    check(from_literal.get_port() == 5 && from_rliteral.get_port() == -5,
          "motor_literals");

    pros::MotorGroup group({(std::int8_t)a, (std::int8_t)-(int)b});
    check(group.size() == 2, "motor_group_size", "(%ld)", (long)group.size());
    std::vector<std::int8_t> ports = group.get_port_all();
    check(ports.size() == 2 && ports[0] == a && ports[1] == -(int)b,
          "motor_group_ports");
    errno = 0;
    std::int32_t moved = group.move(20);
    info("motor_group_move_empty", "(return %ld, errno %d)", (long)moved,
         errno);
    errno = 0;
    double pos = group.get_position();
    check(std::isinf(pos) && errno == ENODEV, "motor_group_get_position_empty",
          "(%g, errno %d)", pos, errno);
    std::vector<double> all = group.get_position_all();
    check(all.size() == 2 && std::isinf(all[0]) && std::isinf(all[1]),
          "motor_group_get_position_all_empty");
    pros::Motor extra(b);
    group.append(extra);
    check(group.size() == 3, "motor_group_append");
    group.erase_port(b);
    info("motor_group_erase_port", "(size now %ld)", (long)group.size());

    pros::Imu imu(a);
    errno = 0;
    check_error_f(imu.get_heading(), ENODEV, "imu_get_heading_empty");
    check(!imu.is_installed(), "imu_is_installed_false");
    pros::Rotation rotation(a);
    errno = 0;
    check_error(rotation.get_angle(), ENODEV, "rotation_get_angle_empty");
    pros::Distance distance(a);
    errno = 0;
    check_error(distance.get(), ENODEV, "distance_get_empty");
    std::ostringstream text;
    text << distance << " " << imu;
    check(!text.str().empty(), "device_stream_operators", "(\"%.100s\")",
          text.str().c_str());
    pros::Optical optical(a);
    errno = 0;
    check_error_f(optical.get_hue(), ENODEV, "optical_get_hue_empty");
    pros::Gps gps(a);
    errno = 0;
    check_error_f(gps.get_heading(), ENODEV, "gps_get_heading_empty");
    pros::Vision vision(a);
    errno = 0;
    check_error(vision.get_object_count(), ENODEV,
                "vision_get_object_count_empty");
    pros::AIVision ai(a);
    errno = 0;
    check_error(ai.get_object_count(), ENODEV,
                "aivision_get_object_count_empty");
    skip("serial_class", "(pros::Serial's constructor puts the port in generic "
                         "serial mode, which VEXos keeps "
                         "after the program ends)");

    check(pros::Device::get_plugged_type(a) == pros::DeviceType::none,
          "device_get_plugged_type_none");
    std::vector<pros::Device> imus =
        pros::Device::get_all_devices(pros::DeviceType::imu);
    info("device_get_all_imus", "(%u)", (unsigned)imus.size());
    std::vector<pros::Motor> motors = pros::Motor::get_all_devices();
    info("motor_get_all_devices", "(%u motors plugged in)",
         (unsigned)motors.size());
    std::vector<pros::Imu> all_imus = pros::Imu::get_all_devices();
    check(all_imus.size() == imus.size(), "imu_get_all_devices_matches", "(%u)",
          (unsigned)all_imus.size());

    errno = 0;
    pros::Imu missing = pros::Imu::get_imu();
    info("get_imu_with_none", "(port %d, errno %d)", missing.get_port(), errno);
}

} // namespace suite
