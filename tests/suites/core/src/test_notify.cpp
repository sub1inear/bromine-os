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
#include <string>

#define TAKE_TIMEOUT_MS 50
#define TIMEOUT_SLACK_MS 3

using namespace pros;
using namespace pros::c;

namespace suite
{

static void reset_own_notification()
{
    task_notify_clear(task_get_current());
    task_notify_ext(task_get_current(), 0, E_NOTIFY_ACTION_OWRITE, nullptr);
    task_notify_take(true, 0);
    task_notify_clear(task_get_current());
}

static void idle_worker(void *) { task_delay(20); }

static void forever_worker(void *) { task_delay(TIMEOUT_MAX); }

static std::atomic<std::uint32_t> waited_value{0};
static std::atomic<int> waited_result{-1};

static void wait_worker(void *)
{
    waited_value = task_notify_take(true, TIMEOUT_MAX);
    waited_result = 1;
}

void test_notify()
{
    begin("notify");
    task_t self = task_get_current();
    reset_own_notification();

    std::uint32_t r = task_notify(self);
    std::uint32_t taken = task_notify_take(true, 0);
    check(r == 1 && taken == 1, "notify_self_take", "(notify %lu, take %lu)",
          (unsigned long)r, (unsigned long)taken);

    if (supported("notify_null_task"))
    {
        r = task_notify(nullptr);
        taken = task_notify_take(true, 0);
        check(r == 1 && taken == 1, "notify_null_task",
              "(notify %lu, take %lu)", (unsigned long)r, (unsigned long)taken);
    }

    if (supported("notify_ext_null_task"))
    {
        r = task_notify_ext(nullptr, 0, E_NOTIFY_ACTION_INCR, nullptr);
        taken = task_notify_take(true, 0);
        check(r == 1 && taken == 1, "notify_ext_null_task",
              "(notify %lu, take %lu)", (unsigned long)r, (unsigned long)taken);
    }

    task_notify(self);
    task_notify(self);
    task_notify(self);
    std::uint32_t first = task_notify_take(false, 0);
    std::uint32_t second = task_notify_take(true, 0);
    std::uint32_t third = task_notify_take(true, 0);
    check(first == 3 && second == 2 && third == 0,
          "notify_take_decrement_then_clear", "(%lu, %lu, %lu)",
          (unsigned long)first, (unsigned long)second, (unsigned long)third);

    std::uint32_t start = millis();
    taken = task_notify_take(true, TAKE_TIMEOUT_MS);
    std::uint32_t waited = millis() - start;
    check(taken == 0 && waited >= TAKE_TIMEOUT_MS &&
              waited <= TAKE_TIMEOUT_MS + TIMEOUT_SLACK_MS,
          "notify_take_timeout", "(value %lu after %lu ms)",
          (unsigned long)taken, (unsigned long)waited);

    reset_own_notification();
    std::uint32_t prev = 0xdead;
    task_notify_ext(self, 0x5, E_NOTIFY_ACTION_OWRITE, &prev);
    task_notify_ext(self, 0x30, E_NOTIFY_ACTION_BITS, &prev);
    std::uint32_t value = task_notify_take(true, 0);
    check(value == 0x35 && prev == 0x5, "notify_ext_owrite_bits",
          "(value 0x%lx, prev 0x%lx)", (unsigned long)value,
          (unsigned long)prev);

    reset_own_notification();
    task_notify_ext(self, 7, E_NOTIFY_ACTION_OWRITE, nullptr);
    std::uint32_t no_owrite =
        task_notify_ext(self, 9, E_NOTIFY_ACTION_NO_OWRITE, nullptr);
    value = task_notify_take(true, 0);
    check(no_owrite == 0 && value == 7, "notify_ext_no_owrite_pending",
          "(return %lu, value %lu)", (unsigned long)no_owrite,
          (unsigned long)value);
    reset_own_notification();
    no_owrite = task_notify_ext(self, 9, E_NOTIFY_ACTION_NO_OWRITE, nullptr);
    value = task_notify_take(true, 0);
    check(no_owrite == 1 && value == 9, "notify_ext_no_owrite_free",
          "(return %lu, value %lu)", (unsigned long)no_owrite,
          (unsigned long)value);

    reset_own_notification();
    task_notify_ext(self, 123, E_NOTIFY_ACTION_NONE, nullptr);
    bool pending = task_notify_clear(self);
    value = task_notify_take(true, 0);
    check(pending && value == 0, "notify_ext_none_keeps_value",
          "(pending %d, value %lu)", pending, (unsigned long)value);

    reset_own_notification();
    task_notify_ext(self, 5, E_NOTIFY_ACTION_INCR, nullptr);
    task_notify_ext(self, 5, E_NOTIFY_ACTION_INCR, &prev);
    value = task_notify_take(true, 0);
    check(value == 2 && prev == 1, "notify_ext_incr", "(value %lu, prev %lu)",
          (unsigned long)value, (unsigned long)prev);

    reset_own_notification();
    task_notify(self);
    check(task_notify_clear(self), "notify_clear_pending");
    check(!task_notify_clear(self), "notify_clear_nothing_pending");

    if (supported("notify_ext_bad_action"))
    {
        errno = 0;
        std::uint32_t bad =
            task_notify_ext(self, 1, (notify_action_e_t)42, nullptr);
        check(bad == 0 && errno == EINVAL, "notify_ext_bad_action",
              "(return %lu, errno %d)", (unsigned long)bad, errno);
    }

    reset_own_notification();
    waited_result = -1;
    task_t waiter = task_create(wait_worker, nullptr, TASK_PRIORITY_DEFAULT,
                                TASK_STACK_DEPTH_DEFAULT, "waiter");
    task_delay(5);
    task_notify_ext(waiter, 0xabc, E_NOTIFY_ACTION_OWRITE, nullptr);
    task_join(waiter);
    check(waited_result.load() == 1 && waited_value.load() == 0xabc,
          "notify_take_other_task", "(result %d, value 0x%lx)",
          waited_result.load(), (unsigned long)waited_value.load());

    reset_own_notification();
    task_t target = task_create(idle_worker, nullptr, TASK_PRIORITY_DEFAULT,
                                TASK_STACK_DEPTH_DEFAULT, "target");
    task_notify_when_deleting(target, task_get_current(), 0x77,
                              E_NOTIFY_ACTION_OWRITE);
    value = task_notify_take(true, 200);
    check(value == 0x77, "notify_when_deleting_return", "(value 0x%lx)",
          (unsigned long)value);

    reset_own_notification();
    target = task_create(forever_worker, nullptr, TASK_PRIORITY_DEFAULT,
                         TASK_STACK_DEPTH_DEFAULT, "target2");
    task_notify_when_deleting(target, task_get_current(), 0x11,
                              E_NOTIFY_ACTION_OWRITE);
    task_notify_when_deleting(target, task_get_current(), 0x22,
                              E_NOTIFY_ACTION_OWRITE);
    task_delete(target);
    value = task_notify_take(true, 100);
    check(value == 0x22, "notify_when_deleting_resubscribe_replaces",
          "(value 0x%lx)", (unsigned long)value);
    value = task_notify_take(true, 20);
    check(value == 0, "notify_when_deleting_once",
          "(second notification 0x%lx)", (unsigned long)value);

    reset_own_notification();
    task_t subscriber =
        task_create(forever_worker, nullptr, TASK_PRIORITY_DEFAULT,
                    TASK_STACK_DEPTH_DEFAULT, "sub");
    target = task_create(idle_worker, nullptr, TASK_PRIORITY_DEFAULT,
                         TASK_STACK_DEPTH_DEFAULT, "target3");
    task_notify_when_deleting(target, subscriber, 1, E_NOTIFY_ACTION_INCR);
    task_delete(subscriber);
    task_delay(40);
    check(true, "notify_when_deleting_subscriber_gone",
          "(no crash when the subscriber dies first)");
    if (supported("join_self_returns"))
    {
        task_join(task_get_current());
        check(true, "join_self_returns");
    }

    reset_own_notification();
}

static void set_seven(void *param) { *(int *)param = 7; }

void test_task_cpp()
{
    begin("task_cpp");

    std::atomic<int> hits{0};
    pros::Task lambda_task([&] { hits++; });
    lambda_task.join();
    check(hits.load() == 1, "lambda_task");

    std::string captured = "captured";
    std::string seen;
    pros::Task capture_task([captured, &seen] { seen = captured; }, "capture");
    capture_task.join();
    check(seen == "captured", "lambda_by_value_capture", "(\"%s\")",
          seen.c_str());

    pros::Task named([] { pros::delay(5); }, TASK_PRIORITY_DEFAULT + 1,
                     TASK_STACK_DEPTH_DEFAULT, "cpp named");
    check(strcmp(named.get_name(), "cpp named") == 0, "get_name", "(\"%s\")",
          named.get_name());
    check(named.get_priority() == TASK_PRIORITY_DEFAULT + 1, "get_priority",
          "(%lu)", (unsigned long)named.get_priority());
    named.set_priority(TASK_PRIORITY_DEFAULT);
    check(named.get_priority() == TASK_PRIORITY_DEFAULT, "set_priority");
    named.join();

    int param = 0;
    pros::Task fn_task(set_seven, &param, "fn task");
    fn_task.join();
    check(param == 7, "function_pointer_task", "(%d)", param);

    pros::Task current = pros::Task::current();
    check(current.get_name() == pros::c::task_get_name(nullptr), "current");
    check(current.get_state() == pros::E_TASK_STATE_RUNNING, "current_state",
          "(%lu)", (unsigned long)current.get_state());

    std::atomic<std::uint32_t> got{0};
    pros::Task notified([&]
                        { got = pros::Task::notify_take(true, TIMEOUT_MAX); },
                        "cpp notified");
    pros::delay(2);
    notified.notify();
    notified.join();
    check(got.load() == 1, "notify_and_notify_take", "(%lu)",
          (unsigned long)got.load());

    std::uint32_t prev = 0;
    pros::Task ext([&] { got = pros::Task::notify_take(true, TIMEOUT_MAX); },
                   "cpp ext");
    pros::delay(2);
    ext.notify_ext(0x40, pros::E_NOTIFY_ACTION_OWRITE, &prev);
    ext.join();
    check(got.load() == 0x40, "notify_ext", "(0x%lx)",
          (unsigned long)got.load());

    std::atomic<int> spins{0};
    std::atomic<bool> stop{false};
    pros::Task spinner(
        [&]
        {
            while (!stop)
            {
                spins++;
                pros::delay(1);
            }
        });
    pros::delay(10);
    spinner.suspend();
    check(spinner.get_state() == pros::E_TASK_STATE_SUSPENDED, "suspend");
    int frozen = spins.load();
    pros::delay(10);
    check(spins.load() == frozen, "suspended_does_not_run", "(%d then %d)",
          frozen, spins.load());
    spinner.resume();
    pros::delay(10);
    check(spins.load() > frozen, "resume", "(%d then %d)", frozen,
          spins.load());
    stop = true;
    spinner.join();

    std::uint32_t count_before = pros::Task::get_count();
    pros::Task removed([] { pros::delay(TIMEOUT_MAX); }, "cpp remove");
    pros::delay(2);
    removed.remove();
    pros::delay(5);
    check(pros::Task::get_count() == count_before, "remove",
          "(count %lu, want %lu)", (unsigned long)pros::Task::get_count(),
          (unsigned long)count_before);

    pros::task_t raw = pros::Task::create([&] { hits++; }, "create static");
    check(raw != nullptr, "create_returns_handle");
    pros::Task wrapped(raw);
    wrapped.join();
    check(hits.load() == 2, "wrap_handle_join", "(%d)", hits.load());

    pros::Task assigned(pros::c::task_get_current());
    assigned = pros::c::task_get_current();
    check((pros::task_t)assigned == pros::c::task_get_current(),
          "assign_and_convert");

    std::uint32_t now = pros::millis();
    std::uint32_t begin_time = now;
    pros::Task::delay_until(&now, 30);
    check(pros::millis() - begin_time >= 30 &&
              pros::millis() - begin_time <= 32,
          "delay_until", "(%lu ms)",
          (unsigned long)(pros::millis() - begin_time));

    pros::Task cleared([] { pros::delay(TIMEOUT_MAX); }, "cpp clear");
    cleared.notify();
    check(cleared.notify_clear(), "notify_clear");
    cleared.remove();

    std::atomic<int> nested{0};
    pros::Task outer(
        [&]
        {
            pros::Task inner([&] { nested++; }, "inner");
            inner.join();
            nested++;
        },
        "outer");
    outer.join();
    check(nested.load() == 2, "nested_tasks_join", "(%d)", nested.load());
}

} // namespace suite
