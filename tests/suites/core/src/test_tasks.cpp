/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "suite.hpp"

#include "pros/apix.h"

#include <atomic>
#include <cerrno>
#include <cstring>
#include <functional>
#include <malloc.h>
#include <stdexcept>
#include <string>
#include <vector>

#define STRESS_TASKS 40
#define LONG_NAME "a task name that is longer than thirty two characters"
#define NAME_LIMIT 32
#define WAIT_TIMEOUT_MS 50
#define CHURN_ROUNDS 200
#define CHURN_REPORT_ROUNDS 5

using namespace pros;
using namespace pros::c;

namespace suite
{

static std::atomic<int> ran{0};
static std::atomic<int> spin_flag{0};
static volatile std::uint32_t taken_value = 0;

static void count_worker(void *) { ran++; }

static void delete_self_worker(void *)
{
    ran++;
    task_delete(CURRENT_TASK);
    ran += 100;
}

static void block_worker(void *)
{
    while (true)
    {
        task_delay(TIMEOUT_MAX);
    }
}

static void resumed_worker(void *)
{
    task_suspend(CURRENT_TASK);
    ran++;
}

static void long_delay_worker(void *)
{
    task_delay(10000);
    spin_flag = 1;
}

static void param_worker(void *param) { *(int *)param = 42; }

static void throw_worker(void *)
{
    throw std::runtime_error("thrown on purpose by the tasks section");
}

static void take_worker(void *)
{
    taken_value = task_notify_take(true, TIMEOUT_MAX);
}

static bool ran_at_least_one() { return ran.load() >= 1; }

void test_tasks()
{
    begin("tasks");

    task_t self = task_get_current();
    check(task_get_name(nullptr) == task_get_name(self),
          "get_name_null_is_current");
    check(task_get_state(self) == E_TASK_STATE_RUNNING, "own_state_running");
    if (supported("get_state_null_is_current"))
    {
        check(task_get_state(nullptr) == E_TASK_STATE_RUNNING,
              "get_state_null_is_current");
    }

    check(task_get_by_name("no such task") == nullptr, "get_by_name_missing");

    std::uint32_t base_count = task_get_count();

    int value = 0;
    task_t t = task_create(param_worker, &value, TASK_PRIORITY_DEFAULT,
                           TASK_STACK_DEPTH_DEFAULT, "param");
    check(t != nullptr, "create");
    task_join(t);
    check(value == 42, "parameter_passed", "(%d)", value);

    ran = 0;
    t = task_create(count_worker, nullptr, TASK_PRIORITY_MAX - 1,
                    TASK_STACK_DEPTH_DEFAULT, "higher");
    check(ran.load() == 1, "higher_priority_preempts",
          "(ran %d right after create)", ran.load());
    task_delay(5);

    ran = 0;
    t = task_create(count_worker, nullptr, TASK_PRIORITY_MIN,
                    TASK_STACK_DEPTH_DEFAULT, "lower");
    check(ran.load() == 0, "lower_priority_waits",
          "(ran %d right after create)", ran.load());
    check(wait_for(ran_at_least_one, 100), "lower_priority_runs_after_delay");

    t = task_create(block_worker, nullptr, TASK_PRIORITY_DEFAULT,
                    TASK_STACK_DEPTH_DEFAULT, "blocker");
    task_delay(2);
    check(task_get_state(t) == E_TASK_STATE_BLOCKED, "state_blocked", "(%d)",
          (int)task_get_state(t));
    task_suspend(t);
    check(task_get_state(t) == E_TASK_STATE_SUSPENDED, "state_suspended",
          "(%d)", (int)task_get_state(t));
    task_resume(t);
    check(task_get_state(t) == E_TASK_STATE_READY ||
              task_get_state(t) == E_TASK_STATE_BLOCKED,
          "state_after_resume", "(%d)", (int)task_get_state(t));

    task_set_priority(t, TASK_PRIORITY_MIN + 2);
    check(task_get_priority(t) == TASK_PRIORITY_MIN + 2, "set_priority",
          "(%lu)", (unsigned long)task_get_priority(t));
    if (supported("set_priority_clamped"))
    {
        task_set_priority(t, 100);
        check(task_get_priority(t) == TASK_PRIORITY_MAX - 1,
              "set_priority_clamped", "(%lu, want %d)",
              (unsigned long)task_get_priority(t), TASK_PRIORITY_MAX - 1);
    }
    task_delete(t);
    task_delay(5);
    check(task_get_count() == base_count, "delete_other_task",
          "(count %lu, want %lu)", (unsigned long)task_get_count(),
          (unsigned long)base_count);

    std::uint32_t own_priority = task_get_priority(self);
    ran = 0;
    t = task_create(resumed_worker, nullptr, own_priority + 1,
                    TASK_STACK_DEPTH_DEFAULT, "resumed");
    task_set_priority(t, own_priority);
    std::uint32_t tick = millis();
    while (millis() == tick)
    {
    }
    task_resume(t);
    check(ran.load() == 1, "resume_equal_priority_switches",
          "(ran %d right after resume)", ran.load());
    task_delay(5);

    ran = 0;
    t = task_create(count_worker, nullptr, own_priority - 1,
                    TASK_STACK_DEPTH_DEFAULT, "raised");
    tick = millis();
    while (millis() == tick)
    {
    }
    task_set_priority(t, own_priority);
    check(ran.load() == 1, "raise_to_equal_priority_switches",
          "(ran %d right after raising)", ran.load());
    task_delay(5);

    t = task_create(count_worker, nullptr, 50, TASK_STACK_DEPTH_DEFAULT,
                    "clamped");
    check(t != nullptr, "create_priority_clamped");
    task_join(t);

    spin_flag = 0;
    t = task_create(long_delay_worker, nullptr, TASK_PRIORITY_DEFAULT,
                    TASK_STACK_DEPTH_DEFAULT, "sleeper");
    task_delay(2);
    std::uint32_t abort_start = millis();
    bool aborted = task_abort_delay(t);
    task_join(t);
    check(aborted && spin_flag.load() == 1 && millis() - abort_start < 100,
          "abort_delay", "(aborted %d, %lu ms)", aborted,
          (unsigned long)(millis() - abort_start));
    check(!task_abort_delay(self), "abort_delay_not_delayed");

    t = task_create(count_worker, nullptr, TASK_PRIORITY_DEFAULT,
                    TASK_STACK_DEPTH_DEFAULT, LONG_NAME);
    check(t != nullptr && strlen(task_get_name(t)) == NAME_LIMIT - 1 &&
              strncmp(task_get_name(t), LONG_NAME, NAME_LIMIT - 1) == 0,
          "long_name_truncated", "(\"%s\")", t ? task_get_name(t) : "null");
    task_join(t);

    if (supported("create_null_name"))
    {
        t = task_create(count_worker, nullptr, TASK_PRIORITY_DEFAULT,
                        TASK_STACK_DEPTH_DEFAULT, nullptr);
        check(t != nullptr, "create_null_name", "(\"%s\")",
              t ? task_get_name(t) : "null");
        task_join(t);
    }

    ran = 0;
    t = task_create(delete_self_worker, nullptr, TASK_PRIORITY_DEFAULT,
                    TASK_STACK_DEPTH_DEFAULT, "self delete");
    task_join(t);
    check(ran.load() == 1, "self_delete_stops", "(ran %d)", ran.load());

    ran = 0;
    std::vector<task_t> tasks;
    for (int i = 0; i < STRESS_TASKS; i++)
    {
        tasks.push_back(task_create(count_worker, nullptr,
                                    TASK_PRIORITY_DEFAULT, TASK_STACK_DEPTH_MIN,
                                    "stress"));
    }
    for (task_t each : tasks)
    {
        task_join(each);
    }
    check(ran.load() == STRESS_TASKS, "create_join_many", "(%d of %d)",
          ran.load(), STRESS_TASKS);
    task_delay(20);
    check(task_get_count() == base_count, "returned_tasks_freed",
          "(count %lu, want %lu)", (unsigned long)task_get_count(),
          (unsigned long)base_count);

    if (supported("task_churn_no_leak"))
    {
        struct mallinfo before = mallinfo();
        for (int round = 0; round < CHURN_ROUNDS; round++)
        {
            task_join(task_create(count_worker, nullptr, TASK_PRIORITY_DEFAULT,
                                  TASK_STACK_DEPTH_DEFAULT, "churn"));
            if (round % CHURN_REPORT_ROUNDS == 0)
            {
                info("churn_progress", "(%d)", round);
            }
        }
        task_delay(20);
        struct mallinfo after = mallinfo();
        info("newlib_heap_after_churn", "(in use %d -> %d bytes)",
             before.uordblks, after.uordblks);
        check(task_get_count() == base_count, "task_churn_no_leak",
              "(%d rounds, count %lu)", CHURN_ROUNDS,
              (unsigned long)task_get_count());
    }

    t = task_create(throw_worker, nullptr, TASK_PRIORITY_DEFAULT,
                    TASK_STACK_DEPTH_DEFAULT, "thrower");
    task_join(t);
    task_delay(5);
    check(task_get_count() == base_count, "uncaught_exception_ends_only_task",
          "(the terminal shows the exception; count %lu)",
          (unsigned long)task_get_count());

    taken_value = 0;
    t = task_create(take_worker, nullptr, TASK_PRIORITY_DEFAULT,
                    TASK_STACK_DEPTH_DEFAULT, "taker");
    task_delay(2);
    task_notify(t);
    task_join(t);
    check(taken_value == 1, "join_after_notify", "(%lu)",
          (unsigned long)taken_value);
}

} // namespace suite
