/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>

#include "devices/port.h"
#include "kapi.h"

static static_sem_s_t lock_buffers[PORT_INDEX_COUNT];
static mutex_t locks[PORT_INDEX_COUNT];

static bool scheduler_running(void)
{
    return xTaskGetSchedulerState() == taskSCHEDULER_RUNNING;
}

void port_lock_initialize(void)
{
    for (uint8_t index = 0; index < PORT_INDEX_COUNT; index++)
    {
        locks[index] = mutex_create_static(&lock_buffers[index]);
    }
}

bool port_lock(uint8_t index)
{
    if (index >= PORT_INDEX_COUNT)
    {
        errno = ENXIO;
        return false;
    }
    if (scheduler_running() && !mutex_take(locks[index], TIMEOUT_MAX))
    {
        errno = EACCES;
        return false;
    }
    return true;
}

void port_unlock(uint8_t index)
{
    if (index < PORT_INDEX_COUNT && scheduler_running())
    {
        mutex_give(locks[index]);
    }
}

void port_lock_all(void)
{
    for (uint8_t index = 0; index < PORT_INDEX_COUNT; index++)
    {
        port_lock(index);
    }
}

void port_unlock_all(void)
{
    for (uint8_t index = 0; index < PORT_INDEX_COUNT; index++)
    {
        port_unlock(index);
    }
}
