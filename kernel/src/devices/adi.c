/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>

#include "devices/adi.h"
#include "devices/port.h"
#include "devices/smart_port.h"
#include "pros/adi.h"
#include "pros/error.h"
#include "pros/ext_adi.h"
#include "pros/rtos.h"
#include "rtos/scheduler.h"
#include "v5_api.h"

#define ADI_MOTOR_SPEED_MAX 127
#define ADI_ANALOG_MAX 4095.0
#define ADI_CALIBRATION_SAMPLES_LOG2 9
#define ADI_CALIBRATION_SAMPLE_DELAY_MS 1
#define ADI_HIGH_RESOLUTION_BITS 4
#define ADI_GYRO_CALIBRATION_MS 1300
#define ADI_POT_EDR_DEGREES 250
#define ADI_POT_V2_DEGREES 330
#define ADI_LED_OFF 0

union adi_port_state
{
    int32_t calibration;
    bool was_pressed;
    bool reversed;
    adi_potentiometer_type_e_t potentiometer_type;
    struct
    {
        double multiplier;
        double tare;
    } gyro;
};

struct adi_port
{
    V5_DeviceT device;
    uint8_t index;
    uint8_t adi;
};

static union adi_port_state states[SMART_PORT_COUNT][ADI_PORT_COUNT];

static bool adi_index(uint8_t adi_port, uint8_t *adi)
{
    if (adi_port >= 'a' && adi_port <= 'h')
    {
        *adi = adi_port - 'a';
    }
    else if (adi_port >= 'A' && adi_port <= 'H')
    {
        *adi = adi_port - 'A';
    }
    else
    {
        *adi = adi_port - 1;
    }
    if (*adi >= ADI_PORT_COUNT)
    {
        errno = ENXIO;
        return false;
    }
    return true;
}

static bool adi_pair_base(uint8_t first, uint8_t second, bool first_is_base,
                          uint8_t *base)
{
    uint8_t a, b;
    if (!adi_index(first, &a) || !adi_index(second, &b))
    {
        return false;
    }
    if (abs(a - b) > 1)
    {
        errno = ENXIO;
        return false;
    }
    *base = a < b ? a : b;
    if (a == b || *base % 2 != 0 || (first_is_base && a != *base))
    {
        errno = EINVAL;
        return false;
    }
    return true;
}

static bool adi_claim_index(uint8_t smart_port, uint8_t adi,
                            struct adi_port *port)
{
    port->index = smart_port - 1;
    port->adi = adi;
    port->device = smart_port_claim(port->index, E_DEVICE_ADI);
    return port->device != NULL;
}

static bool adi_claim(uint8_t smart_port, uint8_t adi_port,
                      struct adi_port *port)
{
    uint8_t adi;
    return adi_index(adi_port, &adi) && adi_claim_index(smart_port, adi, port);
}

static void adi_release(const struct adi_port *port)
{
    smart_port_release(port->index);
}

static bool adi_check(const struct adi_port *port, bool ok, int error)
{
    if (!ok)
    {
        adi_release(port);
        errno = error;
    }
    return ok;
}

static adi_port_config_e_t adi_config(const struct adi_port *port)
{
    return (adi_port_config_e_t)vexDeviceAdiPortConfigGet(port->device,
                                                          port->adi);
}

static void adi_configure(const struct adi_port *port,
                          adi_port_config_e_t config)
{
    vexDeviceAdiPortConfigSet(port->device, port->adi,
                              (V5_AdiPortConfiguration)config);
}

static int32_t adi_value(const struct adi_port *port)
{
    return vexDeviceAdiValueGet(port->device, port->adi);
}

static void adi_set_value(const struct adi_port *port, int32_t value)
{
    vexDeviceAdiValueSet(port->device, port->adi, value);
}

static bool adi_claim_as(uint8_t smart_port, uint8_t adi_port,
                         adi_port_config_e_t config, struct adi_port *port)
{
    return adi_claim(smart_port, adi_port, port) &&
           adi_check(port, adi_config(port) == config, EADDRINUSE);
}

static bool adi_claim_handle(int32_t handle, adi_port_config_e_t config,
                             struct adi_port *port)
{
    return adi_claim_as(adi_handle_smart_port(handle),
                        adi_handle_adi_port(handle), config, port);
}

