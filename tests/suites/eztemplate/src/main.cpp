/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "EZ-Template/api.hpp"
#include "robot.hpp"

#define DRIVE_SPEED 110
#define TURN_SPEED 90
#define NEAR_IN 2.0
#define NEAR_DEG 5.0
#define ANY_PLACE 1000.0

static ez::Drive chassis({1, 2, 3}, {-4, -5, -6}, ROBOT_IMU_PORT,
                         ROBOT_WHEEL_DIAMETER, ROBOT_WHEEL_RPM);

static void configure()
{
    chassis.pid_drive_constants_set(20.0, 0.0, 100.0);
    chassis.pid_heading_constants_set(11.0, 0.0, 20.0);
    chassis.pid_turn_constants_set(3.0, 0.05, 20.0, 15.0);
    chassis.pid_swing_constants_set(6.0, 0.0, 65.0);
    chassis.pid_odom_angular_constants_set(6.5, 0.0, 52.5);
    chassis.pid_odom_boomerang_constants_set(5.8, 0.0, 32.5);
    chassis.pid_turn_exit_condition_set(90, 3, 250, 7, 500, 500);
    chassis.pid_swing_exit_condition_set(90, 3, 250, 7, 500, 500);
    chassis.pid_drive_exit_condition_set(90, 1, 250, 3, 500, 500);
    chassis.pid_odom_turn_exit_condition_set(90, 3, 250, 7, 500, 750);
    chassis.pid_odom_drive_exit_condition_set(90, 1, 250, 3, 500, 750);
    chassis.slew_drive_constants_set(3.0, 70);
}

static void reached(const char *name, double x, double y, double theta,
                    double inches, double degrees)
{
    ez::pose pose = chassis.odom_pose_get();
    arrived(name, pose.x, pose.y, pose.theta, x, y, theta, inches, degrees);
}

static void test()
{
    configure();
    chassis.initialize(false);
    report::check(chassis.drive_imu_calibrated(), "calibrated");
    chassis.drive_imu_reset();
    chassis.drive_sensor_reset();
    chassis.odom_xyt_set(0.0, 0.0, 0.0);
    chassis.odom_enable(true);

    chassis.pid_drive_set(24.0, DRIVE_SPEED, true);
    chassis.pid_wait_until(12.0);
    report::check(std::fabs(chassis.drive_sensor_left() - 12.0) < NEAR_IN * 2,
                  "wait_until", "(%.2f in)", chassis.drive_sensor_left());
    chassis.pid_wait();
    reached("drive", 0, 24, 0, NEAR_IN, NEAR_DEG);

    chassis.pid_turn_set(90.0, TURN_SPEED);
    chassis.pid_wait();
    reached("turn", 0, 24, 90, NEAR_IN, NEAR_DEG);

    chassis.pid_swing_set(ez::LEFT_SWING, 0.0, DRIVE_SPEED);
    chassis.pid_wait();
    reached("swing", 0, 0, 0, ANY_PLACE, NEAR_DEG);

    chassis.odom_xyt_set(0.0, 0.0, 0.0);
    chassis.pid_odom_set({{0, 24}, ez::fwd, DRIVE_SPEED});
    chassis.pid_wait();
    reached("odom_point", 0, 24, 0, NEAR_IN, NEAR_DEG);

    chassis.pid_odom_set(
        {{{6, 34}, ez::fwd, DRIVE_SPEED}, {{0, 54}, ez::fwd, DRIVE_SPEED}},
        true);
    chassis.pid_wait();
    reached("pure_pursuit", 0, 54, 0, NEAR_IN, FULL_TURN);

    chassis.odom_xyt_set(0.0, 0.0, 0.0);
    chassis.pid_odom_set({{24, 24, 90}, ez::fwd, DRIVE_SPEED});
    chassis.pid_wait();
    reached("boomerang", 24, 24, 90, NEAR_IN * 2, FULL_TURN);

    chassis.drive_mode_set(ez::DISABLE);
    chassis.drive_set(127, -60);
    pros::delay(20);
    report::data("drive_set", "%ld %ld", (long)pros::c::motor_get_voltage(1),
                 (long)pros::c::motor_get_voltage(-4));
    chassis.drive_set(0, 0);
    report::finish();
}

void initialize() { test(); }

void disabled() {}

void competition_initialize() {}

void autonomous() {}

void opcontrol() {}
