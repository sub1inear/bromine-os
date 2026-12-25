/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <atomic>
#include <cerrno>
#include <cstdlib>
#include <malloc.h>
#include <string>

#include "main.h"
#include "pros/apix.h"
#include "report.hpp"

#define TRAIL_LENGTH 64
#define PRIORITY_LOW 3
#define PRIORITY_MIDDLE 5
#define PRIORITY_HIGH 12
#define SETTLE_MS 20
#define SHORT_MS 30
#define WRAP_LEAD_MS 50
#define WRAP_WAIT_MS 100
#define WRAP_STEP_MS 10
#define WRAP_STEPS 20
#define US_PER_MS 1000
#define CHURN_ROUNDS 200
#define SMALL_STACK 0x400
#define SPIN_MS 20
#define BIG_ITEM_BYTES 256
#define NAME_LIMIT 31

using namespace pros;
using namespace pros::c;

static char trail[TRAIL_LENGTH];
static std::atomic<int> trail_length{0};
static mutex_t first_mutex;
static mutex_t second_mutex;
static sem_t shared_sem;
static queue_t shared_queue;
static task_t main_task;

static void mark(char event)
{
    int position = trail_length++;
    if (position + 1 < TRAIL_LENGTH)
    {
        trail[position] = event;
        trail[position + 1] = '\0';
    }
}

static void clear_trail()
{
    trail_length = 0;
    trail[0] = '\0';
}

static task_t spawn(task_fn_t function, std::uint32_t priority,
                    const char *name = "worker", char tag = '?')
{
    return task_create(function, reinterpret_cast<void *>(tag), priority,
                       TASK_STACK_DEPTH_DEFAULT, name);
}

static char tag_of(void *parameter)
{
    return static_cast<char>(reinterpret_cast<std::uintptr_t>(parameter));
}

static void expect_trail(const char *name, const char *want)
{
    report::check(std::string(trail) == want, name, "(%s, want %s)", trail,
                  want);
    clear_trail();
}

static void take_and_mark(void *tag)
{
    if (mutex_take(first_mutex, TIMEOUT_MAX))
    {
        mark(tag_of(tag));
        mutex_give(first_mutex);
    }
}

static void mutex_order()
{
    first_mutex = mutex_create();
    mutex_take(first_mutex, TIMEOUT_MAX);
    spawn(take_and_mark, PRIORITY_LOW, "low", 'l');
    spawn(take_and_mark, PRIORITY_HIGH, "high", 'h');
    spawn(take_and_mark, PRIORITY_MIDDLE, "first", '1');
    spawn(take_and_mark, PRIORITY_MIDDLE, "second", '2');
    delay(SETTLE_MS);
    mutex_give(first_mutex);
    delay(SETTLE_MS);
    expect_trail("rtos.mutex_wakes_by_priority_then_order", "h12l");

    mutex_take(first_mutex, TIMEOUT_MAX);
    task_t doomed = spawn(take_and_mark, PRIORITY_HIGH, "doomed", 'x');
    spawn(take_and_mark, PRIORITY_LOW, "next", 'n');
    delay(SETTLE_MS);
    task_delete(doomed);
    delay(SETTLE_MS);
    report::data("rtos.priority_after_deleting_waiter", "%lu",
                 (unsigned long)task_get_priority(nullptr));
    mutex_give(first_mutex);
    delay(SETTLE_MS);
    expect_trail("rtos.deleted_waiter_is_skipped", "n");

    mutex_take(first_mutex, TIMEOUT_MAX);
    task_t paused = spawn(take_and_mark, PRIORITY_HIGH, "paused", 'p');
    spawn(take_and_mark, PRIORITY_LOW, "running", 'r');
    delay(SETTLE_MS);
    task_suspend(paused);
    mutex_give(first_mutex);
    delay(SETTLE_MS);
    mark('|');
    task_resume(paused);
    delay(SETTLE_MS);
    expect_trail("rtos.suspended_waiter_is_skipped", "r|p");
    mutex_delete(first_mutex);
}

static void middle_holder(void *)
{
    mutex_take(second_mutex, TIMEOUT_MAX);
    mutex_take(first_mutex, TIMEOUT_MAX);
    mark('m');
    mutex_give(first_mutex);
    mutex_give(second_mutex);
}

static void second_waiter(void *)
{
    mutex_take(second_mutex, TIMEOUT_MAX);
    mark('h');
    mutex_give(second_mutex);
}