static union adi_port_state *adi_state(const struct adi_port *port)
{
    return &states[port->index][port->adi];
}

static int32_t adi_handle(const struct adi_port *port)
{
    return adi_handle_make(port->index + 1, port->adi + 1);
}

static int32_t adi_init(const struct adi_port *port, adi_port_config_e_t config)
{
    adi_configure(port, config);
    int32_t handle = adi_handle(port);
    adi_release(port);
    return handle;
}

static int32_t adi_shutdown(int32_t handle, adi_port_config_e_t config)
{
    struct adi_port port;
    if (!adi_claim_handle(handle, config, &port))
    {
        return PROS_ERR;
    }
    adi_configure(&port, E_ADI_TYPE_UNDEFINED);
    adi_release(&port);
    return PROS_SUCCESS;
}

static int32_t adi_read_handle(int32_t handle, adi_port_config_e_t config)
{
    struct adi_port port;
    if (!adi_claim_handle(handle, config, &port))
    {
        return PROS_ERR;
    }
    int32_t value = adi_value(&port);
    adi_release(&port);
    return value;
}

static int32_t adi_read_as(uint8_t smart_port, uint8_t adi_port,
                           adi_port_config_e_t config)
{
    struct adi_port port;
    if (!adi_claim_as(smart_port, adi_port, config, &port))
    {
        return PROS_ERR;
    }
    int32_t value = adi_value(&port);
    adi_release(&port);
    return value;
}

static int32_t rounded_shift(uint32_t value, unsigned shift)
{
    return (int32_t)((value + (1u << (shift - 1))) >> shift);
}

adi_port_config_e_t ext_adi_port_get_config(uint8_t smart_port,
                                            uint8_t adi_port)
{
    struct adi_port port;
    if (!adi_claim(smart_port, adi_port, &port))
    {
        return (adi_port_config_e_t)PROS_ERR;
    }
    adi_port_config_e_t config = adi_config(&port);
    adi_release(&port);
    return config;
}

int32_t ext_adi_port_get_value(uint8_t smart_port, uint8_t adi_port)
{
    struct adi_port port;
    if (!adi_claim(smart_port, adi_port, &port))
    {
        return PROS_ERR;
    }
    int32_t value = adi_value(&port);
    adi_release(&port);
    return value;
}

int32_t ext_adi_port_set_config(uint8_t smart_port, uint8_t adi_port,
                                adi_port_config_e_t type)
{
    struct adi_port port;
    if (!adi_claim(smart_port, adi_port, &port))
    {
        return PROS_ERR;
    }
    adi_configure(&port, type);
    adi_release(&port);
    return PROS_SUCCESS;
}

int32_t ext_adi_port_set_value(uint8_t smart_port, uint8_t adi_port,
                               int32_t value)
{
    struct adi_port port;
    if (!adi_claim(smart_port, adi_port, &port))
    {
        return PROS_ERR;
    }
    adi_set_value(&port, value);
    adi_release(&port);
    return PROS_SUCCESS;
}

int32_t ext_adi_analog_calibrate(uint8_t smart_port, uint8_t adi_port)
{
    struct adi_port port;
    if (!adi_claim_as(smart_port, adi_port, E_ADI_ANALOG_IN, &port))
    {
        return PROS_ERR;
    }
    uint32_t total = 0;
    for (uint32_t sample = 0; sample < (1u << ADI_CALIBRATION_SAMPLES_LOG2);
         sample++)
    {
        total += (uint32_t)adi_value(&port);
        task_delay(ADI_CALIBRATION_SAMPLE_DELAY_MS);
    }
    adi_state(&port)->calibration = rounded_shift(
        total, ADI_CALIBRATION_SAMPLES_LOG2 - ADI_HIGH_RESOLUTION_BITS);
    adi_release(&port);
    return rounded_shift(total, ADI_CALIBRATION_SAMPLES_LOG2);
}

int32_t ext_adi_analog_read(uint8_t smart_port, uint8_t adi_port)
{
    return adi_read_as(smart_port, adi_port, E_ADI_ANALOG_IN);
}

