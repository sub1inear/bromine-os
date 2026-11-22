/*
 * Copyright (c) 2025 vexide
 * SPDX-License-Identifier: MIT
 */

#ifndef V5_API_H
#define V5_API_H

#include <stdarg.h>

#include "v5_apitypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define V5_JUMP_TABLE_START 0x037FC000u

void vexDeviceAbsEncReset(V5_DeviceT device);

void vexDeviceAbsEncPositionSet(V5_DeviceT device, int32_t position);

int32_t vexDeviceAbsEncPositionGet(V5_DeviceT device);

int32_t vexDeviceAbsEncVelocityGet(V5_DeviceT device);

int32_t vexDeviceAbsEncAngleGet(V5_DeviceT device);

void vexDeviceAbsEncReverseFlagSet(V5_DeviceT device, bool value);

bool vexDeviceAbsEncReverseFlagGet(V5_DeviceT device);

uint32_t vexDeviceAbsEncStatusGet(V5_DeviceT device);

void vexDeviceAbsEncDataRateSet(V5_DeviceT device, uint32_t rate);

void vexAbsEncReverseFlagSet(uint32_t index, bool value);

void vexDeviceAdiPortConfigSet(V5_DeviceT device, uint32_t port,
                               V5_AdiPortConfiguration config);

V5_AdiPortConfiguration vexDeviceAdiPortConfigGet(V5_DeviceT device,
                                                  uint32_t port);

void vexDeviceAdiValueSet(V5_DeviceT device, uint32_t port, int32_t value);

int32_t vexDeviceAdiValueGet(V5_DeviceT device, uint32_t port);

void vexDeviceAdiAddrLedSet(V5_DeviceT device, uint32_t port, uint32_t *pData,
                            uint32_t nOffset, uint32_t nLength,
                            uint32_t options);

V5_DeviceBumperState vexDeviceBumperGet(V5_DeviceT device);

void vexDeviceGyroReset(V5_DeviceT device);

double vexDeviceGyroHeadingGet(V5_DeviceT device);

double vexDeviceGyroDegreesGet(V5_DeviceT device);

int32_t vexDeviceSonarValueGet(V5_DeviceT device);

int32_t vexDeviceAiVisionClassNameGet(V5_DeviceT device, int32_t id,
                                      uint8_t *pName);

bool vexDeviceAiVisionCodeGet(V5_DeviceT device, uint32_t id,
                              V5_DeviceAiVisionCode *pCode);

void vexDeviceAiVisionCodeSet(V5_DeviceT device, V5_DeviceAiVisionCode *pCode);

bool vexDeviceAiVisionColorGet(V5_DeviceT device, uint32_t id,
                               V5_DeviceAiVisionColor *pColor);

void vexDeviceAiVisionColorSet(V5_DeviceT device,
                               V5_DeviceAiVisionColor *pColor);

uint32_t vexDeviceAiVisionModeGet(V5_DeviceT device);

void vexDeviceAiVisionModeSet(V5_DeviceT device, uint32_t mode);

int32_t vexDeviceAiVisionObjectCountGet(V5_DeviceT device);

int32_t vexDeviceAiVisionObjectGet(V5_DeviceT device, uint32_t indexObj,
                                   V5_DeviceAiVisionObject *pObject);

void vexDeviceAiVisionSensorSet(V5_DeviceT device, double brightness,
                                double contrast);

uint32_t vexDeviceAiVisionStatusGet(V5_DeviceT device);

double vexDeviceAiVisionTemperatureGet(V5_DeviceT device);

void vexDeviceAiVisionReset(V5_DeviceT device);

void vexDeviceAiVisionEnableSet(V5_DeviceT device, uint8_t bits,
                                uint8_t bitmask);

uint8_t vexDeviceAiVisionEnableGet(V5_DeviceT device);

