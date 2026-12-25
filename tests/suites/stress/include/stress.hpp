/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#pragma once

#include "main.h"
#include "pros/apix.h"

#include <atomic>
#include <cstdarg>
#include <cstddef>
#include <cstdint>

extern "C"
{
void rtos_suspend_all(void);
int32_t rtos_resume_all(void);
size_t xPortGetFreeHeapSize(void);
size_t xPortGetMinimumEverFreeHeapSize(void);
__attribute__((weak)) void *pvPortMalloc(size_t size);
__attribute__((weak)) void vPortFree(void *block);
__attribute__((weak)) void *kmalloc(size_t size);
__attribute__((weak)) void kfree(void *block);
unsigned long uxTaskGetStackHighWaterMark(void *task);
__attribute__((weak)) void vTaskListTasks(char *buffer, size_t length);
__attribute__((weak)) void vTaskList(char *buffer);
pros::task_t task_create_static(pros::task_fn_t function, void *parameters,
                                uint32_t priority, size_t stack_depth,
                                const char *name, uint32_t *stack_buffer,
                                void *task_buffer);
uint32_t register_check(uint32_t seed, uint32_t iterations);
int32_t task_notify_wait(uint32_t bits_to_clear_on_entry,
                         uint32_t bits_to_clear_on_exit, uint32_t *value,
                         uint32_t timeout);
}

namespace stress
{

inline bool reference_kernel() { return pvPortMalloc == nullptr; }

inline void *kernel_allocate(size_t size)
{
    return reference_kernel() ? kmalloc(size) : pvPortMalloc(size);
}

inline void kernel_free(void *block)
{
    reference_kernel() ? kfree(block) : vPortFree(block);
}

using namespace pros;
using namespace pros::c;

constexpr uint32_t STATUS_PERIOD_MS = 10000;
constexpr uint32_t AUDIT_MIN_MS = 5000;
constexpr uint32_t AUDIT_MAX_MS = 9000;
constexpr uint32_t PARK_TIMEOUT_MS = 15000;
constexpr uint32_t PARK_POLL_MS = 2;
constexpr uint32_t STALL_MS = 20000;
constexpr uint32_t LOST_WAKEUP_MS = 3000;

constexpr uint32_t PRIO_WORKER_MIN = 1;
constexpr uint32_t PRIO_WORKER_MAX = 8;
constexpr uint32_t PRIO_CHURN = 9;
constexpr uint32_t PRIO_CHAOS = 10;
constexpr uint32_t PRIO_MONITOR = 11;
constexpr uint32_t PRIO_INHERIT_LOW = 12;
constexpr uint32_t PRIO_INHERIT_MID = 13;
constexpr uint32_t PRIO_INHERIT_HIGH = 14;
constexpr uint32_t PRIO_TIMEOUTS = 14;
constexpr uint32_t PRIO_JITTER = 15;

constexpr uint16_t STACK_SMALL = 0x200;
constexpr uint16_t STACK_WORKER = 0x800;
constexpr uint16_t STACK_LARGE = 0x1000;

constexpr size_t MESSAGE_LENGTH = 120;
constexpr size_t FAILURE_RING = 64;
constexpr size_t MAX_WORKERS = 64;
constexpr size_t MAX_WORKLOADS = 32;

enum worker_flags : uint32_t
{
    CHAOS_NONE = 0,
    CHAOS_SUSPEND = 1u << 0,
    CHAOS_PRIORITY = 1u << 1,
    CHAOS_ABORT = 1u << 2,
    CHAOS_ALL = CHAOS_SUSPEND | CHAOS_PRIORITY | CHAOS_ABORT,
};

struct Workload
{
    const char *name;
    void (*audit)(Workload &);
    std::atomic<uint32_t> ops{0};
    std::atomic<uint32_t> fails{0};
    uint32_t ops_reported = 0;
};

struct Worker;
using worker_fn = void (*)(Worker &);

struct Worker
{
    const char *name;
    Workload *load;
    worker_fn function;
    void *arg;
    pros::task_t task;
    uint32_t flags;
    uint32_t base_priority;
    std::atomic<bool> parked{false};
    std::atomic<uint32_t> progress_ms{0};
    bool stalled = false;
};

class Rng
{
public:
    Rng();
    explicit Rng(uint32_t seed) : state(seed ? seed : 0x6d2b79f5u) {}
    uint32_t next();
    uint32_t below(uint32_t n) { return n ? next() % n : 0; }
    uint32_t range(uint32_t lo, uint32_t hi) { return lo + below(hi - lo + 1); }
    bool chance(uint32_t percent) { return below(100) < percent; }

private:
    uint32_t state;
};

extern std::atomic<bool> g_pause;
extern std::atomic<bool> g_go;
extern uint32_t g_start_ms;
extern uint32_t g_run_seed;
extern uint32_t g_run_seconds;

Workload &workload(const char *name, void (*audit)(Workload &) = nullptr);
Worker &spawn(Workload &load, const char *name, worker_fn function, void *arg,
              uint32_t priority, uint16_t stack, uint32_t flags);
void fail(Workload &load, const char *format, ...)
    __attribute__((format(printf, 2, 3)));
void info(const char *format, ...) __attribute__((format(printf, 1, 2)));
void park(Worker &self);
bool checkpoint(Worker &self);
void spin_us(uint32_t microseconds);
uint32_t elapsed_seconds();

size_t workers(Worker **list);
size_t workloads(Workload **list);

void start_monitor();
void start_chaos();
bool chaos_stop(uint32_t timeout_ms);
void chaos_start();
uint32_t chaos_actions();

void start_sync();
void start_notify();
void start_churn();
void start_cpu();
void start_timing();

void timing_status(char *buffer, size_t length);
void churn_status(char *buffer, size_t length);

} // namespace stress