int32_t ext_adi_analog_read_calibrated(uint8_t smart_port, uint8_t adi_port)
{
    struct adi_port port;
    if (!adi_claim_as(smart_port, adi_port, E_ADI_ANALOG_IN, &port))
    {
        return PROS_ERR;
    }
    int32_t value = adi_value(&port) -
                    (adi_state(&port)->calibration >> ADI_HIGH_RESOLUTION_BITS);
    adi_release(&port);
    return value;
}

int32_t ext_adi_analog_read_calibrated_HR(uint8_t smart_port, uint8_t adi_port)
{
    struct adi_port port;
    if (!adi_claim_as(smart_port, adi_port, E_ADI_ANALOG_IN, &port))
    {
        return PROS_ERR;
    }
    int32_t value = (adi_value(&port) << ADI_HIGH_RESOLUTION_BITS) -
                    adi_state(&port)->calibration;
    adi_release(&port);
    return value;
}

int32_t ext_adi_digital_read(uint8_t smart_port, uint8_t adi_port)
{
    return adi_read_as(smart_port, adi_port, E_ADI_DIGITAL_IN);
}

int32_t ext_adi_digital_get_new_press(uint8_t smart_port, uint8_t adi_port)
{
    struct adi_port port;
    if (!adi_claim_as(smart_port, adi_port, E_ADI_DIGITAL_IN, &port))
    {
        return PROS_ERR;
    }
    bool pressed = adi_value(&port) != 0;
    union adi_port_state *state = adi_state(&port);
    bool new_press = pressed && !state->was_pressed;
    state->was_pressed = pressed;
    adi_release(&port);
    return new_press;
}

int32_t ext_adi_digital_write(uint8_t smart_port, uint8_t adi_port, bool value)
{
    struct adi_port port;
    if (!adi_claim_as(smart_port, adi_port, E_ADI_DIGITAL_OUT, &port))
    {
        return PROS_ERR;
    }
    adi_set_value(&port, value);
    adi_release(&port);
    return PROS_SUCCESS;
}

int32_t ext_adi_pin_mode(uint8_t smart_port, uint8_t adi_port, uint8_t mode)
{
    switch (mode)
    {
    case INPUT:
        return ext_adi_port_set_config(smart_port, adi_port, E_ADI_DIGITAL_IN);
    case OUTPUT:
        return ext_adi_port_set_config(smart_port, adi_port, E_ADI_DIGITAL_OUT);
    case INPUT_ANALOG:
        return ext_adi_port_set_config(smart_port, adi_port, E_ADI_ANALOG_IN);
    case OUTPUT_ANALOG:
        return ext_adi_port_set_config(smart_port, adi_port, E_ADI_ANALOG_OUT);
    default:
        errno = EINVAL;
        return PROS_ERR;
    }
}

static bool adi_claim_motor(uint8_t smart_port, uint8_t adi_port,
                            struct adi_port *port)
{
    if (!adi_claim(smart_port, adi_port, port))
    {
        return false;
    }
    adi_port_config_e_t config = adi_config(port);
    return adi_check(port,
                     config == E_ADI_LEGACY_PWM || config == E_ADI_LEGACY_SERVO,
                     EADDRINUSE);
}

int32_t ext_adi_motor_set(uint8_t smart_port, uint8_t adi_port, int8_t speed)
{
    struct adi_port port;
    if (!adi_claim_motor(smart_port, adi_port, &port))
    {
        return PROS_ERR;
    }
    adi_set_value(&port,
                  speed < -ADI_MOTOR_SPEED_MAX ? -ADI_MOTOR_SPEED_MAX : speed);
    adi_release(&port);
    return PROS_SUCCESS;
}

int32_t ext_adi_motor_get(uint8_t smart_port, uint8_t adi_port)
{
    struct adi_port port;
    if (!adi_claim_motor(smart_port, adi_port, &port))
    {
        return PROS_ERR;
    }
    int32_t speed = adi_value(&port) - ADI_MOTOR_SPEED_MAX;
    adi_release(&port);
    return speed;
}

int32_t ext_adi_motor_stop(uint8_t smart_port, uint8_t adi_port)
{
    return ext_adi_motor_set(smart_port, adi_port, 0);
}

