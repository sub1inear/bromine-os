/*
 * Copyright (c) 2025 vexide
 * SPDX-License-Identifier: MIT
 */

#include "jump.h"

int32_t vexScratchMemoryPtr(void **ptr)
{
    return JUMP(0x01c, vexScratchMemoryPtr)(ptr);
}

void vexTaskAdd(int (*callback)(void), int interval, const char *label)
{
    JUMP(0x028, vexTaskAdd)(callback, interval, label);
}

void vexTasksRun(void) { JUMP(0x05c, vexTasksRun)(); }

void vexTaskSleep(uint32_t time) { JUMP(0x06c, vexTaskSleep)(time); }

void *vexTaskGetCallbackAndId(uint32_t index, int *callback_id)
{
    return JUMP(0x084, vexTaskGetCallbackAndId)(index, callback_id);
}

int32_t vex_vprintf(const char *format, va_list args)
{
    return JUMP(0x0f0, vex_vprintf)(format, args);
}

int32_t vex_vsprintf(char *out, const char *format, va_list args)
{
    return JUMP(0x0f4, vex_vsprintf)(out, format, args);
}

int32_t vex_vsnprintf(char *out, uint32_t max_len, const char *format,
                      va_list args)
{
    return JUMP(0x0f8, vex_vsnprintf)(out, max_len, format, args);
}

uint32_t vexSystemTimeGet(void) { return JUMP(0x118, vexSystemTimeGet)(); }

struct time vexGettime(void) { return JUMP(0x11c, vexGettime)(); }

struct date vexGetdate(void) { return JUMP(0x120, vexGetdate)(); }

void vexSystemMemoryDump(void) { JUMP(0x124, vexSystemMemoryDump)(); }

void vexSystemDigitalIO(uint32_t pin, uint32_t value)
{
    JUMP(0x128, vexSystemDigitalIO)(pin, value);
}

uint32_t vexSystemStartupOptions(void)
{
    return JUMP(0x12c, vexSystemStartupOptions)();
}

void vexSystemExitRequest(void) { JUMP(0x130, vexSystemExitRequest)(); }

uint64_t vexSystemHighResTimeGet(void)
{
    return JUMP(0x134, vexSystemHighResTimeGet)();
}

uint64_t vexSystemPowerupTimeGet(void)
{
    return JUMP(0x138, vexSystemPowerupTimeGet)();
}

uint32_t vexSystemLinkAddrGet(void)
{
    return JUMP(0x13c, vexSystemLinkAddrGet)();
}

uint32_t vexSystemUsbStatus(void) { return JUMP(0x174, vexSystemUsbStatus)(); }

uint32_t vexDevicesGetNumber(void)
{
    return JUMP(0x190, vexDevicesGetNumber)();
}

uint32_t vexDevicesGetNumberByType(V5_DeviceType device_type)
{
    return JUMP(0x194, vexDevicesGetNumberByType)(device_type);
}

V5_DeviceT vexDevicesGet(void) { return JUMP(0x198, vexDevicesGet)(); }

V5_DeviceT vexDeviceGetByIndex(uint32_t index)
{
    return JUMP(0x19c, vexDeviceGetByIndex)(index);
}

int32_t vexDeviceGetStatus(V5_DeviceType *devices)
{
    return JUMP(0x1a0, vexDeviceGetStatus)(devices);
}

int32_t vexControllerGet(V5_ControllerId id, V5_ControllerIndex index)
{
    return JUMP(0x1a4, vexControllerGet)(id, index);
}

V5_ControllerStatus vexControllerConnectionStatusGet(V5_ControllerId id)
{
    return JUMP(0x1a8, vexControllerConnectionStatusGet)(id);
}

uint32_t vexControllerTextSet(uint32_t id, uint32_t line, uint32_t col,
                              const uint8_t *buf)
{
    return JUMP(0x1ac, vexControllerTextSet)(id, line, col, buf);
}

uint32_t vexDeviceGetTimestamp(V5_DeviceT device)
{
    return JUMP(0x1b0, vexDeviceGetTimestamp)(device);
}

int vexDeviceButtonStateGet(void)
{
    return JUMP(0x1b4, vexDeviceButtonStateGet)();
}

void vexDeviceLedSet(V5_DeviceT device, V5_DeviceLedColor value)
{
    JUMP(0x1e0, vexDeviceLedSet)(device, value);
}

void vexDeviceLedRgbSet(V5_DeviceT device, uint32_t color)
{
    JUMP(0x1e4, vexDeviceLedRgbSet)(device, color);
}

V5_DeviceLedColor vexDeviceLedGet(V5_DeviceT device)
{
    return JUMP(0x1e8, vexDeviceLedGet)(device);
}

uint32_t vexDeviceLedRgbGet(V5_DeviceT device)
{
    return JUMP(0x1ec, vexDeviceLedRgbGet)(device);
}

void vexDeviceAdiPortConfigSet(V5_DeviceT device, uint32_t port,
                               V5_AdiPortConfiguration config)
{
    JUMP(0x208, vexDeviceAdiPortConfigSet)(device, port, config);
}

V5_AdiPortConfiguration vexDeviceAdiPortConfigGet(V5_DeviceT device,
                                                  uint32_t port)
{
    return JUMP(0x20c, vexDeviceAdiPortConfigGet)(device, port);
}

void vexDeviceAdiValueSet(V5_DeviceT device, uint32_t port, int32_t value)
{
    JUMP(0x210, vexDeviceAdiValueSet)(device, port, value);
}

int32_t vexDeviceAdiValueGet(V5_DeviceT device, uint32_t port)
{
    return JUMP(0x214, vexDeviceAdiValueGet)(device, port);
}

void vexDeviceAdiAddrLedSet(V5_DeviceT device, uint32_t port, uint32_t *pData,
                            uint32_t nOffset, uint32_t nLength,
                            uint32_t options)
{
    JUMP(0x21c, vexDeviceAdiAddrLedSet)(device, port, pData, nOffset, nLength,
                                        options);
}

V5_DeviceBumperState vexDeviceBumperGet(V5_DeviceT device)
{
    return JUMP(0x230, vexDeviceBumperGet)(device);
}

void vexDeviceGyroReset(V5_DeviceT device)
{
    JUMP(0x258, vexDeviceGyroReset)(device);
}

double vexDeviceGyroHeadingGet(V5_DeviceT device)
{
    return JUMP(0x25c, vexDeviceGyroHeadingGet)(device);
}

double vexDeviceGyroDegreesGet(V5_DeviceT device)
{
    return JUMP(0x260, vexDeviceGyroDegreesGet)(device);
}

int32_t vexDeviceSonarValueGet(V5_DeviceT device)
{
    return JUMP(0x280, vexDeviceSonarValueGet)(device);
}

int32_t vexDeviceGenericValueGet(V5_DeviceT device)
{
    return JUMP(0x2a8, vexDeviceGenericValueGet)(device);
}

void vexDeviceMotorVelocitySet(V5_DeviceT device, int32_t velocity)
{
    JUMP(0x2d0, vexDeviceMotorVelocitySet)(device, velocity);
}

