/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "lemlib/api.hpp"
#include "robot.hpp"

#define TIMEOUT_MS 4000
#define NEAR_IN 2.0
#define NEAR_DEG 4.0
#define ANY_ANGLE 360.0
#define ANY_PLACE 1000.0
#define CANCEL_MS 200
#define LOOK_AHEAD 8

static pros::MotorGroup left({1, 2, 3}, pros::MotorGearset::blue);
static pros::MotorGroup right({-4, -5, -6}, pros::MotorGearset::blue);
static pros::Imu imu(ROBOT_IMU_PORT);
static lemlib::Drivetrain drivetrain(&left, &right, ROBOT_TRACK_WIDTH,
                                     ROBOT_WHEEL_DIAMETER, ROBOT_WHEEL_RPM, 2);
static lemlib::ControllerSettings linear(10, 0, 3, 3, 1, 100, 3, 500, 20);
static lemlib::ControllerSettings angular(2, 0, 10, 3, 1, 100, 3, 500, 0);
static lemlib::OdomSensors sensors(nullptr, nullptr, nullptr, nullptr, &imu);
static lemlib::Chassis chassis(drivetrain, linear, angular, sensors);

static void reached(const char *name, double x, double y, double theta,
                    double inches, double degrees)
{
    lemlib::Pose pose = chassis.getPose();
    arrived(name, pose.x, pose.y, pose.theta, x, y, theta, inches, degrees);
}

static void test()
{
    chassis.calibrate();
    report::check(!imu.is_calibrating(), "calibrated");
    chassis.setPose(0, 0, 0);

    chassis.moveToPoint(0, 24, TIMEOUT_MS);
    report::check(chassis.isInMotion(), "asynchronous_motion_starts");
    chassis.waitUntil(12);
    report::check(chassis.isInMotion(), "wait_until_returns_on_the_way");
    chassis.waitUntilDone();
    reached("move_to_point", 0, 24, 0, NEAR_IN, NEAR_DEG);

    chassis.turnToHeading(90, TIMEOUT_MS, {}, false);
    reached("turn_to_heading", 0, 24, 90, NEAR_IN, NEAR_DEG);

    chassis.turnToPoint(0, 0, TIMEOUT_MS, {}, false);
    reached("turn_to_point", 0, 24, 180, NEAR_IN, NEAR_DEG);

    chassis.moveToPoint(0, 48, TIMEOUT_MS, {.forwards = false}, false);
    reached("move_backwards", 0, 48, 180, NEAR_IN, NEAR_DEG);

    chassis.swingToHeading(90, lemlib::DriveSide::LEFT, TIMEOUT_MS, {}, false);
    reached("swing_to_heading", 0, 0, 90, ANY_PLACE, NEAR_DEG);

    chassis.setPose(0, 0, 0);
    chassis.moveToPose(24, 24, 90, TIMEOUT_MS, {}, false);
    reached("move_to_pose", 24, 24, 90, NEAR_IN * 2, NEAR_DEG * 4);

    chassis.setPose(0, 0, 0);
    static char path[] = "0, 0, 80\n0, 6, 80\n0, 12, 80\n0, 18, 80\n"
                         "0, 24, 80\n0, 30, 60\n0, 36, 0\nendData\n";
    asset text = {reinterpret_cast<std::uint8_t *>(path), sizeof path - 1};
    chassis.follow(text, LOOK_AHEAD, TIMEOUT_MS, true, false);
    reached("follow", 0, 36, 0, NEAR_IN * 3, NEAR_DEG);

    chassis.setPose(0, 0, 0);
    chassis.moveToPoint(0, 100, TIMEOUT_MS);
    pros::delay(CANCEL_MS);
    chassis.cancelAllMotions();
    pros::delay(CANCEL_MS);
    report::check(!chassis.isInMotion(), "motions_cancel");

    chassis.tank(127, 127);
    report::data("tank", "%ld %ld", (long)left.get_voltage(),
                 (long)right.get_voltage());
    chassis.arcade(60, 40);
    report::data("arcade", "%ld %ld", (long)left.get_voltage(),
                 (long)right.get_voltage());
    chassis.curvature(60, 40);
    report::data("curvature", "%ld %ld", (long)left.get_voltage(),
                 (long)right.get_voltage());
    chassis.tank(0, 0);
    report::finish();
}

void initialize() { test(); }

void disabled() {}

void competition_initialize() {}

void autonomous() {}

void opcontrol() {}