static void timed_waiter(void *)
{
    mark(mutex_take(first_mutex, SHORT_MS) ? 't' : 'f');
}

static void inheritance()
{
    first_mutex = mutex_create();
    second_mutex = mutex_create();
    mutex_take(first_mutex, TIMEOUT_MAX);
    spawn(middle_holder, PRIORITY_MIDDLE + TASK_PRIORITY_DEFAULT, "middle");
    delay(SETTLE_MS);
    std::uint32_t one = task_get_priority(nullptr);
    spawn(second_waiter, TASK_PRIORITY_MAX - 1, "top");
    delay(SETTLE_MS);
    std::uint32_t chained = task_get_priority(nullptr);
    mutex_give(first_mutex);
    delay(SETTLE_MS);
    report::data("rtos.inherited_through_chain", "%lu then %lu, after %lu",
                 (unsigned long)one, (unsigned long)chained,
                 (unsigned long)task_get_priority(nullptr));
    expect_trail("rtos.chained_mutexes_finish", "mh");

    mutex_take(first_mutex, TIMEOUT_MAX);
    spawn(timed_waiter, PRIORITY_HIGH, "timed");
    delay(SHORT_MS / 2);
    std::uint32_t raised = task_get_priority(nullptr);
    delay(SHORT_MS);
    report::check(raised == PRIORITY_HIGH &&
                      task_get_priority(nullptr) == TASK_PRIORITY_DEFAULT,
                  "rtos.inheritance_ends_when_waiter_times_out", "(%lu, %lu)",
                  (unsigned long)raised,
                  (unsigned long)task_get_priority(nullptr));
    expect_trail("rtos.timed_waiter_fails", "f");

    task_set_priority(nullptr, PRIORITY_LOW);
    spawn(timed_waiter, PRIORITY_HIGH, "timed");
    delay(SHORT_MS / 2);
    task_set_priority(nullptr, PRIORITY_MIDDLE);
    std::uint32_t while_raised = task_get_priority(nullptr);
    mutex_give(first_mutex);
    delay(SETTLE_MS);
    report::check(while_raised == PRIORITY_HIGH &&
                      task_get_priority(nullptr) == PRIORITY_MIDDLE,
                  "rtos.set_priority_while_inheriting", "(%lu, %lu)",
                  (unsigned long)while_raised,
                  (unsigned long)task_get_priority(nullptr));
    task_set_priority(nullptr, TASK_PRIORITY_DEFAULT);
    expect_trail("rtos.waiter_gets_mutex", "t");
    mutex_delete(first_mutex);
    mutex_delete(second_mutex);
}

static void sem_waiter(void *tag)
{
    bool got = sem_wait(shared_sem, TIMEOUT_MAX);
    mark(got ? tag_of(tag) : '-');
}

static void queue_reader(void *tag)
{
    int item = 0;
    bool got = queue_recv(shared_queue, &item, TIMEOUT_MAX);
    mark(got ? tag_of(tag) : '-');
    mark(static_cast<char>('0' + item));
}

static void queue_writer(void *tag)
{
    int item = tag_of(tag) - '0';
    mark(queue_append(shared_queue, &item, TIMEOUT_MAX) ? 'w' : '-');
}

static void delayer(void *)
{
    std::uint32_t start = millis();
    task_delay(WRAP_WAIT_MS);
    mark(millis() - start < WRAP_WAIT_MS ? 'e' : 'f');
}

