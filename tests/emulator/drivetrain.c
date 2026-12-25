/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "internal.h"

#define STEP_US 1000
#define STEP_S 0.001
#define STEPS_MAX 5000
#define RESPONSE_S 0.1
#define FULL_VOLTAGE 12000.0
#define STALL_MILLIAMPS 2500.0
#define PI 3.14159265358979323846
#define HALF_TURN 180.0
#define FULL_TURN 360.0
#define SECONDS_PER_MINUTE 60.0
#define COUNTS_FULL_TURN 1800.0
#define RED_RATIO 1.0
#define GREEN_RATIO 3.0
#define BLUE_RATIO 6.0
#define IMU_CALIBRATION_US 2000000
#define IMU_CALIBRATING 19
#define SIDES 2

static const uint32_t motors[SIDES] = {ROBOT_LEFT_PORTS, ROBOT_RIGHT_PORTS};
static bool active;
static uint64_t updated;
static uint64_t calibrated;
static double speeds[SIDES];
static double travel[SIDES];
static double heading;
static double heading_zero;
static double origins[DEVICE_COUNT];

static int side_of(int32_t port)
{
    if (!active || port < 0)
    {
        return -1;
    }
    for (int side = 0; side < SIDES; side++)
    {
        if (motors[side] & (1u << port))
        {
            return side;
        }
    }
    return -1;
}

static double direction_of(int32_t port)
{
    return ROBOT_RIGHT_PORTS & (1u << port) ? -1.0 : 1.0;
}

static double side_voltage(int side)
{
    double total = 0.0;
    int count = 0;
    for (int32_t port = 0; port < (int32_t)DEVICE_COUNT; port++)
    {
        if (side_of(port) == side)
        {
            total += direction_of(port) * motor_voltage(port);
            count++;
        }
    }
    return count > 0 ? total / count : 0.0;
}

static void step(void)
{
    double inches[SIDES];
    for (int side = 0; side < SIDES; side++)
    {
        double target = side_voltage(side) / FULL_VOLTAGE * ROBOT_WHEEL_RPM;
        speeds[side] += (target - speeds[side]) * STEP_S / RESPONSE_S;
        double turns = speeds[side] / SECONDS_PER_MINUTE * STEP_S;
        travel[side] += turns * FULL_TURN * ROBOT_MOTOR_RPM / ROBOT_WHEEL_RPM;
        inches[side] = turns * PI * ROBOT_WHEEL_DIAMETER;
    }
    if (updated >= calibrated)
    {
        heading += (inches[0] - inches[1]) / ROBOT_TRACK_WIDTH * HALF_TURN / PI;
    }
}

void drivetrain_update(void)
{
    if (!active)
    {
        return;
    }
    uint32_t lock = interrupts_lock();
    uint64_t now = hardware_micros();
    for (int i = 0; i < STEPS_MAX && updated + STEP_US <= now; i++)
    {
        step();
        updated += STEP_US;
    }
    interrupts_unlock(lock);
}

void drivetrain_reset(void) { active = false; }

void drivetrain_connect(void)
{
    for (int side = 0; side < SIDES; side++)
    {
        for (uint32_t port = 0; port < DEVICE_COUNT; port++)
        {
            if (motors[side] & (1u << port))
            {
                devices[port].type = kDeviceTypeMotorSensor;
            }
        }
    }
    devices[ROBOT_IMU_PORT - 1].type = kDeviceTypeImuSensor;
    updated = hardware_micros();
    calibrated = updated;
    active = true;
}

static double degrees_of(int32_t port)
{
    int side = side_of(port);
    if (side < 0)
    {
        return 0.0;
    }
    drivetrain_update();
    return direction_of(port) * travel[side];
}

static double units_per_degree(int32_t port)
{
    static const double ratios[] = {RED_RATIO, GREEN_RATIO, BLUE_RATIO};
    switch (motor_units(port))
    {
    case kMotorEncoderDegrees:
        return 1.0;
    case kMotorEncoderRotations:
        return 1.0 / FULL_TURN;
    default:
        return COUNTS_FULL_TURN / ratios[motor_gearing(port)] / FULL_TURN;
    }
}

double vexDeviceMotorPositionGet(V5_DeviceT device)
{
    int32_t port = device_index((uint32_t)device);
    return side_of(port) < 0
               ? 0.0
               : (degrees_of(port) - origins[port]) * units_per_degree(port);
}

void vexDeviceMotorPositionReset(V5_DeviceT device)
{
    int32_t port = device_index((uint32_t)device);
    if (side_of(port) >= 0)
    {
        origins[port] = degrees_of(port);
    }
}

void vexDeviceMotorPositionSet(V5_DeviceT device, double position)
{
    int32_t port = device_index((uint32_t)device);
    if (side_of(port) >= 0)
    {
        origins[port] = degrees_of(port) - position / units_per_degree(port);
    }
}

double vexDeviceMotorActualVelocityGet(V5_DeviceT device)
{
    int32_t port = device_index((uint32_t)device);
    int side = side_of(port);
    if (side < 0)
    {
        return 0.0;
    }
    drivetrain_update();
    return direction_of(port) * speeds[side] * ROBOT_MOTOR_RPM /
           ROBOT_WHEEL_RPM;
}

int32_t vexDeviceMotorCurrentGet(V5_DeviceT device)
{
    int32_t port = device_index((uint32_t)device);
    int side = side_of(port);
    if (side < 0)
    {
        return 0;
    }
    drivetrain_update();
    double lag =
        side_voltage(side) / FULL_VOLTAGE - speeds[side] / ROBOT_WHEEL_RPM;
    return (int32_t)((lag < 0 ? -lag : lag) * STALL_MILLIAMPS);
}

static bool is_imu(V5_DeviceT device)
{
    return active && device_index((uint32_t)device) == ROBOT_IMU_PORT - 1;
}

void vexDeviceImuReset(V5_DeviceT device)
{
    if (is_imu(device))
    {
        drivetrain_update();
        heading_zero = heading;
        calibrated = hardware_micros() + IMU_CALIBRATION_US;
    }
}

uint32_t vexDeviceImuStatusGet(V5_DeviceT device)
{
    return is_imu(device) && hardware_micros() < calibrated ? IMU_CALIBRATING
                                                            : 0;
}

double vexDeviceImuHeadingGet(V5_DeviceT device)
{
    if (!is_imu(device))
    {
        return 0.0;
    }
    drivetrain_update();
    return heading - heading_zero;
}

double vexDeviceImuDegreesGet(V5_DeviceT device)
{
    double degrees = vexDeviceImuHeadingGet(device);
    int32_t turns = (int32_t)(degrees / FULL_TURN);
    degrees -= turns * FULL_TURN;
    return degrees < 0.0 ? degrees + FULL_TURN : degrees;
}
