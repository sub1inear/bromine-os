/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <math.h>

#include "devices/smart_port.h"
#include "pros/error.h"
#include "pros/gps.h"
#include "v5_api.h"

#define GPS_MINIMUM_DATA_RATE 5

static V5_DeviceT gps_claim(uint8_t port)
{
    return smart_port_claim(port - 1, E_DEVICE_GPS);
}

static void gps_release(uint8_t port) { smart_port_release(port - 1); }

static bool gps_read_attitude(uint8_t port, V5_DeviceGpsAttitude *attitude)
{
    V5_DeviceT device = gps_claim(port);
    if (device == NULL)
    {
        return false;
    }
    vexDeviceGpsAttitudeGet(device, attitude, false);
    gps_release(port);
    return true;
}

static bool gps_read_gyro(uint8_t port, V5_DeviceGpsRaw *raw)
{
    V5_DeviceT device = gps_claim(port);
    if (device == NULL)
    {
        return false;
    }
    vexDeviceGpsRawGyroGet(device, raw);
    gps_release(port);
    return true;
}

static bool gps_read_accel(uint8_t port, V5_DeviceGpsRaw *raw)
{
    V5_DeviceT device = gps_claim(port);
    if (device == NULL)
    {
        return false;
    }
    vexDeviceGpsRawAccelGet(device, raw);
    gps_release(port);
    return true;
}

static struct gps_raw_s gps_raw_vector(const V5_DeviceGpsRaw *raw)
{
    return (struct gps_raw_s){.x = raw->x, .y = raw->y, .z = raw->z};
}

static const struct gps_raw_s gps_raw_error = {
    .x = PROS_ERR_F,
    .y = PROS_ERR_F,
    .z = PROS_ERR_F,
};

int32_t gps_initialize_full(uint8_t port, double x_initial, double y_initial,
                            double heading_initial, double x_offset,
                            double y_offset)
{
    V5_DeviceT device = gps_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceGpsOriginSet(device, x_offset, y_offset);
    vexDeviceGpsInitialPositionSet(device, x_initial, y_initial,
                                   heading_initial);
    gps_release(port);
    return PROS_SUCCESS;
}

int32_t gps_set_offset(uint8_t port, double x_offset, double y_offset)
{
    V5_DeviceT device = gps_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceGpsOriginSet(device, x_offset, y_offset);
    gps_release(port);
    return PROS_SUCCESS;
}

gps_position_s_t gps_get_offset(uint8_t port)
{
    V5_DeviceT device = gps_claim(port);
    if (device == NULL)
    {
        return (gps_position_s_t){.x = PROS_ERR_F, .y = PROS_ERR_F};
    }
    double x;
    double y;
    vexDeviceGpsOriginGet(device, &x, &y);
    gps_release(port);
    return (gps_position_s_t){.x = x, .y = y};
}

int32_t gps_set_position(uint8_t port, double x_initial, double y_initial,
                         double heading_initial)
{
    V5_DeviceT device = gps_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceGpsInitialPositionSet(device, x_initial, y_initial,
                                   heading_initial);
    gps_release(port);
    return PROS_SUCCESS;
}

int32_t gps_set_data_rate(uint8_t port, uint32_t rate)
{
    V5_DeviceT device = gps_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceGpsDataRateSet(device,
                            smart_port_data_rate(rate, GPS_MINIMUM_DATA_RATE));
    gps_release(port);
    return PROS_SUCCESS;
}

double gps_get_error(uint8_t port)
{
    V5_DeviceT device = gps_claim(port);
    if (device == NULL)
    {
        return PROS_ERR_F;
    }
    double error = vexDeviceGpsErrorGet(device);
    gps_release(port);
    return error;
}

gps_status_s_t gps_get_position_and_orientation(uint8_t port)
{
    V5_DeviceGpsAttitude attitude;
    if (!gps_read_attitude(port, &attitude))
    {
        return (gps_status_s_t){
            .x = PROS_ERR_F,
            .y = PROS_ERR_F,
            .pitch = PROS_ERR_F,
            .roll = PROS_ERR_F,
            .yaw = PROS_ERR_F,
        };
    }
    return (gps_status_s_t){
        .x = attitude.position_x,
        .y = attitude.position_y,
        .pitch = attitude.pitch,
        .roll = attitude.roll,
        .yaw = attitude.yaw,
    };
}

gps_position_s_t gps_get_position(uint8_t port)
{
    V5_DeviceGpsAttitude attitude;
    if (!gps_read_attitude(port, &attitude))
    {
        return (gps_position_s_t){.x = PROS_ERR_F, .y = PROS_ERR_F};
    }
    return (gps_position_s_t){
        .x = attitude.position_x,
        .y = attitude.position_y,
    };
}

double gps_get_position_x(uint8_t port) { return gps_get_position(port).x; }

double gps_get_position_y(uint8_t port) { return gps_get_position(port).y; }

gps_orientation_s_t gps_get_orientation(uint8_t port)
{
    V5_DeviceGpsAttitude attitude;
    if (!gps_read_attitude(port, &attitude))
    {
        return (gps_orientation_s_t){
            .pitch = PROS_ERR_F,
            .roll = PROS_ERR_F,
            .yaw = PROS_ERR_F,
        };
    }
    return (gps_orientation_s_t){
        .pitch = attitude.pitch,
        .roll = attitude.roll,
        .yaw = attitude.yaw,
    };
}

double gps_get_pitch(uint8_t port) { return gps_get_orientation(port).pitch; }

double gps_get_roll(uint8_t port) { return gps_get_orientation(port).roll; }

double gps_get_yaw(uint8_t port) { return gps_get_orientation(port).yaw; }

double gps_get_heading(uint8_t port)
{
    V5_DeviceT device = gps_claim(port);
    if (device == NULL)
    {
        return PROS_ERR_F;
    }
    double heading = vexDeviceGpsDegreesGet(device);
    gps_release(port);
    return heading;
}

double gps_get_heading_raw(uint8_t port)
{
    V5_DeviceT device = gps_claim(port);
    if (device == NULL)
    {
        return PROS_ERR_F;
    }
    double heading = vexDeviceGpsHeadingGet(device);
    gps_release(port);
    return heading;
}

gps_gyro_s_t gps_get_gyro_rate(uint8_t port)
{
    V5_DeviceGpsRaw raw;
    return gps_read_gyro(port, &raw) ? gps_raw_vector(&raw) : gps_raw_error;
}

double gps_get_gyro_rate_x(uint8_t port) { return gps_get_gyro_rate(port).x; }

double gps_get_gyro_rate_y(uint8_t port) { return gps_get_gyro_rate(port).y; }

double gps_get_gyro_rate_z(uint8_t port) { return gps_get_gyro_rate(port).z; }

gps_accel_s_t gps_get_accel(uint8_t port)
{
    V5_DeviceGpsRaw raw;
    return gps_read_accel(port, &raw) ? gps_raw_vector(&raw) : gps_raw_error;
}

double gps_get_accel_x(uint8_t port) { return gps_get_accel(port).x; }

double gps_get_accel_y(uint8_t port) { return gps_get_accel(port).y; }

double gps_get_accel_z(uint8_t port) { return gps_get_accel(port).z; }