int32_t vexDeviceMotorVelocityGet(V5_DeviceT device)
{
    return JUMP(0x2d4, vexDeviceMotorVelocityGet)(device);
}

double vexDeviceMotorActualVelocityGet(V5_DeviceT device)
{
    return JUMP(0x2d8, vexDeviceMotorActualVelocityGet)(device);
}

int32_t vexDeviceMotorDirectionGet(V5_DeviceT device)
{
    return JUMP(0x2dc, vexDeviceMotorDirectionGet)(device);
}

void vexDeviceMotorModeSet(V5_DeviceT device, V5MotorControlMode mode)
{
    JUMP(0x2e0, vexDeviceMotorModeSet)(device, mode);
}

V5MotorControlMode vexDeviceMotorModeGet(V5_DeviceT device)
{
    return JUMP(0x2e4, vexDeviceMotorModeGet)(device);
}

void vexDeviceMotorPwmSet(V5_DeviceT device, int32_t pwm)
{
    JUMP(0x2e8, vexDeviceMotorPwmSet)(device, pwm);
}

int32_t vexDeviceMotorPwmGet(V5_DeviceT device)
{
    return JUMP(0x2ec, vexDeviceMotorPwmGet)(device);
}

void vexDeviceMotorCurrentLimitSet(V5_DeviceT device, int32_t limit)
{
    JUMP(0x2f0, vexDeviceMotorCurrentLimitSet)(device, limit);
}

int32_t vexDeviceMotorCurrentLimitGet(V5_DeviceT device)
{
    return JUMP(0x2f4, vexDeviceMotorCurrentLimitGet)(device);
}

int32_t vexDeviceMotorCurrentGet(V5_DeviceT device)
{
    return JUMP(0x2f8, vexDeviceMotorCurrentGet)(device);
}

double vexDeviceMotorPowerGet(V5_DeviceT device)
{
    return JUMP(0x2fc, vexDeviceMotorPowerGet)(device);
}

double vexDeviceMotorTorqueGet(V5_DeviceT device)
{
    return JUMP(0x300, vexDeviceMotorTorqueGet)(device);
}

double vexDeviceMotorEfficiencyGet(V5_DeviceT device)
{
    return JUMP(0x304, vexDeviceMotorEfficiencyGet)(device);
}

double vexDeviceMotorTemperatureGet(V5_DeviceT device)
{
    return JUMP(0x308, vexDeviceMotorTemperatureGet)(device);
}

bool vexDeviceMotorOverTempFlagGet(V5_DeviceT device)
{
    return JUMP(0x30c, vexDeviceMotorOverTempFlagGet)(device);
}

bool vexDeviceMotorCurrentLimitFlagGet(V5_DeviceT device)
{
    return JUMP(0x310, vexDeviceMotorCurrentLimitFlagGet)(device);
}

bool vexDeviceMotorZeroVelocityFlagGet(V5_DeviceT device)
{
    return JUMP(0x314, vexDeviceMotorZeroVelocityFlagGet)(device);
}

bool vexDeviceMotorZeroPositionFlagGet(V5_DeviceT device)
{
    return JUMP(0x318, vexDeviceMotorZeroPositionFlagGet)(device);
}

void vexDeviceMotorReverseFlagSet(V5_DeviceT device, bool reverse)
{
    JUMP(0x31c, vexDeviceMotorReverseFlagSet)(device, reverse);
}

bool vexDeviceMotorReverseFlagGet(V5_DeviceT device)
{
    return JUMP(0x320, vexDeviceMotorReverseFlagGet)(device);
}

void vexDeviceMotorEncoderUnitsSet(V5_DeviceT device, V5MotorEncoderUnits units)
{
    JUMP(0x324, vexDeviceMotorEncoderUnitsSet)(device, units);
}

V5MotorEncoderUnits vexDeviceMotorEncoderUnitsGet(V5_DeviceT device)
{
    return JUMP(0x328, vexDeviceMotorEncoderUnitsGet)(device);
}

void vexDeviceMotorBrakeModeSet(V5_DeviceT device, V5MotorBrakeMode mode)
{
    JUMP(0x32c, vexDeviceMotorBrakeModeSet)(device, mode);
}

V5MotorBrakeMode vexDeviceMotorBrakeModeGet(V5_DeviceT device)
{
    return JUMP(0x330, vexDeviceMotorBrakeModeGet)(device);
}

void vexDeviceMotorPositionSet(V5_DeviceT device, double position)
{
    JUMP(0x334, vexDeviceMotorPositionSet)(device, position);
}

double vexDeviceMotorPositionGet(V5_DeviceT device)
{
    return JUMP(0x338, vexDeviceMotorPositionGet)(device);
}

int32_t vexDeviceMotorPositionRawGet(V5_DeviceT device, uint32_t *timestamp)
{
    return JUMP(0x33c, vexDeviceMotorPositionRawGet)(device, timestamp);
}

void vexDeviceMotorPositionReset(V5_DeviceT device)
{
    JUMP(0x340, vexDeviceMotorPositionReset)(device);
}

double vexDeviceMotorTargetGet(V5_DeviceT device)
{
    return JUMP(0x344, vexDeviceMotorTargetGet)(device);
}

void vexDeviceMotorServoTargetSet(V5_DeviceT device, double position)
{
    JUMP(0x348, vexDeviceMotorServoTargetSet)(device, position);
}

void vexDeviceMotorAbsoluteTargetSet(V5_DeviceT device, double position,
                                     int32_t veloctiy)
{
    JUMP(0x34c, vexDeviceMotorAbsoluteTargetSet)(device, position, veloctiy);
}

void vexDeviceMotorRelativeTargetSet(V5_DeviceT device, double position,
                                     int32_t velocity)
{
    JUMP(0x350, vexDeviceMotorRelativeTargetSet)(device, position, velocity);
}

uint32_t vexDeviceMotorFaultsGet(V5_DeviceT device)
{
    return JUMP(0x354, vexDeviceMotorFaultsGet)(device);
}

uint32_t vexDeviceMotorFlagsGet(V5_DeviceT device)
{
    return JUMP(0x358, vexDeviceMotorFlagsGet)(device);
}

void vexDeviceMotorVoltageSet(V5_DeviceT device, int32_t voltage)
{
    JUMP(0x35c, vexDeviceMotorVoltageSet)(device, voltage);
}

int32_t vexDeviceMotorVoltageGet(V5_DeviceT device)
{
    return JUMP(0x360, vexDeviceMotorVoltageGet)(device);
}

void vexDeviceMotorGearingSet(V5_DeviceT device, V5MotorGearset gearset)
{
    JUMP(0x364, vexDeviceMotorGearingSet)(device, gearset);
}

V5MotorGearset vexDeviceMotorGearingGet(V5_DeviceT device)
{
    return JUMP(0x368, vexDeviceMotorGearingGet)(device);
}

void vexDeviceMotorVoltageLimitSet(V5_DeviceT device, int32_t limit)
{
    JUMP(0x36c, vexDeviceMotorVoltageLimitSet)(device, limit);
}

