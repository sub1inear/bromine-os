/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <reent.h>

#include "FreeRTOS.h"
#include "task.h"

void __malloc_lock(struct _reent *reent)
{
    (void)reent;
    vTaskSuspendAll();
}

void __malloc_unlock(struct _reent *reent)
{
    (void)reent;
    xTaskResumeAll();
}

void __env_lock(struct _reent *reent)
{
    (void)reent;
    vTaskSuspendAll();
}

void __env_unlock(struct _reent *reent)
{
    (void)reent;
    xTaskResumeAll();
}
