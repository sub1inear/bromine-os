/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "suite.hpp"

#include "pros/apix.h"

#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <sys/time.h>
#include <unistd.h>

#define DELAY_MS 100
#define DELAY_TOLERANCE_US 1500
#define PERIOD_MS 20
#define PERIODS 10
#define USLEEP_US 5000
#define CLOCK_TOLERANCE_MS 3

extern "C" const char *const _PROS_COMPILE_TIMESTAMP;
extern "C" const int _PROS_COMPILE_TIMESTAMP_INT;
extern "C" const char *const _PROS_COMPILE_DIRECTORY;

int suite_constructor_order[3];
static int constructor_count = 0;
std::uint32_t suite_initialize_millis = 0;

__attribute__((constructor(101))) static void early_constructor()
{
    suite_constructor_order[constructor_count++] = 101;
}

__attribute__((constructor(65535))) static void late_constructor()
{
    suite_constructor_order[constructor_count++] = 65535;
}

struct global_probe
{
    bool constructed = false;
    int scheduler_state_seen = -1;
    global_probe()
    {
        constructed = true;
        scheduler_state_seen = (int)pros::c::millis();
    }
};

static global_probe probe;

namespace suite
{

void test_boot()
{
    begin("boot");
    check(probe.constructed, "global_constructor");
    check(constructor_count >= 2, "constructor_attributes", "(%d ran)",
          constructor_count);
    check(constructor_count < 2 || suite_constructor_order[0] == 101,
          "constructor_priority_order", "(first %d)",
          suite_constructor_order[0]);
    info("initialize_entry_millis", "%lu",
         (unsigned long)suite_initialize_millis);

    check(PROS_VERSION_MAJOR == 4 && PROS_VERSION_MINOR == 2, "version_macros",
          "(%s)", PROS_VERSION_STRING);
#ifdef BROMINE_VERSION_STRING
    info("bromine_version", "%s", BROMINE_VERSION_STRING);
#else
    info("bromine_version", "(not a Bromine kernel)");
#endif

    check(_PROS_COMPILE_TIMESTAMP != nullptr &&
              strlen(_PROS_COMPILE_TIMESTAMP) > 10,
          "compile_timestamp", "(\"%s\")",
          _PROS_COMPILE_TIMESTAMP ? _PROS_COMPILE_TIMESTAMP : "null");
    check(_PROS_COMPILE_TIMESTAMP_INT > 1700000000, "compile_timestamp_int",
          "(%d)", _PROS_COMPILE_TIMESTAMP_INT);
    check(_PROS_COMPILE_DIRECTORY != nullptr &&
              strlen(_PROS_COMPILE_DIRECTORY) > 0,
          "compile_directory", "(\"%s\")",
          _PROS_COMPILE_DIRECTORY ? _PROS_COMPILE_DIRECTORY : "null");

    pros::task_t self = pros::c::task_get_current();
    const char *name = pros::c::task_get_name(self);
    bool in_init = strcmp(name, "User Initialization (PROS)") == 0;
    bool in_terminal = strcmp(name, "suite command") == 0;
    check(in_init || in_terminal, "current_task_name", "(\"%s\")", name);

    static const char *const system_tasks[] = {
        "PROS System Daemon",
        "Serial Daemon (PROS)",
        "PROS Graphics Touch Handler",
    };
    for (const char *task : system_tasks)
    {
        pros::task_t handle = pros::c::task_get_by_name(task);
        check(handle != nullptr, "system_task_exists", "(\"%s\")", task);
    }
    pros::task_t daemon = pros::c::task_get_by_name("PROS System Daemon");
    if (daemon)
    {
        info("system_daemon_priority", "%lu",
             (unsigned long)pros::c::task_get_priority(daemon));
    }
    info("task_count", "%lu", (unsigned long)pros::c::task_get_count());
}

void test_time()
{
    begin("time");

    std::uint32_t m0 = pros::millis();
    std::uint64_t u0 = pros::micros();
    pros::delay(DELAY_MS);
    std::uint64_t elapsed_us = pros::micros() - u0;
    std::uint32_t elapsed_ms = pros::millis() - m0;
    check(elapsed_us + DELAY_TOLERANCE_US >= DELAY_MS * 1000ULL &&
              elapsed_us <= DELAY_MS * 1000ULL + DELAY_TOLERANCE_US,
          "delay_100ms_micros", "(%llu us)", (unsigned long long)elapsed_us);
    check(elapsed_ms >= DELAY_MS && elapsed_ms <= DELAY_MS + 2,
          "delay_100ms_millis", "(%lu ms)", (unsigned long)elapsed_ms);

    std::uint64_t a = pros::micros();
    std::uint64_t b = pros::micros();
    check(b >= a, "micros_monotonic", "(%llu then %llu)", (unsigned long long)a,
          (unsigned long long)b);

    std::uint32_t now = pros::millis();
    std::uint32_t start = now;
    for (int i = 0; i < PERIODS; i++)
    {
        pros::c::task_delay_until(&now, PERIOD_MS);
    }
    std::uint32_t total = pros::millis() - start;
    check(total >= PERIODS * PERIOD_MS && total <= PERIODS * PERIOD_MS + 2,
          "task_delay_until", "(%lu ms for %d x %d)", (unsigned long)total,
          PERIODS, PERIOD_MS);
    check(now == start + PERIODS * PERIOD_MS, "task_delay_until_prev_time",
          "(prev %lu, want %lu)", (unsigned long)now,
          (unsigned long)(start + PERIODS * PERIOD_MS));

    if (supported("task_delay_until_zero_delta"))
    {
        std::uint32_t zero = 0;
        pros::c::task_delay_until(&zero, 0);
        check(zero >= start, "task_delay_until_zero_delta", "(prev %lu)",
              (unsigned long)zero);
    }
    if (supported("task_delay_until_null"))
    {
        pros::c::task_delay_until(nullptr, PERIOD_MS);
        check(true, "task_delay_until_null");
    }

    std::uint32_t before_zero = pros::millis();
    pros::delay(0);
    check(pros::millis() - before_zero <= 1, "delay_zero_yields");

    timespec ts{};
    int r = clock_gettime(CLOCK_MONOTONIC, &ts);
    double mono_ms = ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
    double micros_ms = pros::micros() / 1000.0;
    check(r == 0 && std::fabs(mono_ms - micros_ms) <= CLOCK_TOLERANCE_MS,
          "clock_monotonic", "(%.3f ms vs micros %.3f ms)", mono_ms, micros_ms);
    timespec ts2{};
    clock_gettime(CLOCK_MONOTONIC, &ts2);
    check(ts2.tv_sec > ts.tv_sec ||
              (ts2.tv_sec == ts.tv_sec && ts2.tv_nsec >= ts.tv_nsec),
          "clock_monotonic_order");
    check(ts.tv_nsec >= 0 && ts.tv_nsec < 1000000000L,
          "clock_monotonic_nsec_range", "(%ld)", (long)ts.tv_nsec);

    errno = 0;
    r = clock_gettime(CLOCK_MONOTONIC, nullptr);
    check(r == -1 && errno == EINVAL, "clock_gettime_null",
          "(return %d, errno %d)", r, errno);
    errno = 0;
    r = clock_gettime((clockid_t)99, &ts);
    check(r == -1 && errno == EINVAL, "clock_gettime_bad_clock",
          "(return %d, errno %d)", r, errno);

    timespec real{};
    r = clock_gettime(CLOCK_REALTIME, &real);
    long long expected_real = (long long)_PROS_COMPILE_TIMESTAMP_INT +
                              (long long)(pros::micros() / 1000000ULL);
    check(r == 0 && std::llabs((long long)real.tv_sec - expected_real) <= 1,
          "clock_realtime_from_compile_time", "(return %d, %lld s, want %lld)",
          r, (long long)real.tv_sec, expected_real);

    timeval tv{};
    r = gettimeofday(&tv, nullptr);
    check(r == 0 && tv.tv_usec >= 0 && tv.tv_usec < 1000000 &&
              std::llabs((long long)tv.tv_sec - expected_real) <= 1,
          "gettimeofday", "(%lld s %ld us)", (long long)tv.tv_sec,
          (long)tv.tv_usec);
    time_t t = time(nullptr);
    char text[64];
    strftime(text, sizeof text, "%Y-%m-%d %H:%M:%S", gmtime(&t));
    info("time_now", "(%lld = %s UTC, the compile time plus uptime)",
         (long long)t, text);

    timespec set_to = {2000000000, 500000000};
    r = clock_settime(CLOCK_REALTIME, &set_to);
    clock_gettime(CLOCK_REALTIME, &real);
    check(r == 0 && real.tv_sec == set_to.tv_sec, "clock_settime_realtime",
          "(return %d, now %lld s)", r, (long long)real.tv_sec);
    t = time(nullptr);
    check(t == set_to.tv_sec, "time_after_settime", "(%lld)", (long long)t);
    errno = 0;
    r = clock_settime(CLOCK_MONOTONIC, &set_to);
    check(r == -1 && errno == EINVAL, "clock_settime_monotonic_rejected",
          "(return %d, errno %d)", r, errno);
    timespec bad = {0, 1000000000L};
    errno = 0;
    r = clock_settime(CLOCK_REALTIME, &bad);
    check(r == -1 && errno == EINVAL, "clock_settime_bad_nsec",
          "(return %d, errno %d)", r, errno);

    u0 = pros::micros();
    usleep(USLEEP_US);
    elapsed_us = pros::micros() - u0;
    check(elapsed_us + DELAY_TOLERANCE_US >= USLEEP_US &&
              elapsed_us <= USLEEP_US + DELAY_TOLERANCE_US,
          "usleep", "(%llu us for %d)", (unsigned long long)elapsed_us,
          USLEEP_US);

    m0 = pros::millis();
    unsigned left = sleep(1);
    elapsed_ms = pros::millis() - m0;
    check(elapsed_ms >= 1000 && elapsed_ms <= 1002, "sleep_1s", "(%lu ms)",
          (unsigned long)elapsed_ms);
    info("sleep_return_value", "%u (PROS returns 1)", left);

    u0 = pros::micros();
    usleep(200);
    elapsed_us = pros::micros() - u0;
    check(elapsed_us >= 200 && elapsed_us <= 400, "usleep_short_busy_wait",
          "(%llu us for 200)", (unsigned long long)elapsed_us);

    auto c0 = pros::Clock::now();
    pros::delay(DELAY_MS);
    auto c1 = pros::Clock::now();
    long long clock_ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(c1 - c0).count();
    check(clock_ms >= DELAY_MS && clock_ms <= DELAY_MS + 2, "pros_clock",
          "(%lld ms)", clock_ms);

    auto s0 = std::chrono::steady_clock::now();
    pros::delay(DELAY_MS);
    auto s1 = std::chrono::steady_clock::now();
    long long steady_ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(s1 - s0).count();
    check(steady_ms >= DELAY_MS - 1 && steady_ms <= DELAY_MS + 2,
          "std_steady_clock", "(%lld ms)", steady_ms);

    auto h0 = std::chrono::high_resolution_clock::now();
    pros::delay(DELAY_MS);
    auto h1 = std::chrono::high_resolution_clock::now();
    long long high_us =
        std::chrono::duration_cast<std::chrono::microseconds>(h1 - h0).count();
    check(high_us >= DELAY_MS * 1000 - DELAY_TOLERANCE_US &&
              high_us <= DELAY_MS * 1000 + DELAY_TOLERANCE_US,
          "std_high_resolution_clock", "(%lld us)", high_us);

    std::uint64_t spin_start = pros::micros();
    std::uint32_t spin_ms = pros::millis();
    while (pros::millis() - spin_ms < 50)
    {
    }
    std::uint64_t spun = pros::micros() - spin_start;
    check(spun >= 49000 && spun <= 51000, "millis_tracks_micros",
          "(50 ms of millis = %llu us)", (unsigned long long)spun);
}

} // namespace suite
