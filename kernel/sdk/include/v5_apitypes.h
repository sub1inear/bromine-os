/*
 * Copyright (c) 2025 vexide
 * SPDX-License-Identifier: MIT
 */

#ifndef V5_APITYPES_H
#define V5_APITYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef void *V5_Device;

typedef V5_Device *V5_DeviceT;

typedef void FIL;

typedef enum __attribute__((packed))
{
    kAdiPortTypeAnalogIn = 0,
    kAdiPortTypeAnalogOut = 1,
    kAdiPortTypeDigitalIn = 2,
    kAdiPortTypeDigitalOut = 3,
    kAdiPortTypeSmartButton = 4,
    kAdiPortTypeSmartPot = 5,
    kAdiPortTypeLegacyButton = 6,
    kAdiPortTypeLegacyPotentiometer = 7,
    kAdiPortTypeLegacyLineSensor = 8,
    kAdiPortTypeLegacyLightSensor = 9,
    kAdiPortTypeLegacyGyro = 10,
    kAdiPortTypeLegacyAccelerometer = 11,
    kAdiPortTypeLegacyServo = 12,
    kAdiPortTypeLegacyPwm = 13,
    kAdiPortTypeQuadEncoder = 14,
    kAdiPortTypeSonar = 15,
    kAdiPortTypeLegacyPwmSlew = 16,
    kAdiPortTypeUndefined = 255,
} V5_AdiPortConfiguration;

typedef enum __attribute__((packed))
{
    kBumperReleased = 0,
    kBumperPressed = 1,
} V5_DeviceBumperState;

typedef struct V5_DeviceAiVisionColor
{
    uint8_t id;
    uint8_t red;
    uint8_t grn;
    uint8_t blu;
    float hangle;
    float hdsat;
    uint32_t reserved;
} __attribute__((packed)) V5_DeviceAiVisionColor;

typedef struct V5_DeviceAiVisionColorData
{
    uint16_t xoffset;
    uint16_t yoffset;
    uint16_t width;
    uint16_t height;
    uint16_t angle;
} V5_DeviceAiVisionColorData;

typedef struct V5_DeviceAiVisionTagData
{
    int16_t x0;
    int16_t y0;
    int16_t x1;
    int16_t y1;
    int16_t x2;
    int16_t y2;
    int16_t x3;
    int16_t y3;
} V5_DeviceAiVisionTagData;

typedef struct V5_DeviceAiVisionModelData
{
    uint16_t xoffset;
    uint16_t yoffset;
    uint16_t width;
    uint16_t height;
    uint16_t score;
} V5_DeviceAiVisionModelData;

typedef union V5_DeviceAiVisionObjectData
{
    V5_DeviceAiVisionColorData color;
    V5_DeviceAiVisionTagData tag;
    V5_DeviceAiVisionModelData model;
} V5_DeviceAiVisionObjectData;

typedef struct V5_DeviceAiVisionObject
{
    uint8_t id;
    uint8_t type;
    V5_DeviceAiVisionObjectData object;
} __attribute__((packed)) V5_DeviceAiVisionObject;

typedef struct V5_DeviceAiVisionCode
{
    uint8_t id;
    uint8_t len;
    int16_t c1;
    int16_t c2;
    int16_t c3;
    int16_t c4;
    int16_t c5;
    int16_t c6;
    int16_t c7;
} __attribute__((packed)) V5_DeviceAiVisionCode;

typedef struct V5_DeviceArmTipPosition
{
    int32_t tip_x;
    int32_t tip_y;
    int32_t tip_z;
    int32_t tip_roll;
    int32_t tip_pitch;
    int32_t tip_yaw;
    int8_t pose;
    int16_t velocity;
} V5_DeviceArmTipPosition;

typedef enum __attribute__((packed))
{
    kControllerMaster = 0,
    kControllerPartner = 1,
} V5_ControllerId;

typedef enum __attribute__((packed))
{
    kV5ControllerOffline = 0,
    kV5ControllerTethered = 1,
    kV5ControllerVexnet = 2,
} V5_ControllerStatus;