int32_t vexDeviceMotorVoltageLimitGet(V5_DeviceT device)
{
    return JUMP(0x370, vexDeviceMotorVoltageLimitGet)(device);
}

void vexDeviceMotorVelocityUpdate(V5_DeviceT device, int32_t velocity)
{
    JUMP(0x374, vexDeviceMotorVelocityUpdate)(device, velocity);
}

void vexDeviceMotorPositionPidSet(V5_DeviceT device, V5_DeviceMotorPid *pid)
{
    JUMP(0x378, vexDeviceMotorPositionPidSet)(device, pid);
}

void vexDeviceMotorVelocityPidSet(V5_DeviceT device, V5_DeviceMotorPid *pid)
{
    JUMP(0x37c, vexDeviceMotorVelocityPidSet)(device, pid);
}

void vexDeviceMotorExternalProfileSet(V5_DeviceT device, double position,
                                      int32_t velocity)
{
    JUMP(0x380, vexDeviceMotorExternalProfileSet)(device, position, velocity);
}

int32_t vexDeviceMotorTypeGet(V5_DeviceT device)
{
    return JUMP(0x384, vexDeviceMotorTypeGet)(device);
}

void vexDeviceVisionModeSet(V5_DeviceT device, V5VisionMode mode)
{
    JUMP(0x398, vexDeviceVisionModeSet)(device, mode);
}

V5VisionMode vexDeviceVisionModeGet(V5_DeviceT device)
{
    return JUMP(0x39c, vexDeviceVisionModeGet)(device);
}

int32_t vexDeviceVisionObjectCountGet(V5_DeviceT device)
{
    return JUMP(0x3a0, vexDeviceVisionObjectCountGet)(device);
}

int32_t vexDeviceVisionObjectGet(V5_DeviceT device, uint32_t index,
                                 V5_DeviceVisionObject *object)
{
    return JUMP(0x3a4, vexDeviceVisionObjectGet)(device, index, object);
}

void vexDeviceVisionSignatureSet(V5_DeviceT device,
                                 V5_DeviceVisionSignature *signature)
{
    JUMP(0x3a8, vexDeviceVisionSignatureSet)(device, signature);
}

bool vexDeviceVisionSignatureGet(V5_DeviceT device, uint32_t id,
                                 V5_DeviceVisionSignature *signature)
{
    return JUMP(0x3ac, vexDeviceVisionSignatureGet)(device, id, signature);
}

void vexDeviceVisionBrightnessSet(V5_DeviceT device, uint8_t percent)
{
    JUMP(0x3b0, vexDeviceVisionBrightnessSet)(device, percent);
}

uint8_t vexDeviceVisionBrightnessGet(V5_DeviceT device)
{
    return JUMP(0x3b4, vexDeviceVisionBrightnessGet)(device);
}

void vexDeviceVisionWhiteBalanceModeSet(V5_DeviceT device, V5VisionWBMode mode)
{
    JUMP(0x3b8, vexDeviceVisionWhiteBalanceModeSet)(device, mode);
}

V5VisionWBMode vexDeviceVisionWhiteBalanceModeGet(V5_DeviceT device)
{
    return JUMP(0x3bc, vexDeviceVisionWhiteBalanceModeGet)(device);
}

void vexDeviceVisionWhiteBalanceSet(V5_DeviceT device, V5_DeviceVisionRgb color)
{
    JUMP(0x3c0, vexDeviceVisionWhiteBalanceSet)(device, color);
}

V5_DeviceVisionRgb vexDeviceVisionWhiteBalanceGet(V5_DeviceT device)
{
    return JUMP(0x3c4, vexDeviceVisionWhiteBalanceGet)(device);
}

void vexDeviceVisionLedModeSet(V5_DeviceT device, V5VisionLedMode mode)
{
    JUMP(0x3c8, vexDeviceVisionLedModeSet)(device, mode);
}

V5VisionLedMode vexDeviceVisionLedModeGet(V5_DeviceT device)
{
    return JUMP(0x3cc, vexDeviceVisionLedModeGet)(device);
}

void vexDeviceVisionLedBrigntnessSet(V5_DeviceT device, uint8_t percent)
{
    JUMP(0x3d0, vexDeviceVisionLedBrigntnessSet)(device, percent);
}

uint8_t vexDeviceVisionLedBrigntnessGet(V5_DeviceT device)
{
    return JUMP(0x3d4, vexDeviceVisionLedBrigntnessGet)(device);
}

void vexDeviceVisionLedColorSet(V5_DeviceT device, V5_DeviceVisionRgb color)
{
    JUMP(0x3d8, vexDeviceVisionLedColorSet)(device, color);
}

V5_DeviceVisionRgb vexDeviceVisionLedColorGet(V5_DeviceT device)
{
    return JUMP(0x3dc, vexDeviceVisionLedColorGet)(device);
}

void vexDeviceVisionWifiModeSet(V5_DeviceT device, V5VisionWifiMode mode)
{
    JUMP(0x3e0, vexDeviceVisionWifiModeSet)(device, mode);
}

V5VisionWifiMode vexDeviceVisionWifiModeGet(V5_DeviceT device)
{
    return JUMP(0x3e4, vexDeviceVisionWifiModeGet)(device);
}

void vexDeviceImuReset(V5_DeviceT device)
{
    JUMP(0x410, vexDeviceImuReset)(device);
}

double vexDeviceImuHeadingGet(V5_DeviceT device)
{
    return JUMP(0x414, vexDeviceImuHeadingGet)(device);
}

double vexDeviceImuDegreesGet(V5_DeviceT device)
{
    return JUMP(0x418, vexDeviceImuDegreesGet)(device);
}

void vexDeviceImuQuaternionGet(V5_DeviceT device, V5_DeviceImuQuaternion *data)
{
    JUMP(0x41c, vexDeviceImuQuaternionGet)(device, data);
}

void vexDeviceImuAttitudeGet(V5_DeviceT device, V5_DeviceImuAttitude *data)
{
    JUMP(0x420, vexDeviceImuAttitudeGet)(device, data);
}

void vexDeviceImuRawGyroGet(V5_DeviceT device, V5_DeviceImuRaw *data)
{
    JUMP(0x424, vexDeviceImuRawGyroGet)(device, data);
}

void vexDeviceImuRawAccelGet(V5_DeviceT device, V5_DeviceImuRaw *data)
{
    JUMP(0x428, vexDeviceImuRawAccelGet)(device, data);
}

uint32_t vexDeviceImuStatusGet(V5_DeviceT device)
{
    return JUMP(0x42c, vexDeviceImuStatusGet)(device);
}

void vexDeviceImuModeSet(V5_DeviceT device, uint32_t mode)
{
    JUMP(0x438, vexDeviceImuModeSet)(device, mode);
}

uint32_t vexDeviceImuModeGet(V5_DeviceT device)
{
    return JUMP(0x43c, vexDeviceImuModeGet)(device);
}

