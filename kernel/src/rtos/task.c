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
#include "timers.h"
#include "v5_api.h"

#define TASK_ENTRY_SLOT 0

static const eNotifyAction notify_actions[] = {
    [E_NOTIFY_ACTION_NONE] = eNoAction,
    [E_NOTIFY_ACTION_BITS] = eSetBits,
    [E_NOTIFY_ACTION_INCR] = eIncrement,
    [E_NOTIFY_ACTION_OWRITE] = eSetValueWithOverwrite,
    [E_NOTIFY_ACTION_NO_OWRITE] = eSetValueWithoutOverwrite,
};

static UBaseType_t clamp_priority(uint32_t priority)
{
    return priority < configMAX_PRIORITIES ? priority
                                           : configMAX_PRIORITIES - 1;
}

static TaskHandle_t resolve(task_t task)
{
    return task != NULL ? task : xTaskGetCurrentTaskHandle();
}

static void task_entry(void *parameters)
{
    task_fn_t function =
        (task_fn_t)(uintptr_t)pvTaskGetThreadLocalStoragePointer(
            NULL, TASK_ENTRY_SLOT);
    task_fn_wrapper(function, parameters);
    task_delete(NULL);
}

static void set_entry(TaskHandle_t task, task_fn_t function)
{
    vTaskSetThreadLocalStoragePointer(task, TASK_ENTRY_SLOT,
                                      (void *)(uintptr_t)function);
}

static void delete_from_timer_task(void *task, uint32_t unused)
{
    (void)unused;
    vTaskDelete(task);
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
    if (xTaskCreate(task_entry, name, stack_depth, parameters,
                    clamp_priority(prio), &task) == pdPASS)
    {
        set_entry(task, function);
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
        xTaskCreateStatic(task_entry, name, stack_size, param,
                          clamp_priority(priority), stack_buffer, task_buffer);
    if (task != NULL)
    {
        set_entry(task, task_code);
    }
    xTaskResumeAll();
    return task;
}

void task_delete(task_t task)
{
    TaskHandle_t handle = resolve(task);
    delete_notify_publish(handle);

    if (handle != xTaskGetCurrentTaskHandle())
    {
        vTaskDelete(handle);
        return;
    }

    xTimerPendFunctionCall(delete_from_timer_task, handle, 0, portMAX_DELAY);
    vTaskSuspend(NULL);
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

void task_set_priority(task_t task, uint32_t prio)
{
    vTaskPrioritySet(task, clamp_priority(prio));
}

task_state_e_t task_get_state(task_t task)
{
    switch (eTaskGetState(resolve(task)))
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

void task_resume(task_t task) { vTaskResume(task); }

uint32_t task_get_count(void) { return uxTaskGetNumberOfTasks(); }

char *task_get_name(task_t task) { return pcTaskGetName(task); }

task_t task_get_by_name(const char *name) { return xTaskGetHandle(name); }

task_t task_get_current(void) { return xTaskGetCurrentTaskHandle(); }

bool task_abort_delay(task_t task) { return xTaskAbortDelay(task) == pdPASS; }

uint32_t task_notify(task_t task) { return xTaskNotifyGive(task); }

uint32_t task_notify_ext(task_t task, uint32_t value, notify_action_e_t action,
                         uint32_t *prev_value)
{
    if ((size_t)action >= sizeof(notify_actions) / sizeof(notify_actions[0]))
    {
        errno = EINVAL;
        return pdFAIL;
    }
    return xTaskGenericNotify(resolve(task), tskDEFAULT_INDEX_TO_NOTIFY, value,
                              notify_actions[action], prev_value);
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
    if ((size_t)notify_action >=
        sizeof(notify_actions) / sizeof(notify_actions[0]))
    {
        return;
    }
    delete_notify_subscribe(resolve(target_task), resolve(task_to_notify),
                            value, notify_actions[notify_action]);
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