void vexDeviceArmMoveTipCommandLinearAdv(V5_DeviceT device,
                                         V5_DeviceArmTipPosition *position,
                                         double j6_rotation,
                                         uint16_t j6_velocity, bool relative);

void vexDeviceArmMoveTipCommandJointAdv(V5_DeviceT device,
                                        V5_DeviceArmTipPosition *position,
                                        double j6_rotation,
                                        uint16_t j6_velocity, bool relative);

void vexDeviceArmTipPositionGetAdv(V5_DeviceT device,
                                   V5_DeviceArmTipPosition *position);

void vexDeviceArmPoseSet(V5_DeviceT device, uint8_t pose, uint16_t velocity);

void vexDeviceArmMoveTipCommandLinear(V5_DeviceT device, int32_t x, int32_t y,
                                      int32_t z, uint8_t pose,
                                      uint16_t velocity, double rotation,
                                      uint16_t rot_velocity, bool relative);

void vexDeviceArmMoveTipCommandJoint(V5_DeviceT device, int32_t x, int32_t y,
                                     int32_t z, uint8_t pose, uint16_t velocity,
                                     double rotation, uint16_t rot_velocity,
                                     bool relative);

void vexDeviceArmMoveJointsCommand(V5_DeviceT device, double *positions,
                                   uint16_t *velocities, double j6_rotation,
                                   uint16_t j6_velocity, double j7_volts,
                                   uint16_t j7_timeout, uint16_t j7_i_limit,
                                   bool relative);

void vexDeviceArmSpinJoints(V5_DeviceT device, double *velocities);

void vexDeviceArmSetJointPositions(V5_DeviceT device, double *new_positions);

void vexDeviceArmPickUpCommand(V5_DeviceT device);

void vexDeviceArmDropCommand(V5_DeviceT device);

void vexDeviceArmMoveVoltsCommand(V5_DeviceT device, double *voltages);

void vexDeviceArmFullStop(V5_DeviceT device, uint8_t brakeMode);

void vexDeviceArmEnableProfiler(V5_DeviceT device, uint8_t enable);

void vexDeviceArmProfilerVelocitySet(V5_DeviceT device,
                                     uint16_t linear_velocity,
                                     uint16_t joint_velocity);

void vexDeviceArmSaveZeroValues(V5_DeviceT device);

void vexDeviceArmForceZeroCommand(V5_DeviceT device);

void vexDeviceArmClearZeroValues(V5_DeviceT device);

void vexDeviceArmBootload(V5_DeviceT device);

void vexDeviceArmTipPositionGet(V5_DeviceT device, int32_t *x, int32_t *y,
                                int32_t *z);

void vexDeviceArmJointInfoGet(V5_DeviceT device, double *positions,
                              double *velocities, int32_t *currents);

double vexDeviceArmJ6PositionGet(V5_DeviceT device);

int32_t vexDeviceArmBatteryGet(V5_DeviceT device);

int32_t vexDeviceArmServoFlagsGet(V5_DeviceT device, uint32_t servoID);

uint32_t vexDeviceArmStatusGet(V5_DeviceT device);

uint32_t vexDeviceArmDebugGet(V5_DeviceT device, int32_t id);

void vexDeviceArmJointErrorsGet(V5_DeviceT device, uint8_t *errors);

void vexDeviceArmJ6PositionSet(V5_DeviceT device, int16_t position);

void vexDeviceArmStopJointsCommand(V5_DeviceT device, int16_t *brakeModes);

void vexDeviceArmReboot(V5_DeviceT device);

void vexDeviceArmTipOffsetSet(V5_DeviceT device, int32_t x, int32_t y,
                              int32_t z);

int32_t vexBatteryVoltageGet(void);

int32_t vexBatteryCurrentGet(void);

double vexBatteryTemperatureGet(void);

double vexBatteryCapacityGet(void);

uint32_t vexCompetitionStatus(void);

void vexCompetitionControl(uint32_t data);

int32_t vexControllerGet(V5_ControllerId id, V5_ControllerIndex index);

