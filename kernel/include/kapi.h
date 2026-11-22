/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef KAPI_H
#define KAPI_H

#include <stddef.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"

#include "pros/apix.h"

#ifdef __cplusplus
extern "C"
{
#define task_t pros::task_t
#define task_fn_t pros::task_fn_t
#define mutex_t pros::mutex_t
#define sem_t pros::c::sem_t
#define queue_t pros::c::queue_t
#endif

#define KDBG_FILENO 3

typedef StackType_t task_stack_t;
typedef StaticTask_t static_task_s_t;
typedef StaticSemaphore_t static_sem_s_t;
typedef StaticQueue_t static_queue_s_t;

void rtos_suspend_all(void);
int32_t rtos_resume_all(void);

int32_t task_notify_wait(uint32_t bits_to_clear_on_entry,
                         uint32_t bits_to_clear_on_exit, uint32_t *value,
                         uint32_t timeout);

task_t task_create_static(task_fn_t task_code, void *const param,
                          uint32_t priority, const size_t stack_size,
                          const char *const name,
                          task_stack_t *const stack_buffer,
                          static_task_s_t *const task_buffer);
mutex_t mutex_create_static(static_sem_s_t *mutex_buffer);
sem_t sem_create_static(uint32_t max_count, uint32_t init_count,
                        static_sem_s_t *semaphore_buffer);
queue_t queue_create_static(uint32_t length, uint32_t item_size,
                            uint8_t *storage_buffer,
                            static_queue_s_t *queue_buffer);

#ifdef __cplusplus
#undef task_t
#undef task_fn_t
#undef mutex_t
#undef sem_t
#undef queue_t
}
#endif

#endif
