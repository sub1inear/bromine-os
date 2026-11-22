/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>
#include <stddef.h>
#include <stdint.h>

#include "kapi.h"
#include "rtos/ticks.h"

static void *check_created(void *handle)
{
    if (handle == NULL)
    {
        errno = ENOMEM;
    }
    return handle;
}

static bool check_not_null(const void *handle)
{
    if (handle == NULL)
    {
        errno = EINVAL;
        return false;
    }
    return true;
}

static bool check_sent(BaseType_t result)
{
    if (result != pdPASS)
    {
        errno = ENOSPC;
        return false;
    }
    return true;
}

mutex_t mutex_create(void) { return check_created(xSemaphoreCreateMutex()); }

mutex_t mutex_create_static(static_sem_s_t *mutex_buffer)
{
    if (!check_not_null(mutex_buffer))
    {
        return NULL;
    }
    return xSemaphoreCreateMutexStatic(mutex_buffer);
}

bool mutex_take(mutex_t mutex, uint32_t timeout)
{
    return check_not_null(mutex) &&
           xSemaphoreTake(mutex, timeout_to_ticks(timeout)) == pdTRUE;
}

bool mutex_give(mutex_t mutex)
{
    return check_not_null(mutex) && check_sent(xSemaphoreGive(mutex));
}

mutex_t mutex_recursive_create(void)
{
    return check_created(xSemaphoreCreateRecursiveMutex());
}

bool mutex_recursive_take(mutex_t mutex, uint32_t timeout)
{
    return check_not_null(mutex) &&
           xSemaphoreTakeRecursive(mutex, timeout_to_ticks(timeout)) == pdTRUE;
}

bool mutex_recursive_give(mutex_t mutex)
{
    return check_not_null(mutex) && xSemaphoreGiveRecursive(mutex) == pdTRUE;
}

task_t mutex_get_owner(mutex_t mutex)
{
    return check_not_null(mutex) ? xSemaphoreGetMutexHolder(mutex) : NULL;
}

void mutex_delete(mutex_t mutex)
{
    if (mutex != NULL)
    {
        vSemaphoreDelete(mutex);
    }
}

sem_t sem_create(uint32_t max_count, uint32_t init_count)
{
    if (max_count == 0 || init_count > max_count)
    {
        errno = EINVAL;
        return NULL;
    }
    return check_created(xSemaphoreCreateCounting(max_count, init_count));
}

sem_t sem_create_static(uint32_t max_count, uint32_t init_count,
                        static_sem_s_t *semaphore_buffer)
{
    if (!check_not_null(semaphore_buffer) || max_count == 0 ||
        init_count > max_count)
    {
        errno = EINVAL;
        return NULL;
    }
    return xSemaphoreCreateCountingStatic(max_count, init_count,
                                          semaphore_buffer);
}

sem_t sem_binary_create(void)
{
    return check_created(xSemaphoreCreateBinary());
}

bool sem_wait(sem_t sem, uint32_t timeout)
{
    return check_not_null(sem) &&
           xSemaphoreTake(sem, timeout_to_ticks(timeout)) == pdTRUE;
}

bool sem_post(sem_t sem)
{
    return check_not_null(sem) && check_sent(xSemaphoreGive(sem));
}

uint32_t sem_get_count(sem_t sem)
{
    return check_not_null(sem) ? uxSemaphoreGetCount(sem) : 0;
}

void sem_delete(sem_t sem)
{
    if (sem != NULL)
    {
        vSemaphoreDelete(sem);
    }
}

queue_t queue_create(uint32_t length, uint32_t item_size)
{
    if (length == 0)
    {
        errno = EINVAL;
        return NULL;
    }
    return check_created(xQueueCreate(length, item_size));
}

queue_t queue_create_static(uint32_t length, uint32_t item_size,
                            uint8_t *storage_buffer,
                            static_queue_s_t *queue_buffer)
{
    if (length == 0 || !check_not_null(queue_buffer))
    {
        errno = EINVAL;
        return NULL;
    }
    return xQueueCreateStatic(length, item_size, storage_buffer, queue_buffer);
}

bool queue_prepend(queue_t queue, const void *item, uint32_t timeout)
{
    return check_not_null(queue) &&
           check_sent(
               xQueueSendToFront(queue, item, timeout_to_ticks(timeout)));
}

bool queue_append(queue_t queue, const void *item, uint32_t timeout)
{
    return check_not_null(queue) &&
           check_sent(xQueueSendToBack(queue, item, timeout_to_ticks(timeout)));
}

bool queue_peek(queue_t queue, void *const buffer, uint32_t timeout)
{
    return check_not_null(queue) &&
           xQueuePeek(queue, buffer, timeout_to_ticks(timeout)) == pdTRUE;
}

bool queue_recv(queue_t queue, void *const buffer, uint32_t timeout)
{
    return check_not_null(queue) &&
           xQueueReceive(queue, buffer, timeout_to_ticks(timeout)) == pdTRUE;
}

uint32_t queue_get_waiting(const queue_t queue)
{
    return check_not_null(queue) ? uxQueueMessagesWaiting(queue) : 0;
}

uint32_t queue_get_available(const queue_t queue)
{
    return check_not_null(queue) ? uxQueueSpacesAvailable(queue) : 0;
}

void queue_reset(queue_t queue)
{
    if (queue != NULL)
    {
        xQueueReset(queue);
    }
}

void queue_delete(queue_t queue)
{
    if (queue != NULL)
    {
        vQueueDelete(queue);
    }
}
