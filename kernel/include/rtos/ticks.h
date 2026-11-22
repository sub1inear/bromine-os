/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef RTOS_TICKS_H
#define RTOS_TICKS_H

#include <stdint.h>

#include "FreeRTOS.h"

#include "pros/rtos.h"

_Static_assert(configTICK_RATE_HZ == 1000,
               "PROS timing functions use one tick per millisecond");

static inline TickType_t timeout_to_ticks(uint32_t milliseconds)
{
    return milliseconds == TIMEOUT_MAX ? portMAX_DELAY
                                       : pdMS_TO_TICKS(milliseconds);
}

#endif