typedef enum __attribute__((packed))
{
    AnaLeftX = 0,
    AnaLeftY = 1,
    AnaRightX = 2,
    AnaRightY = 3,
    AnaSpare1 = 4,
    AnaSpare2 = 5,
    Button5U = 6,
    Button5D = 7,
    Button6U = 8,
    Button6D = 9,
    Button7U = 10,
    Button7D = 11,
    Button7L = 12,
    Button7R = 13,
    Button8U = 14,
    Button8D = 15,
    Button8L = 16,
    Button8R = 17,
    ButtonSEL = 18,
    BatteryLevel = 19,
    ButtonAll = 20,
    Flags = 21,
    BatteryCapacity = 22,
    Axis1 = AnaRightX,
    Axis2 = AnaRightY,
    Axis3 = AnaLeftY,
    Axis4 = AnaLeftX,
    ButtonL1 = Button5U,
    ButtonL2 = Button5D,
    ButtonR1 = Button6U,
    ButtonR2 = Button6D,
    ButtonUp = Button7U,
    ButtonDown = Button7D,
    ButtonLeft = Button7L,
    ButtonRight = Button7R,
    ButtonX = Button8U,
    ButtonB = Button8D,
    ButtonY = Button8L,
    ButtonA = Button8R,
} V5_ControllerIndex;

typedef enum __attribute__((packed))
{
    kDeviceTypeNoSensor = 0,
    kDeviceTypeMotorSensor = 2,
    kDeviceTypeLedSensor = 3,
    kDeviceTypeAbsEncSensor = 4,
    kDeviceTypeCrMotorSensor = 5,
    kDeviceTypeImuSensor = 6,
    kDeviceTypeDistanceSensor = 7,
    kDeviceTypeRadioSensor = 8,
    kDeviceTypeTetherSensor = 9,
    kDeviceTypeBrainSensor = 10,
    kDeviceTypeVisionSensor = 11,
    kDeviceTypeAdiSensor = 12,
    kDeviceTypeRes1Sensor = 13,
    kDeviceTypeRes2Sensor = 14,
    kDeviceTypeRes3Sensor = 15,
    kDeviceTypeOpticalSensor = 16,
    kDeviceTypeMagnetSensor = 17,
    kDeviceTypeGpsSensor = 20,
    kDeviceTypeAicameraSensor = 26,
    kDeviceTypeLightTowerSensor = 27,
    kDeviceTypeArmDevice = 28,
    kDeviceTypeAiVisionSensor = 29,
    kDeviceTypePneumaticSensor = 30,
    kDeviceTypeBumperSensor = 0x40,
    kDeviceTypeGyroSensor = 0x46,
    kDeviceTypeSonarSensor = 0x47,
    kDeviceTypeGenericSensor = 128,
    kDeviceTypeGenericSerial = 129,
    kDeviceTypeUndefinedSensor = 255,
} V5_DeviceType;

#define V5_MAX_DEVICE_PORTS (32u)

typedef struct v5_image
{
    uint16_t width;
    uint16_t height;
    uint32_t *data;
    uint32_t *p;
} __attribute__((packed)) v5_image;

typedef enum __attribute__((packed))
{
    FR_OK = 0,
    FR_DISK_ERR = 1,
    FR_INT_ERR = 2,
    FR_NOT_READY = 3,
    FR_NO_FILE = 4,
    FR_NO_PATH = 5,
    FR_INVALID_NAME = 6,
    FR_DENIED = 7,
    FR_EXIST = 8,
    FR_INVALID_OBJECT = 9,
    FR_WRITE_PROTECTED = 10,
    FR_INVALID_DRIVE = 11,
    FR_NOT_ENABLED = 12,
    FR_NO_FILESYSTEM = 13,
    FR_MKFS_ABORTED = 14,
    FR_TIMEOUT = 15,
    FR_LOCKED = 16,
    FR_NOT_ENOUGH_CORE = 17,
    FR_TOO_MANY_OPEN_FILES = 18,
    FR_INVALID_PARAMETER = 19,
} FRESULT;

