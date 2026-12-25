/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "stress.hpp"

#include <cstdio>
#include <cstring>

using namespace pros::c;

namespace stress
{

namespace
{

constexpr int GIVERS = 3;
constexpr uint32_t TAKE_WAIT_MS = 50;

Workload *count_load;
Worker *taker;
std::atomic<uint32_t> given{0};
std::atomic<uint32_t> taken{0};

void giver_worker(Worker &self)
{
    Rng rng;
    while (true)
    {
        checkpoint(self);
        given.fetch_add(1);
        if (rng.chance(50))
        {
            task_notify(taker->task);
        }
        else
        {
            uint32_t previous = 0;
            task_notify_ext(taker->task, 0, E_NOTIFY_ACTION_INCR, &previous);
        }
        self.load->ops.fetch_add(1);
        if (rng.chance(60))
        {
            delay(rng.below(3));
        }
    }
}

void taker_worker(Worker &self)
{
    Rng rng;
    while (true)
    {
        checkpoint(self);
        bool clear = rng.chance(50);
        uint32_t value = task_notify_take(
            clear, rng.chance(20) ? 0 : rng.range(1, TAKE_WAIT_MS));
        if (value == 0)
        {
            continue;
        }
        uint32_t now = taken.fetch_add(clear ? value : 1) + (clear ? value : 1);
        if (now > given.load())
        {
            fail(*count_load, "taken %lu exceeds given %lu", (unsigned long)now,
                 (unsigned long)given.load());
        }
        self.load->ops.fetch_add(1);
    }
}

void count_audit(Workload &w)
{
    uint32_t pending = 0;
    task_notify_ext(taker->task, 0, E_NOTIFY_ACTION_NONE, &pending);
    if (given.load() != taken.load() + pending)
    {
        fail(w, "given %lu, taken %lu, pending %lu",
             (unsigned long)given.load(), (unsigned long)taken.load(),
             (unsigned long)pending);
    }
}

constexpr int SETTERS = 4;
constexpr uint32_t ACK_WAIT_MS = 50;
constexpr uint32_t ALL_BITS = 0xffffffffu;

Workload *bits_load;
Worker *bit_waiter;
Worker *bit_setters[SETTERS];
std::atomic<bool> outstanding[SETTERS];

void setter_worker(Worker &self)
{
    int id = (int)(intptr_t)self.arg;
    Rng rng;
    while (true)
    {
        checkpoint(self);
        outstanding[id].store(true);
        task_notify_ext(bit_waiter->task, 1u << id, E_NOTIFY_ACTION_BITS,
                        nullptr);
        uint32_t since = millis();
        while (!task_notify_take(true, ACK_WAIT_MS))
        {
            if (g_pause.load())
            {
                park(self);
                since = millis();
                continue;
            }
            self.progress_ms.store(millis());
            bool waiter_alive =
                millis() - bit_waiter->progress_ms.load() < ACK_WAIT_MS * 10;
            if (!waiter_alive)
            {
                since = millis();
            }
            else if (millis() - since > LOST_WAKEUP_MS)
            {
                fail(*bits_load, "%s: bit %d never acknowledged", self.name,
                     id);
                since = millis();
            }
        }
        self.load->ops.fetch_add(1);
        if (rng.chance(50))
        {
            delay(rng.below(3));
        }
    }
}

void waiter_worker(Worker &self)
{
    while (true)
    {
        checkpoint(self);
        uint32_t bits = 0;
        if (!task_notify_wait(0, ALL_BITS, &bits, ACK_WAIT_MS))
        {
            continue;
        }
        if (bits >> SETTERS)
        {
            fail(*bits_load, "unexpected bits 0x%08lx", (unsigned long)bits);
        }
        for (int id = 0; id < SETTERS; id++)
        {
            if (!(bits & (1u << id)))
            {
                continue;
            }
            if (!outstanding[id].exchange(false))
            {
                fail(*bits_load, "bit %d delivered twice", id);
            }
            task_notify(bit_setters[id]->task);
        }
        self.load->ops.fetch_add(1);
    }
}

constexpr uint32_t SEMANTICS_BATCH = 25;
constexpr uint32_t SEMANTICS_REST_MS = 2;
constexpr uint32_t SEMANTIC_OPS = 8;
constexpr char HELPER_NAME[] = "stress notify target";

Workload *semantics_load;
pros::task_t helper;
sem_t never_posted;

void helper_task(void *)
{
    while (true)
    {
        if (sem_wait(never_posted, TIMEOUT_MAX))
        {
            fail(*semantics_load, "never-posted semaphore was taken");
        }
    }
}

void semantics_worker(Worker &self)
{
    Rng rng;
    uint32_t value = 0;
    bool pending = false;
    task_notify_clear(helper);
    task_notify_ext(helper, 0, E_NOTIFY_ACTION_OWRITE, nullptr);
    task_notify_clear(helper);
    if (task_get_by_name(HELPER_NAME) != helper ||
        strcmp(task_get_name(helper), HELPER_NAME) != 0)
    {
        fail(*semantics_load, "task lookup by name failed");
    }
    while (true)
    {
        checkpoint(self);
        for (uint32_t k = 0; k < SEMANTICS_BATCH; k++)
        {
            uint32_t x = rng.next();
            uint32_t before = value;
            uint32_t previous = ~value;
            uint32_t result = 1;
            bool check_previous = true;
            uint32_t op = rng.below(SEMANTIC_OPS);
            switch (op)
            {
            case 0:
                result = task_notify_ext(helper, x, E_NOTIFY_ACTION_OWRITE,
                                         &previous);
                value = x;
                pending = true;
                break;
            case 1:
            {
                bool was_pending = pending;
                result = task_notify_ext(helper, x, E_NOTIFY_ACTION_NO_OWRITE,
                                         &previous);
                if (was_pending != (result == 0))
                {
                    fail(*semantics_load,
                         "NO_OWRITE returned %lu with pending %d",
                         (unsigned long)result, was_pending);
                }
                if (!was_pending)
                {
                    value = x;
                }
                pending = true;
                result = 1;
                break;
            }
            case 2:
                result =
                    task_notify_ext(helper, x, E_NOTIFY_ACTION_BITS, &previous);
                value |= x;
                pending = true;
                break;
            case 3:
                result =
                    task_notify_ext(helper, x, E_NOTIFY_ACTION_INCR, &previous);
                value++;
                pending = true;
                break;
            case 4:
                result =
                    task_notify_ext(helper, x, E_NOTIFY_ACTION_NONE, &previous);
                pending = true;
                break;
            case 5:
            {
                bool cleared = task_notify_clear(helper);
                if (cleared != pending)
                {
                    fail(*semantics_load,
                         "notify_clear returned %d with pending %d", cleared,
                         pending);
                }
                pending = false;
                check_previous = false;
                break;
            }
            case 6:
            {
                task_suspend(helper);
                if (task_get_state(helper) != E_TASK_STATE_SUSPENDED)
                {
                    fail(*semantics_load, "suspended helper reports state %lu",
                         (unsigned long)task_get_state(helper));
                }
                result = task_notify_ext(helper, x, E_NOTIFY_ACTION_OWRITE,
                                         &previous);
                value = x;
                pending = true;
                task_resume(helper);
                uint32_t state = task_get_state(helper);
                if (state != E_TASK_STATE_READY &&
                    state != E_TASK_STATE_BLOCKED)
                {
                    fail(*semantics_load, "resumed helper reports state %lu",
                         (unsigned long)state);
                }
                break;
            }
            default:
            {
                uint32_t own = 0;
                task_notify_ext(task_get_current(), x, E_NOTIFY_ACTION_OWRITE,
                                nullptr);
                if (!task_notify_wait(0, ALL_BITS, &own, 0) || own != x)
                {
                    fail(*semantics_load,
                         "own notification 0x%08lx read back as 0x%08lx",
                         (unsigned long)x, (unsigned long)own);
                }
                if (task_notify_wait(0, 0, &own, 0))
                {
                    fail(*semantics_load,
                         "own notification still pending after it was read");
                }
                if (task_get_state(task_get_current()) != E_TASK_STATE_RUNNING)
                {
                    fail(*semantics_load,
                         "current task does not report running");
                }
                continue;
            }
            }
            if (check_previous && previous != before)
            {
                fail(*semantics_load,
                     "op %lu reported previous 0x%08lx, model 0x%08lx",
                     (unsigned long)op, (unsigned long)previous,
                     (unsigned long)before);
            }
            if (result != 1)
            {
                fail(*semantics_load, "notify op %lu returned %lu",
                     (unsigned long)op, (unsigned long)result);
            }
            uint32_t check = ~value;
            task_notify_ext(helper, 0, E_NOTIFY_ACTION_NONE, &check);
            pending = true;
            if (check != value)
            {
                fail(*semantics_load,
                     "after op %lu helper value 0x%08lx, model 0x%08lx",
                     (unsigned long)op, (unsigned long)check,
                     (unsigned long)value);
                value = check;
            }
            if (rng.chance(50))
            {
                if (!task_notify_clear(helper))
                {
                    fail(*semantics_load,
                         "notify_clear found nothing pending after a notify");
                }
                pending = false;
            }
            self.load->ops.fetch_add(1);
        }
        delay(SEMANTICS_REST_MS);
    }
}

} // namespace

void start_notify()
{
    char name[24];

    count_load = &workload("notify count", count_audit);
    taker = &spawn(*count_load, "notify taker", taker_worker, nullptr, 4,
                   STACK_WORKER, CHAOS_ALL);
    for (int k = 0; k < GIVERS; k++)
    {
        snprintf(name, sizeof name, "notify giver %d", k);
        spawn(*count_load, name, giver_worker, nullptr, 2 + 2 * k, STACK_WORKER,
              CHAOS_ALL);
    }

    bits_load = &workload("notify bits");
    bit_waiter = &spawn(*bits_load, "bit waiter", waiter_worker, nullptr, 5,
                        STACK_WORKER, CHAOS_ALL);
    for (int k = 0; k < SETTERS; k++)
    {
        snprintf(name, sizeof name, "bit setter %d", k);
        bit_setters[k] =
            &spawn(*bits_load, name, setter_worker, (void *)(intptr_t)k,
                   1 + 2 * k, STACK_WORKER, CHAOS_ALL);
    }

    semantics_load = &workload("notify model");
    never_posted = sem_binary_create();
    helper = task_create(helper_task, nullptr, PRIO_WORKER_MIN, STACK_SMALL,
                         HELPER_NAME);
    spawn(*semantics_load, "notify model", semantics_worker, nullptr,
          PRIO_WORKER_MAX, STACK_WORKER, CHAOS_NONE);
}

} // namespace stress
