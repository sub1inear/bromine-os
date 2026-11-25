/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef RTOS_DELETE_NOTIFY_H
#define RTOS_DELETE_NOTIFY_H

#include <stdbool.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"

#pragma GCC visibility push(hidden)

#ifdef __cplusplus
extern "C"
{
#endif

bool delete_notify_subscribe(TaskHandle_t target, TaskHandle_t subscriber,
                             uint32_t value, eNotifyAction action);
void delete_notify_publish(TaskHandle_t task);

#ifdef __cplusplus
}
#endif

#pragma GCC visibility pop

#endif
