/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stdbool.h>
#include <stddef.h>

#include "kapi.h"
#include "rtos/delete_notify.h"
#include "timers.h"

struct pending_delete
{
    struct pending_delete *next;
    TaskHandle_t task;
};

static struct pending_delete *pending_deletes;

static bool claim_pending(TaskHandle_t task)
{
    for (struct pending_delete **link = &pending_deletes; *link != NULL;
         link = &(*link)->next)
    {
        struct pending_delete *entry = *link;
        if (entry->task == task)
        {
            *link = entry->next;
            vPortFree(entry);
            return true;
        }
    }
    return false;
}

static void finish_pending_delete(void *task, uint32_t unused)
{
    (void)unused;
    vTaskSuspendAll();
    if (claim_pending(task))
    {
        vTaskDelete(task);
    }
    xTaskResumeAll();
}

static void delete_other(TaskHandle_t task)
{
    vTaskSuspendAll();
    if (claim_pending(task) || eTaskGetState(task) != eDeleted)
    {
        vTaskDelete(task);
    }
    xTaskResumeAll();
}

static void delete_self(TaskHandle_t self)
{
    struct pending_delete *entry = pvPortMalloc(sizeof(*entry));
    if (entry == NULL)
    {
        vTaskDelete(NULL);
    }

    vTaskSuspendAll();
    *entry = (struct pending_delete){.next = pending_deletes, .task = self};
    pending_deletes = entry;
    xTaskResumeAll();

    if (xTimerPendFunctionCall(finish_pending_delete, self, 0, portMAX_DELAY) !=
        pdPASS)
    {
        vTaskSuspendAll();
        claim_pending(self);
        xTaskResumeAll();
        vTaskDelete(NULL);
    }
    vTaskSuspend(NULL);
}

void task_delete(task_t task)
{
    TaskHandle_t self = xTaskGetCurrentTaskHandle();
    TaskHandle_t target = task != NULL ? task : self;

    delete_notify_publish(target);
    if (target == self)
    {
        delete_self(self);
    }
    else
    {
        delete_other(target);
    }
}