V5_ControllerStatus vexControllerConnectionStatusGet(V5_ControllerId id);

uint32_t vexControllerTextSet(uint32_t id, uint32_t line, uint32_t col,
                              const uint8_t *buf);

uint32_t vexDevicesGetNumber(void);

uint32_t vexDevicesGetNumberByType(V5_DeviceType device_type);

V5_DeviceT vexDevicesGet(void);

V5_DeviceT vexDeviceGetByIndex(uint32_t index);

int32_t vexDeviceGetStatus(V5_DeviceType *devices);

uint32_t vexDeviceGetTimestamp(V5_DeviceT device);

int32_t vexDeviceGenericValueGet(V5_DeviceT device);

int vexDeviceButtonStateGet(void);

void vexDisplayForegroundColor(uint32_t col);

void vexDisplayBackgroundColor(uint32_t col);

void vexDisplayErase(void);

void vexDisplayScroll(int32_t nStartLine, int32_t nLines);

void vexDisplayScrollRect(int32_t x1, int32_t y1, int32_t x2, int32_t y2,
                          int32_t nLines);

void vexDisplayCopyRect(int32_t x1, int32_t y1, int32_t x2, int32_t y2,
                        uint32_t *pSrc, int32_t srcStride);

void vexDisplayPixelSet(uint32_t x, uint32_t y);

void vexDisplayPixelClear(uint32_t x, uint32_t y);

void vexDisplayLineDraw(int32_t x1, int32_t y1, int32_t x2, int32_t y2);

void vexDisplayLineClear(int32_t x1, int32_t y1, int32_t x2, int32_t y2);

void vexDisplayRectDraw(int32_t x1, int32_t y1, int32_t x2, int32_t y2);

void vexDisplayRectClear(int32_t x1, int32_t y1, int32_t x2, int32_t y2);

void vexDisplayRectFill(int32_t x1, int32_t y1, int32_t x2, int32_t y2);

void vexDisplayCircleDraw(int32_t xc, int32_t yc, int32_t radius);

void vexDisplayCircleClear(int32_t xc, int32_t yc, int32_t radius);

void vexDisplayCircleFill(int32_t xc, int32_t yc, int32_t radius);

void vexDisplayTextSize(uint32_t n, uint32_t d);

void vexDisplayFontNamedSet(const char *pFontName);

uint32_t vexDisplayForegroundColorGet(void);

uint32_t vexDisplayBackgroundColorGet(void);

int32_t vexDisplayStringWidthGet(const char *pString);

int32_t vexDisplayStringHeightGet(const char *pString);

void vexDisplayClipRegionSet(int32_t x1, int32_t y1, int32_t x2, int32_t y2);

void vexDisplayRender(bool bVsyncWait, bool bRunScheduler);

void vexDisplayDoubleBufferDisable(void);

void vexDisplayClipRegionSetWithIndex(int32_t index, int32_t x1, int32_t y1,
                                      int32_t x2, int32_t y2);

uint32_t vexImageBmpRead(const uint8_t *ibuf, v5_image *oBuf, uint32_t maxw,
                         uint32_t maxh);

uint32_t vexImagePngRead(const uint8_t *ibuf, v5_image *oBuf, uint32_t maxw,
                         uint32_t maxh, uint32_t ibuflen);

void vexDisplayPrintf(int32_t xpos, int32_t ypos, int32_t bOpaque,
                      const char *format, ...);

void vexDisplayString(int32_t nLineNumber, const char *format, ...);

void vexDisplayStringAt(int32_t xpos, int32_t ypos, const char *format, ...);

void vexDisplayBigString(int32_t nLineNumber, const char *format, ...);

void vexDisplayBigStringAt(int32_t xpos, int32_t ypos, const char *format, ...);

void vexDisplaySmallStringAt(int32_t xpos, int32_t ypos, const char *format,
                             ...);

