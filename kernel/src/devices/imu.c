/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>
#include <math.h>

#include "devices/port.h"
#include "devices/smart_port.h"
#include "pros/error.h"
#include "pros/imu.h"
#include "v5_api.h"

#define IMU_EULER_LIMIT 180.0
#define IMU_EULER_RANGE (2.0 * IMU_EULER_LIMIT)
#define IMU_HEADING_MAX 360.0
#define IMU_RESET_FLAG_SET_TIMEOUT_MS 1000
#define IMU_RESET_TIMEOUT_MS 3000
#define IMU_ORIENTATION_SHIFT 1
#define IMU_ORIENTATION_MASK 0x7
#define DEGREES_TO_RADIANS (M_PI / 180.0)

#define IMU_AXIS_PITCH (1u << 0)
#define IMU_AXIS_ROLL (1u << 1)
#define IMU_AXIS_YAW (1u << 2)
#define IMU_AXIS_ALL (IMU_AXIS_PITCH | IMU_AXIS_ROLL | IMU_AXIS_YAW)

struct imu_offsets
{
    double heading;
    double rotation;
    double pitch;
    double roll;
    double yaw;
};

struct imu
{
    V5_DeviceT device;
    uint8_t index;
};

static struct imu_offsets offsets[SMART_PORT_COUNT];

static const euler_s_t euler_error = {
    .pitch = PROS_ERR_F,
    .roll = PROS_ERR_F,
    .yaw = PROS_ERR_F,
};

static const struct imu_raw_s raw_error = {
    .x = PROS_ERR_F,
    .y = PROS_ERR_F,
    .z = PROS_ERR_F,
};

static bool imu_calibrating(V5_DeviceT device)
{
    return vexDeviceImuStatusGet(device) & E_IMU_STATUS_CALIBRATING;
}

static bool imu_settled(V5_DeviceT device) { return !imu_calibrating(device); }

static bool imu_claim(uint8_t port, struct imu *imu)
{
    imu->index = port - 1;
    imu->device = smart_port_claim(imu->index, E_DEVICE_IMU);
    if (imu->device == NULL)
    {
        return false;
    }
    if (imu_calibrating(imu->device))
    {
        smart_port_release(imu->index);
        errno = EAGAIN;
        return false;
    }
    return true;
}

static void imu_release(const struct imu *imu)
{
    smart_port_release(imu->index);
}

static double clamp(double value, double minimum, double maximum)
{
    if (value < minimum)
    {
        return minimum;
    }
    if (value > maximum)
    {
        return maximum;
    }
    return value;
}

static double clamp_euler(double angle)
{
    return clamp(angle, -IMU_EULER_LIMIT, IMU_EULER_LIMIT);
}

static euler_s_t imu_attitude(const struct imu *imu)
{
    V5_DeviceImuAttitude attitude;
    vexDeviceImuAttitudeGet(imu->device, &attitude);
    return (euler_s_t){
        .pitch = attitude.pitch,
        .roll = attitude.roll,
        .yaw = attitude.yaw,
    };
}

static euler_s_t imu_euler(const struct imu *imu)
{
    euler_s_t attitude = imu_attitude(imu);
    const struct imu_offsets *offset = &offsets[imu->index];
    return (euler_s_t){
        .pitch = fmod(attitude.pitch + offset->pitch, IMU_EULER_RANGE),
        .roll = fmod(attitude.roll + offset->roll, IMU_EULER_RANGE),
        .yaw = fmod(attitude.yaw + offset->yaw, IMU_EULER_RANGE),
    };
}

static quaternion_s_t euler_to_quaternion(euler_s_t euler)
{
    double half = DEGREES_TO_RADIANS / 2.0;
    double cy = cos(euler.yaw * half);
    double sy = sin(euler.yaw * half);
    double cp = cos(euler.pitch * half);
    double sp = sin(euler.pitch * half);
    double cr = cos(euler.roll * half);
    double sr = sin(euler.roll * half);
    return (quaternion_s_t){
        .x = sr * cp * cy - cr * sp * sy,
        .y = cr * sp * cy + sr * cp * sy,
        .z = cr * cp * sy - sr * sp * cy,
        .w = cr * cp * cy + sr * sp * sy,
    };
}

