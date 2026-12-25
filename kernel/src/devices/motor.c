/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>

#include "devices/motor.h"
#include "devices/port.h"
#include "devices/registry.h"
#include "devices/smart_port.h"
#include "pros/error.h"
#include "pros/motors.h"
#include "v5_api.h"

#define MOTOR_MOVE_MAX 127
#define MOTOR_VOLTAGE_MAX 12000

struct motor
{
    V5_DeviceT device;
    uint8_t index;
    bool reversed;
};

static bool motor_claim(int8_t port, struct motor *motor)
{
    motor->index = (uint8_t)(abs(port) - 1);
    motor->reversed = port < 0;
    motor->device = smart_port_claim(motor->index, E_DEVICE_MOTOR);
    return motor->device != NULL;
}

static void motor_release(const struct motor *motor)
{
    smart_port_release(motor->index);
}

static int32_t directed(const struct motor *motor, int32_t value)
{
    return motor->reversed ? -value : value;
}

static double directed_f(const struct motor *motor, double value)
{
    return motor->reversed ? -value : value;
}

static int32_t clamp(int32_t value, int32_t limit)
{
    if (value > limit)
    {
        return limit;
    }
    if (value < -limit)
    {
        return -limit;
    }
    return value;
}

int32_t motor_move(int8_t port, int32_t voltage)
{
    int32_t direction = port < 0 ? -1 : 1;
    int32_t command = direction * clamp(voltage, MOTOR_MOVE_MAX);
    int32_t millivolts =
        (command + MOTOR_MOVE_MAX) * MOTOR_VOLTAGE_MAX / MOTOR_MOVE_MAX -
        MOTOR_VOLTAGE_MAX;
    return motor_move_voltage(port, direction * millivolts);
}

int32_t motor_brake(int8_t port) { return motor_move_velocity(port, 0); }

int32_t motor_move_absolute(int8_t port, double position, int32_t velocity)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    vexDeviceMotorAbsoluteTargetSet(motor.device, directed_f(&motor, position),
                                    velocity);
    motor_release(&motor);
    return PROS_SUCCESS;
}

int32_t motor_move_relative(int8_t port, double position, int32_t velocity)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    vexDeviceMotorRelativeTargetSet(motor.device, directed_f(&motor, position),
                                    velocity);
    motor_release(&motor);
    return PROS_SUCCESS;
}

int32_t motor_move_velocity(int8_t port, int32_t velocity)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    vexDeviceMotorVelocitySet(motor.device, directed(&motor, velocity));
    motor_release(&motor);
    return PROS_SUCCESS;
}

void motor_stop_all(void)
{
    for (uint8_t index = 0; index < SMART_PORT_USER_COUNT; index++)
    {
        if (registry_get_plugged(index) == E_DEVICE_MOTOR)
        {
            vexDeviceMotorVoltageSet(vexDeviceGetByIndex(index), 0);
        }
    }
}

int32_t motor_move_voltage(int8_t port, int32_t voltage)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    vexDeviceMotorVoltageSet(motor.device, directed(&motor, voltage));
    motor_release(&motor);
    return PROS_SUCCESS;
}

int32_t motor_modify_profiled_velocity(int8_t port, int32_t velocity)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    vexDeviceMotorVelocityUpdate(motor.device, directed(&motor, velocity));
    motor_release(&motor);
    return PROS_SUCCESS;
}

double motor_get_target_position(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR_F;
    }
    double position = directed_f(&motor, vexDeviceMotorTargetGet(motor.device));
    motor_release(&motor);
    return position;
}

int32_t motor_get_target_velocity(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    int32_t velocity =
        directed(&motor, vexDeviceMotorVelocityGet(motor.device));
    motor_release(&motor);
    return velocity;
}

double motor_get_actual_velocity(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR_F;
    }
    double velocity =
        directed_f(&motor, vexDeviceMotorActualVelocityGet(motor.device));
    motor_release(&motor);
    return velocity;
}

int32_t motor_get_current_draw(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    int32_t current = vexDeviceMotorCurrentGet(motor.device);
    motor_release(&motor);
    return current;
}

int32_t motor_get_direction(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    int32_t direction =
        directed(&motor, vexDeviceMotorDirectionGet(motor.device));
    motor_release(&motor);
    return direction;
}

double motor_get_efficiency(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR_F;
    }
    double efficiency = vexDeviceMotorEfficiencyGet(motor.device);
    motor_release(&motor);
    return efficiency;
}

int32_t motor_is_over_current(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    int32_t over_current = vexDeviceMotorCurrentLimitFlagGet(motor.device);
    motor_release(&motor);
    return over_current;
}

int32_t motor_is_over_temp(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    int32_t over_temp = vexDeviceMotorOverTempFlagGet(motor.device);
    motor_release(&motor);
    return over_temp;
}

uint32_t motor_get_faults(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    uint32_t faults = vexDeviceMotorFaultsGet(motor.device);
    motor_release(&motor);
    return faults;
}