void vexDisplayCenteredString(int32_t nLineNumber, const char *format, ...);

void vexDisplayBigCenteredString(int32_t nLineNumber, const char *format, ...);

void vexDisplayVPrintf(int32_t xpos, int32_t ypos, int32_t bOpaque,
                       const char *format, va_list args);

void vexDisplayVStringAt(int32_t xpos, int32_t ypos, const char *format,
                         va_list args);

void vexDisplayVBigStringAt(int32_t xpos, int32_t ypos, const char *format,
                            va_list args);

void vexDisplayVSmallStringAt(int32_t xpos, int32_t ypos, const char *format,
                              va_list args);

void vexDisplayVString(int32_t nLineNumber, const char *format, va_list args);

void vexDisplayVBigString(int32_t nLineNumber, const char *format,
                          va_list args);

void vexDisplayVCenteredString(int32_t nLineNumber, const char *format,
                               va_list args);

void vexDisplayVBigCenteredString(int32_t nLineNumber, const char *format,
                                  va_list args);

uint32_t vexDeviceDistanceDistanceGet(V5_DeviceT device);

uint32_t vexDeviceDistanceConfidenceGet(V5_DeviceT device);

uint32_t vexDeviceDistanceStatusGet(V5_DeviceT device);

int32_t vexDeviceDistanceObjectSizeGet(V5_DeviceT device);

double vexDeviceDistanceObjectVelocityGet(V5_DeviceT device);

FRESULT vexFileMountSD(void);

FRESULT vexFileDirectoryGet(const char *path, char *buffer, uint32_t len);

FIL *vexFileOpen(const char *filename, const char *mode);

FIL *vexFileOpenWrite(const char *filename);

FIL *vexFileOpenCreate(const char *filename);

void vexFileClose(FIL *fdp);

int32_t vexFileWrite(char *buf, uint32_t size, uint32_t nItems, FIL *fdp);

int32_t vexFileSize(FIL *fdp);

FRESULT vexFileSeek(FIL *fdp, uint32_t offset, int32_t whence);

int32_t vexFileRead(char *buf, uint32_t size, uint32_t nItems, FIL *fdp);

bool vexFileDriveStatus(uint32_t drive);

int32_t vexFileTell(FIL *fdp);

void vexFileSync(FIL *fdp);

uint32_t vexFileStatus(const char *filename);

void vexDeviceGenericRadioConnection(V5_DeviceT device, char *link_id, int type,
                                     bool ov);

int32_t vexDeviceGenericRadioWriteFree(V5_DeviceT device);

int32_t vexDeviceGenericRadioTransmit(V5_DeviceT device, const uint8_t *data,
                                      uint16_t size);

int32_t vexDeviceGenericRadioReceiveAvail(V5_DeviceT device);

int32_t vexDeviceGenericRadioReceive(V5_DeviceT device, uint8_t *data,
                                     uint16_t size);

bool vexDeviceGenericRadioLinkStatus(V5_DeviceT device);

void vexDeviceGenericSerialEnable(V5_DeviceT device, int32_t options);

void vexDeviceGenericSerialBaudrate(V5_DeviceT device, int32_t baudrate);

int32_t vexDeviceGenericSerialWriteChar(V5_DeviceT device, uint8_t c);

int32_t vexDeviceGenericSerialWriteFree(V5_DeviceT device);

int32_t vexDeviceGenericSerialTransmit(V5_DeviceT device, const uint8_t *buffer,
                                       int32_t length);

int32_t vexDeviceGenericSerialReadChar(V5_DeviceT device);

int32_t vexDeviceGenericSerialPeekChar(V5_DeviceT device);

int32_t vexDeviceGenericSerialReceiveAvail(V5_DeviceT device);

int32_t vexDeviceGenericSerialReceive(V5_DeviceT device, uint8_t *buffer,
                                      int32_t length);

void vexDeviceGenericSerialFlush(V5_DeviceT device);

void vexDeviceGpsReset(V5_DeviceT device);