static void waiting()
{
    shared_sem = sem_create(3, 0);
    spawn(sem_waiter, PRIORITY_LOW, "low", 'l');
    spawn(sem_waiter, PRIORITY_HIGH, "high", 'h');
    delay(SETTLE_MS);
    sem_post(shared_sem);
    delay(SETTLE_MS);
    mark('|');
    sem_post(shared_sem);
    delay(SETTLE_MS);
    expect_trail("rtos.sem_wakes_by_priority", "h|l");

    task_t waiter = spawn(sem_waiter, PRIORITY_HIGH, "aborted", 'g');
    delay(SETTLE_MS);
    bool aborted = task_abort_delay(waiter);
    delay(SETTLE_MS);
    report::data("rtos.abort_sem_wait", "returned %d, trail %s", aborted,
                 trail);
    clear_trail();
    waiter = spawn(delayer, PRIORITY_HIGH, "delayer");
    delay(SETTLE_MS);
    aborted = task_abort_delay(waiter);
    delay(SETTLE_MS);
    report::check(aborted, "rtos.abort_delay_reports_success");
    expect_trail("rtos.abort_delay_wakes_early", "e");
    task_t suspended = spawn(delayer, PRIORITY_HIGH, "sleeper");
    delay(SETTLE_MS);
    task_suspend(suspended);
    report::data("rtos.abort_suspended", "%d, state %d",
                 task_abort_delay(suspended), task_get_state(suspended));
    delay(WRAP_WAIT_MS * 2);
    mark('|');
    task_resume(suspended);
    delay(SETTLE_MS);
    report::data("rtos.suspend_replaces_delay", "trail %s", trail);
    clear_trail();
    sem_delete(shared_sem);

    shared_queue = queue_create(2, sizeof(int));
    spawn(queue_reader, PRIORITY_HIGH, "reader", 'r');
    delay(SETTLE_MS);
    int item = 7;
    queue_prepend(shared_queue, &item, 0);
    delay(SETTLE_MS);
    expect_trail("rtos.queue_reader_wakes", "r7");
    for (item = 1; item <= 2; item++)
    {
        queue_append(shared_queue, &item, 0);
    }
    spawn(queue_writer, PRIORITY_HIGH, "writer", '3');
    delay(SETTLE_MS);
    report::check(trail_length == 0, "rtos.queue_writer_blocks");
    queue_recv(shared_queue, &item, 0);
    delay(SETTLE_MS);
    report::check(item == 1 && queue_get_waiting(shared_queue) == 2,
                  "rtos.queue_writer_continues");
    clear_trail();
    spawn(queue_writer, PRIORITY_HIGH, "writer", '4');
    delay(SETTLE_MS);
    queue_reset(shared_queue);
    delay(SETTLE_MS);
    report::data("rtos.queue_reset_wakes_writer", "trail %s, waiting %lu",
                 trail, (unsigned long)queue_get_waiting(shared_queue));
    clear_trail();
    queue_delete(shared_queue);

    static unsigned char big[BIG_ITEM_BYTES];
    static unsigned char copy[BIG_ITEM_BYTES];
    for (int i = 0; i < BIG_ITEM_BYTES; i++)
    {
        big[i] = static_cast<unsigned char>(i);
    }
    queue_t queue = queue_create(3, BIG_ITEM_BYTES);
    bool same = queue_append(queue, big, 0) && queue_prepend(queue, copy, 0) &&
                queue_recv(queue, copy, 0) && queue_recv(queue, copy, 0) &&
                std::memcmp(big, copy, sizeof big) == 0;
    report::check(same, "rtos.queue_large_items");
    queue_delete(queue);
}

static void finishes(void *) { delay(SHORT_MS); }

static void joins(void *target)
{
    task_join(target);
    mark('j');
}

static void notified(void *)
{
    std::uint32_t value = task_notify_take(true, WRAP_WAIT_MS);
    mark(static_cast<char>('0' + value));
}

static std::uint32_t symbol(const char *name)
{
    std::string key = std::string(name) + "=";
    const char *option = std::strstr(emulator()->options(), key.c_str());
    return option == nullptr ? 0
                             : std::strtoul(option + key.length(), nullptr, 0);
}

static std::uint32_t kernel_heap_free()
{
    return *reinterpret_cast<volatile std::uint32_t *>(
        symbol("xFreeBytesRemaining"));
}

