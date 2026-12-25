/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <string.h>

#include "internal.h"

#define CONTROLLER_COUNT 2
#define CONTROLLER_VALUES 32
#define ADI_PORTS 8
#define ADI_FLOATING 127
#define BATTERY_MILLIVOLTS 12800
#define VISION_OBJECT_STEP 10
#define VISION_OBJECT_SIZE 40
#define VISION_SIGNATURES 2

static uint32_t competition_status;
static V5_TouchStatus touch_status;
static V5_ControllerStatus controller_status[CONTROLLER_COUNT];
static int32_t controller_values[CONTROLLER_COUNT][CONTROLLER_VALUES];
static V5_AdiPortConfiguration adi_configuration[DEVICE_COUNT][ADI_PORTS];
static int32_t adi_values[DEVICE_COUNT][ADI_PORTS];

void devices_reset(void)
{
    memset(devices, 0, sizeof devices);
    drivetrain_reset();
    devices[ADI_PORT_INDEX].type = kDeviceTypeAdiSensor;
    competition_status = 0;
    touch_status = (V5_TouchStatus){.lastEvent = kTouchEventRelease};
    memset(controller_status, 0, sizeof controller_status);
    memset(controller_values, 0, sizeof controller_values);
    memset(adi_configuration, 0, sizeof adi_configuration);
    for (size_t port = 0; port < DEVICE_COUNT; port++)
    {
        for (size_t channel = 0; channel < ADI_PORTS; channel++)
        {
            adi_values[port][channel] = ADI_FLOATING;
        }
    }
}

EMULATOR_CALL void devices_competition(uint32_t status)
{
    competition_status = status;
}

EMULATOR_CALL void devices_touch(bool pressed, int32_t x, int32_t y)
{
    uint32_t lock = interrupts_lock();
    bool was_pressed = touch_status.lastEvent != kTouchEventRelease;
    touch_status.lastXpos = (int16_t)x;
    touch_status.lastYpos = (int16_t)y;
    touch_status.pressCount += pressed && !was_pressed;
    touch_status.releaseCount += !pressed && was_pressed;
    touch_status.lastEvent = pressed ? kTouchEventPress : kTouchEventRelease;
    interrupts_unlock(lock);
}

EMULATOR_CALL void devices_controller(uint32_t id, uint32_t status)
{
    if (id < CONTROLLER_COUNT)
    {
        controller_status[id] = (V5_ControllerStatus)status;
    }
}

EMULATOR_CALL void devices_controller_value(uint32_t id, uint32_t index,
                                            int32_t value)
{
    if (id < CONTROLLER_COUNT && index < CONTROLLER_VALUES)
    {
        controller_values[id][index] = value;
    }
}

V5_DeviceT vexDeviceGetByIndex(uint32_t index)
{
    return index < DEVICE_COUNT ? (V5_DeviceT)&devices[index] : NULL;
}

int32_t vexDeviceGetStatus(V5_DeviceType *types)
{
    int32_t count = 0;
    for (size_t port = 0; port < DEVICE_COUNT; port++)
    {
        types[port] = devices[port].type;
        count += devices[port].type != kDeviceTypeNoSensor;
    }
    return count;
}

uint32_t vexCompetitionStatus(void) { return competition_status; }

void vexTouchDataGet(V5_TouchStatus *status) { *status = touch_status; }

int32_t vexBatteryVoltageGet(void) { return BATTERY_MILLIVOLTS; }

double vexBatteryTemperatureGet(void) { return 25.0; }

double vexBatteryCapacityGet(void) { return 80.0; }

V5_ControllerStatus vexControllerConnectionStatusGet(V5_ControllerId id)
{
    return id < CONTROLLER_COUNT ? controller_status[id] : kV5ControllerOffline;
}

int32_t vexControllerGet(V5_ControllerId id, V5_ControllerIndex index)
{
    return id < CONTROLLER_COUNT && index < CONTROLLER_VALUES
               ? controller_values[id][index]
               : 0;
}

uint32_t vexControllerTextSet(uint32_t id, uint32_t line, uint32_t column,
                              const uint8_t *text)
{
    (void)line;
    (void)column;
    (void)text;
    return id < CONTROLLER_COUNT &&
           controller_status[id] != kV5ControllerOffline;
}