double vexDeviceGpsHeadingGet(V5_DeviceT device);

double vexDeviceGpsDegreesGet(V5_DeviceT device);

void vexDeviceGpsQuaternionGet(V5_DeviceT device, V5_DeviceGpsQuaternion *data);

void vexDeviceGpsAttitudeGet(V5_DeviceT device, V5_DeviceGpsAttitude *data,
                             bool bRaw);

void vexDeviceGpsRawGyroGet(V5_DeviceT device, V5_DeviceGpsRaw *data);

void vexDeviceGpsRawAccelGet(V5_DeviceT device, V5_DeviceGpsRaw *data);

uint32_t vexDeviceGpsStatusGet(V5_DeviceT device);

void vexDeviceGpsModeSet(V5_DeviceT device, uint32_t mode);

uint32_t vexDeviceGpsModeGet(V5_DeviceT device);

void vexDeviceGpsDataRateSet(V5_DeviceT device, uint32_t rate);

void vexDeviceGpsOriginSet(V5_DeviceT device, double ox, double oy);

void vexDeviceGpsOriginGet(V5_DeviceT device, double *ox, double *oy);

void vexDeviceGpsRotationSet(V5_DeviceT device, double value);

double vexDeviceGpsRotationGet(V5_DeviceT device);

void vexDeviceGpsInitialPositionSet(V5_DeviceT device, double initial_x,
                                    double initial_y, double initial_rotation);

double vexDeviceGpsErrorGet(V5_DeviceT device);

void vexDeviceImuReset(V5_DeviceT device);

double vexDeviceImuHeadingGet(V5_DeviceT device);

double vexDeviceImuDegreesGet(V5_DeviceT device);

void vexDeviceImuQuaternionGet(V5_DeviceT device, V5_DeviceImuQuaternion *data);

void vexDeviceImuAttitudeGet(V5_DeviceT device, V5_DeviceImuAttitude *data);

void vexDeviceImuRawGyroGet(V5_DeviceT device, V5_DeviceImuRaw *data);

void vexDeviceImuRawAccelGet(V5_DeviceT device, V5_DeviceImuRaw *data);

uint32_t vexDeviceImuStatusGet(V5_DeviceT device);

void vexDeviceImuModeSet(V5_DeviceT device, uint32_t mode);

uint32_t vexDeviceImuModeGet(V5_DeviceT device);

void vexDeviceImuDataRateSet(V5_DeviceT device, uint32_t rate);

void vexDeviceLedSet(V5_DeviceT device, V5_DeviceLedColor value);

void vexDeviceLedRgbSet(V5_DeviceT device, uint32_t color);

V5_DeviceLedColor vexDeviceLedGet(V5_DeviceT device);

uint32_t vexDeviceLedRgbGet(V5_DeviceT device);

void vexDeviceLightTowerBlinkSet(V5_DeviceT device, uint8_t select,
                                 uint8_t mask, int32_t onTime, int32_t offTime);

void vexDeviceLightTowerColorSet(V5_DeviceT device, uint32_t color_id,
                                 uint32_t value);

uint32_t vexDeviceLightTowerRgbGet(V5_DeviceT device);

void vexDeviceLightTowerRgbSet(V5_DeviceT device, uint32_t rgb_value,
                               uint32_t xyw_value);

uint32_t vexDeviceLightTowerStatusGet(V5_DeviceT device);

uint32_t vexDeviceLightTowerDebugGet(V5_DeviceT device, int32_t id);

uint32_t vexDeviceLightTowerXywGet(V5_DeviceT device);

void vexDeviceMagnetPowerSet(V5_DeviceT device, int32_t value, int32_t time);

int32_t vexDeviceMagnetPowerGet(V5_DeviceT device);

void vexDeviceMagnetPickup(V5_DeviceT device, V5_DeviceMagnetDuration duration);