typedef struct V5_DeviceGpsRaw
{
    double x;
    double y;
    double z;
    double w;
} __attribute__((packed)) V5_DeviceGpsRaw;

typedef struct V5_DeviceGpsAttitude
{
    double pitch;
    double roll;
    double yaw;
    double position_x;
    double position_y;
    double position_z;
    double az;
    double el;
    double rot;
} __attribute__((packed)) V5_DeviceGpsAttitude;

typedef struct V5_DeviceGpsQuaternion
{
    double x;
    double y;
    double z;
    double w;
} __attribute__((packed)) V5_DeviceGpsQuaternion;

typedef enum __attribute__((packed))
{
    kImuOrientationZUp = 0x00,
    kImuOrientationZDown = 0x10,
    kImuOrientationXUp = 0x20,
    kImuOrientationXDown = 0x30,
    kImuOrientationYUp = 0x40,
    kImuOrientationYDown = 0x50,
    kImuOrientationAuto = 0x80,
} V5ImuOrientationMode;

typedef struct V5_DeviceImuRaw
{
    double x;
    double y;
    double z;
    double w;
} __attribute__((packed)) V5_DeviceImuRaw;

typedef struct V5_DeviceImuQuaternion
{
    double a;
    double b;
    double c;
    double d;
} __attribute__((packed)) V5_DeviceImuQuaternion;

typedef struct V5_DeviceImuAttitude
{
    double pitch;
    double roll;
    double yaw;
} __attribute__((packed)) V5_DeviceImuAttitude;

typedef enum
{
    kLedColorBlack = 0,
    kLedColorRed = 0xFF0000,
    kLedColorGreen = 0x00FF00,
    kLedColorBlue = 0x0000FF,
    kLedColorYellow = 0xFFFF00,
    kLedColorCyan = 0x00FFFF,
    kLedColorMagenta = 0xFF00FF,
    kLedColorWhite = 0xFFFFFF,
} V5_DeviceLedColor;

typedef enum __attribute__((packed))
{
    kMagnetDurationShort = 0,
    kMagnetDurationMedium = 1,
    kMagnetDurationLong = 2,
    kMagnetDurationExtraLong = 3,
} V5_DeviceMagnetDuration;

typedef enum __attribute__((packed))
{
    kV5MotorBrakeModeCoast = 0,
    kV5MotorBrakeModeBrake = 1,
    kV5MotorBrakeModeHold = 2,
} V5MotorBrakeMode;

typedef enum __attribute__((packed))
{
    kMotorControlModeOFF = 0,
    kMotorControlModeBRAKE = 1,
    kMotorControlModeHOLD = 2,
    kMotorControlModeSERVO = 3,
    kMotorControlModePROFILE = 4,
    kMotorControlModeVELOCITY = 5,
    kMotorControlModeUNDEFINED = 6,
} V5MotorControlMode;

typedef enum __attribute__((packed))
{
    kMotorEncoderDegrees = 0,
    kMotorEncoderRotations = 1,
    kMotorEncoderCounts = 2,
} V5MotorEncoderUnits;

typedef enum __attribute__((packed))
{
    kMotorGearSet_36 = 0,
    kMotorGearSet_18 = 1,
    kMotorGearSet_06 = 2,
} V5MotorGearset;

typedef struct V5_DeviceMotorPid
{
    uint8_t kf;
    uint8_t kp;
    uint8_t ki;
    uint8_t kd;
    uint8_t filter;
    uint8_t pad1;
    uint16_t limit;
    uint8_t threshold;
    uint8_t loopspeed;
    uint8_t pad2[2];
} __attribute__((packed)) V5_DeviceMotorPid;

typedef struct V5_DeviceOpticalRaw
{
    uint16_t clear;
    uint16_t red;
    uint16_t green;
    uint16_t blue;
} V5_DeviceOpticalRaw;

typedef struct V5_DeviceOpticalRgb
{
    double red;
    double green;
    double blue;
    double brightness;
} V5_DeviceOpticalRgb;