static struct imu_raw_s imu_raw_vector(const V5_DeviceImuRaw *raw)
{
    return (struct imu_raw_s){.x = raw->x, .y = raw->y, .z = raw->z};
}

static void offset_euler(struct imu_offsets *offset, euler_s_t target,
                         euler_s_t attitude, unsigned axes)
{
    if (axes & IMU_AXIS_PITCH)
    {
        offset->pitch = target.pitch - attitude.pitch;
    }
    if (axes & IMU_AXIS_ROLL)
    {
        offset->roll = target.roll - attitude.roll;
    }
    if (axes & IMU_AXIS_YAW)
    {
        offset->yaw = target.yaw - attitude.yaw;
    }
}

static int32_t imu_set_axes(uint8_t port, euler_s_t target, unsigned axes)
{
    struct imu imu;
    if (!imu_claim(port, &imu))
    {
        return PROS_ERR;
    }
    euler_s_t clamped = {
        .pitch = clamp_euler(target.pitch),
        .roll = clamp_euler(target.roll),
        .yaw = clamp_euler(target.yaw),
    };
    offset_euler(&offsets[imu.index], clamped, imu_attitude(&imu), axes);
    imu_release(&imu);
    return PROS_SUCCESS;
}

static int32_t imu_start_reset(uint8_t port, bool blocking)
{
    struct imu imu;
    if (!imu_claim(port, &imu))
    {
        return PROS_ERR;
    }
    vexDeviceImuReset(imu.device);
    uint32_t elapsed_ms = 0;
    V5_DeviceT device =
        smart_port_wait(imu.index, E_DEVICE_IMU, imu.device, imu_calibrating,
                        &elapsed_ms, IMU_RESET_FLAG_SET_TIMEOUT_MS);
    if (device != NULL && blocking)
    {
        device = smart_port_wait(imu.index, E_DEVICE_IMU, device, imu_settled,
                                 &elapsed_ms, IMU_RESET_TIMEOUT_MS);
    }
    if (device == NULL)
    {
        return PROS_ERR;
    }
    imu_release(&imu);
    return PROS_SUCCESS;
}

int32_t imu_reset(uint8_t port) { return imu_start_reset(port, false); }

int32_t imu_reset_blocking(uint8_t port) { return imu_start_reset(port, true); }

int32_t imu_set_data_rate(uint8_t port, uint32_t rate)
{
    struct imu imu;
    if (!imu_claim(port, &imu))
    {
        return PROS_ERR;
    }
    vexDeviceImuDataRateSet(imu.device,
                            smart_port_data_rate(rate, IMU_MINIMUM_DATA_RATE));
    imu_release(&imu);
    return PROS_SUCCESS;
}

double imu_get_rotation(uint8_t port)
{
    struct imu imu;
    if (!imu_claim(port, &imu))
    {
        return PROS_ERR_F;
    }
    double rotation =
        vexDeviceImuHeadingGet(imu.device) + offsets[imu.index].rotation;
    imu_release(&imu);
    return rotation;
}

double imu_get_heading(uint8_t port)
{
    struct imu imu;
    if (!imu_claim(port, &imu))
    {
        return PROS_ERR_F;
    }
    double heading =
        vexDeviceImuDegreesGet(imu.device) + offsets[imu.index].heading;
    imu_release(&imu);
    return fmod(heading + IMU_HEADING_MAX, IMU_HEADING_MAX);
}

quaternion_s_t imu_get_quaternion(uint8_t port)
{
    struct imu imu;
    if (!imu_claim(port, &imu))
    {
        return (quaternion_s_t){
            .x = PROS_ERR_F,
            .y = PROS_ERR_F,
            .z = PROS_ERR_F,
            .w = PROS_ERR_F,
        };
    }
    euler_s_t euler = imu_euler(&imu);
    imu_release(&imu);
    return euler_to_quaternion(euler);
}

euler_s_t imu_get_euler(uint8_t port)
{
    struct imu imu;
    if (!imu_claim(port, &imu))
    {
        return euler_error;
    }
    euler_s_t euler = imu_euler(&imu);
    imu_release(&imu);
    return euler;
}

double imu_get_pitch(uint8_t port) { return imu_get_euler(port).pitch; }