void vexDeviceMagnetDrop(V5_DeviceT device, V5_DeviceMagnetDuration duration);

double vexDeviceMagnetTemperatureGet(V5_DeviceT device);

double vexDeviceMagnetCurrentGet(V5_DeviceT device);

uint32_t vexDeviceMagnetStatusGet(V5_DeviceT device);

void vexDeviceMotorVelocitySet(V5_DeviceT device, int32_t velocity);

int32_t vexDeviceMotorVelocityGet(V5_DeviceT device);

double vexDeviceMotorActualVelocityGet(V5_DeviceT device);

int32_t vexDeviceMotorDirectionGet(V5_DeviceT device);

void vexDeviceMotorModeSet(V5_DeviceT device, V5MotorControlMode mode);

V5MotorControlMode vexDeviceMotorModeGet(V5_DeviceT device);

void vexDeviceMotorPwmSet(V5_DeviceT device, int32_t pwm);

int32_t vexDeviceMotorPwmGet(V5_DeviceT device);

void vexDeviceMotorCurrentLimitSet(V5_DeviceT device, int32_t limit);

int32_t vexDeviceMotorCurrentLimitGet(V5_DeviceT device);

int32_t vexDeviceMotorCurrentGet(V5_DeviceT device);

double vexDeviceMotorPowerGet(V5_DeviceT device);

double vexDeviceMotorTorqueGet(V5_DeviceT device);

double vexDeviceMotorEfficiencyGet(V5_DeviceT device);

double vexDeviceMotorTemperatureGet(V5_DeviceT device);

bool vexDeviceMotorOverTempFlagGet(V5_DeviceT device);

bool vexDeviceMotorCurrentLimitFlagGet(V5_DeviceT device);

bool vexDeviceMotorZeroVelocityFlagGet(V5_DeviceT device);

bool vexDeviceMotorZeroPositionFlagGet(V5_DeviceT device);

void vexDeviceMotorReverseFlagSet(V5_DeviceT device, bool reverse);

bool vexDeviceMotorReverseFlagGet(V5_DeviceT device);

void vexDeviceMotorEncoderUnitsSet(V5_DeviceT device,
                                   V5MotorEncoderUnits units);

V5MotorEncoderUnits vexDeviceMotorEncoderUnitsGet(V5_DeviceT device);

void vexDeviceMotorBrakeModeSet(V5_DeviceT device, V5MotorBrakeMode mode);

V5MotorBrakeMode vexDeviceMotorBrakeModeGet(V5_DeviceT device);

void vexDeviceMotorPositionSet(V5_DeviceT device, double position);

double vexDeviceMotorPositionGet(V5_DeviceT device);

int32_t vexDeviceMotorPositionRawGet(V5_DeviceT device, uint32_t *timestamp);

void vexDeviceMotorPositionReset(V5_DeviceT device);

double vexDeviceMotorTargetGet(V5_DeviceT device);

void vexDeviceMotorServoTargetSet(V5_DeviceT device, double position);

void vexDeviceMotorAbsoluteTargetSet(V5_DeviceT device, double position,
                                     int32_t veloctiy);

void vexDeviceMotorRelativeTargetSet(V5_DeviceT device, double position,
                                     int32_t velocity);

uint32_t vexDeviceMotorFaultsGet(V5_DeviceT device);

uint32_t vexDeviceMotorFlagsGet(V5_DeviceT device);

void vexDeviceMotorVoltageSet(V5_DeviceT device, int32_t voltage);

int32_t vexDeviceMotorVoltageGet(V5_DeviceT device);

void vexDeviceMotorGearingSet(V5_DeviceT device, V5MotorGearset gearset);

V5MotorGearset vexDeviceMotorGearingGet(V5_DeviceT device);

void vexDeviceMotorVoltageLimitSet(V5_DeviceT device, int32_t limit);

int32_t vexDeviceMotorVoltageLimitGet(V5_DeviceT device);

