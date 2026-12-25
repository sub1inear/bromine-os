/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>
#include <stdint.h>

#include "kapi.h"
#include "rtos/delete_notify.h"
#include "rtos/ticks.h"
#include "system/cpp_support.h"
#include "v5_api.h"

#define TASK_FUNCTION_SLOT 0

static const eNotifyAction notify_actions[] = {
    [E_NOTIFY_ACTION_NONE] = eNoAction,
    [E_NOTIFY_ACTION_BITS] = eSetBits,
    [E_NOTIFY_ACTION_INCR] = eIncrement,
    [E_NOTIFY_ACTION_OWRITE] = eSetValueWithOverwrite,
    [E_NOTIFY_ACTION_NO_OWRITE] = eSetValueWithoutOverwrite,
};

static bool convert_notify_action(notify_action_e_t action,
                                  eNotifyAction *converted)
{
    if ((size_t)action >= sizeof(notify_actions) / sizeof(notify_actions[0]))
    {
        return false;
    }
    *converted = notify_actions[action];
    return true;
}

static UBaseType_t clamp_priority(uint32_t priority)
{
    return priority < configMAX_PRIORITIES ? priority
                                           : configMAX_PRIORITIES - 1;
}

static TaskHandle_t task_or_current(task_t task)
{
    return task != NULL ? task : xTaskGetCurrentTaskHandle();
}

static void task_trampoline(void *parameters)
{
    task_fn_t function =
        (task_fn_t)(uintptr_t)pvTaskGetThreadLocalStoragePointer(
            NULL, TASK_FUNCTION_SLOT);
    task_fn_wrapper(function, parameters);
    task_delete(NULL);
}

static void set_task_function(TaskHandle_t task, task_fn_t function)
{
    vTaskSetThreadLocalStoragePointer(task, TASK_FUNCTION_SLOT,
                                      (void *)(uintptr_t)function);
}

void rtos_suspend_all(void) { vTaskSuspendAll(); }

int32_t rtos_resume_all(void) { return xTaskResumeAll(); }

uint32_t millis(void) { return xTaskGetTickCount(); }

uint64_t micros(void) { return vexSystemHighResTimeGet(); }

task_t task_create(task_fn_t function, void *const parameters, uint32_t prio,
                   const uint16_t stack_depth, const char *const name)
{
    TaskHandle_t task = NULL;

    vTaskSuspendAll();
    if (xTaskCreate(task_trampoline, name, stack_depth, parameters,
                    clamp_priority(prio), &task) == pdPASS)
    {
        set_task_function(task, function);
    }
    xTaskResumeAll();

    if (task == NULL)
    {
        errno = ENOMEM;
    }
    return task;
}

task_t task_create_static(task_fn_t task_code, void *const param,
                          uint32_t priority, const size_t stack_size,
                          const char *const name,
                          task_stack_t *const stack_buffer,
                          static_task_s_t *const task_buffer)
{
    if (stack_buffer == NULL || task_buffer == NULL)
    {
        errno = EINVAL;
        return NULL;
    }

    vTaskSuspendAll();
    TaskHandle_t task =
        xTaskCreateStatic(task_trampoline, name, stack_size, param,
                          clamp_priority(priority), stack_buffer, task_buffer);
    if (task != NULL)
    {
        set_task_function(task, task_code);
    }
    xTaskResumeAll();
    return task;
}

void task_delay(const uint32_t milliseconds)
{
    vTaskDelay(pdMS_TO_TICKS(milliseconds));
}

void delay(const uint32_t milliseconds) { task_delay(milliseconds); }

void task_delay_until(uint32_t *const prev_time, const uint32_t delta)
{
    if (prev_time == NULL)
    {
        return;
    }
    if (delta == 0)
    {
        *prev_time = millis();
        taskYIELD();
        return;
    }
    xTaskDelayUntil(prev_time, pdMS_TO_TICKS(delta));
}

uint32_t task_get_priority(task_t task) { return uxTaskPriorityGet(task); }

static bool shares_current_priority(TaskHandle_t task, UBaseType_t priority)
{
    return xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED &&
           task != xTaskGetCurrentTaskHandle() &&
           priority == uxTaskPriorityGet(NULL);
}

void task_set_priority(task_t task, uint32_t prio)
{
    TaskHandle_t target = task_or_current(task);
    UBaseType_t priority = clamp_priority(prio);
    bool switches = priority > uxTaskBasePriorityGet(target) &&
                    shares_current_priority(target, priority);
    vTaskPrioritySet(target, priority);
    if (switches)
    {
        taskYIELD();
    }
}

task_state_e_t task_get_state(task_t task)
{
    switch (eTaskGetState(task_or_current(task)))
    {
    case eRunning:
        return E_TASK_STATE_RUNNING;
    case eReady:
        return E_TASK_STATE_READY;
    case eBlocked:
        return E_TASK_STATE_BLOCKED;
    case eSuspended:
        return E_TASK_STATE_SUSPENDED;
    case eDeleted:
        return E_TASK_STATE_DELETED;
    default:
        return E_TASK_STATE_INVALID;
    }
}

void task_suspend(task_t task) { vTaskSuspend(task); }

void task_resume(task_t task)
{
    bool switches = task != NULL && eTaskGetState(task) == eSuspended &&
                    shares_current_priority(task, uxTaskPriorityGet(task));
    vTaskResume(task);
    if (switches)
    {
        taskYIELD();
    }
}

uint32_t task_get_count(void) { return uxTaskGetNumberOfTasks(); }

char *task_get_name(task_t task) { return pcTaskGetName(task); }

task_t task_get_by_name(const char *name) { return xTaskGetHandle(name); }

task_t task_get_current(void) { return xTaskGetCurrentTaskHandle(); }

bool task_abort_delay(task_t task) { return xTaskAbortDelay(task) == pdPASS; }

uint32_t task_notify(task_t task)
{
    return xTaskNotifyGive(task_or_current(task));
}

uint32_t task_notify_ext(task_t task, uint32_t value, notify_action_e_t action,
                         uint32_t *prev_value)
{
    eNotifyAction freertos_action;
    if (!convert_notify_action(action, &freertos_action))
    {
        errno = EINVAL;
        return 0;
    }
    return xTaskGenericNotify(task_or_current(task), tskDEFAULT_INDEX_TO_NOTIFY,
                              value, freertos_action, prev_value);
}

uint32_t task_notify_take(bool clear_on_exit, uint32_t timeout)
{
    return ulTaskNotifyTake(clear_on_exit ? pdTRUE : pdFALSE,
                            timeout_to_ticks(timeout));
}

int32_t task_notify_wait(uint32_t bits_to_clear_on_entry,
                         uint32_t bits_to_clear_on_exit, uint32_t *value,
                         uint32_t timeout)
{
    return xTaskNotifyWait(bits_to_clear_on_entry, bits_to_clear_on_exit, value,
                           timeout_to_ticks(timeout));
}

bool task_notify_clear(task_t task)
{
    return xTaskNotifyStateClear(task) == pdTRUE;
}

void task_notify_when_deleting(task_t target_task, task_t task_to_notify,
                               uint32_t value, notify_action_e_t notify_action)
{
    eNotifyAction freertos_action;
    if (convert_notify_action(notify_action, &freertos_action))
    {
        delete_notify_subscribe(task_or_current(target_task),
                                task_or_current(task_to_notify), value,
                                freertos_action);
    }
}

void task_join(task_t task)
{
    if (task == NULL || !delete_notify_subscribe(
                            task, xTaskGetCurrentTaskHandle(), 1, eIncrement))
    {
        return;
    }
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
}