void vexDeviceImuDataRateSet(V5_DeviceT device, uint32_t rate)
{
    JUMP(0x444, vexDeviceImuDataRateSet)(device, rate);
}

void vexDeviceAbsEncReset(V5_DeviceT device)
{
    JUMP(0x488, vexDeviceAbsEncReset)(device);
}

void vexDeviceAbsEncPositionSet(V5_DeviceT device, int32_t position)
{
    JUMP(0x48c, vexDeviceAbsEncPositionSet)(device, position);
}

int32_t vexDeviceAbsEncPositionGet(V5_DeviceT device)
{
    return JUMP(0x490, vexDeviceAbsEncPositionGet)(device);
}

int32_t vexDeviceAbsEncVelocityGet(V5_DeviceT device)
{
    return JUMP(0x494, vexDeviceAbsEncVelocityGet)(device);
}

int32_t vexDeviceAbsEncAngleGet(V5_DeviceT device)
{
    return JUMP(0x498, vexDeviceAbsEncAngleGet)(device);
}

void vexDeviceAbsEncReverseFlagSet(V5_DeviceT device, bool value)
{
    JUMP(0x49c, vexDeviceAbsEncReverseFlagSet)(device, value);
}

bool vexDeviceAbsEncReverseFlagGet(V5_DeviceT device)
{
    return JUMP(0x4a0, vexDeviceAbsEncReverseFlagGet)(device);
}

uint32_t vexDeviceAbsEncStatusGet(V5_DeviceT device)
{
    return JUMP(0x4a4, vexDeviceAbsEncStatusGet)(device);
}

void vexDeviceAbsEncDataRateSet(V5_DeviceT device, uint32_t rate)
{
    JUMP(0x4c0, vexDeviceAbsEncDataRateSet)(device, rate);
}

int32_t vexDeviceRangeValueGet(V5_DeviceT device)
{
    return JUMP(0x4d8, vexDeviceRangeValueGet)(device);
}

uint32_t vexDeviceDistanceDistanceGet(V5_DeviceT device)
{
    return JUMP(0x500, vexDeviceDistanceDistanceGet)(device);
}

uint32_t vexDeviceDistanceConfidenceGet(V5_DeviceT device)
{
    return JUMP(0x504, vexDeviceDistanceConfidenceGet)(device);
}

uint32_t vexDeviceDistanceStatusGet(V5_DeviceT device)
{
    return JUMP(0x508, vexDeviceDistanceStatusGet)(device);
}

int32_t vexDeviceDistanceObjectSizeGet(V5_DeviceT device)
{
    return JUMP(0x518, vexDeviceDistanceObjectSizeGet)(device);
}

double vexDeviceDistanceObjectVelocityGet(V5_DeviceT device)
{
    return JUMP(0x51c, vexDeviceDistanceObjectVelocityGet)(device);
}

double vexDeviceOpticalHueGet(V5_DeviceT device)
{
    return JUMP(0x528, vexDeviceOpticalHueGet)(device);
}

double vexDeviceOpticalSatGet(V5_DeviceT device)
{
    return JUMP(0x52c, vexDeviceOpticalSatGet)(device);
}

double vexDeviceOpticalBrightnessGet(V5_DeviceT device)
{
    return JUMP(0x530, vexDeviceOpticalBrightnessGet)(device);
}

int32_t vexDeviceOpticalProximityGet(V5_DeviceT device)
{
    return JUMP(0x534, vexDeviceOpticalProximityGet)(device);
}

void vexDeviceOpticalRgbGet(V5_DeviceT device, V5_DeviceOpticalRgb *data)
{
    JUMP(0x538, vexDeviceOpticalRgbGet)(device, data);
}

void vexDeviceOpticalLedPwmSet(V5_DeviceT device, int32_t value)
{
    JUMP(0x53c, vexDeviceOpticalLedPwmSet)(device, value);
}

int32_t vexDeviceOpticalLedPwmGet(V5_DeviceT device)
{
    return JUMP(0x540, vexDeviceOpticalLedPwmGet)(device);
}

uint32_t vexDeviceOpticalStatusGet(V5_DeviceT device)
{
    return JUMP(0x544, vexDeviceOpticalStatusGet)(device);
}

void vexDeviceOpticalRawGet(V5_DeviceT device, V5_DeviceOpticalRaw *data)
{
    JUMP(0x548, vexDeviceOpticalRawGet)(device, data);
}

void vexDeviceOpticalModeSet(V5_DeviceT device, uint32_t mode)
{
    JUMP(0x550, vexDeviceOpticalModeSet)(device, mode);
}

uint32_t vexDeviceOpticalModeGet(V5_DeviceT device)
{
    return JUMP(0x554, vexDeviceOpticalModeGet)(device);
}

uint32_t vexDeviceOpticalGestureGet(V5_DeviceT device,
                                    V5_DeviceOpticalGesture *pData)
{
    return JUMP(0x558, vexDeviceOpticalGestureGet)(device, pData);
}

void vexDeviceOpticalGestureEnable(V5_DeviceT device)
{
    JUMP(0x55c, vexDeviceOpticalGestureEnable)(device);
}

void vexDeviceOpticalGestureDisable(V5_DeviceT device)
{
    JUMP(0x560, vexDeviceOpticalGestureDisable)(device);
}

void vexDeviceOpticalProximityThreshold(V5_DeviceT device, int32_t value)
{
    JUMP(0x564, vexDeviceOpticalProximityThreshold)(device, value);
}

void vexDeviceMagnetPowerSet(V5_DeviceT device, int32_t value, int32_t time)
{
    JUMP(0x578, vexDeviceMagnetPowerSet)(device, value, time);
}

int32_t vexDeviceMagnetPowerGet(V5_DeviceT device)
{
    return JUMP(0x57c, vexDeviceMagnetPowerGet)(device);
}

void vexDeviceMagnetPickup(V5_DeviceT device, V5_DeviceMagnetDuration duration)
{
    JUMP(0x580, vexDeviceMagnetPickup)(device, duration);
}

void vexDeviceMagnetDrop(V5_DeviceT device, V5_DeviceMagnetDuration duration)
{
    JUMP(0x584, vexDeviceMagnetDrop)(device, duration);
}

double vexDeviceMagnetTemperatureGet(V5_DeviceT device)
{
    return JUMP(0x588, vexDeviceMagnetTemperatureGet)(device);
}

double vexDeviceMagnetCurrentGet(V5_DeviceT device)
{
    return JUMP(0x58c, vexDeviceMagnetCurrentGet)(device);
}

uint32_t vexDeviceMagnetStatusGet(V5_DeviceT device)
{
    return JUMP(0x590, vexDeviceMagnetStatusGet)(device);
}

void vexDeviceLightTowerRgbSet(V5_DeviceT device, uint32_t rgb_value,
                               uint32_t xyw_value)
{
    JUMP(0x5a0, vexDeviceLightTowerRgbSet)(device, rgb_value, xyw_value);
}

void vexDeviceLightTowerColorSet(V5_DeviceT device, uint32_t color_id,
                                 uint32_t value)
{
    JUMP(0x5a4, vexDeviceLightTowerColorSet)(device, color_id, value);
}