double imu_get_roll(uint8_t port) { return imu_get_euler(port).roll; }

double imu_get_yaw(uint8_t port) { return imu_get_euler(port).yaw; }

imu_gyro_s_t imu_get_gyro_rate(uint8_t port)
{
    struct imu imu;
    if (!imu_claim(port, &imu))
    {
        return raw_error;
    }
    V5_DeviceImuRaw raw;
    vexDeviceImuRawGyroGet(imu.device, &raw);
    imu_release(&imu);
    return imu_raw_vector(&raw);
}

imu_accel_s_t imu_get_accel(uint8_t port)
{
    struct imu imu;
    if (!imu_claim(port, &imu))
    {
        return raw_error;
    }
    V5_DeviceImuRaw raw;
    vexDeviceImuRawAccelGet(imu.device, &raw);
    imu_release(&imu);
    return imu_raw_vector(&raw);
}

imu_status_e_t imu_get_status(uint8_t port)
{
    V5_DeviceT device = smart_port_claim(port - 1, E_DEVICE_IMU);
    if (device == NULL)
    {
        return E_IMU_STATUS_ERROR;
    }
    imu_status_e_t status = (imu_status_e_t)vexDeviceImuStatusGet(device);
    smart_port_release(port - 1);
    return status;
}

imu_orientation_e_t imu_get_physical_orientation(uint8_t port)
{
    imu_status_e_t status = imu_get_status(port);
    if (status == E_IMU_STATUS_ERROR)
    {
        return E_IMU_ORIENTATION_ERROR;
    }
    return (imu_orientation_e_t)((status >> IMU_ORIENTATION_SHIFT) &
                                 IMU_ORIENTATION_MASK);
}

int32_t imu_tare(uint8_t port)
{
    struct imu imu;
    if (!imu_claim(port, &imu))
    {
        return PROS_ERR;
    }
    struct imu_offsets *offset = &offsets[imu.index];
    offset->rotation = -vexDeviceImuHeadingGet(imu.device);
    offset->heading = -vexDeviceImuDegreesGet(imu.device);
    offset_euler(offset, (euler_s_t){0}, imu_attitude(&imu), IMU_AXIS_ALL);
    imu_release(&imu);
    return PROS_SUCCESS;
}

int32_t imu_tare_euler(uint8_t port)
{
    return imu_set_euler(port, (euler_s_t){0});
}

int32_t imu_tare_heading(uint8_t port) { return imu_set_heading(port, 0); }

int32_t imu_tare_rotation(uint8_t port) { return imu_set_rotation(port, 0); }

int32_t imu_tare_pitch(uint8_t port) { return imu_set_pitch(port, 0); }

int32_t imu_tare_roll(uint8_t port) { return imu_set_roll(port, 0); }

int32_t imu_tare_yaw(uint8_t port) { return imu_set_yaw(port, 0); }

int32_t imu_set_rotation(uint8_t port, double target)
{
    struct imu imu;
    if (!imu_claim(port, &imu))
    {
        return PROS_ERR;
    }
    offsets[imu.index].rotation = target - vexDeviceImuHeadingGet(imu.device);
    imu_release(&imu);
    return PROS_SUCCESS;
}

int32_t imu_set_heading(uint8_t port, double target)
{
    struct imu imu;
    if (!imu_claim(port, &imu))
    {
        return PROS_ERR;
    }
    offsets[imu.index].heading =
        clamp(target, 0, IMU_HEADING_MAX) - vexDeviceImuDegreesGet(imu.device);
    imu_release(&imu);
    return PROS_SUCCESS;
}

int32_t imu_set_pitch(uint8_t port, double target)
{
    return imu_set_axes(port, (euler_s_t){.pitch = target}, IMU_AXIS_PITCH);
}

int32_t imu_set_roll(uint8_t port, double target)
{
    return imu_set_axes(port, (euler_s_t){.roll = target}, IMU_AXIS_ROLL);
}

int32_t imu_set_yaw(uint8_t port, double target)
{
    return imu_set_axes(port, (euler_s_t){.yaw = target}, IMU_AXIS_YAW);
}

int32_t imu_set_euler(uint8_t port, euler_s_t target)
{
    return imu_set_axes(port, target, IMU_AXIS_ALL);
}