ext_adi_encoder_t ext_adi_encoder_init(uint8_t smart_port, uint8_t adi_port_top,
                                       uint8_t adi_port_bottom, bool reverse)
{
    uint8_t base;
    struct adi_port port;
    if (!adi_pair_base(adi_port_top, adi_port_bottom, false, &base) ||
        !adi_claim_index(smart_port, base, &port))
    {
        return PROS_ERR;
    }
    adi_state(&port)->reversed = reverse;
    return adi_init(&port, E_ADI_LEGACY_ENCODER);
}

int32_t ext_adi_encoder_get(ext_adi_encoder_t enc)
{
    struct adi_port port;
    if (!adi_claim_handle(enc, E_ADI_LEGACY_ENCODER, &port))
    {
        return PROS_ERR;
    }
    int32_t value = adi_value(&port);
    if (adi_state(&port)->reversed)
    {
        value = -value;
    }
    adi_release(&port);
    return value;
}

int32_t ext_adi_encoder_reset(ext_adi_encoder_t enc)
{
    struct adi_port port;
    if (!adi_claim_handle(enc, E_ADI_LEGACY_ENCODER, &port))
    {
        return PROS_ERR;
    }
    adi_set_value(&port, 0);
    adi_release(&port);
    return PROS_SUCCESS;
}

int32_t ext_adi_encoder_shutdown(ext_adi_encoder_t enc)
{
    return adi_shutdown(enc, E_ADI_LEGACY_ENCODER);
}

ext_adi_ultrasonic_t ext_adi_ultrasonic_init(uint8_t smart_port,
                                             uint8_t adi_port_ping,
                                             uint8_t adi_port_echo)
{
    uint8_t base;
    struct adi_port port;
    if (!adi_pair_base(adi_port_ping, adi_port_echo, true, &base) ||
        !adi_claim_index(smart_port, base, &port))
    {
        return PROS_ERR;
    }
    return adi_init(&port, E_ADI_LEGACY_ULTRASONIC);
}

int32_t ext_adi_ultrasonic_get(ext_adi_ultrasonic_t ult)
{
    return adi_read_handle(ult, E_ADI_LEGACY_ULTRASONIC);
}

int32_t ext_adi_ultrasonic_shutdown(ext_adi_ultrasonic_t ult)
{
    return adi_shutdown(ult, E_ADI_LEGACY_ULTRASONIC);
}

ext_adi_gyro_t ext_adi_gyro_init(uint8_t smart_port, uint8_t adi_port,
                                 double multiplier)
{
    struct adi_port port;
    if (!adi_claim(smart_port, adi_port, &port))
    {
        return PROS_ERR;
    }
    union adi_port_state *state = adi_state(&port);
    state->gyro.multiplier = multiplier == 0 ? 1 : multiplier;
    state->gyro.tare = 0;
    if (adi_config(&port) != E_ADI_LEGACY_GYRO)
    {
        adi_configure(&port, E_ADI_LEGACY_GYRO);
        if (scheduler_is_running())
        {
            task_delay(ADI_GYRO_CALIBRATION_MS);
        }
    }
    int32_t handle = adi_handle(&port);
    adi_release(&port);
    return handle;
}

double ext_adi_gyro_get(ext_adi_gyro_t gyro)
{
    struct adi_port port;
    if (!adi_claim_handle(gyro, E_ADI_LEGACY_GYRO, &port))
    {
        return errno == ENXIO ? PROS_ERR : PROS_ERR_F;
    }
    const union adi_port_state *state = adi_state(&port);
    double value =
        ((double)adi_value(&port) - state->gyro.tare) * state->gyro.multiplier;
    adi_release(&port);
    return value;
}

int32_t ext_adi_gyro_reset(ext_adi_gyro_t gyro)
{
    struct adi_port port;
    if (!adi_claim_handle(gyro, E_ADI_LEGACY_GYRO, &port))
    {
        return PROS_ERR;
    }
    adi_state(&port)->gyro.tare = adi_value(&port);
    adi_release(&port);
    return PROS_SUCCESS;
}

int32_t ext_adi_gyro_shutdown(ext_adi_gyro_t gyro)
{
    return adi_shutdown(gyro, E_ADI_LEGACY_GYRO);
}