uint32_t vexDeviceLightTowerRgbGet(V5_DeviceT device)
{
    return JUMP(0x5a8, vexDeviceLightTowerRgbGet)(device);
}

uint32_t vexDeviceLightTowerXywGet(V5_DeviceT device)
{
    return JUMP(0x5ac, vexDeviceLightTowerXywGet)(device);
}

uint32_t vexDeviceLightTowerStatusGet(V5_DeviceT device)
{
    return JUMP(0x5b0, vexDeviceLightTowerStatusGet)(device);
}

uint32_t vexDeviceLightTowerDebugGet(V5_DeviceT device, int32_t id)
{
    return JUMP(0x5b4, vexDeviceLightTowerDebugGet)(device, id);
}

void vexDeviceLightTowerBlinkSet(V5_DeviceT device, uint8_t select,
                                 uint8_t mask, int32_t onTime, int32_t offTime)
{
    JUMP(0x5b8, vexDeviceLightTowerBlinkSet)(device, select, mask, onTime,
                                             offTime);
}

void vexDeviceGpsReset(V5_DeviceT device)
{
    JUMP(0x5c8, vexDeviceGpsReset)(device);
}

double vexDeviceGpsHeadingGet(V5_DeviceT device)
{
    return JUMP(0x5cc, vexDeviceGpsHeadingGet)(device);
}

double vexDeviceGpsDegreesGet(V5_DeviceT device)
{
    return JUMP(0x5d0, vexDeviceGpsDegreesGet)(device);
}

void vexDeviceGpsQuaternionGet(V5_DeviceT device, V5_DeviceGpsQuaternion *data)
{
    JUMP(0x5d4, vexDeviceGpsQuaternionGet)(device, data);
}

void vexDeviceGpsAttitudeGet(V5_DeviceT device, V5_DeviceGpsAttitude *data,
                             bool bRaw)
{
    JUMP(0x5d8, vexDeviceGpsAttitudeGet)(device, data, bRaw);
}

void vexDeviceGpsRawGyroGet(V5_DeviceT device, V5_DeviceGpsRaw *data)
{
    JUMP(0x5dc, vexDeviceGpsRawGyroGet)(device, data);
}

void vexDeviceGpsRawAccelGet(V5_DeviceT device, V5_DeviceGpsRaw *data)
{
    JUMP(0x5e0, vexDeviceGpsRawAccelGet)(device, data);
}

uint32_t vexDeviceGpsStatusGet(V5_DeviceT device)
{
    return JUMP(0x5e4, vexDeviceGpsStatusGet)(device);
}

void vexDeviceGpsModeSet(V5_DeviceT device, uint32_t mode)
{
    JUMP(0x5f0, vexDeviceGpsModeSet)(device, mode);
}

uint32_t vexDeviceGpsModeGet(V5_DeviceT device)
{
    return JUMP(0x5f4, vexDeviceGpsModeGet)(device);
}

void vexDeviceGpsDataRateSet(V5_DeviceT device, uint32_t rate)
{
    JUMP(0x5f8, vexDeviceGpsDataRateSet)(device, rate);
}

void vexDeviceGpsOriginSet(V5_DeviceT device, double ox, double oy)
{
    JUMP(0x5fc, vexDeviceGpsOriginSet)(device, ox, oy);
}

void vexDeviceGpsOriginGet(V5_DeviceT device, double *ox, double *oy)
{
    JUMP(0x600, vexDeviceGpsOriginGet)(device, ox, oy);
}

void vexDeviceGpsRotationSet(V5_DeviceT device, double value)
{
    JUMP(0x604, vexDeviceGpsRotationSet)(device, value);
}

double vexDeviceGpsRotationGet(V5_DeviceT device)
{
    return JUMP(0x608, vexDeviceGpsRotationGet)(device);
}

void vexDeviceGpsInitialPositionSet(V5_DeviceT device, double initial_x,
                                    double initial_y, double initial_rotation)
{
    JUMP(0x60c, vexDeviceGpsInitialPositionSet)(device, initial_x, initial_y,
                                                initial_rotation);
}

double vexDeviceGpsErrorGet(V5_DeviceT device)
{
    return JUMP(0x614, vexDeviceGpsErrorGet)(device);
}

void vexDisplayForegroundColor(uint32_t col)
{
    JUMP(0x640, vexDisplayForegroundColor)(col);
}

void vexDisplayBackgroundColor(uint32_t col)
{
    JUMP(0x644, vexDisplayBackgroundColor)(col);
}

void vexDisplayErase(void) { JUMP(0x648, vexDisplayErase)(); }

void vexDisplayScroll(int32_t nStartLine, int32_t nLines)
{
    JUMP(0x64c, vexDisplayScroll)(nStartLine, nLines);
}

void vexDisplayVString(int32_t nLineNumber, const char *format, va_list args)
{
    JUMP(0x684, vexDisplayVString)(nLineNumber, format, args);
}

void vexDisplayVBigString(int32_t nLineNumber, const char *format, va_list args)
{
    JUMP(0x68c, vexDisplayVBigString)(nLineNumber, format, args);
}

void vexDisplayVCenteredString(int32_t nLineNumber, const char *format,
                               va_list args)
{
    JUMP(0x694, vexDisplayVCenteredString)(nLineNumber, format, args);
}

void vexDisplayVBigCenteredString(int32_t nLineNumber, const char *format,
                                  va_list args)
{
    JUMP(0x698, vexDisplayVBigCenteredString)(nLineNumber, format, args);
}

void vexDisplayTextSize(uint32_t n, uint32_t d)
{
    JUMP(0x6a8, vexDisplayTextSize)(n, d);
}

void vexDisplayFontNamedSet(const char *pFontName)
{
    JUMP(0x6b4, vexDisplayFontNamedSet)(pFontName);
}

uint32_t vexDisplayForegroundColorGet(void)
{
    return JUMP(0x6b8, vexDisplayForegroundColorGet)();
}

uint32_t vexDisplayBackgroundColorGet(void)
{
    return JUMP(0x6bc, vexDisplayBackgroundColorGet)();
}

int32_t vexDisplayStringWidthGet(const char *pString)
{
    return JUMP(0x6c0, vexDisplayStringWidthGet)(pString);
}

int32_t vexDisplayStringHeightGet(const char *pString)
{
    return JUMP(0x6c4, vexDisplayStringHeightGet)(pString);
}

void vexDisplayRender(bool bVsyncWait, bool bRunScheduler)
{
    JUMP(0x7a0, vexDisplayRender)(bVsyncWait, bRunScheduler);
}

void vexDisplayDoubleBufferDisable(void)
{
    JUMP(0x7a4, vexDisplayDoubleBufferDisable)();
}

FRESULT vexFileMountSD(void) { return JUMP(0x7d0, vexFileMountSD)(); }

FRESULT vexFileDirectoryGet(const char *path, char *buffer, uint32_t len)
{
    return JUMP(0x7d4, vexFileDirectoryGet)(path, buffer, len);
}

