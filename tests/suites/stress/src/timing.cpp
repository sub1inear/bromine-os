/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "report.hpp"
#include "stress.hpp"

#include <cstdio>

using namespace pros::c;

namespace stress
{

namespace
{

constexpr uint32_t US_PER_MS = 1000;
constexpr uint32_t TICK_SLACK_US = 1100;
constexpr int64_t EARLY_LIMIT_US = -1000;
constexpr int64_t LATE_LIMIT_US = 10000;
constexpr int64_t DRIFT_JUMP_US = 500;
constexpr int64_t DRIFT_LIMIT_PPM = 100;
constexpr int64_t DRIFT_SETTLE_US = 60 * 1000 * 1000;
constexpr int64_t PPM = 1000 * 1000;
constexpr uint32_t PERIOD_MAX_MS = 10;
constexpr uint32_t ROUNDS_MIN = 5;
constexpr uint32_t ROUNDS_MAX = 40;
constexpr uint32_t TIMEOUT_MAX_MS = 30;
constexpr size_t BUCKETS = 6;
constexpr int64_t bucket_limits[BUCKETS - 1] = {100, 500, 1000, 2000, 5000};

Workload *jitter_load;
Workload *timeout_load;

std::atomic<uint32_t> histogram[BUCKETS];
std::atomic<int32_t> late_max{0};
std::atomic<int32_t> early_max{0};
std::atomic<int32_t> drift_min{0};
std::atomic<int32_t> drift_max{0};
std::atomic<int32_t> drift_ppm{0};
std::atomic<int32_t> overshoot_max{0};
std::atomic<uint32_t> overshoot_op{0};

void record_late(int64_t late)
{
    size_t bucket = 0;
    while (bucket < BUCKETS - 1 && late >= bucket_limits[bucket])
    {
        bucket++;
    }
    histogram[bucket].fetch_add(1);
    if (late > late_max.load())
    {
        late_max.store((int32_t)late);
    }
    if (late < early_max.load())
    {
        early_max.store((int32_t)late);
    }
}

int64_t tick_offset()
{
    uint32_t tick = millis();
    while (millis() == tick)
    {
    }
    uint64_t edge = micros();
    return (int64_t)edge - (int64_t)millis() * US_PER_MS;
}

void jitter_worker(Worker &self)
{
    Rng rng;
    int64_t first_offset = tick_offset();
    int64_t first_us = (int64_t)micros();
    int64_t previous_drift = 0;
    bool rate_reported = false;
    while (true)
    {
        checkpoint(self);
        int64_t offset = tick_offset();
        int64_t drift = offset - first_offset;
        if (drift < drift_min.load())
        {
            drift_min.store((int32_t)drift);
        }
        if (drift > drift_max.load())
        {
            drift_max.store((int32_t)drift);
        }
        if (drift - previous_drift > DRIFT_JUMP_US ||
            previous_drift - drift > DRIFT_JUMP_US)
        {
            fail(*jitter_load,
                 "tick count jumped %ld us against the microsecond timer (lost "
                 "or extra ticks)",
                 (long)(drift - previous_drift));
        }
        previous_drift = drift;
        int64_t span = (int64_t)micros() - first_us;
        if (span > DRIFT_SETTLE_US)
        {
            int64_t ppm = drift * PPM / span;
            drift_ppm.store((int32_t)ppm);
            if (!rate_reported &&
                (ppm > DRIFT_LIMIT_PPM || ppm < -DRIFT_LIMIT_PPM))
            {
                rate_reported = true;
                fail(*jitter_load,
                     "tick rate is %ld ppm off the microsecond timer",
                     (long)ppm);
            }
        }
        uint32_t period = rng.range(1, PERIOD_MAX_MS);
        uint32_t rounds = rng.range(ROUNDS_MIN, ROUNDS_MAX);
        uint32_t previous = millis();
        for (uint32_t k = 0; k < rounds; k++)
        {
            uint32_t expected = previous + period;
            task_delay_until(&previous, period);
            uint64_t now = micros();
            if (previous != expected)
            {
                fail(*jitter_load,
                     "delay_until moved the wake time to %lu, expected %lu",
                     (unsigned long)previous, (unsigned long)expected);
                previous = expected;
            }
            int64_t late =
                (int64_t)now - (offset + (int64_t)previous * US_PER_MS);
            record_late(late);
            if (late < EARLY_LIMIT_US)
            {
                fail(*jitter_load, "woke %ld us before tick %lu", (long)-late,
                     (unsigned long)previous);
            }
            else if (late > LATE_LIMIT_US)
            {
                fail(*jitter_load, "woke %ld us after tick %lu at priority %lu",
                     (long)late, (unsigned long)previous,
                     (unsigned long)PRIO_JITTER);
            }
            self.load->ops.fetch_add(1);
        }
        if (report::option_names("skip", "time.task_delay_until_zero_delta"))
        {
            continue;
        }
        uint32_t zero = 0;
        task_delay_until(&zero, 0);
        uint32_t now = millis();
        if (zero != now && zero + 1 != now)
        {
            fail(*jitter_load,
                 "delay_until with no period set the wake time to %lu at %lu",
                 (unsigned long)zero, (unsigned long)now);
        }
    }
}

enum timeout_op : uint32_t
{
    OP_MUTEX,
    OP_SEM,
    OP_RECV,
    OP_APPEND,
    OP_NOTIFY_TAKE,
    OP_NOTIFY_WAIT,
    OP_DELAY,
    OP_PEEK,
    TIMEOUT_OPS,
};

const char *const op_names[TIMEOUT_OPS] = {
    "mutex_take",       "sem_wait",         "queue_recv", "queue_append",
    "task_notify_take", "task_notify_wait", "delay",      "queue_peek",
};

mutex_t blocked_mutex;
sem_t blocked_sem;
queue_t empty_queue;
queue_t full_queue;
sem_t holder_wait;

void timing_holder(void *)
{
    mutex_take(blocked_mutex, TIMEOUT_MAX);
    while (true)
    {
        sem_wait(holder_wait, TIMEOUT_MAX);
    }
}

void timeout_worker(Worker &self)
{
    Rng rng;
    while (mutex_get_owner(blocked_mutex) == nullptr)
    {
        delay(1);
    }
    while (true)
    {
        checkpoint(self);
        uint32_t op = rng.below(TIMEOUT_OPS);
        uint32_t timeout = rng.range(1, TIMEOUT_MAX_MS);
        uint32_t item = 0;
        bool got = false;
        uint64_t start = micros();
        switch (op)
        {
        case OP_MUTEX:
            got = mutex_take(blocked_mutex, timeout);
            break;
        case OP_SEM:
            got = sem_wait(blocked_sem, timeout);
            break;
        case OP_RECV:
            got = queue_recv(empty_queue, &item, timeout);
            break;
        case OP_APPEND:
            got = queue_append(full_queue, &item, timeout);
            break;
        case OP_NOTIFY_TAKE:
            got = task_notify_take(true, timeout) != 0;
            break;
        case OP_NOTIFY_WAIT:
            got = task_notify_wait(0, 0, &item, timeout);
            break;
        case OP_DELAY:
            delay(timeout);
            break;
        default:
            got = queue_peek(empty_queue, &item, timeout);
            break;
        }
        uint64_t elapsed = micros() - start;
        if (got)
        {
            fail(*timeout_load,
                 "%s succeeded on something that is never available",
                 op_names[op]);
        }
        if (elapsed + TICK_SLACK_US < (uint64_t)timeout * US_PER_MS)
        {
            fail(*timeout_load, "%s(%lu ms) returned after %lu us",
                 op_names[op], (unsigned long)timeout, (unsigned long)elapsed);
        }
        int64_t overshoot = (int64_t)elapsed - (int64_t)timeout * US_PER_MS;
        if (overshoot > overshoot_max.load())
        {
            overshoot_max.store((int32_t)overshoot);
            overshoot_op.store(op);
        }
        if (overshoot > LATE_LIMIT_US)
        {
            fail(*timeout_load, "%s(%lu ms) took %lu us at priority %lu",
                 op_names[op], (unsigned long)timeout, (unsigned long)elapsed,
                 (unsigned long)PRIO_TIMEOUTS);
        }
        self.load->ops.fetch_add(1);
    }
}

} // namespace

void timing_status(char *buffer, size_t length)
{
    snprintf(
        buffer, length,
        "wake latency max %ld us, earliest %ld us, <0.1/0.5/1/2/5/more ms "
        "%lu/%lu/%lu/%lu/%lu/%lu, "
        "tick drift %ld..%ld us (%ld ppm), worst timeout overshoot %ld us (%s)",
        (long)late_max.load(), (long)early_max.load(),
        (unsigned long)histogram[0].load(), (unsigned long)histogram[1].load(),
        (unsigned long)histogram[2].load(), (unsigned long)histogram[3].load(),
        (unsigned long)histogram[4].load(), (unsigned long)histogram[5].load(),
        (long)drift_min.load(), (long)drift_max.load(), (long)drift_ppm.load(),
        (long)overshoot_max.load(), op_names[overshoot_op.load()]);
}

void start_timing()
{
    jitter_load = &workload("delay_until");
    spawn(*jitter_load, "jitter", jitter_worker, nullptr, PRIO_JITTER,
          STACK_WORKER, CHAOS_NONE);

    timeout_load = &workload("timeouts");
    blocked_mutex = mutex_create();
    blocked_sem = sem_binary_create();
    holder_wait = sem_binary_create();
    empty_queue = queue_create(1, sizeof(uint32_t));
    full_queue = queue_create(1, sizeof(uint32_t));
    uint32_t filler = 0;
    queue_append(full_queue, &filler, 0);
    task_create(timing_holder, nullptr, PRIO_WORKER_MIN, STACK_SMALL,
                "stress timing holder");
    spawn(*timeout_load, "timeouts", timeout_worker, nullptr, PRIO_TIMEOUTS,
          STACK_WORKER, CHAOS_NONE);
}

} // namespace stress
