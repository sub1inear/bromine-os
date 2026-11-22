/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include "FreeRTOS.h"
#include "task.h"

#include "system/port.h"
#include "v5_api.h"

#define US_PER_S 1000000
#define US_PER_MS 1000
#define MS_PER_S 1000
#define NS_PER_US 1000
#define NS_PER_S 1000000000

static int (*compile_timestamp)(void);
static bool realtime_set;
static int64_t realtime_offset_us;

void set_compile_timestamp_source(int (*get_timestamp)(void))
{
    compile_timestamp = get_timestamp;
}

static int64_t monotonic_us(void) { return (int64_t)vexSystemHighResTimeGet(); }

static int realtime_us(int64_t *now)
{
    int64_t elapsed = monotonic_us();
    int result = 0;

    vTaskSuspendAll();
    if (realtime_set)
    {
        *now = realtime_offset_us + elapsed;
    }
    else if (compile_timestamp != NULL)
    {
        *now = (int64_t)compile_timestamp() * US_PER_S + elapsed;
    }
    else
    {
        result = -1;
    }
    xTaskResumeAll();

    if (result != 0)
    {
        errno = ENOSYS;
    }
    return result;
}

int _gettimeofday(struct timeval *tp, void *tzp)
{
    (void)tzp;

    int64_t now;
    if (realtime_us(&now) != 0)
    {
        return -1;
    }
    tp->tv_sec = (time_t)(now / US_PER_S);
    tp->tv_usec = (suseconds_t)(now % US_PER_S);
    return 0;
}

int clock_settime(clockid_t clock_id, const struct timespec *tp)
{
    if (tp == NULL || clock_id != CLOCK_REALTIME || tp->tv_nsec < 0 ||
        tp->tv_nsec >= NS_PER_S)
    {
        errno = EINVAL;
        return -1;
    }

    int64_t requested =
        (int64_t)tp->tv_sec * US_PER_S + tp->tv_nsec / NS_PER_US;
    int64_t elapsed = monotonic_us();

    vTaskSuspendAll();
    realtime_offset_us = requested - elapsed;
    realtime_set = true;
    xTaskResumeAll();
    return 0;
}

int clock_gettime(clockid_t clock_id, struct timespec *tp)
{
    if (tp == NULL)
    {
        errno = EINVAL;
        return -1;
    }

    int64_t now;
    switch (clock_id)
    {
    case CLOCK_REALTIME:
        if (realtime_us(&now) != 0)
        {
            return -1;
        }
        break;
    case CLOCK_MONOTONIC:
        now = monotonic_us();
        break;
    default:
        errno = EINVAL;
        return -1;
    }

    tp->tv_sec = (time_t)(now / US_PER_S);
    tp->tv_nsec = (long)(now % US_PER_S) * NS_PER_US;
    return 0;
}

int usleep(useconds_t period)
{
    if (period >= US_PER_MS)
    {
        vTaskDelay(pdMS_TO_TICKS(period / US_PER_MS));
        return 0;
    }

    int64_t end = monotonic_us() + period;
    while (monotonic_us() < end)
    {
        __asm__ volatile("yield");
    }
    return 0;
}

unsigned sleep(unsigned seconds)
{
    vTaskDelay(pdMS_TO_TICKS(seconds * MS_PER_S));
    return 1;
}