FIL *vexFileOpen(const char *filename, const char *mode)
{
    return JUMP(0x7d8, vexFileOpen)(filename, mode);
}

FIL *vexFileOpenWrite(const char *filename)
{
    return JUMP(0x7dc, vexFileOpenWrite)(filename);
}

FIL *vexFileOpenCreate(const char *filename)
{
    return JUMP(0x7e0, vexFileOpenCreate)(filename);
}

void vexFileClose(FIL *fdp) { JUMP(0x7e4, vexFileClose)(fdp); }

int32_t vexFileWrite(char *buf, uint32_t size, uint32_t nItems, FIL *fdp)
{
    return JUMP(0x7ec, vexFileWrite)(buf, size, nItems, fdp);
}

int32_t vexFileSize(FIL *fdp) { return JUMP(0x7f0, vexFileSize)(fdp); }

FRESULT vexFileSeek(FIL *fdp, uint32_t offset, int32_t whence)
{
    return JUMP(0x7f4, vexFileSeek)(fdp, offset, whence);
}

int32_t vexFileRead(char *buf, uint32_t size, uint32_t nItems, FIL *fdp)
{
    return JUMP(0x7f8, vexFileRead)(buf, size, nItems, fdp);
}

bool vexFileDriveStatus(uint32_t drive)
{
    return JUMP(0x7fc, vexFileDriveStatus)(drive);
}

int32_t vexFileTell(FIL *fdp) { return JUMP(0x800, vexFileTell)(fdp); }

void vexFileSync(FIL *fdp) { JUMP(0x804, vexFileSync)(fdp); }

uint32_t vexFileStatus(const char *filename)
{
    return JUMP(0x808, vexFileStatus)(filename);
}

int32_t vexSerialWriteChar(uint32_t channel, uint8_t c)
{
    return JUMP(0x898, vexSerialWriteChar)(channel, c);
}

int32_t vexSerialWriteBuffer(uint32_t channel, const uint8_t *data,
                             uint32_t data_len)
{
    return JUMP(0x89c, vexSerialWriteBuffer)(channel, data, data_len);
}

int32_t vexSerialReadChar(uint32_t channel)
{
    return JUMP(0x8a0, vexSerialReadChar)(channel);
}

int32_t vexSerialPeekChar(uint32_t channel)
{
    return JUMP(0x8a4, vexSerialPeekChar)(channel);
}

int32_t vexSerialWriteFree(uint32_t channel)
{
    return JUMP(0x8ac, vexSerialWriteFree)(channel);
}

void vexSystemTimerStop(void) { JUMP(0x8c0, vexSystemTimerStop)(); }

void vexSystemTimerClearInterrupt(void)
{
    JUMP(0x8c4, vexSystemTimerClearInterrupt)();
}

int32_t vexSystemTimerReinitForRtos(uint32_t priority, void (*handler)(void *))
{
    return JUMP(0x8c8, vexSystemTimerReinitForRtos)(priority, handler);
}

void vexSystemApplicationIRQHandler(uint32_t ulICCIAR)
{
    JUMP(0x8cc, vexSystemApplicationIRQHandler)(ulICCIAR);
}

int32_t vexSystemWatchdogReinitRtos(void)
{
    return JUMP(0x8d0, vexSystemWatchdogReinitRtos)();
}

uint32_t vexSystemWatchdogGet(void)
{
    return JUMP(0x8d4, vexSystemWatchdogGet)();
}

void vexSystemBoot(void) { JUMP(0x910, vexSystemBoot)(); }

void vexSystemUndefinedException(void)
{
    JUMP(0x914, vexSystemUndefinedException)();
}

void vexSystemFIQInterrupt(void) { JUMP(0x918, vexSystemFIQInterrupt)(); }

void vexSystemIRQInterrupt(void) { JUMP(0x91c, vexSystemIRQInterrupt)(); }

void vexSystemSWInterrupt(void) { JUMP(0x920, vexSystemSWInterrupt)(); }

void vexSystemDataAbortInterrupt(void)
{
    JUMP(0x924, vexSystemDataAbortInterrupt)();
}

void vexSystemPrefetchAbortInterrupt(void)
{
    JUMP(0x928, vexSystemPrefetchAbortInterrupt)();
}

void vexTouchUserCallbackSet(void (*callback)(V5_TouchEvent, int32_t, int32_t))
{
    JUMP(0x960, vexTouchUserCallbackSet)(callback);
}

void vexTouchDataGet(V5_TouchStatus *status)
{
    JUMP(0x964, vexTouchDataGet)(status);
}

uint32_t vexImageBmpRead(const uint8_t *ibuf, v5_image *oBuf, uint32_t maxw,
                         uint32_t maxh)
{
    return JUMP(0x990, vexImageBmpRead)(ibuf, oBuf, maxw, maxh);
}

uint32_t vexImagePngRead(const uint8_t *ibuf, v5_image *oBuf, uint32_t maxw,
                         uint32_t maxh, uint32_t ibuflen)
{
    return JUMP(0x994, vexImagePngRead)(ibuf, oBuf, maxw, maxh, ibuflen);
}

bool vexScratchMemoryLock(void) { return JUMP(0x998, vexScratchMemoryLock)(); }

void vexScratchMemoryUnlock(void) { JUMP(0x99c, vexScratchMemoryUnlock)(); }

uint32_t vexCompetitionStatus(void)
{
    return JUMP(0x9d8, vexCompetitionStatus)();
}

void vexCompetitionControl(uint32_t data)
{
    JUMP(0x9dc, vexCompetitionControl)(data);
}

int32_t vexBatteryVoltageGet(void)
{
    return JUMP(0xa00, vexBatteryVoltageGet)();
}

int32_t vexBatteryCurrentGet(void)
{
    return JUMP(0xa04, vexBatteryCurrentGet)();
}

double vexBatteryTemperatureGet(void)
{
    return JUMP(0xa08, vexBatteryTemperatureGet)();
}

double vexBatteryCapacityGet(void)
{
    return JUMP(0xa0c, vexBatteryCapacityGet)();
}

void vexDeviceGenericSerialEnable(V5_DeviceT device, int32_t options)
{
    JUMP(0xa50, vexDeviceGenericSerialEnable)(device, options);
}

void vexDeviceGenericSerialBaudrate(V5_DeviceT device, int32_t baudrate)
{
    JUMP(0xa54, vexDeviceGenericSerialBaudrate)(device, baudrate);
}

int32_t vexDeviceGenericSerialWriteChar(V5_DeviceT device, uint8_t c)
{
    return JUMP(0xa58, vexDeviceGenericSerialWriteChar)(device, c);
}

int32_t vexDeviceGenericSerialWriteFree(V5_DeviceT device)
{
    return JUMP(0xa5c, vexDeviceGenericSerialWriteFree)(device);
}

int32_t vexDeviceGenericSerialTransmit(V5_DeviceT device, const uint8_t *buffer,
                                       int32_t length)
{
    return JUMP(0xa60, vexDeviceGenericSerialTransmit)(device, buffer, length);
}