void vexDeviceAdiPortConfigSet(V5_DeviceT device, uint32_t port,
                               V5_AdiPortConfiguration configuration)
{
    if (port < ADI_PORTS && configuration != kAdiPortTypeUndefined)
    {
        adi_configuration[device_index((uint32_t)device)][port] = configuration;
    }
}

V5_AdiPortConfiguration vexDeviceAdiPortConfigGet(V5_DeviceT device,
                                                  uint32_t port)
{
    return port < ADI_PORTS
               ? adi_configuration[device_index((uint32_t)device)][port]
               : kAdiPortTypeUndefined;
}

void vexDeviceAdiValueSet(V5_DeviceT device, uint32_t port, int32_t value)
{
    if (port < ADI_PORTS)
    {
        adi_values[device_index((uint32_t)device)][port] = value;
    }
}

int32_t vexDeviceAdiValueGet(V5_DeviceT device, uint32_t port)
{
    if (port >= ADI_PORTS)
    {
        return 0;
    }
    int32_t index = device_index((uint32_t)device);
    int32_t value = adi_values[index][port];
    switch (adi_configuration[index][port])
    {
    case kAdiPortTypeDigitalIn:
    case kAdiPortTypeSmartButton:
    case kAdiPortTypeLegacyButton:
        return value == ADI_FLOATING ? 0 : value;
    default:
        return value;
    }
}

int32_t vexDeviceVisionObjectGet(V5_DeviceT device, uint32_t index,
                                 V5_DeviceVisionObject *object)
{
    (void)device;
    uint16_t position = (uint16_t)(index * VISION_OBJECT_STEP);
    *object = (V5_DeviceVisionObject){
        .signature = (uint16_t)(index % VISION_SIGNATURES + 1),
        .xoffset = position,
        .yoffset = (uint16_t)(position + 1),
        .width = (uint16_t)(VISION_OBJECT_SIZE - index),
        .height = (uint16_t)(VISION_OBJECT_SIZE - index),
    };
    return 1;
}

static double gps_origin[DEVICE_COUNT][2];

void vexDeviceGpsOriginSet(V5_DeviceT device, double ox, double oy)
{
    double *origin = gps_origin[device_index((uint32_t)device)];
    origin[0] = ox;
    origin[1] = oy;
}

void vexDeviceGpsOriginGet(V5_DeviceT device, double *ox, double *oy)
{
    const double *origin = gps_origin[device_index((uint32_t)device)];
    *ox = origin[0];
    *oy = origin[1];
}

#define MOTOR_WORD_PROPERTY(property, type)                                    \
    static type motor_##property[DEVICE_COUNT];                                \
    void vexDeviceMotor##property##Set(V5_DeviceT device, type value)          \
    {                                                                          \
        motor_##property[device_index((uint32_t)device)] = value;              \
    }                                                                          \
    type vexDeviceMotor##property##Get(V5_DeviceT device)                      \
    {                                                                          \
        return motor_##property[device_index((uint32_t)device)];               \
    }

MOTOR_WORD_PROPERTY(CurrentLimit, int32_t)
MOTOR_WORD_PROPERTY(VoltageLimit, int32_t)
MOTOR_WORD_PROPERTY(ReverseFlag, bool)
MOTOR_WORD_PROPERTY(EncoderUnits, V5MotorEncoderUnits)
MOTOR_WORD_PROPERTY(BrakeMode, V5MotorBrakeMode)
MOTOR_WORD_PROPERTY(Gearing, V5MotorGearset)

static int32_t voltages[DEVICE_COUNT];

void vexDeviceMotorVoltageSet(V5_DeviceT device, int32_t value)
{
    drivetrain_update();
    voltages[device_index((uint32_t)device)] = value;
}

int32_t vexDeviceMotorVoltageGet(V5_DeviceT device)
{
    return voltages[device_index((uint32_t)device)];
}

int32_t motor_voltage(int32_t port) { return voltages[port]; }

V5MotorEncoderUnits motor_units(int32_t port)
{
    return motor_EncoderUnits[port];
}

V5MotorGearset motor_gearing(int32_t port) { return motor_Gearing[port]; }
