/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "stress.hpp"

#include "report.hpp"

#include <cstdio>
#include <cstring>
#include <malloc.h>

using namespace pros::c;

namespace stress
{

std::atomic<bool> g_pause{false};
std::atomic<bool> g_go{false};
uint32_t g_start_ms = 0;
uint32_t g_run_seed = 0;
uint32_t g_run_seconds = 0;

namespace
{

constexpr uint32_t MONITOR_POLL_MS = 200;
constexpr uint32_t GO_POLL_MS = 10;
constexpr uint32_t AUDIT_SETTLE_MS = 250;
constexpr int32_t KERNEL_HEAP_TOLERANCE = 1024;
constexpr int32_t NEWLIB_HEAP_TOLERANCE = 16 * 1024;
constexpr uint32_t CHAOS_HELD_MAX = 8;
constexpr uint32_t CHAOS_SUSPEND_MAX_MS = 200;
constexpr uint32_t CHAOS_BURST_MAX_US = 800;
constexpr uint32_t CHAOS_FLIPS_MAX = 20;
constexpr uint32_t CHAOS_GAP_MAX_MS = 5;
constexpr size_t TASK_LIST_LENGTH = 6144;
constexpr size_t NAME_LENGTH = 24;
constexpr uint32_t SCREEN_WIDTH = 480;
constexpr uint32_t SCREEN_HEIGHT = 240;
constexpr uint32_t COLOR_PASS = 0x0000c000;
constexpr uint32_t COLOR_FAIL = 0x00e00000;
constexpr uint32_t COLOR_TEXT = 0x00ffffff;
constexpr uint32_t COLOR_BACK = 0x00000000;
constexpr uint32_t MS_PER_S = 1000;
constexpr uint32_t BYTES_PER_KIB = 1024;
constexpr int16_t HEARTBEAT_LINE = 6;

struct FailureEntry
{
    std::atomic<bool> ready{false};
    uint32_t ms;
    Workload *load;
    char text[MESSAGE_LENGTH];
};

FailureEntry failure_ring[FAILURE_RING];
std::atomic<uint32_t> failure_next{0};
std::atomic<uint32_t> failure_total{0};
uint32_t failure_printed = 0;

Workload workload_table[MAX_WORKLOADS];
std::atomic<size_t> workload_count{0};
Worker worker_table[MAX_WORKERS];
char worker_names[MAX_WORKERS][NAME_LENGTH];
std::atomic<size_t> worker_count{0};

Workload *audit_load;
uint32_t audits_done = 0;
uint32_t audits_clean = 0;
uint32_t stall_total = 0;
bool baseline_set = false;
uint32_t baseline_tasks = 0;
size_t baseline_kernel_free = 0;
size_t baseline_newlib_used = 0;
char task_list[TASK_LIST_LENGTH];

std::atomic<bool> chaos_running{false};
std::atomic<uint32_t> chaos_request{0};
std::atomic<uint32_t> chaos_ack{0};
std::atomic<uint32_t> chaos_count{0};

const char *state_name(uint32_t state)
{
    switch (state)
    {
    case E_TASK_STATE_RUNNING:
        return "running";
    case E_TASK_STATE_READY:
        return "ready";
    case E_TASK_STATE_BLOCKED:
        return "blocked";
    case E_TASK_STATE_SUSPENDED:
        return "suspended";
    case E_TASK_STATE_DELETED:
        return "deleted";
    default:
        return "invalid";
    }
}

void worker_trampoline(void *parameters)
{
    Worker &self = *static_cast<Worker *>(parameters);
    while (!g_go.load())
    {
        delay(GO_POLL_MS);
    }
    self.progress_ms.store(millis());
    self.function(self);
    fail(*self.load, "worker %s returned", self.name);
    self.parked.store(true);
    while (true)
    {
        delay(MS_PER_S);
    }
}

void print_task_list()
{
    if (!reference_kernel())
    {
        vTaskListTasks(task_list, sizeof task_list);
    }
    else
    {
        vTaskList(task_list);
    }
    printf("Tasks (name, state, priority, stack free words, number):\n%s",
           task_list);
}

void flush_failures()
{
    uint32_t claimed = failure_next.load();
    uint32_t limit = claimed < FAILURE_RING ? claimed : FAILURE_RING;
    while (failure_printed < limit &&
           failure_ring[failure_printed].ready.load(std::memory_order_acquire))
    {
        FailureEntry &entry = failure_ring[failure_printed];
        printf("FAIL  [%6lu ms] %s: %s\n", (unsigned long)entry.ms,
               entry.load->name, entry.text);
        failure_printed++;
        if (failure_printed == FAILURE_RING)
        {
            printf("FAIL  (ring full, further failures are only counted)\n");
        }
    }
}

void check_stalls()
{
    if (g_pause.load())
    {
        return;
    }
    uint32_t now = millis();
    size_t count = worker_count.load();
    for (size_t k = 0; k < count; k++)
    {
        Worker &w = worker_table[k];
        uint32_t quiet = now - w.progress_ms.load();
        if (!w.stalled && quiet > STALL_MS)
        {
            w.stalled = true;
            stall_total++;
            printf("STALL %s (%s): no progress for %lu ms, state %s, priority "
                   "%lu\n",
                   w.name, w.load->name, (unsigned long)quiet,
                   state_name(task_get_state(w.task)),
                   (unsigned long)task_get_priority(w.task));
        }
        else if (w.stalled && quiet < STALL_MS)
        {
            w.stalled = false;
            printf("INFO  %s recovered from a stall\n", w.name);
        }
    }
}

void draw_screen(const char *verdict, bool ok)
{
    pros::c::screen_set_pen(COLOR_BACK);
    pros::c::screen_fill_rect(0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1);
    pros::c::screen_set_pen(COLOR_TEXT);
    pros::c::screen_print(pros::E_TEXT_MEDIUM, 0,
                          "Scheduler stress  seed 0x%08lx",
                          (unsigned long)g_run_seed);
    pros::c::screen_print(pros::E_TEXT_MEDIUM, 1, "Elapsed %lu / %lu s",
                          (unsigned long)elapsed_seconds(),
                          (unsigned long)g_run_seconds);
    pros::c::screen_set_pen(ok ? COLOR_PASS : COLOR_FAIL);
    pros::c::screen_print(pros::E_TEXT_MEDIUM, 2, "%s", verdict);
    pros::c::screen_set_pen(COLOR_TEXT);
    pros::c::screen_print(
        pros::E_TEXT_MEDIUM, 3, "Failures %lu  stalls %lu  audits %lu/%lu",
        (unsigned long)failure_total.load(), (unsigned long)stall_total,
        (unsigned long)audits_clean, (unsigned long)audits_done);
    pros::c::screen_print(
        pros::E_TEXT_MEDIUM, 4, "Tasks %lu  kernel heap free %lu KiB",
        (unsigned long)task_get_count(),
        (unsigned long)(xPortGetFreeHeapSize() / BYTES_PER_KIB));
    if (failure_printed > 0)
    {
        pros::c::screen_set_pen(COLOR_FAIL);
        pros::c::screen_print(pros::E_TEXT_SMALL, 10, "%s: %.60s",
                              failure_ring[0].load->name, failure_ring[0].text);
    }
}

void print_status()
{
    struct mallinfo mi = mallinfo();
    printf("[%5lu s] %lu failures, %lu stalls, %lu/%lu audits clean | tasks "
           "%lu, kernel heap %lu KiB free "
           "(min %lu), newlib %lu KiB used | chaos %lu actions\n",
           (unsigned long)elapsed_seconds(),
           (unsigned long)failure_total.load(), (unsigned long)stall_total,
           (unsigned long)audits_clean, (unsigned long)audits_done,
           (unsigned long)task_get_count(),
           (unsigned long)(xPortGetFreeHeapSize() / BYTES_PER_KIB),
           (unsigned long)(xPortGetMinimumEverFreeHeapSize() / BYTES_PER_KIB),
           (unsigned long)(mi.uordblks / BYTES_PER_KIB),
           (unsigned long)chaos_count.load());
    printf("  ops:");
    size_t count = workload_count.load();
    for (size_t k = 0; k < count; k++)
    {
        Workload &w = workload_table[k];
        uint32_t ops = w.ops.load();
        printf(" %s %lu%s", w.name, (unsigned long)(ops - w.ops_reported),
               w.fails.load() ? "(F)" : "");
        w.ops_reported = ops;
    }
    printf("\n");
    char line[256];
    timing_status(line, sizeof line);
    printf("  timing: %s\n", line);
    churn_status(line, sizeof line);
    printf("  churn: %s\n", line);
    bool ok = failure_total.load() == 0 && stall_total == 0;
    draw_screen(ok ? "RUNNING, no problems so far" : "RUNNING, PROBLEMS FOUND",
                ok);
}

bool all_parked(uint32_t timeout_ms)
{
    uint32_t start = millis();
    while (millis() - start < timeout_ms)
    {
        bool done = true;
        size_t count = worker_count.load();
        for (size_t k = 0; k < count && done; k++)
        {
            done = worker_table[k].parked.load();
        }
        if (done)
        {
            return true;
        }
        delay(PARK_POLL_MS * 5);
    }
    return false;
}

void run_audit()
{
    audits_done++;
    uint32_t start = millis();
    uint32_t failures_before = failure_total.load();
    if (!chaos_stop(PARK_TIMEOUT_MS))
    {
        fail(*audit_load, "chaos task did not stop within %lu ms",
             (unsigned long)PARK_TIMEOUT_MS);
    }
    g_pause.store(true);
    if (!all_parked(PARK_TIMEOUT_MS))
    {
        size_t count = worker_count.load();
        for (size_t k = 0; k < count; k++)
        {
            Worker &w = worker_table[k];
            if (!w.parked.load())
            {
                fail(*audit_load,
                     "%s (%s) did not park within %lu ms: state %s, priority "
                     "%lu",
                     w.name, w.load->name, (unsigned long)PARK_TIMEOUT_MS,
                     state_name(task_get_state(w.task)),
                     (unsigned long)task_get_priority(w.task));
            }
        }
        flush_failures();
        print_task_list();
        g_pause.store(false);
        chaos_start();
        return;
    }
    delay(AUDIT_SETTLE_MS);

    size_t count = workload_count.load();
    for (size_t k = 0; k < count; k++)
    {
        Workload &w = workload_table[k];
        if (w.audit)
        {
            w.audit(w);
        }
    }

    uint32_t tasks = task_get_count();
    size_t kernel_free = xPortGetFreeHeapSize();
    size_t newlib_used = mallinfo().uordblks;
    if (!baseline_set)
    {
        baseline_set = true;
        baseline_tasks = tasks;
        baseline_kernel_free = kernel_free;
        baseline_newlib_used = newlib_used;
        printf("INFO  audit baseline: %lu tasks, kernel heap %lu bytes free, "
               "newlib %lu bytes used\n",
               (unsigned long)tasks, (unsigned long)kernel_free,
               (unsigned long)newlib_used);
        print_task_list();
    }
    else
    {
        int32_t kernel_delta =
            (int32_t)baseline_kernel_free - (int32_t)kernel_free;
        int32_t newlib_delta =
            (int32_t)newlib_used - (int32_t)baseline_newlib_used;
        if (tasks != baseline_tasks)
        {
            fail(*audit_load, "%lu tasks exist while quiet, baseline %lu",
                 (unsigned long)tasks, (unsigned long)baseline_tasks);
            flush_failures();
            print_task_list();
        }
        if (kernel_delta > KERNEL_HEAP_TOLERANCE)
        {
            fail(*audit_load, "kernel heap lost %ld bytes since the baseline",
                 (long)kernel_delta);
        }
        if (newlib_delta > NEWLIB_HEAP_TOLERANCE)
        {
            fail(*audit_load, "newlib heap grew %ld bytes since the baseline",
                 (long)newlib_delta);
        }
        printf("INFO  audit %lu: kernel heap delta %ld bytes, newlib delta %ld "
               "bytes\n",
               (unsigned long)audits_done, (long)kernel_delta,
               (long)newlib_delta);
    }

    for (size_t k = 0; k < worker_count.load(); k++)
    {
        worker_table[k].progress_ms.store(millis());
    }
    g_pause.store(false);
    chaos_start();
    flush_failures();
    bool clean = failure_total.load() == failures_before;
    if (clean)
    {
        audits_clean++;
    }
    printf("AUDIT %lu %s in %lu ms\n", (unsigned long)audits_done,
           clean ? "clean" : "FOUND PROBLEMS",
           (unsigned long)(millis() - start));
}

void print_summary()
{
    flush_failures();
    bool ok = failure_total.load() == 0 && stall_total == 0;
    printf("==== SUMMARY after %lu s: %s, %lu failures, %lu stalls, %lu/%lu "
           "audits clean ====\n",
           (unsigned long)elapsed_seconds(), ok ? "PASS" : "FAIL",
           (unsigned long)failure_total.load(), (unsigned long)stall_total,
           (unsigned long)audits_clean, (unsigned long)audits_done);
    size_t count = workload_count.load();
    for (size_t k = 0; k < count; k++)
    {
        Workload &w = workload_table[k];
        printf("  %-14s %10lu ops %6lu failures\n", w.name,
               (unsigned long)w.ops.load(), (unsigned long)w.fails.load());
    }
    char line[256];
    timing_status(line, sizeof line);
    printf("  timing: %s\n", line);
    churn_status(line, sizeof line);
    printf("  churn: %s\n", line);
    print_task_list();
    printf("==== END SUMMARY ====\n");
    draw_screen(ok ? "PASS (still running)" : "FAIL (still running)", ok);
}

void report_results()
{
    bool stopped = chaos_stop(PARK_TIMEOUT_MS);
    g_pause.store(true);
    stopped = all_parked(PARK_TIMEOUT_MS) && stopped;
    print_summary();
    report::check(stopped, "stress.workers_park");
    size_t count = workload_count.load();
    for (size_t k = 0; k < count; k++)
    {
        Workload &w = workload_table[k];
        char name[NAME_LENGTH * 2];
        snprintf(name, sizeof name, "stress.%s", w.name);
        for (char &c : name)
        {
            c = c == ' ' ? '_' : c;
        }
        bool active = &w == audit_load || w.ops.load() > 0;
        report::check(w.fails.load() == 0 && active, name, "(%lu failures)",
                      (unsigned long)w.fails.load());
    }
    report::check(stall_total == 0, "stress.no_stalls", "(%lu)",
                  (unsigned long)stall_total);
    report::check(audits_clean == audits_done && audits_done > 1,
                  "stress.audits_clean", "(%lu of %lu)",
                  (unsigned long)audits_clean, (unsigned long)audits_done);
    for (uint32_t k = 0; k < failure_printed; k++)
    {
        report::data("failure", "[%lu ms] %s: %s",
                     (unsigned long)failure_ring[k].ms,
                     failure_ring[k].load->name, failure_ring[k].text);
    }
    report::finish();
}

void monitor_task(void *)
{
    while (!g_go.load())
    {
        delay(GO_POLL_MS);
    }
    Rng rng;
    uint32_t next_status = g_start_ms + STATUS_PERIOD_MS;
    uint32_t next_audit = g_start_ms + rng.range(AUDIT_MIN_MS, AUDIT_MAX_MS);
    uint32_t next_summary = g_start_ms + g_run_seconds * MS_PER_S;
    uint32_t next_beat = g_start_ms + MS_PER_S;
    while (true)
    {
        delay(MONITOR_POLL_MS);
        flush_failures();
        check_stalls();
        uint32_t now = millis();
        if ((int32_t)(now - next_beat) >= 0)
        {
            next_beat = now + MS_PER_S;
            pros::c::screen_print(pros::E_TEXT_MEDIUM, HEARTBEAT_LINE,
                                  "Heartbeat %lu s, %lu tasks      ",
                                  (unsigned long)elapsed_seconds(),
                                  (unsigned long)task_get_count());
            if (elapsed_seconds() <= STATUS_PERIOD_MS / MS_PER_S)
            {
                printf("INFO  heartbeat %lu s, %lu tasks\n",
                       (unsigned long)elapsed_seconds(),
                       (unsigned long)task_get_count());
            }
        }
        if ((int32_t)(now - next_status) >= 0)
        {
            print_status();
            next_status = now + STATUS_PERIOD_MS;
        }
        if ((int32_t)(now - next_audit) >= 0)
        {
            run_audit();
            next_audit = millis() + rng.range(AUDIT_MIN_MS, AUDIT_MAX_MS);
        }
        if ((int32_t)(now - next_summary) >= 0)
        {
            run_audit();
            report_results();
        }
    }
}

struct Held
{
    Worker *worker;
    uint32_t until;
};

Held chaos_held[CHAOS_HELD_MAX];

Worker *pick_worker(Rng &rng, uint32_t flag)
{
    size_t count = worker_count.load();
    size_t eligible = 0;
    for (size_t k = 0; k < count; k++)
    {
        eligible += (worker_table[k].flags & flag) != 0;
    }
    if (eligible == 0)
    {
        return nullptr;
    }
    size_t pick = rng.below(eligible);
    for (size_t k = 0; k < count; k++)
    {
        if (worker_table[k].flags & flag)
        {
            if (pick-- == 0)
            {
                return &worker_table[k];
            }
        }
    }
    return nullptr;
}

bool is_held(Worker *w)
{
    for (auto &h : chaos_held)
    {
        if (h.worker == w)
        {
            return true;
        }
    }
    return false;
}

void release_expired(bool all)
{
    uint32_t now = millis();
    for (auto &h : chaos_held)
    {
        if (h.worker && (all || (int32_t)(now - h.until) >= 0))
        {
            task_resume(h.worker->task);
            h.worker = nullptr;
        }
    }
}

void restore_priorities()
{
    size_t count = worker_count.load();
    for (size_t k = 0; k < count; k++)
    {
        Worker &w = worker_table[k];
        if (w.flags & CHAOS_PRIORITY)
        {
            task_set_priority(w.task, w.base_priority);
        }
    }
}

void chaos_task(void *)
{
    Rng rng;
    while (true)
    {
        if (!chaos_running.load())
        {
            release_expired(true);
            restore_priorities();
            chaos_ack.store(chaos_request.load());
            delay(PARK_POLL_MS);
            continue;
        }
        release_expired(false);
        uint32_t roll = rng.below(100);
        if (roll < 30)
        {
            Worker *w = pick_worker(rng, CHAOS_SUSPEND);
            if (w && !is_held(w))
            {
                for (auto &h : chaos_held)
                {
                    if (!h.worker)
                    {
                        task_suspend(w->task);
                        h.worker = w;
                        h.until = millis() + rng.range(1, CHAOS_SUSPEND_MAX_MS);
                        break;
                    }
                }
            }
        }
        else if (roll < 55)
        {
            Worker *w = pick_worker(rng, CHAOS_PRIORITY);
            if (w)
            {
                task_set_priority(w->task,
                                  rng.range(PRIO_WORKER_MIN, PRIO_WORKER_MAX));
            }
        }
        else if (roll < 75)
        {
            Worker *w = pick_worker(rng, CHAOS_ABORT);
            if (w)
            {
                task_abort_delay(w->task);
            }
        }
        else if (roll < 87)
        {
            rtos_suspend_all();
            spin_us(rng.range(10, CHAOS_BURST_MAX_US));
            rtos_resume_all();
        }
        else if (roll < 95)
        {
            Worker *w = pick_worker(rng, CHAOS_PRIORITY);
            if (w)
            {
                uint32_t flips = rng.range(1, CHAOS_FLIPS_MAX);
                for (uint32_t k = 0; k < flips; k++)
                {
                    task_set_priority(
                        w->task, rng.range(PRIO_WORKER_MIN, PRIO_WORKER_MAX));
                }
            }
        }
        else
        {
            release_expired(true);
        }
        chaos_count.fetch_add(1);
        delay(rng.below(CHAOS_GAP_MAX_MS + 1));
    }
}

} // namespace

uint32_t Rng::next()
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

Rng::Rng()
    : Rng((uint32_t)micros() ^
          ((uint32_t)(uintptr_t)task_get_current() * 0x9e3779b9u) ^ g_run_seed)
{
    for (int k = 0; k < 4; k++)
    {
        next();
    }
}

Workload &workload(const char *name, void (*audit)(Workload &))
{
    size_t index = workload_count.fetch_add(1);
    Workload &w = workload_table[index];
    w.name = name;
    w.audit = audit;
    return w;
}

Worker &spawn(Workload &load, const char *name, worker_fn function, void *arg,
              uint32_t priority, uint16_t stack, uint32_t flags)
{
    size_t index = worker_count.load();
    Worker &w = worker_table[index];
    snprintf(worker_names[index], NAME_LENGTH, "%s", name);
    w.name = worker_names[index];
    w.load = &load;
    w.function = function;
    w.arg = arg;
    w.flags = flags;
    w.base_priority = priority;
    w.progress_ms.store(millis());
    w.task = task_create(worker_trampoline, &w, priority, stack, w.name);
    if (w.task == nullptr)
    {
        printf("FAIL  could not create worker %s\n", name);
        return w;
    }
    worker_count.store(index + 1);
    return w;
}

void fail(Workload &load, const char *format, ...)
{
    load.fails.fetch_add(1);
    failure_total.fetch_add(1);
    uint32_t index = failure_next.fetch_add(1);
    if (index >= FAILURE_RING)
    {
        return;
    }
    FailureEntry &entry = failure_ring[index];
    entry.ms = millis();
    entry.load = &load;
    va_list args;
    va_start(args, format);
    vsnprintf(entry.text, sizeof entry.text, format, args);
    va_end(args);
    entry.ready.store(true, std::memory_order_release);
}

void info(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    printf("INFO  ");
    vprintf(format, args);
    printf("\n");
    va_end(args);
}

void park(Worker &self)
{
    self.parked.store(true);
    while (g_pause.load())
    {
        delay(PARK_POLL_MS);
    }
    self.parked.store(false);
    self.progress_ms.store(millis());
}

bool checkpoint(Worker &self)
{
    self.progress_ms.store(millis());
    if (!g_pause.load())
    {
        return false;
    }
    park(self);
    return true;
}

void spin_us(uint32_t microseconds)
{
    uint64_t end = micros() + microseconds;
    while (micros() < end)
    {
    }
}

uint32_t elapsed_seconds() { return (millis() - g_start_ms) / MS_PER_S; }

size_t workers(Worker **list)
{
    *list = worker_table;
    return worker_count.load();
}

size_t workloads(Workload **list)
{
    *list = workload_table;
    return workload_count.load();
}

void start_monitor()
{
    audit_load = &workload("audit");
    task_create(monitor_task, nullptr, PRIO_MONITOR, STACK_LARGE,
                "stress monitor");
}

void start_chaos()
{
    task_create(chaos_task, nullptr, PRIO_CHAOS, STACK_WORKER, "stress chaos");
}

bool chaos_stop(uint32_t timeout_ms)
{
    uint32_t request = chaos_request.fetch_add(1) + 1;
    chaos_running.store(false);
    uint32_t start = millis();
    while (chaos_ack.load() != request)
    {
        if (millis() - start > timeout_ms)
        {
            return false;
        }
        delay(PARK_POLL_MS);
    }
    return true;
}

void chaos_start() { chaos_running.store(true); }

uint32_t chaos_actions() { return chaos_count.load(); }

} // namespace stress
