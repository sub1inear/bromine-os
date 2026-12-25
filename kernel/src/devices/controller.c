/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>

#include "devices/port.h"
#include "pros/error.h"
#include "pros/misc.h"
#include "v5_api.h"

#define CONTROLLER_COUNT 2
#define CONTROLLER_COLUMN_MAX 20
#define CONTROLLER_TEXT_SIZE 32
#define CONTROLLER_TEXT_PERIOD_MS 50
#define CONTROLLER_LINE_ALL 0
#define CONTROLLER_LINE_RUMBLE 3
#define BUTTON_FIRST E_CONTROLLER_DIGITAL_L1
#define BUTTON_LAST E_CONTROLLER_DIGITAL_POWER
#define BUTTONS_ALL ((1u << (BUTTON_LAST - BUTTON_FIRST + 1)) - 1)

struct button_edges
{
    uint16_t pressed;
    uint16_t released;
};

static struct button_edges edges[CONTROLLER_COUNT] = {
    {.pressed = 0, .released = BUTTONS_ALL},
    {.pressed = 0, .released = BUTTONS_ALL},
};

static bool controller_claim(controller_id_e_t id)
{
    if ((unsigned)id >= CONTROLLER_COUNT)
    {
        errno = EINVAL;
        return false;
    }
    return port_lock(PORT_INDEX_CONTROLLER_MASTER + id);
}

static void controller_release(controller_id_e_t id)
{
    port_unlock(PORT_INDEX_CONTROLLER_MASTER + id);
}

static int32_t controller_read(controller_id_e_t id, V5_ControllerIndex index)
{
    if (!controller_claim(id))
    {
        return PROS_ERR;
    }
    int32_t value = vexControllerGet((V5_ControllerId)id, index);
    controller_release(id);
    return value;
}

static bool claim_text_period(void)
{
    static _Atomic uint32_t next_send;
    uint32_t now = vexSystemTimeGet();
    uint32_t next = atomic_load(&next_send);
    return (next == 0 || (int32_t)(now - next) >= 0) &&
           atomic_compare_exchange_strong(&next_send, &next,
                                          now + CONTROLLER_TEXT_PERIOD_MS);
}

static uint32_t sdk_line(uint8_t line) { return (uint8_t)(line + 1); }

static uint32_t sdk_column(uint8_t col)
{
    return col >= CONTROLLER_COLUMN_MAX ? CONTROLLER_COLUMN_MAX : col + 1u;
}

static int32_t controller_write(controller_id_e_t id, uint32_t line,
                                uint32_t col, const char *text)
{
    if (!controller_claim(id))
    {
        return PROS_ERR;
    }
    bool sent = claim_text_period() &&
                vexControllerTextSet(id, line, col, (const uint8_t *)text);
    controller_release(id);
    if (!sent)
    {
        errno = EAGAIN;
        return PROS_ERR;
    }
    return PROS_SUCCESS;
}

static int32_t detect_edge(controller_id_e_t id, controller_digital_e_t button,
                           bool want_pressed)
{
    if (button < BUTTON_FIRST || button > BUTTON_LAST)
    {
        errno = EINVAL;
        return PROS_ERR;
    }
    if (!controller_claim(id))
    {
        return PROS_ERR;
    }
    bool pressed =
        vexControllerGet((V5_ControllerId)id, (V5_ControllerIndex)button) != 0;
    uint16_t *seen = want_pressed ? &edges[id].pressed : &edges[id].released;
    uint16_t bit = (uint16_t)(1u << (button - BUTTON_FIRST));
    bool edge = false;
    if (pressed != want_pressed)
    {
        *seen &= (uint16_t)~bit;
    }
    else if (!(*seen & bit))
    {
        *seen |= bit;
        edge = true;
    }
    controller_release(id);
    return edge;
}

int32_t controller_is_connected(controller_id_e_t id)
{
    if (!controller_claim(id))
    {
        return PROS_ERR;
    }
    int32_t status = vexControllerConnectionStatusGet((V5_ControllerId)id);
    controller_release(id);
    return status;
}

int32_t controller_get_analog(controller_id_e_t id,
                              controller_analog_e_t channel)
{
    return controller_read(id, (V5_ControllerIndex)channel);
}

int32_t controller_get_battery_capacity(controller_id_e_t id)
{
    return controller_read(id, BatteryCapacity);
}

int32_t controller_get_battery_level(controller_id_e_t id)
{
    return controller_read(id, BatteryLevel);
}

int32_t controller_get_digital(controller_id_e_t id,
                               controller_digital_e_t button)
{
    return controller_read(id, (V5_ControllerIndex)button);
}

int32_t controller_get_digital_new_press(controller_id_e_t id,
                                         controller_digital_e_t button)
{
    return detect_edge(id, button, true);
}

int32_t controller_get_digital_new_release(controller_id_e_t id,
                                           controller_digital_e_t button)
{
    return detect_edge(id, button, false);
}

int32_t controller_set_text(controller_id_e_t id, uint8_t line, uint8_t col,
                            const char *str)
{
    char text[CONTROLLER_TEXT_SIZE];
    snprintf(text, sizeof text, "%s", str);
    return controller_write(id, sdk_line(line), sdk_column(col), text);
}

int32_t controller_print(controller_id_e_t id, uint8_t line, uint8_t col,
                         const char *fmt, ...)
{
    char text[CONTROLLER_TEXT_SIZE];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof text, fmt, args);
    va_end(args);
    return controller_write(id, sdk_line(line), sdk_column(col), text);
}

int32_t controller_clear_line(controller_id_e_t id, uint8_t line)
{
    return controller_write(id, sdk_line(line), sdk_column(0), "");
}

int32_t controller_clear(controller_id_e_t id)
{
    return controller_write(id, CONTROLLER_LINE_ALL, sdk_column(0), "");
}

int32_t controller_rumble(controller_id_e_t id, const char *rumble_pattern)
{
    return controller_set_text(id, CONTROLLER_LINE_RUMBLE, 0, rumble_pattern);
}