void vexDeviceMotorVelocityUpdate(V5_DeviceT device, int32_t velocity);

void vexDeviceMotorPositionPidSet(V5_DeviceT device, V5_DeviceMotorPid *pid);

void vexDeviceMotorVelocityPidSet(V5_DeviceT device, V5_DeviceMotorPid *pid);

void vexDeviceMotorExternalProfileSet(V5_DeviceT device, double position,
                                      int32_t velocity);

int32_t vexDeviceMotorTypeGet(V5_DeviceT device);

double vexDeviceOpticalHueGet(V5_DeviceT device);

double vexDeviceOpticalSatGet(V5_DeviceT device);

double vexDeviceOpticalBrightnessGet(V5_DeviceT device);

int32_t vexDeviceOpticalProximityGet(V5_DeviceT device);

void vexDeviceOpticalRgbGet(V5_DeviceT device, V5_DeviceOpticalRgb *data);

void vexDeviceOpticalLedPwmSet(V5_DeviceT device, int32_t value);

int32_t vexDeviceOpticalLedPwmGet(V5_DeviceT device);

uint32_t vexDeviceOpticalStatusGet(V5_DeviceT device);

void vexDeviceOpticalRawGet(V5_DeviceT device, V5_DeviceOpticalRaw *data);

void vexDeviceOpticalModeSet(V5_DeviceT device, uint32_t mode);

uint32_t vexDeviceOpticalModeGet(V5_DeviceT device);

uint32_t vexDeviceOpticalGestureGet(V5_DeviceT device,
                                    V5_DeviceOpticalGesture *pData);

void vexDeviceOpticalGestureEnable(V5_DeviceT device);

void vexDeviceOpticalGestureDisable(V5_DeviceT device);

void vexDeviceOpticalProximityThreshold(V5_DeviceT device, int32_t value);

void vexDeviceOpticalIntegrationTimeSet(V5_DeviceT device, double timeMs);

double vexDeviceOpticalIntegrationTimeGet(V5_DeviceT device);

uint32_t vexDevicePneumaticActuationStatusGet(V5_DeviceT device, uint16_t *ac1,
                                              uint16_t *ac2, uint16_t *ac3,
                                              uint16_t *ac4);

void vexDevicePneumaticCompressorSet(V5_DeviceT device, bool bState);

void vexDevicePneumaticCtrlSet(V5_DeviceT device,
                               V5_DevicePneumaticCtrl *pCtrl);

void vexDevicePneumaticCylinderPwmSet(V5_DeviceT device, uint32_t id,
                                      bool bState, uint8_t pwm);

void vexDevicePneumaticCylinderSet(V5_DeviceT device, uint32_t id, bool bState);

uint32_t vexDevicePneumaticPwmGet(V5_DeviceT device);

void vexDevicePneumaticPwmSet(V5_DeviceT device, uint8_t pwm);

uint32_t vexDevicePneumaticStatusGet(V5_DeviceT device);

int32_t vexDeviceRangeValueGet(V5_DeviceT device);

int32_t vexSerialWriteChar(uint32_t channel, uint8_t c);

int32_t vexSerialWriteBuffer(uint32_t channel, const uint8_t *data,
                             uint32_t data_len);

int32_t vexSerialReadChar(uint32_t channel);

int32_t vexSerialPeekChar(uint32_t channel);

int32_t vexSerialWriteFree(uint32_t channel);

int32_t vexScratchMemoryPtr(void **ptr);

bool vexScratchMemoryLock(void);

void vexScratchMemoryUnlock(void);

uint32_t vexSystemTimeGet(void);

struct time vexGettime(void);

struct date vexGetdate(void);

void vexSystemMemoryDump(void);

void vexSystemDigitalIO(uint32_t pin, uint32_t value);

uint32_t vexSystemStartupOptions(void);

void vexSystemExitRequest(void);

uint64_t vexSystemHighResTimeGet(void);

uint64_t vexSystemPowerupTimeGet(void);

