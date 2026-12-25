/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "suite.hpp"

#include "pros/apix.h"

#include <atomic>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstring>
#include <mutex>
#include <optional>
#include <system_error>

#define STRESS_ITERATIONS 2000
#define CONTENDERS 4
#define QUEUE_LENGTH 4
#define QUEUE_ITEMS 1000
#define TIMEOUT_MS 20
#define TIMEOUT_SLACK_MS 3
#define LOW_PRIORITY 2
#define HIGH_PRIORITY 10
#define FPU_TASKS 4
#define FPU_ROUNDS 200

using namespace pros;
using namespace pros::c;

#define STATIC_OBJECT_BYTES 256

static pros::Mutex global_mutex;
static pros::RecursiveMutex global_recursive;

namespace suite
{

static std::atomic<int> lock_outcome{-1};
static mutex_t counter_mutex;
static volatile int counter = 0;
static std::atomic<int> contenders_done{0};

static void counter_worker(void *)
{
    for (int i = 0; i < STRESS_ITERATIONS; i++)
    {
        mutex_take(counter_mutex, TIMEOUT_MAX);
        int v = counter;
        if ((i & 15) == 0)
        {
            task_delay(0);
        }
        counter = v + 1;
        mutex_give(counter_mutex);
    }
    contenders_done++;
}

static mutex_t inherit_mutex;
static std::atomic<bool> release_inherit{false};
static std::atomic<bool> holder_has_mutex{false};

static void low_holder(void *)
{
    mutex_take(inherit_mutex, TIMEOUT_MAX);
    holder_has_mutex = true;
    while (!release_inherit)
    {
        task_delay(1);
    }
    mutex_give(inherit_mutex);
}

static void high_waiter(void *)
{
    mutex_take(inherit_mutex, TIMEOUT_MAX);
    mutex_give(inherit_mutex);
}

static mutex_t held_mutex;
static std::atomic<bool> release_held{false};

static void hold_worker(void *)
{
    mutex_take(held_mutex, TIMEOUT_MAX);
    while (!release_held)
    {
        task_delay(1);
    }
    mutex_give(held_mutex);
}

static mutex_t recursive_mutex;
static std::atomic<int> other_took{-1};
static std::atomic<int> other_gave{-1};

static void recursive_worker(void *)
{
    other_gave = mutex_recursive_give(recursive_mutex);
    other_took = mutex_recursive_take(recursive_mutex, 0);
    if (other_took)
    {
        mutex_recursive_give(recursive_mutex);
    }
}

static sem_t signal_sem;
static std::atomic<std::uint32_t> signalled_at{0};

static void sem_worker(void *)
{
    if (sem_wait(signal_sem, TIMEOUT_MAX))
    {
        signalled_at = millis();
    }
}

static queue_t item_queue;
static std::atomic<long> consumed_sum{0};

static void producer(void *)
{
    for (int i = 1; i <= QUEUE_ITEMS; i++)
    {
        queue_append(item_queue, &i, TIMEOUT_MAX);
    }
}

static void consumer(void *)
{
    int item;
    for (int i = 0; i < QUEUE_ITEMS; i++)
    {
        if (queue_recv(item_queue, &item, TIMEOUT_MAX))
        {
            consumed_sum += item;
        }
    }
}

static bool all_contenders_done()
{
    return contenders_done.load() == CONTENDERS;
}

static bool holder_ready() { return holder_has_mutex.load(); }

void test_sync()
{
    begin("sync");

    counter_mutex = mutex_create();
    check(counter_mutex != nullptr, "mutex_create");
    counter = 0;
    contenders_done = 0;
    for (int i = 0; i < CONTENDERS; i++)
    {
        task_create(counter_worker, nullptr, TASK_PRIORITY_DEFAULT,
                    TASK_STACK_DEPTH_DEFAULT, "contender");
    }
    wait_for(all_contenders_done, 10000);
    check(counter == CONTENDERS * STRESS_ITERATIONS, "mutex_contention",
          "(%d of %d)", counter, CONTENDERS * STRESS_ITERATIONS);

    check(mutex_take(counter_mutex, 0), "mutex_take_free");
    check(mutex_get_owner(counter_mutex) == task_get_current(),
          "mutex_get_owner");
    check(mutex_give(counter_mutex), "mutex_give");
    check(mutex_get_owner(counter_mutex) == nullptr, "mutex_owner_after_give");
    mutex_delete(counter_mutex);

    held_mutex = mutex_create();
    release_held = false;
    task_t holder = task_create(hold_worker, nullptr, TASK_PRIORITY_DEFAULT,
                                TASK_STACK_DEPTH_DEFAULT, "holder");
    task_delay(2);
    std::uint32_t start = millis();
    bool took = mutex_take(held_mutex, TIMEOUT_MS);
    std::uint32_t waited = millis() - start;
    check(!took && waited >= TIMEOUT_MS &&
              waited <= TIMEOUT_MS + TIMEOUT_SLACK_MS,
          "mutex_take_timeout", "(took %d after %lu ms)", took,
          (unsigned long)waited);
    release_held = true;
    task_join(holder);
    check(mutex_take(held_mutex, TIMEOUT_MS), "mutex_take_after_release");
    mutex_give(held_mutex);
    mutex_delete(held_mutex);

    inherit_mutex = mutex_create();
    release_inherit = false;
    holder_has_mutex = false;
    task_t low = task_create(low_holder, nullptr, LOW_PRIORITY,
                             TASK_STACK_DEPTH_DEFAULT, "low holder");
    wait_for(holder_ready, 200);
    task_t high = task_create(high_waiter, nullptr, HIGH_PRIORITY,
                              TASK_STACK_DEPTH_DEFAULT, "high waiter");
    task_delay(2);
    std::uint32_t inherited = task_get_priority(low);
    release_inherit = true;
    task_join(high);
    task_join(low);
    check(inherited == HIGH_PRIORITY, "priority_inheritance",
          "(holder priority %lu while waited on, want %d)",
          (unsigned long)inherited, HIGH_PRIORITY);
    mutex_delete(inherit_mutex);

    errno = 0;
    if (supported("mutex_take_null"))
    {
        check(!mutex_take(nullptr, 0) && errno == EINVAL, "mutex_take_null",
              "(errno %d)", errno);
    }
    errno = 0;
    if (supported("mutex_give_null"))
    {
        check(!mutex_give(nullptr) && errno == EINVAL, "mutex_give_null",
              "(errno %d)", errno);
    }

    recursive_mutex = mutex_recursive_create();
    bool nested = mutex_recursive_take(recursive_mutex, 0) &&
                  mutex_recursive_take(recursive_mutex, 0) &&
                  mutex_recursive_take(recursive_mutex, 0);
    check(nested, "recursive_take_three_times");
    other_took = -1;
    other_gave = -1;
    task_join(task_create(recursive_worker, nullptr, TASK_PRIORITY_DEFAULT,
                          TASK_STACK_DEPTH_DEFAULT, "rec 1"));
    check(other_took.load() == 0 && other_gave.load() == 0,
          "recursive_blocks_and_refuses_other_give", "(took %d, gave %d)",
          other_took.load(), other_gave.load());
    mutex_recursive_give(recursive_mutex);
    mutex_recursive_give(recursive_mutex);
    task_join(task_create(recursive_worker, nullptr, TASK_PRIORITY_DEFAULT,
                          TASK_STACK_DEPTH_DEFAULT, "rec 2"));
    check(other_took.load() == 0, "recursive_held_until_last_give");
    mutex_recursive_give(recursive_mutex);
    task_join(task_create(recursive_worker, nullptr, TASK_PRIORITY_DEFAULT,
                          TASK_STACK_DEPTH_DEFAULT, "rec 3"));
    check(other_took.load() == 1, "recursive_free_after_last_give");
    check(!mutex_recursive_give(recursive_mutex), "recursive_give_unowned");
    mutex_delete(recursive_mutex);

    sem_t sem = sem_create(3, 1);
    check(sem != nullptr && sem_get_count(sem) == 1, "sem_create",
          "(count %lu)", (unsigned long)sem_get_count(sem));
    check(sem_post(sem) && sem_post(sem) && sem_get_count(sem) == 3,
          "sem_post_to_max");
    errno = 0;
    bool over = sem_post(sem);
    check(!over, "sem_post_over_max_fails", "(errno %d)", errno);
    check(sem_wait(sem, 0) && sem_wait(sem, 0) && sem_wait(sem, 0),
          "sem_wait_three");
    start = millis();
    bool empty_wait = sem_wait(sem, TIMEOUT_MS);
    waited = millis() - start;
    check(!empty_wait && waited >= TIMEOUT_MS &&
              waited <= TIMEOUT_MS + TIMEOUT_SLACK_MS,
          "sem_wait_timeout", "(%lu ms)", (unsigned long)waited);
    sem_delete(sem);

    errno = 0;
    if (supported("sem_create_zero_max"))
    {
        sem = sem_create(0, 0);
        check(sem == nullptr && errno == EINVAL, "sem_create_zero_max",
              "(errno %d)", errno);
    }
    errno = 0;
    if (supported("sem_create_init_over_max"))
    {
        sem = sem_create(2, 3);
        check(sem == nullptr && errno == EINVAL, "sem_create_init_over_max",
              "(errno %d)", errno);
    }
    errno = 0;
    if (supported("sem_wait_null"))
    {
        check(!sem_wait(nullptr, 0) && errno == EINVAL, "sem_wait_null");
    }
    if (supported("sem_get_count_null"))
    {
        check(sem_get_count(nullptr) == 0, "sem_get_count_null");
    }

    signal_sem = sem_binary_create();
    check(signal_sem != nullptr && !sem_wait(signal_sem, 0),
          "sem_binary_starts_empty");
    signalled_at = 0;
    task_t waiter = task_create(sem_worker, nullptr, TASK_PRIORITY_DEFAULT + 1,
                                TASK_STACK_DEPTH_DEFAULT, "sem wait");
    task_delay(10);
    std::uint32_t posted_at = millis();
    sem_post(signal_sem);
    task_join(waiter);
    check(signalled_at.load() != 0 && signalled_at.load() - posted_at <= 1,
          "sem_binary_wakes_waiter", "(%lu ms)",
          (unsigned long)(signalled_at.load() - posted_at));
    check(sem_post(signal_sem) && !sem_post(signal_sem),
          "sem_binary_saturates");
    sem_delete(signal_sem);

    queue_t q = queue_create(QUEUE_LENGTH, sizeof(int));
    check(q != nullptr, "queue_create");
    int one = 1, two = 2, zero = 0, out = -1;
    check(queue_append(q, &one, 0) && queue_append(q, &two, 0) &&
              queue_prepend(q, &zero, 0),
          "queue_append_prepend");
    check(queue_get_waiting(q) == 3 && queue_get_available(q) == 1,
          "queue_counts", "(waiting %lu, available %lu)",
          (unsigned long)queue_get_waiting(q),
          (unsigned long)queue_get_available(q));
    check(queue_peek(q, &out, 0) && out == 0 && queue_get_waiting(q) == 3,
          "queue_peek", "(%d)", out);
    int order[3] = {-1, -1, -1};
    for (int &each : order)
    {
        queue_recv(q, &each, 0);
    }
    check(order[0] == 0 && order[1] == 1 && order[2] == 2, "queue_order",
          "(%d %d %d)", order[0], order[1], order[2]);
    for (int i = 0; i < QUEUE_LENGTH; i++)
    {
        queue_append(q, &i, 0);
    }
    errno = 0;
    bool full = queue_append(q, &one, 0);
    check(!full, "queue_append_full_fails", "(errno %d)", errno);
    queue_reset(q);
    check(queue_get_waiting(q) == 0 && queue_get_available(q) == QUEUE_LENGTH,
          "queue_reset");
    start = millis();
    bool got = queue_recv(q, &out, TIMEOUT_MS);
    waited = millis() - start;
    check(!got && waited >= TIMEOUT_MS &&
              waited <= TIMEOUT_MS + TIMEOUT_SLACK_MS,
          "queue_recv_timeout", "(%lu ms)", (unsigned long)waited);
    queue_delete(q);

    item_queue = queue_create(QUEUE_LENGTH, sizeof(int));
    consumed_sum = 0;
    task_t c = task_create(consumer, nullptr, TASK_PRIORITY_DEFAULT,
                           TASK_STACK_DEPTH_DEFAULT, "consumer");
    task_t p = task_create(producer, nullptr, TASK_PRIORITY_DEFAULT,
                           TASK_STACK_DEPTH_DEFAULT, "producer");
    task_join(p);
    task_join(c);
    long expected = (long)QUEUE_ITEMS * (QUEUE_ITEMS + 1) / 2;
    check(consumed_sum.load() == expected, "queue_producer_consumer",
          "(%ld, want %ld)", consumed_sum.load(), expected);
    queue_delete(item_queue);

    struct pose
    {
        double x, y, theta;
        char tag[8];
    };
    queue_t pq = queue_create(2, sizeof(pose));
    pose in = {1.5, -2.25, 3.125, "pose"};
    pose back = {};
    queue_append(pq, &in, 0);
    queue_recv(pq, &back, 0);
    check(back.x == 1.5 && back.y == -2.25 && back.theta == 3.125 &&
              strcmp(back.tag, "pose") == 0,
          "queue_struct_items");
    queue_delete(pq);

    errno = 0;
    if (supported("queue_create_zero_length"))
    {
        check(queue_create(0, sizeof(int)) == nullptr && errno == EINVAL,
              "queue_create_zero_length", "(errno %d)", errno);
    }
    errno = 0;
    if (supported("queue_append_null"))
    {
        check(!queue_append(nullptr, &one, 0) && errno == EINVAL,
              "queue_append_null");
    }
    if (supported("queue_counts_null"))
    {
        check(queue_get_waiting(nullptr) == 0 &&
                  queue_get_available(nullptr) == 0,
              "queue_counts_null");
    }
}

extern "C"
{
void *sem_create_static(std::uint32_t max_count, std::uint32_t init_count,
                        void *buffer);
void *task_create_static(void (*function)(void *), void *parameters,
                         std::uint32_t priority, std::size_t stack_size,
                         const char *name, void *stack, void *task);
void *queue_create_static(std::uint32_t length, std::uint32_t item_size,
                          std::uint8_t *storage, void *buffer);
}

static void test_static_objects()
{
    alignas(8) static std::uint8_t sem_buffer[STATIC_OBJECT_BYTES];
    alignas(8) static std::uint8_t queue_buffer[STATIC_OBJECT_BYTES];
    static std::uint8_t storage[2 * sizeof(int)];
    sem_t sem = sem_create_static(2, 1, sem_buffer);
    check(sem != nullptr && sem_get_count(sem) == 1 && sem_wait(sem, 0) &&
              !sem_wait(sem, 0),
          "sem_create_static");
    queue_t queue = queue_create_static(2, sizeof(int), storage, queue_buffer);
    int value = 42;
    int taken = 0;
    check(queue != nullptr && queue_append(queue, &value, 0) &&
              queue_recv(queue, &taken, 0) && taken == value,
          "queue_create_static");
}

static void test_static_arguments()
{
    alignas(8) static std::uint8_t buffer[STATIC_OBJECT_BYTES];
    if (supported("sem_create_static_invalid"))
    {
        check(sem_create_static(0, 0, buffer) == nullptr &&
                  sem_create_static(1, 2, buffer) == nullptr &&
                  sem_create_static(1, 0, nullptr) == nullptr,
              "sem_create_static_invalid");
    }
    if (supported("queue_create_static_invalid"))
    {
        check(queue_create_static(0, 1, buffer, buffer) == nullptr &&
                  queue_create_static(1, 1, buffer, nullptr) == nullptr,
              "queue_create_static_invalid");
    }
    if (supported("task_create_static_invalid"))
    {
        check(task_create_static([](void *) {}, nullptr, 1, 1, "none", nullptr,
                                 nullptr) == nullptr,
              "task_create_static_invalid");
    }
}

template <typename T>
static void lock_worker(void *mutex)
{
    try
    {
        static_cast<T *>(mutex)->lock();
        lock_outcome = 0;
    }
    catch (const std::system_error &)
    {
        lock_outcome = 1;
    }
}

template <typename T>
static bool aborted_lock_throws(T &mutex)
{
    lock_outcome = -1;
    mutex.lock();
    task_t waiter =
        task_create(lock_worker<T>, &mutex, TASK_PRIORITY_DEFAULT + 1,
                    TASK_STACK_DEPTH_DEFAULT, "locker");
    task_delay(5);
    task_abort_delay(waiter);
    task_delay(5);
    mutex.unlock();
    return lock_outcome == 1;
}

void test_sync_cpp()
{
    begin("sync_cpp");
    test_static_objects();
    test_static_arguments();
    check(aborted_lock_throws(global_mutex), "aborted_lock_throws");
    check(aborted_lock_throws(global_recursive),
          "aborted_recursive_lock_throws");

    global_mutex.lock();
    check(true, "global_mutex_lazy_init_lock");
    global_mutex.unlock();
    check(global_mutex.take(0), "global_mutex_take");
    check(global_mutex.give(), "global_mutex_give");
    check(global_mutex.take(), "mutex_take_forever");
    global_mutex.give();
    check(global_recursive.take() && global_recursive.take(),
          "recursive_take_forever");
    check(global_recursive.give() && global_recursive.give(),
          "recursive_give_twice");
    {
        std::lock_guard<pros::Mutex> guard(global_mutex);
        check(!global_mutex.try_lock(), "lock_guard_holds");
    }
    check(global_mutex.try_lock(), "lock_guard_released");
    global_mutex.unlock();

    std::atomic<int> state{0};
    pros::Mutex local;
    pros::Task holder(
        [&]
        {
            std::unique_lock<pros::Mutex> lock(local);
            state = 1;
            while (state.load() != 2)
            {
                pros::delay(1);
            }
        });
    while (state.load() != 1)
    {
        pros::delay(1);
    }
    std::uint32_t start = pros::millis();
    bool got = local.try_lock_for(std::chrono::milliseconds(TIMEOUT_MS));
    std::uint32_t waited = pros::millis() - start;
    check(!got && waited >= TIMEOUT_MS &&
              waited <= TIMEOUT_MS + TIMEOUT_SLACK_MS,
          "try_lock_for_timeout", "(%lu ms)", (unsigned long)waited);
#ifdef BROMINE_VERSION
    start = pros::millis();
    got = local.try_lock_until(pros::Clock::now() +
                               std::chrono::milliseconds(TIMEOUT_MS));
    waited = pros::millis() - start;
    check(!got && waited >= TIMEOUT_MS - 1 &&
              waited <= TIMEOUT_MS + TIMEOUT_SLACK_MS,
          "try_lock_until_timeout", "(%lu ms)", (unsigned long)waited);
    start = pros::millis();
    got = local.try_lock_until(pros::Clock::now() -
                               std::chrono::milliseconds(TIMEOUT_MS));
    waited = pros::millis() - start;
    check(!got && waited <= 1, "try_lock_until_past_deadline", "(%lu ms)",
          (unsigned long)waited);
#endif
    state = 2;
    holder.join();
    check(local.try_lock_for(std::chrono::milliseconds(TIMEOUT_MS)),
          "try_lock_for_success");
    local.unlock();

    global_recursive.lock();
    global_recursive.lock();
    check(global_recursive.try_lock(), "recursive_mutex_nested");
    global_recursive.unlock();
    global_recursive.unlock();
    global_recursive.unlock();
    std::atomic<int> other{-1};
    pros::Task probe(
        [&]
        {
            other = global_recursive.try_lock();
            if (other)
            {
                global_recursive.unlock();
            }
        });
    probe.join();
    check(other.load() == 1, "recursive_mutex_released");

    pros::MutexVar<int> shared(5);
    {
        auto lock = shared.lock();
        check(*lock == 5, "mutex_var_lock_reads");
        *lock = 9;
    }
    auto attempt = shared.try_lock(TIMEOUT_MS);
    check(attempt.has_value() && **attempt == 9,
          "mutex_var_try_lock_timeout_overload");
    attempt.reset();
    if (supported("mutex_var_try_lock_duration_overload"))
    {
        auto timed = shared.try_lock(std::chrono::milliseconds(TIMEOUT_MS));
        check(timed.has_value(), "mutex_var_try_lock_duration_overload");
        std::atomic<int> blocked{-1};
        pros::Task contender(
            [&]
            {
                blocked =
                    shared.try_lock(std::chrono::milliseconds(5)).has_value();
            });
        contender.join();
        check(blocked.load() == 0, "mutex_var_try_lock_fails_while_held");
        timed.reset();
    }

    struct point
    {
        int x;
        int y;
    };
    pros::MutexVar<point> var(point{1, 2});
    check(var.lock()->y == 2, "mutex_var_arrow");

    std::atomic<long> total{0};
    pros::Mutex counter_lock;
    long plain = 0;
    pros::Task a(
        [&]
        {
            for (int i = 0; i < STRESS_ITERATIONS; i++)
            {
                std::lock_guard<pros::Mutex> g(counter_lock);
                long v = plain;
                if ((i & 31) == 0)
                {
                    pros::delay(0);
                }
                plain = v + 1;
            }
            total++;
        });
    pros::Task b(
        [&]
        {
            for (int i = 0; i < STRESS_ITERATIONS; i++)
            {
                std::lock_guard<pros::Mutex> g(counter_lock);
                long v = plain;
                if ((i & 31) == 0)
                {
                    pros::delay(0);
                }
                plain = v + 1;
            }
            total++;
        });
    a.join();
    b.join();
    check(plain == 2 * STRESS_ITERATIONS, "pros_mutex_contention", "(%ld)",
          plain);
}

static std::atomic<int> fpu_done{0};
static double fpu_results[FPU_TASKS];

static double fpu_work(int seed, bool yield)
{
    double acc = 0;
    float facc = 0;
    for (int round = 0; round < FPU_ROUNDS; round++)
    {
        double x = seed + round * 0.001;
        acc += std::sin(x) * std::cos(x * 0.5) + std::sqrt(x + 1.0);
        facc += std::sin((float)x) * 0.5f;
        if (yield && (round % 7) == 0)
        {
            pros::delay(0);
        }
        if (yield && (round % 31) == 0)
        {
            pros::delay(1);
        }
    }
    return acc + facc;
}

static void fpu_worker(void *param)
{
    int index = (int)(intptr_t)param;
    fpu_results[index] = fpu_work(index + 1, true);
    fpu_done++;
}

static bool fpu_all_done() { return fpu_done.load() == FPU_TASKS; }

void test_fpu()
{
    begin("fpu");
    double expected[FPU_TASKS];
    for (int i = 0; i < FPU_TASKS; i++)
    {
        expected[i] = fpu_work(i + 1, false);
    }
    fpu_done = 0;
    for (int i = 0; i < FPU_TASKS; i++)
    {
        task_create(fpu_worker, (void *)(intptr_t)i, TASK_PRIORITY_DEFAULT,
                    TASK_STACK_DEPTH_DEFAULT, "fpu");
    }
    double mine = fpu_work(FPU_TASKS + 1, true);
    wait_for(fpu_all_done, 10000);
    bool same = true;
    for (int i = 0; i < FPU_TASKS; i++)
    {
        same = same && fpu_results[i] == expected[i];
    }
    check(same, "fpu_state_preserved_across_switches",
          "(%d tasks, results bit-identical to a single task)", FPU_TASKS);
    check(mine == fpu_work(FPU_TASKS + 1, false), "fpu_state_in_test_task");

    volatile double zero = 0.0;
    double inf = 1.0 / zero;
    double nan = zero / zero;
    check(std::isinf(inf) && std::isnan(nan), "ieee_inf_nan_no_trap");
    volatile float denormal = 1e-40f;
    info("float_denormal", "(1e-40f * 2 = %g; 0 means flush-to-zero)",
         (double)(denormal * 2.0f));
    volatile double big = 1e308;
    check(std::isinf(big * 10.0), "double_overflow_to_inf");
    check(std::fabs(std::sqrt(2.0) - 1.4142135623730951) < 1e-15,
          "sqrt_double_precision");
    check(std::fma(2.0, 3.0, 1.0) == 7.0, "fma");
}

} // namespace suite