static void lifetimes()
{
    task_t target = spawn(finishes, PRIORITY_LOW, "target");
    for (int i = 0; i < 3; i++)
    {
        task_create(joins, target, PRIORITY_HIGH, TASK_STACK_DEPTH_DEFAULT,
                    "joiner");
    }
    delay(SETTLE_MS);
    report::check(trail_length == 0, "rtos.join_waits");
    delay(SHORT_MS + SETTLE_MS);
    report::data("rtos.join_from_several_tasks", "trail %s", trail);
    clear_trail();

    task_t watched = spawn(finishes, PRIORITY_LOW, "watched");
    task_t watcher = spawn(notified, PRIORITY_HIGH, "watcher");
    task_notify_when_deleting(watched, watcher, 5, E_NOTIFY_ACTION_OWRITE);
    delay(SHORT_MS + SETTLE_MS);
    expect_trail("rtos.notify_when_deleting", "5");
    watched = spawn(finishes, PRIORITY_LOW, "watched");
    watcher = spawn(notified, PRIORITY_HIGH, "watcher");
    task_notify_when_deleting(watched, watcher, 4, E_NOTIFY_ACTION_OWRITE);
    task_delete(watched);
    delay(SETTLE_MS);
    expect_trail("rtos.notify_when_deleted_by_another", "4");

    std::uint32_t count = task_get_count();
    for (int i = 0; i < CHURN_ROUNDS; i++)
    {
        spawn([](void *) {}, PRIORITY_HIGH, "short");
        if (i % 10 == 0)
        {
            delay(2);
        }
    }
    delay(SETTLE_MS);
    std::uint32_t kernel_before = kernel_heap_free();
    struct mallinfo before = mallinfo();
    for (int i = 0; i < CHURN_ROUNDS; i++)
    {
        task_t task =
            spawn([](void *) { delay(1000); }, PRIORITY_HIGH, "killed");
        mutex_t mutex = mutex_create();
        queue_t queue = queue_create(4, 8);
        sem_t sem = sem_binary_create();
        task_delete(task);
        mutex_delete(mutex);
        queue_delete(queue);
        sem_delete(sem);
        delay(1);
    }
    delay(SETTLE_MS);
    struct mallinfo after = mallinfo();
    report::check(task_get_count() == count, "rtos.finished_tasks_are_counted",
                  "(%lu, want %lu)", (unsigned long)task_get_count(),
                  (unsigned long)count);
    std::uint32_t kernel_after = kernel_heap_free();
    report::check(kernel_before > 0 && kernel_after == kernel_before,
                  "rtos.kernel_heap_does_not_leak", "(%lu free, then %lu)",
                  (unsigned long)kernel_before, (unsigned long)kernel_after);
    report::check(after.uordblks <= before.uordblks,
                  "rtos.user_heap_does_not_leak", "(%d bytes)",
                  after.uordblks - before.uordblks);

    const char *longest = "a task name that is much longer than allowed";
    task_t named = spawn(finishes, PRIORITY_LOW, longest);
    std::string name = task_get_name(named);
    report::check(name == std::string(longest).substr(0, NAME_LIMIT),
                  "rtos.name_is_cut", "(%s)", name.c_str());
    report::check(task_get_by_name(name.c_str()) == named &&
                      task_get_by_name("nobody") == nullptr,
                  "rtos.find_by_name");
    delay(SHORT_MS + SETTLE_MS);
    report::check(task_get_by_name(name.c_str()) == nullptr,
                  "rtos.finished_task_has_no_name");
}

static std::atomic<std::uint32_t> spins[2];
static std::atomic<bool> stop_spinning{false};

static void spinner(void *tag)
{
    while (!stop_spinning)
    {
        spins[static_cast<unsigned char>(tag_of(tag))]++;
    }
}

static void scheduling()
{
    spawn(spinner, PRIORITY_MIDDLE, "spin0", 0);
    spawn(spinner, PRIORITY_MIDDLE, "spin1", 1);
    delay(SPIN_MS * 5);
    stop_spinning = true;
    delay(SETTLE_MS);
    double ratio = static_cast<double>(spins[0]) / spins[1];
    report::check(ratio > 0.8 && ratio < 1.25, "rtos.equal_tasks_share_time",
                  "(%.2f)", ratio);

    for (std::uint32_t priority : {0u, 1u, 15u})
    {
        task_t task = spawn([](void *) { delay(SHORT_MS); }, priority, "edge");
        char name[TRAIL_LENGTH];
        std::snprintf(name, sizeof name, "rtos.create_priority_%lu",
                      (unsigned long)priority);
        report::data(name, "%lu", (unsigned long)task_get_priority(task));
        delay(SHORT_MS + SETTLE_MS);
    }

    task_notify(main_task);
    task_notify(main_task);
    report::check(task_notify_take(false, 0) == 2 &&
                      task_notify_take(true, 0) == 1 &&
                      task_notify_take(true, 0) == 0,
                  "rtos.notifications_count_down");
    std::uint32_t start = millis();
    task_notify_take(true, SHORT_MS);
    report::check(millis() - start == SHORT_MS, "rtos.notify_take_timeout",
                  "(%lu ms)", (unsigned long)(millis() - start));

    std::uint32_t previous = millis() - WRAP_WAIT_MS;
    start = millis();
    task_delay_until(&previous, WRAP_STEP_MS);
    report::check(millis() - start <= 1, "rtos.delay_until_missed_deadline",
                  "(%lu ms)", (unsigned long)(millis() - start));
}

