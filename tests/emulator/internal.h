/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef EMULATOR_INTERNAL_H
#define EMULATOR_INTERNAL_H

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "control.h"
#include "v5_api.h"

#define SLOT_COUNT 1024
#define DEVICE_COUNT V5_MAX_DEVICE_PORTS
#define ADI_PORT_INDEX 21
#define EXIT_FAULT 90
#define EXIT_UNKNOWN_CALL 91
#define EXIT_USAGE 92
#define EXIT_REQUESTED 93

struct sdk_entry
{
    const char *name;
    const char *arguments;
    void *implementation;
};

struct device
{
    V5_DeviceType type;
};

extern const struct sdk_entry sdk_table[SLOT_COUNT];
extern struct device devices[DEVICE_COUNT];

uint32_t interrupts_lock(void);
void interrupts_unlock(uint32_t state);

void host_log(const char *format, ...) __attribute__((format(printf, 1, 2)));
int host_open(const char *name, bool write);
void host_write(int file, const void *data, size_t size);
__attribute__((noreturn)) void host_exit(int code);
size_t host_read(int file, void *data, size_t size);
int emulator_format(char *out, size_t size, const char *format, va_list args);

void hardware_initialize(void);
void hardware_interrupt(uint32_t id, uint32_t priority, void (*handler)(void *),
                        void *data);
void hardware_raise(uint32_t id);
uint64_t hardware_micros(void);

int sdk_find(const char *name);
void sdk_store(const char *name, int32_t port, uint64_t value);
int32_t device_index(uint32_t handle);
void trace_flush(void);
void sdk_report(void);

void system_configure(uint32_t link_address);
void serial_initialize(void);
void serial_flush(void);
void serial_input(const void *data, uint32_t size);
void serial_attached(bool attached);
void display_reset(void);
uint32_t display_pixel(uint32_t x, uint32_t y);
void display_screenshot(const char *name);
void files_card(bool inserted);
void files_error(uint32_t result);
void devices_reset(void);
void devices_competition(uint32_t status);
void devices_touch(bool pressed, int32_t x, int32_t y);
void devices_controller(uint32_t id, uint32_t status);
void wire_reset(bool enabled, bool crossed);
void drivetrain_reset(void);
void drivetrain_update(void);
void drivetrain_connect(void);
int32_t motor_voltage(int32_t port);
V5MotorEncoderUnits motor_units(int32_t port);
V5MotorGearset motor_gearing(int32_t port);
void devices_controller_value(uint32_t id, uint32_t index, int32_t value);

#endif
