/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef EMULATOR_CONTROL_H
#define EMULATOR_CONTROL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define EMULATOR_ADDRESS 0x037FE000u
#define EMULATOR_MAGIC 0x45353656u
#define EMULATOR_ANY_PORT -1
#define EMULATOR_ARGUMENT_WORDS 8
#define ROBOT_LEFT_PORTS 0x07u
#define ROBOT_RIGHT_PORTS 0x38u
#define ROBOT_IMU_PORT 7
#define ROBOT_WHEEL_DIAMETER 3.25
#define ROBOT_WHEEL_RPM 450.0
#define ROBOT_MOTOR_RPM 600.0
#define ROBOT_TRACK_WIDTH 12.0
#ifndef EMULATOR_CALL
#define EMULATOR_CALL __attribute__((pcs("aapcs")))
#endif

#ifdef __cplusplus
extern "C"
{
#endif

struct emulator_call
{
    uint32_t sequence;
    int32_t port;
    uint32_t words[EMULATOR_ARGUMENT_WORDS];
};

struct emulator_control
{
    uint32_t magic;
    void (*exit)(int code) EMULATOR_CALL;
    void (*log)(const char *text) EMULATOR_CALL;
    void (*reset)(void) EMULATOR_CALL;
    void (*plug)(uint32_t port, uint32_t type) EMULATOR_CALL;
    void (*respond)(const char *name, int32_t port,
                    uint64_t value) EMULATOR_CALL;
    void (*respond_data)(const char *name, uint32_t argument, const void *data,
                         uint32_t size) EMULATOR_CALL;
    uint32_t (*count)(const char *name) EMULATOR_CALL;
    bool (*last)(const char *name, struct emulator_call *call) EMULATOR_CALL;
    void (*trace)(bool enabled) EMULATOR_CALL;
    void (*serial_input)(const void *data, uint32_t size) EMULATOR_CALL;
    void (*serial_attached)(bool attached) EMULATOR_CALL;
    void (*competition)(uint32_t status) EMULATOR_CALL;
    void (*touch)(bool pressed, int32_t x, int32_t y) EMULATOR_CALL;
    void (*controller)(uint32_t id, uint32_t status) EMULATOR_CALL;
    void (*controller_value)(uint32_t id, uint32_t index,
                             int32_t value) EMULATOR_CALL;
    void (*card)(bool inserted) EMULATOR_CALL;
    void (*card_error)(uint32_t result) EMULATOR_CALL;
    uint32_t (*pixel)(uint32_t x, uint32_t y) EMULATOR_CALL;
    void (*screenshot)(const char *name) EMULATOR_CALL;
    void (*interrupt)(uint32_t id, uint32_t priority, void (*handler)(void *),
                      void *data) EMULATOR_CALL;
    void (*raise)(uint32_t id) EMULATOR_CALL;
    const char *(*options)(void)EMULATOR_CALL;
    void (*mark)(const char *text) EMULATOR_CALL;
};

static inline const struct emulator_control *emulator(void)
{
    return *(const struct emulator_control *const volatile *)EMULATOR_ADDRESS;
}

#ifdef __cplusplus
}
#endif

#endif
