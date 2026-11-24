/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef RTOS_SCHEDULER_H
#define RTOS_SCHEDULER_H

#include <stdbool.h>

#include "FreeRTOS.h"
#include "task.h"

static inline bool scheduler_is_running(void)
{
    return xTaskGetSchedulerState() == taskSCHEDULER_RUNNING;
}

#endif