int32_t vexDeviceGenericSerialReadChar(V5_DeviceT device)
{
    return JUMP(0xa64, vexDeviceGenericSerialReadChar)(device);
}

int32_t vexDeviceGenericSerialPeekChar(V5_DeviceT device)
{
    return JUMP(0xa68, vexDeviceGenericSerialPeekChar)(device);
}

int32_t vexDeviceGenericSerialReceiveAvail(V5_DeviceT device)
{
    return JUMP(0xa6c, vexDeviceGenericSerialReceiveAvail)(device);
}

int32_t vexDeviceGenericSerialReceive(V5_DeviceT device, uint8_t *buffer,
                                      int32_t length)
{
    return JUMP(0xa70, vexDeviceGenericSerialReceive)(device, buffer, length);
}

void vexDeviceGenericSerialFlush(V5_DeviceT device)
{
    JUMP(0xa74, vexDeviceGenericSerialFlush)(device);
}

void vexDeviceGenericRadioConnection(V5_DeviceT device, char *link_id, int type,
                                     bool ov)
{
    JUMP(0xaa4, vexDeviceGenericRadioConnection)(device, link_id, type, ov);
}

int32_t vexDeviceGenericRadioWriteFree(V5_DeviceT device)
{
    return JUMP(0xaac, vexDeviceGenericRadioWriteFree)(device);
}

int32_t vexDeviceGenericRadioTransmit(V5_DeviceT device, const uint8_t *data,
                                      uint16_t size)
{
    return JUMP(0xab0, vexDeviceGenericRadioTransmit)(device, data, size);
}

int32_t vexDeviceGenericRadioReceiveAvail(V5_DeviceT device)
{
    return JUMP(0xabc, vexDeviceGenericRadioReceiveAvail)(device);
}

int32_t vexDeviceGenericRadioReceive(V5_DeviceT device, uint8_t *data,
                                     uint16_t size)
{
    return JUMP(0xac0, vexDeviceGenericRadioReceive)(device, data, size);
}

bool vexDeviceGenericRadioLinkStatus(V5_DeviceT device)
{
    return JUMP(0xac8, vexDeviceGenericRadioLinkStatus)(device);
}

void vexDeviceOpticalIntegrationTimeSet(V5_DeviceT device, double timeMs)
{
    JUMP(0xb40, vexDeviceOpticalIntegrationTimeSet)(device, timeMs);
}

double vexDeviceOpticalIntegrationTimeGet(V5_DeviceT device)
{
    return JUMP(0xb44, vexDeviceOpticalIntegrationTimeGet)(device);
}

void vexDeviceArmMoveTipCommandLinearAdv(V5_DeviceT device,
                                         V5_DeviceArmTipPosition *position,
                                         double j6_rotation,
                                         uint16_t j6_velocity, bool relative)
{
    JUMP(0xb54, vexDeviceArmMoveTipCommandLinearAdv)(
        device, position, j6_rotation, j6_velocity, relative);
}

void vexDeviceArmMoveTipCommandJointAdv(V5_DeviceT device,
                                        V5_DeviceArmTipPosition *position,
                                        double j6_rotation,
                                        uint16_t j6_velocity, bool relative)
{
    JUMP(0xb58, vexDeviceArmMoveTipCommandJointAdv)(
        device, position, j6_rotation, j6_velocity, relative);
}

void vexDeviceArmTipPositionGetAdv(V5_DeviceT device,
                                   V5_DeviceArmTipPosition *position)
{
    JUMP(0xb5c, vexDeviceArmTipPositionGetAdv)(device, position);
}

void vexDevicePneumaticCompressorSet(V5_DeviceT device, bool bState)
{
    JUMP(0xc08, vexDevicePneumaticCompressorSet)(device, bState);
}

void vexDevicePneumaticCylinderSet(V5_DeviceT device, uint32_t id, bool bState)
{
    JUMP(0xc0c, vexDevicePneumaticCylinderSet)(device, id, bState);
}

void vexDevicePneumaticCtrlSet(V5_DeviceT device, V5_DevicePneumaticCtrl *pCtrl)
{
    JUMP(0xc10, vexDevicePneumaticCtrlSet)(device, pCtrl);
}

uint32_t vexDevicePneumaticStatusGet(V5_DeviceT device)
{
    return JUMP(0xc14, vexDevicePneumaticStatusGet)(device);
}

void vexDevicePneumaticPwmSet(V5_DeviceT device, uint8_t pwm)
{
    JUMP(0xc18, vexDevicePneumaticPwmSet)(device, pwm);
}

uint32_t vexDevicePneumaticPwmGet(V5_DeviceT device)
{
    return JUMP(0xc1c, vexDevicePneumaticPwmGet)(device);
}

void vexDevicePneumaticCylinderPwmSet(V5_DeviceT device, uint32_t id,
                                      bool bState, uint8_t pwm)
{
    JUMP(0xc20, vexDevicePneumaticCylinderPwmSet)(device, id, bState, pwm);
}

uint32_t vexDevicePneumaticActuationStatusGet(V5_DeviceT device, uint16_t *ac1,
                                              uint16_t *ac2, uint16_t *ac3,
                                              uint16_t *ac4)
{
    return JUMP(0xc28, vexDevicePneumaticActuationStatusGet)(device, ac1, ac2,
                                                             ac3, ac4);
}

void vexDeviceArmPoseSet(V5_DeviceT device, uint8_t pose, uint16_t velocity)
{
    JUMP(0xc30, vexDeviceArmPoseSet)(device, pose, velocity);
}

void vexDeviceArmMoveTipCommandLinear(V5_DeviceT device, int32_t x, int32_t y,
                                      int32_t z, uint8_t pose,
                                      uint16_t velocity, double rotation,
                                      uint16_t rot_velocity, bool relative)
{
    JUMP(0xc34, vexDeviceArmMoveTipCommandLinear)(
        device, x, y, z, pose, velocity, rotation, rot_velocity, relative);
}

void vexDeviceArmMoveTipCommandJoint(V5_DeviceT device, int32_t x, int32_t y,
                                     int32_t z, uint8_t pose, uint16_t velocity,
                                     double rotation, uint16_t rot_velocity,
                                     bool relative)
{
    JUMP(0xc38, vexDeviceArmMoveTipCommandJoint)(
        device, x, y, z, pose, velocity, rotation, rot_velocity, relative);
}

void vexDeviceArmMoveJointsCommand(V5_DeviceT device, double *positions,
                                   uint16_t *velocities, double j6_rotation,
                                   uint16_t j6_velocity, double j7_volts,
                                   uint16_t j7_timeout, uint16_t j7_i_limit,
                                   bool relative)
{
    JUMP(0xc3c, vexDeviceArmMoveJointsCommand)(
        device, positions, velocities, j6_rotation, j6_velocity, j7_volts,
        j7_timeout, j7_i_limit, relative);
}

void vexDeviceArmSpinJoints(V5_DeviceT device, double *velocities)
{
    JUMP(0xc40, vexDeviceArmSpinJoints)(device, velocities);
}