typedef struct V5_DeviceOpticalGesture
{
    uint8_t udata;
    uint8_t ddata;
    uint8_t ldata;
    uint8_t rdata;
    uint8_t gesture_type;
    uint8_t padding;
    uint16_t count;
    uint32_t time;
} V5_DeviceOpticalGesture;

typedef struct V5_DevicePneumaticCtrl
{
    uint16_t flags;
    uint8_t m1_pwm;
    uint8_t m2_pwm;
    uint8_t m3_pwm;
    uint8_t m4_pwm;
    uint8_t m1_time;
    uint8_t m2_time;
    uint8_t m3_time;
    uint8_t m4_time;
    uint8_t comp_pwm;
} V5_DevicePneumaticCtrl;

typedef struct vcodesig
{
    uint32_t magic;
    uint32_t type;
    uint32_t owner;
    uint32_t options;
} __attribute__((packed)) vcodesig;

struct time
{
    uint8_t ti_hour;
    uint8_t ti_min;
    uint8_t ti_sec;
    uint8_t ti_hund;
};

struct date
{
    uint16_t da_year;
    uint8_t da_day;
    uint8_t da_mon;
};

#define V5_SIG_MAGIC (0x35585658u)

#define EX_SIG_MAGIC (0x45585658u)

#define V5_SIG_TYPE_USER (0u)

#define V5_SIG_OWNER_SYS (0u)

#define V5_SIG_OWNER_VEX (1u)

#define V5_SIG_OWNER_PARTNER (2u)

#define V5_SIG_OPTIONS_NONE (0u)

#define V5_SIG_OPTIONS_INDG (1 << 0)

#define V5_SIG_OPTIONS_EXIT (1 << 1)

#define V5_SIG_OPTIONS_THDG (1 << 2)

typedef enum __attribute__((packed))
{
    kTouchEventRelease = 0,
    kTouchEventPress = 1,
    kTouchEventPressAuto = 2,
} V5_TouchEvent;

typedef struct V5_TouchStatus
{
    V5_TouchEvent lastEvent;
    int16_t lastXpos;
    int16_t lastYpos;
    int32_t pressCount;
    int32_t releaseCount;
} V5_TouchStatus;

typedef enum __attribute__((packed))
{
    kVisionModeNormal = 0,
    kVisionModeMixed = 1,
    kVisionModeLineDetect = 2,
    kVisionTypeTest = 3,
} V5VisionMode;

typedef enum __attribute__((packed))
{
    kVisionTypeNormal = 0,
    kVisionTypeColorCode = 1,
    kVisionTypeLineDetect = 2,
} V5VisionBlockType;

typedef enum __attribute__((packed))
{
    kVisionWBNormal = 0,
    kVisionWBStart = 1,
    kVisionWBManual = 2,
} V5VisionWBMode;

typedef enum __attribute__((packed))
{
    kVisionLedModeAuto = 0,
    kVisionLedModeManual = 1,
} V5VisionLedMode;

typedef enum __attribute__((packed))
{
    kVisionWifiModeOff = 0,
    kVisionWifiModeOn = 1,
} V5VisionWifiMode;

typedef struct V5_DeviceVisionObject
{
    uint16_t signature;
    V5VisionBlockType type;
    uint16_t xoffset;
    uint16_t yoffset;
    uint16_t width;
    uint16_t height;
    uint16_t angle;
} __attribute__((packed)) V5_DeviceVisionObject;

typedef struct V5_DeviceVisionSignature
{
    uint8_t id;
    uint8_t flags;
    uint8_t pad[2];
    float range;
    int32_t uMin;
    int32_t uMax;
    int32_t uMean;
    int32_t vMin;
    int32_t vMax;
    int32_t vMean;
    uint32_t mRgb;
    uint32_t mType;
} __attribute__((packed)) V5_DeviceVisionSignature;

typedef struct V5_DeviceVisionRgb
{
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint8_t brightness;
} __attribute__((packed)) V5_DeviceVisionRgb;

#ifdef __cplusplus
}
#endif

#endif
