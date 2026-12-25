/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>

#include "main.h"
#include "pros/apix.h"
#include "report.hpp"
#include "v5_apitypes.h"

#define NS_PER_US 1000
#define ROUNDS 200
#define PERIODS 100
#define PERIOD_MS 10
#define SETTLE_MS 20
#define DELAY_ERROR_US 200
#define MOTOR_PORT 1
#define IMU_PORT 2
#define HIGH_PRIORITY (TASK_PRIORITY_DEFAULT + 2)

using namespace pros::c;

static std::uint64_t entered_initialize;
static std::atomic<std::uint64_t> woke_at{0};
static pros::mutex_t mutex;
static pros::c::sem_t semaphore;
static pros::c::queue_t queue;

template <typename F>
static void cost(const char *name, F work)
{
    std::uint64_t best = UINT64_MAX;
    for (int batch = 0; batch < 5; batch++)
    {
        std::uint64_t start = pros::micros();
        for (int i = 0; i < ROUNDS; i++)
        {
            work();
        }
        best = std::min(best, pros::micros() - start);
    }
    char full[64];
    std::snprintf(full, sizeof full, "cost.%s", name);
    report::data(full, "%lu", (unsigned long)(best * NS_PER_US / ROUNDS));
}

template <typename F>
static void wake(const char *name, pros::task_fn_t waiter, F signal)
{
    pros::task_t task = task_create(waiter, nullptr, HIGH_PRIORITY,
                                    TASK_STACK_DEPTH_DEFAULT, "waiter");
    std::uint64_t worst = 0;
    for (int i = 0; i < ROUNDS; i++)
    {
        delay(1);
        woke_at = 0;
        std::uint64_t start = pros::micros();
        signal(task);
        worst = std::max(worst, woke_at.load() - start);
    }
    task_delete(task);
    char full[64];
    std::snprintf(full, sizeof full, "wake.%s_us", name);
    report::data(full, "%lu", (unsigned long)worst);
}

static void test_delays()
{
    for (std::uint32_t length : {1, 2, 10, 50})
    {
        delay(1);
        std::uint64_t start = pros::micros();
        delay(length);
        long error = (long)(pros::micros() - start) - (long)length * 1000;
        char name[64];
        std::snprintf(name, sizeof name, "wake.delay_%lu_error_us",
                      (unsigned long)length);
        report::data(name, "%ld", error);
        report::check(std::labs(error) < DELAY_ERROR_US, "timing.delay",
                      "(%ld us off)", error);
    }
    std::uint32_t now = millis();
    task_delay_until(&now, PERIOD_MS);
    std::uint64_t first = pros::micros();
    long worst = 0;
    for (int i = 1; i <= PERIODS; i++)
    {
        task_delay_until(&now, PERIOD_MS);
        long error =
            (long)(pros::micros() - first) - (long)i * PERIOD_MS * 1000;
        worst = std::max(worst, std::labs(error));
    }
    report::data("wake.delay_until_worst_us", "%ld", worst);
    report::check(worst < DELAY_ERROR_US, "timing.delay_until", "(%ld us off)",
                  worst);
}

static void test_wakes()
{
    wake(
        "notify",
        [](void *)
        {
            for (;;)
            {
                task_notify_take(true, TIMEOUT_MAX);
                woke_at = pros::micros();
            }
        },
        [](pros::task_t task) { task_notify(task); });
    semaphore = sem_create(1, 0);
    wake(
        "semaphore",
        [](void *)
        {
            for (;;)
            {
                sem_wait(semaphore, TIMEOUT_MAX);
                woke_at = pros::micros();
            }
        },
        [](pros::task_t) { sem_post(semaphore); });
    queue = queue_create(1, sizeof(int));
    wake(
        "queue",
        [](void *)
        {
            int item;
            for (;;)
            {
                queue_recv(queue, &item, TIMEOUT_MAX);
                woke_at = pros::micros();
            }
        },
        [](pros::task_t)
        {
            int item = 1;
            queue_append(queue, &item, 0);
        });
    wake(
        "resume",
        [](void *)
        {
            for (;;)
            {
                task_suspend(nullptr);
                woke_at = pros::micros();
            }
        },
        [](pros::task_t task) { task_resume(task); });
}

static void test_costs()
{
    emulator()->plug(MOTOR_PORT - 1, kDeviceTypeMotorSensor);
    emulator()->plug(IMU_PORT - 1, kDeviceTypeImuSensor);
    delay(SETTLE_MS);
    adi_port_set_config(1, pros::E_ADI_DIGITAL_IN);
    mutex = mutex_create();
    cost("millis", [] { millis(); });
    cost("micros", [] { pros::micros(); });
    cost("mutex",
         []
         {
             mutex_take(mutex, TIMEOUT_MAX);
             mutex_give(mutex);
         });
    cost("semaphore",
         []
         {
             sem_post(semaphore);
             sem_wait(semaphore, 0);
         });
    cost("queue",
         []
         {
             int item = 1;
             queue_append(queue, &item, 0);
             queue_recv(queue, &item, 0);
         });
    cost("motor_move", [] { motor_move(MOTOR_PORT, 50); });
    cost("motor_move_velocity", [] { motor_move_velocity(MOTOR_PORT, 50); });
    cost("motor_get_position", [] { motor_get_position(MOTOR_PORT); });
    cost("motor_unplugged", [] { motor_get_position(MOTOR_PORT + 10); });
    cost("imu_get_heading", [] { imu_get_heading(IMU_PORT); });
    cost("controller_get_analog",
         []
         {
             controller_get_analog(pros::E_CONTROLLER_MASTER,
                                   pros::E_CONTROLLER_ANALOG_LEFT_Y);
         });
    cost("controller_new_press",
         []
         {
             controller_get_digital_new_press(pros::E_CONTROLLER_MASTER,
                                              pros::E_CONTROLLER_DIGITAL_A);
         });
    cost("adi_digital_read", [] { adi_digital_read(1); });
    cost("competition_get_status", [] { competition_get_status(); });
    cost("battery_get_voltage", [] { battery_get_voltage(); });
    cost("screen_draw_line", [] { screen_draw_line(0, 0, 10, 10); });
    cost("screen_print",
         [] { screen_print(pros::E_TEXT_MEDIUM, 1, "value %d", 42); });
    cost("malloc",
         []
         {
             void *volatile block = std::malloc(64);
             std::free(block);
         });
    cost("task_create_delete",
         []
         {
             pros::task_t task =
                 task_create([](void *) { delay(1000); }, nullptr,
                             TASK_PRIORITY_MIN, TASK_STACK_DEPTH_MIN, "short");
             task_delete(task);
         });
    char text[64];
    cost("snprintf_float",
         [&] { std::snprintf(text, sizeof text, "%.2f", 1.0 / 3); });
    std::uint64_t total = 0;
    for (int i = 0; i < 20; i++)
    {
        delay(5);
        std::uint64_t start = pros::micros();
        std::printf("a line of ordinary output %d\n", i);
        total += pros::micros() - start;
    }
    report::data("cost.printf", "%lu", (unsigned long)(total * NS_PER_US / 20));
}

void initialize() { entered_initialize = pros::micros(); }

void disabled() {}

void competition_initialize() {}

void autonomous() {}

void opcontrol()
{
    std::uint64_t entered = pros::micros();
    report::data("start.initialize_ms", "%lu",
                 (unsigned long)(entered_initialize / 1000));
    report::data("start.opcontrol_ms", "%lu", (unsigned long)(entered / 1000));
    test_delays();
    test_wakes();
    test_costs();
    report::finish();
}