void vexDeviceArmSetJointPositions(V5_DeviceT device, double *new_positions)
{
    JUMP(0xc44, vexDeviceArmSetJointPositions)(device, new_positions);
}

void vexDeviceArmPickUpCommand(V5_DeviceT device)
{
    JUMP(0xc48, vexDeviceArmPickUpCommand)(device);
}

void vexDeviceArmDropCommand(V5_DeviceT device)
{
    JUMP(0xc4c, vexDeviceArmDropCommand)(device);
}

void vexDeviceArmMoveVoltsCommand(V5_DeviceT device, double *voltages)
{
    JUMP(0xc50, vexDeviceArmMoveVoltsCommand)(device, voltages);
}

void vexDeviceArmFullStop(V5_DeviceT device, uint8_t brakeMode)
{
    JUMP(0xc54, vexDeviceArmFullStop)(device, brakeMode);
}

void vexDeviceArmEnableProfiler(V5_DeviceT device, uint8_t enable)
{
    JUMP(0xc58, vexDeviceArmEnableProfiler)(device, enable);
}

void vexDeviceArmProfilerVelocitySet(V5_DeviceT device,
                                     uint16_t linear_velocity,
                                     uint16_t joint_velocity)
{
    JUMP(0xc5c, vexDeviceArmProfilerVelocitySet)(device, linear_velocity,
                                                 joint_velocity);
}

void vexDeviceArmSaveZeroValues(V5_DeviceT device)
{
    JUMP(0xc60, vexDeviceArmSaveZeroValues)(device);
}

void vexDeviceArmForceZeroCommand(V5_DeviceT device)
{
    JUMP(0xc64, vexDeviceArmForceZeroCommand)(device);
}

void vexDeviceArmClearZeroValues(V5_DeviceT device)
{
    JUMP(0xc68, vexDeviceArmClearZeroValues)(device);
}

void vexDeviceArmBootload(V5_DeviceT device)
{
    JUMP(0xc6c, vexDeviceArmBootload)(device);
}

void vexDeviceArmTipPositionGet(V5_DeviceT device, int32_t *x, int32_t *y,
                                int32_t *z)
{
    JUMP(0xc70, vexDeviceArmTipPositionGet)(device, x, y, z);
}

void vexDeviceArmJointInfoGet(V5_DeviceT device, double *positions,
                              double *velocities, int32_t *currents)
{
    JUMP(0xc74, vexDeviceArmJointInfoGet)(device, positions, velocities,
                                          currents);
}

double vexDeviceArmJ6PositionGet(V5_DeviceT device)
{
    return JUMP(0xc78, vexDeviceArmJ6PositionGet)(device);
}

int32_t vexDeviceArmBatteryGet(V5_DeviceT device)
{
    return JUMP(0xc7c, vexDeviceArmBatteryGet)(device);
}

int32_t vexDeviceArmServoFlagsGet(V5_DeviceT device, uint32_t servoID)
{
    return JUMP(0xc80, vexDeviceArmServoFlagsGet)(device, servoID);
}

uint32_t vexDeviceArmStatusGet(V5_DeviceT device)
{
    return JUMP(0xc84, vexDeviceArmStatusGet)(device);
}

uint32_t vexDeviceArmDebugGet(V5_DeviceT device, int32_t id)
{
    return JUMP(0xc88, vexDeviceArmDebugGet)(device, id);
}

void vexDeviceArmJointErrorsGet(V5_DeviceT device, uint8_t *errors)
{
    JUMP(0xc8c, vexDeviceArmJointErrorsGet)(device, errors);
}

void vexDeviceArmJ6PositionSet(V5_DeviceT device, int16_t position)
{
    JUMP(0xc90, vexDeviceArmJ6PositionSet)(device, position);
}

void vexDeviceArmStopJointsCommand(V5_DeviceT device, int16_t *brakeModes)
{
    JUMP(0xc94, vexDeviceArmStopJointsCommand)(device, brakeModes);
}

void vexDeviceArmReboot(V5_DeviceT device)
{
    JUMP(0xc98, vexDeviceArmReboot)(device);
}

void vexDeviceArmTipOffsetSet(V5_DeviceT device, int32_t x, int32_t y,
                              int32_t z)
{
    JUMP(0xc9c, vexDeviceArmTipOffsetSet)(device, x, y, z);
}

void vexDeviceAiVisionModeSet(V5_DeviceT device, uint32_t mode)
{
    JUMP(0xca8, vexDeviceAiVisionModeSet)(device, mode);
}

uint32_t vexDeviceAiVisionModeGet(V5_DeviceT device)
{
    return JUMP(0xcac, vexDeviceAiVisionModeGet)(device);
}

int32_t vexDeviceAiVisionObjectCountGet(V5_DeviceT device)
{
    return JUMP(0xcb0, vexDeviceAiVisionObjectCountGet)(device);
}

int32_t vexDeviceAiVisionObjectGet(V5_DeviceT device, uint32_t indexObj,
                                   V5_DeviceAiVisionObject *pObject)
{
    return JUMP(0xcb4, vexDeviceAiVisionObjectGet)(device, indexObj, pObject);
}

void vexDeviceAiVisionColorSet(V5_DeviceT device,
                               V5_DeviceAiVisionColor *pColor)
{
    JUMP(0xcb8, vexDeviceAiVisionColorSet)(device, pColor);
}

bool vexDeviceAiVisionColorGet(V5_DeviceT device, uint32_t id,
                               V5_DeviceAiVisionColor *pColor)
{
    return JUMP(0xcbc, vexDeviceAiVisionColorGet)(device, id, pColor);
}

void vexDeviceAiVisionCodeSet(V5_DeviceT device, V5_DeviceAiVisionCode *pCode)
{
    JUMP(0xcc0, vexDeviceAiVisionCodeSet)(device, pCode);
}

bool vexDeviceAiVisionCodeGet(V5_DeviceT device, uint32_t id,
                              V5_DeviceAiVisionCode *pCode)
{
    return JUMP(0xcc4, vexDeviceAiVisionCodeGet)(device, id, pCode);
}

uint32_t vexDeviceAiVisionStatusGet(V5_DeviceT device)
{
    return JUMP(0xcc8, vexDeviceAiVisionStatusGet)(device);
}

double vexDeviceAiVisionTemperatureGet(V5_DeviceT device)
{
    return JUMP(0xccc, vexDeviceAiVisionTemperatureGet)(device);
}

int32_t vexDeviceAiVisionClassNameGet(V5_DeviceT device, int32_t id,
                                      uint8_t *pName)
{
    return JUMP(0xcd4, vexDeviceAiVisionClassNameGet)(device, id, pName);
}

void vexDeviceAiVisionSensorSet(V5_DeviceT device, double brightness,
                                double contrast)
{
    JUMP(0xcd8, vexDeviceAiVisionSensorSet)(device, brightness, contrast);
}

void vexBackgroundProcessing(void) { JUMP(0xf74, vexBackgroundProcessing)(); }