static void memory()
{
    mutex_delete(mutex_create());
    std::uint32_t room = kernel_heap_free();
    queue_t queue = queue_create(1, room / 2);
    report::check(queue != nullptr && kernel_heap_free() < room / 2 + 1,
                  "rtos.large_kernel_allocation");
    queue_delete(queue);
    report::check(kernel_heap_free() == room, "rtos.large_allocation_returned");
    queue_create(1, room * 2);
    report::check(false, "rtos.stops_without_kernel_memory");
}

static volatile std::uint32_t *tick_count()
{
    return reinterpret_cast<volatile std::uint32_t *>(symbol("xTickCount"));
}

static void near_wrap()
{
    *tick_count() = 0u - WRAP_LEAD_MS;
    delay(2);
}

static void check_wait(const char *name, std::uint64_t start, bool failed)
{
    std::uint32_t waited =
        static_cast<std::uint32_t>((micros() - start) / US_PER_MS);
    report::check(failed && waited + 1 >= WRAP_WAIT_MS &&
                      waited <= WRAP_WAIT_MS + 1 && millis() < WRAP_WAIT_MS,
                  name, "(%lu ms, now %lu)", (unsigned long)waited,
                  (unsigned long)millis());
}

static void wrap()
{
    if (!report::check(tick_count() != nullptr, "rtos.tick_symbol"))
    {
        return;
    }
    near_wrap();
    report::check(millis() > 0u - WRAP_LEAD_MS, "rtos.wrap_is_close");
    std::uint64_t start = micros();
    delay(WRAP_WAIT_MS);
    check_wait("rtos.wrap_delay", start, true);

    near_wrap();
    std::uint32_t previous = millis();
    start = micros();
    for (int i = 0; i < WRAP_STEPS; i++)
    {
        task_delay_until(&previous, WRAP_STEP_MS);
    }
    std::uint32_t waited =
        static_cast<std::uint32_t>((micros() - start) / US_PER_MS);
    report::check(waited + 1 >= WRAP_STEPS * WRAP_STEP_MS &&
                      waited <= WRAP_STEPS * WRAP_STEP_MS + 1,
                  "rtos.wrap_delay_until", "(%lu ms)", (unsigned long)waited);

    first_mutex = mutex_create();
    spawn(
        [](void *)
        {
            mutex_take(first_mutex, TIMEOUT_MAX);
            task_notify_take(true, TIMEOUT_MAX);
            mutex_give(first_mutex);
        },
        PRIORITY_HIGH, "holder");
    delay(2);
    near_wrap();
    start = micros();
    bool got = mutex_take(first_mutex, WRAP_WAIT_MS);
    check_wait("rtos.wrap_mutex", start, !got);
    near_wrap();
    start = micros();
    check_wait("rtos.wrap_notify", start,
               task_notify_take(true, WRAP_WAIT_MS) == 0);
    shared_sem = sem_create(1, 0);
    near_wrap();
    start = micros();
    got = sem_wait(shared_sem, WRAP_WAIT_MS);
    check_wait("rtos.wrap_sem", start, !got);
    shared_queue = queue_create(1, sizeof(int));
    near_wrap();
    start = micros();
    int item;
    got = queue_recv(shared_queue, &item, WRAP_WAIT_MS);
    check_wait("rtos.wrap_queue", start, !got);

    near_wrap();
    clear_trail();
    spawn(
        [](void *)
        {
            delay(WRAP_WAIT_MS);
            mark('3');
        },
        PRIORITY_HIGH, "late");
    spawn(
        [](void *)
        {
            delay(WRAP_LEAD_MS / 2);
            mark('1');
        },
        PRIORITY_HIGH, "early");
    spawn(
        [](void *)
        {
            delay(WRAP_LEAD_MS);
            mark('2');
        },
        PRIORITY_HIGH, "at");
    delay(WRAP_WAIT_MS * 2);
    expect_trail("rtos.wrap_wakes_in_order", "123");
}

struct section
{
    const char *name;
    void (*run)();
};

static const section sections[] = {
    {"mutex_order", mutex_order},
    {"inheritance", inheritance},
    {"waiting", waiting},
    {"lifetimes", lifetimes},
    {"scheduling", scheduling},
    {"memory", memory},
    {"wrap", wrap},
};

void initialize()
{
    main_task = task_get_current();
    for (const section &entry : sections)
    {
        if (report::selected(entry.name))
        {
            clear_trail();
            entry.run();
        }
    }
    report::finish();
}

void disabled() {}

void competition_initialize() {}

void autonomous() {}

void opcontrol() {}
