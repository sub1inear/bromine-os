/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <math.h>
#include <stddef.h>

#include "devices/smart_port.h"
#include "pros/error.h"
#include "pros/optical.h"
#include "v5_api.h"

#define OPTICAL_INTEGRATION_TIME_MIN_MS 3.0
#define OPTICAL_INTEGRATION_TIME_MAX_MS 712.0

static V5_DeviceT optical_claim(uint8_t port)
{
    return smart_port_claim(port - 1, E_DEVICE_OPTICAL);
}

static void optical_release(uint8_t port) { smart_port_release(port - 1); }

double optical_get_hue(uint8_t port)
{
    V5_DeviceT device = optical_claim(port);
    if (device == NULL)
    {
        return PROS_ERR_F;
    }
    double hue = vexDeviceOpticalHueGet(device);
    optical_release(port);
    return hue;
}

double optical_get_saturation(uint8_t port)
{
    V5_DeviceT device = optical_claim(port);
    if (device == NULL)
    {
        return PROS_ERR_F;
    }
    double saturation = vexDeviceOpticalSatGet(device);
    optical_release(port);
    return saturation;
}

double optical_get_brightness(uint8_t port)
{
    V5_DeviceT device = optical_claim(port);
    if (device == NULL)
    {
        return PROS_ERR_F;
    }
    double brightness = vexDeviceOpticalBrightnessGet(device);
    optical_release(port);
    return brightness;
}

int32_t optical_get_proximity(uint8_t port)
{
    V5_DeviceT device = optical_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t proximity = vexDeviceOpticalProximityGet(device);
    optical_release(port);
    return proximity;
}

int32_t optical_set_led_pwm(uint8_t port, uint8_t value)
{
    V5_DeviceT device = optical_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceOpticalLedPwmSet(device, value);
    optical_release(port);
    return PROS_SUCCESS;
}

int32_t optical_get_led_pwm(uint8_t port)
{
    V5_DeviceT device = optical_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t value = vexDeviceOpticalLedPwmGet(device);
    optical_release(port);
    return value;
}

optical_rgb_s_t optical_get_rgb(uint8_t port)
{
    V5_DeviceT device = optical_claim(port);
    if (device == NULL)
    {
        return (optical_rgb_s_t){
            .red = PROS_ERR_F,
            .green = PROS_ERR_F,
            .blue = PROS_ERR_F,
            .brightness = PROS_ERR_F,
        };
    }
    V5_DeviceOpticalRgb rgb;
    vexDeviceOpticalRgbGet(device, &rgb);
    optical_release(port);
    return (optical_rgb_s_t){
        .red = rgb.red,
        .green = rgb.green,
        .blue = rgb.blue,
        .brightness = rgb.brightness,
    };
}

optical_raw_s_t optical_get_raw(uint8_t port)
{
    V5_DeviceT device = optical_claim(port);
    if (device == NULL)
    {
        return (optical_raw_s_t){
            .clear = PROS_ERR,
            .red = PROS_ERR,
            .green = PROS_ERR,
            .blue = PROS_ERR,
        };
    }
    V5_DeviceOpticalRaw raw;
    vexDeviceOpticalRawGet(device, &raw);
    optical_release(port);
    return (optical_raw_s_t){
        .clear = raw.clear,
        .red = raw.red,
        .green = raw.green,
        .blue = raw.blue,
    };
}

optical_direction_e_t optical_get_gesture(uint8_t port)
{
    V5_DeviceT device = optical_claim(port);
    if (device == NULL)
    {
        return OPT_GESTURE_ERR;
    }
    optical_direction_e_t gesture =
        (optical_direction_e_t)vexDeviceOpticalGestureGet(device, NULL);
    optical_release(port);
    return gesture;
}

optical_gesture_s_t optical_get_gesture_raw(uint8_t port)
{
    V5_DeviceT device = optical_claim(port);
    if (device == NULL)
    {
        return (optical_gesture_s_t){
            .udata = OPT_GESTURE_ERR,
            .ddata = OPT_GESTURE_ERR,
            .ldata = OPT_GESTURE_ERR,
            .rdata = OPT_GESTURE_ERR,
            .type = OPT_GESTURE_ERR,
            .pad = OPT_GESTURE_ERR,
            .count = OPT_COUNT_ERR,
            .time = OPT_TIME_ERR,
        };
    }
    V5_DeviceOpticalGesture gesture;
    vexDeviceOpticalGestureGet(device, &gesture);
    optical_release(port);
    return (optical_gesture_s_t){
        .udata = gesture.udata,
        .ddata = gesture.ddata,
        .ldata = gesture.ldata,
        .rdata = gesture.rdata,
        .type = gesture.gesture_type,
        .pad = gesture.padding,
        .count = gesture.count,
        .time = gesture.time,
    };
}

int32_t optical_enable_gesture(uint8_t port)
{
    V5_DeviceT device = optical_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceOpticalGestureEnable(device);
    optical_release(port);
    return PROS_SUCCESS;
}

int32_t optical_disable_gesture(uint8_t port)
{
    V5_DeviceT device = optical_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceOpticalGestureDisable(device);
    optical_release(port);
    return PROS_SUCCESS;
}

double optical_get_integration_time(uint8_t port)
{
    V5_DeviceT device = optical_claim(port);
    if (device == NULL)
    {
        return PROS_ERR_F;
    }
    double time = vexDeviceOpticalIntegrationTimeGet(device);
    optical_release(port);
    return time;
}

int32_t optical_set_integration_time(uint8_t port, double time)
{
    V5_DeviceT device = optical_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    if (time < OPTICAL_INTEGRATION_TIME_MIN_MS)
    {
        time = OPTICAL_INTEGRATION_TIME_MIN_MS;
    }
    else if (time > OPTICAL_INTEGRATION_TIME_MAX_MS)
    {
        time = OPTICAL_INTEGRATION_TIME_MAX_MS;
    }
    vexDeviceOpticalIntegrationTimeSet(device, time);
    optical_release(port);
    return PROS_SUCCESS;
}
