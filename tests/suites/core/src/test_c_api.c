/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "api.h"
#include "pros/apix.h"

#include <errno.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#define C_QUEUE_LENGTH 3

static atomic_int c_counter;

static void c_worker(void *param)
{
    atomic_fetch_add(&c_counter, *(int *)param);
}

#define TYPE_NAME(x)                                                           \
    _Generic((x), int: "int", double: "double", default: "other")

static_assert(sizeof(int32_t) == 4, "int32_t size");

int suite_c_api(char *detail, size_t size)
{
    int failures = 0;
    char failed[128] = "";

#define C_EXPECT(cond, name)                                                   \
    do                                                                         \
    {                                                                          \
        if (!(cond))                                                           \
        {                                                                      \
            failures++;                                                        \
            strncat(failed, name " ", sizeof failed - strlen(failed) - 1);     \
        }                                                                      \
    } while (0)

    uint32_t before = millis();
    delay(5);
    C_EXPECT(millis() - before >= 5, "delay");

    int add = 3;
    atomic_store(&c_counter, 0);
    task_t task = task_create(c_worker, &add, TASK_PRIORITY_DEFAULT,
                              TASK_STACK_DEPTH_DEFAULT, "c worker");
    task_join(task);
    C_EXPECT(atomic_load(&c_counter) == 3, "task");

    mutex_t mutex = mutex_create();
    C_EXPECT(mutex_take(mutex, 0) && mutex_give(mutex), "mutex");
    mutex_delete(mutex);

    queue_t queue = queue_create(C_QUEUE_LENGTH, sizeof(int));
    int in = 11, out = 0;
    C_EXPECT(queue_append(queue, &in, 0) && queue_recv(queue, &out, 0) &&
                 out == 11,
             "queue");
    queue_delete(queue);

    errno = 0;
    C_EXPECT(motor_move(0, 0) == PROS_ERR && errno == ENXIO, "motor_enxio");

    C_EXPECT(adi_port_set_config('A', E_ADI_DIGITAL_OUT) == 1 &&
                 adi_port_get_config('A') == E_ADI_DIGITAL_OUT,
             "adi_config");
    adi_port_set_config('A', E_ADI_TYPE_UNDEFINED);

    C_EXPECT(strcmp(TYPE_NAME(1.0), "double") == 0, "generic");

    struct
    {
        int a;
        int b;
    } designated = {.b = 2};
    C_EXPECT(designated.a == 0 && designated.b == 2, "designated");

    C_EXPECT(screen_set_pen(0x00ff00) == 1 && screen_get_pen() == 0x00ff00,
             "screen_pen");

    C_EXPECT(battery_get_voltage() > 0, "battery");
    C_EXPECT(controller_is_connected(E_CONTROLLER_MASTER) >= 0, "controller");
    C_EXPECT(competition_get_status() != 0xff, "competition");

    snprintf(detail, size, "%s",
             failures
                 ? failed
                 : "(task, mutex, queue, errno, ADI, screen, C23 features)");
    return failures;
}