uint32_t vexSystemLinkAddrGet(void);

uint32_t vexSystemUsbStatus(void);

void vexSystemTimerStop(void);

void vexSystemTimerClearInterrupt(void);

int32_t vexSystemTimerReinitForRtos(uint32_t priority, void (*handler)(void *));

void vexSystemApplicationIRQHandler(uint32_t ulICCIAR);

int32_t vexSystemWatchdogReinitRtos(void);

uint32_t vexSystemWatchdogGet(void);

void vexSystemBoot(void);

void vexSystemUndefinedException(void);

void vexSystemFIQInterrupt(void);

void vexSystemIRQInterrupt(void);

void vexSystemSWInterrupt(void);

void vexSystemDataAbortInterrupt(void);

void vexSystemPrefetchAbortInterrupt(void);

uint32_t vexSystemVersion(void);

uint32_t vexStdlibVersion(void);

int32_t vex_printf(const char *format, ...);

int32_t vex_sprintf(char *out, const char *format, ...);

int32_t vex_snprintf(char *out, uint32_t max_len, const char *format, ...);

int32_t vex_vprintf(const char *format, va_list args);

int32_t vex_vsprintf(char *out, const char *format, va_list args);

int32_t vex_vsnprintf(char *out, uint32_t max_len, const char *format,
                      va_list args);

void vexTaskAdd(int (*callback)(void), int interval, const char *label);

void *vexTaskGetCallbackAndId(uint32_t index, int *callback_id);

void vexTaskSleep(uint32_t time);

void vexBackgroundProcessing(void);

void vexTasksRun(void);

void vexTouchUserCallbackSet(void (*callback)(V5_TouchEvent, int32_t, int32_t));

void vexTouchDataGet(V5_TouchStatus *status);

void vexDeviceVisionModeSet(V5_DeviceT device, V5VisionMode mode);

V5VisionMode vexDeviceVisionModeGet(V5_DeviceT device);

int32_t vexDeviceVisionObjectCountGet(V5_DeviceT device);

int32_t vexDeviceVisionObjectGet(V5_DeviceT device, uint32_t index,
                                 V5_DeviceVisionObject *object);

void vexDeviceVisionSignatureSet(V5_DeviceT device,
                                 V5_DeviceVisionSignature *signature);

bool vexDeviceVisionSignatureGet(V5_DeviceT device, uint32_t id,
                                 V5_DeviceVisionSignature *signature);

void vexDeviceVisionBrightnessSet(V5_DeviceT device, uint8_t percent);

uint8_t vexDeviceVisionBrightnessGet(V5_DeviceT device);

void vexDeviceVisionWhiteBalanceModeSet(V5_DeviceT device, V5VisionWBMode mode);

V5VisionWBMode vexDeviceVisionWhiteBalanceModeGet(V5_DeviceT device);

void vexDeviceVisionWhiteBalanceSet(V5_DeviceT device,
                                    V5_DeviceVisionRgb color);

V5_DeviceVisionRgb vexDeviceVisionWhiteBalanceGet(V5_DeviceT device);

void vexDeviceVisionLedModeSet(V5_DeviceT device, V5VisionLedMode mode);

V5VisionLedMode vexDeviceVisionLedModeGet(V5_DeviceT device);

void vexDeviceVisionLedBrigntnessSet(V5_DeviceT device, uint8_t percent);

uint8_t vexDeviceVisionLedBrigntnessGet(V5_DeviceT device);

void vexDeviceVisionLedColorSet(V5_DeviceT device, V5_DeviceVisionRgb color);

V5_DeviceVisionRgb vexDeviceVisionLedColorGet(V5_DeviceT device);

void vexDeviceVisionWifiModeSet(V5_DeviceT device, V5VisionWifiMode mode);

V5VisionWifiMode vexDeviceVisionWifiModeGet(V5_DeviceT device);

#ifdef __cplusplus
}
#endif

#endif