ext_adi_potentiometer_t
ext_adi_potentiometer_init(uint8_t smart_port, uint8_t adi_port,
                           adi_potentiometer_type_e_t potentiometer_type)
{
    struct adi_port port;
    if (!adi_claim(smart_port, adi_port, &port))
    {
        return PROS_ERR;
    }
    adi_state(&port)->potentiometer_type = potentiometer_type;
    return adi_init(&port, E_ADI_ANALOG_IN);
}

static bool potentiometer_range(adi_potentiometer_type_e_t type, double *range)
{
    switch (type)
    {
    case E_ADI_POT_EDR:
        *range = ADI_POT_EDR_DEGREES;
        return true;
    case E_ADI_POT_V2:
        *range = ADI_POT_V2_DEGREES;
        return true;
    default:
        return false;
    }
}

double ext_adi_potentiometer_get_angle(ext_adi_potentiometer_t potentiometer)
{
    struct adi_port port;
    double range;
    if (!adi_claim_handle(potentiometer, E_ADI_ANALOG_IN, &port) ||
        !adi_check(
            &port,
            potentiometer_range(adi_state(&port)->potentiometer_type, &range),
            ENXIO))
    {
        return PROS_ERR_F;
    }
    double angle = adi_value(&port) * range / ADI_ANALOG_MAX;
    adi_release(&port);
    return angle;
}

ext_adi_led_t ext_adi_led_init(uint8_t smart_port, uint8_t adi_port)
{
    struct adi_port port;
    if (!adi_claim(smart_port, adi_port, &port))
    {
        return PROS_ERR;
    }
    return adi_init(&port, E_ADI_DIGITAL_OUT);
}

static bool led_claim(ext_adi_led_t led, const uint32_t *buffer,
                      uint32_t buffer_length, struct adi_port *port)
{
    return adi_claim_handle(led, E_ADI_DIGITAL_OUT, port) &&
           adi_check(port, buffer != NULL && buffer_length > 0, EINVAL);
}

static int32_t led_send(const struct adi_port *port, uint32_t *buffer,
                        uint32_t buffer_length)
{
    uint32_t count =
        buffer_length > ADI_LED_COUNT_MAX ? ADI_LED_COUNT_MAX : buffer_length;
    vexDeviceAdiAddrLedSet(port->device, port->adi, buffer, 0, count, 0);
    adi_release(port);
    return PROS_SUCCESS;
}

int32_t ext_adi_led_set(ext_adi_led_t led, uint32_t *buffer,
                        uint32_t buffer_length)
{
    struct adi_port port;
    if (!led_claim(led, buffer, buffer_length, &port))
    {
        return PROS_ERR;
    }
    return led_send(&port, buffer, buffer_length);
}

int32_t ext_adi_led_set_pixel(ext_adi_led_t led, uint32_t *buffer,
                              uint32_t buffer_length, uint32_t color,
                              uint32_t pixel_position)
{
    struct adi_port port;
    if (!led_claim(led, buffer, buffer_length, &port) ||
        !adi_check(&port, pixel_position < buffer_length, EINVAL))
    {
        return PROS_ERR;
    }
    buffer[pixel_position] = color;
    return led_send(&port, buffer, buffer_length);
}

int32_t ext_adi_led_set_all(ext_adi_led_t led, uint32_t *buffer,
                            uint32_t buffer_length, uint32_t color)
{
    struct adi_port port;
    if (!led_claim(led, buffer, buffer_length, &port))
    {
        return PROS_ERR;
    }
    for (uint32_t pixel = 0; pixel < buffer_length; pixel++)
    {
        buffer[pixel] = color;
    }
    return led_send(&port, buffer, buffer_length);
}

int32_t ext_adi_led_clear_all(ext_adi_led_t led, uint32_t *buffer,
                              uint32_t buffer_length)
{
    return ext_adi_led_set_all(led, buffer, buffer_length, ADI_LED_OFF);
}

int32_t ext_adi_led_clear_pixel(ext_adi_led_t led, uint32_t *buffer,
                                uint32_t buffer_length, uint32_t pixel_position)
{
    return ext_adi_led_set_pixel(led, buffer, buffer_length, ADI_LED_OFF,
                                 pixel_position);
}