uint32_t motor_get_flags(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    uint32_t flags = vexDeviceMotorFlagsGet(motor.device);
    motor_release(&motor);
    return flags;
}

int32_t motor_get_raw_position(int8_t port, uint32_t *const timestamp)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    int32_t position =
        directed(&motor, vexDeviceMotorPositionRawGet(motor.device, timestamp));
    motor_release(&motor);
    return position;
}

double motor_get_position(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR_F;
    }
    double position =
        directed_f(&motor, vexDeviceMotorPositionGet(motor.device));
    motor_release(&motor);
    return position;
}

double motor_get_power(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR_F;
    }
    double power = vexDeviceMotorPowerGet(motor.device);
    motor_release(&motor);
    return power;
}

double motor_get_temperature(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR_F;
    }
    double temperature = vexDeviceMotorTemperatureGet(motor.device);
    motor_release(&motor);
    return temperature;
}

double motor_get_torque(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR_F;
    }
    double torque = vexDeviceMotorTorqueGet(motor.device);
    motor_release(&motor);
    return torque;
}

int32_t motor_get_voltage(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    int32_t voltage = directed(&motor, vexDeviceMotorVoltageGet(motor.device));
    motor_release(&motor);
    return voltage;
}

int32_t motor_set_zero_position(int8_t port, const double position)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    vexDeviceMotorPositionSet(motor.device, position);
    motor_release(&motor);
    return PROS_SUCCESS;
}

int32_t motor_tare_position(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    vexDeviceMotorPositionReset(motor.device);
    motor_release(&motor);
    return PROS_SUCCESS;
}

int32_t motor_set_brake_mode(int8_t port, const motor_brake_mode_e_t mode)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    vexDeviceMotorBrakeModeSet(motor.device, (V5MotorBrakeMode)mode);
    motor_release(&motor);
    return PROS_SUCCESS;
}

int32_t motor_set_current_limit(int8_t port, const int32_t limit)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    vexDeviceMotorCurrentLimitSet(motor.device, limit);
    motor_release(&motor);
    return PROS_SUCCESS;
}

int32_t motor_set_encoder_units(int8_t port,
                                const motor_encoder_units_e_t units)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    vexDeviceMotorEncoderUnitsSet(motor.device, (V5MotorEncoderUnits)units);
    motor_release(&motor);
    return PROS_SUCCESS;
}

int32_t motor_set_gearing(int8_t port, const motor_gearset_e_t gearset)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    vexDeviceMotorGearingSet(motor.device, (V5MotorGearset)gearset);
    motor_release(&motor);
    return PROS_SUCCESS;
}

int32_t motor_set_reversed(int8_t port, const bool reverse)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    vexDeviceMotorReverseFlagSet(motor.device, reverse);
    motor_release(&motor);
    return PROS_SUCCESS;
}

int32_t motor_set_voltage_limit(int8_t port, const int32_t limit)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    vexDeviceMotorVoltageLimitSet(motor.device, limit);
    motor_release(&motor);
    return PROS_SUCCESS;
}

motor_brake_mode_e_t motor_get_brake_mode(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return E_MOTOR_BRAKE_INVALID;
    }
    motor_brake_mode_e_t mode =
        (motor_brake_mode_e_t)vexDeviceMotorBrakeModeGet(motor.device);
    motor_release(&motor);
    return mode;
}

int32_t motor_get_current_limit(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    int32_t limit = vexDeviceMotorCurrentLimitGet(motor.device);
    motor_release(&motor);
    return limit;
}

motor_encoder_units_e_t motor_get_encoder_units(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return E_MOTOR_ENCODER_INVALID;
    }
    motor_encoder_units_e_t units =
        (motor_encoder_units_e_t)vexDeviceMotorEncoderUnitsGet(motor.device);
    motor_release(&motor);
    return units;
}

motor_gearset_e_t motor_get_gearing(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return E_MOTOR_GEARSET_INVALID;
    }
    motor_gearset_e_t gearset =
        (motor_gearset_e_t)vexDeviceMotorGearingGet(motor.device);
    motor_release(&motor);
    return gearset;
}

int32_t motor_is_reversed(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    int32_t reversed = vexDeviceMotorReverseFlagGet(motor.device);
    motor_release(&motor);
    return reversed;
}

int32_t motor_get_voltage_limit(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return PROS_ERR;
    }
    int32_t limit = vexDeviceMotorVoltageLimitGet(motor.device);
    motor_release(&motor);
    return limit;
}

motor_type_e_t motor_get_type(int8_t port)
{
    struct motor motor;
    if (!motor_claim(port, &motor))
    {
        return E_MOTOR_TYPE_INVALID;
    }
    motor_type_e_t type = (motor_type_e_t)vexDeviceMotorTypeGet(motor.device);
    motor_release(&motor);
    return type;
}
