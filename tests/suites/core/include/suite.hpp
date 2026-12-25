/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#pragma once

#include "main.h"
#include "pros/apix.h"
#include "pros/serial.h"
#include "pros/serial.hpp"
#include "pros/version.h"

#include <cstdarg>
#include <cstdint>
#include <mutex>

#define SUITE_SCREEN_LINES 12
#define SUITE_TEXT_MAX 160

namespace suite
{

using section_fn = void (*)();

struct section
{
    const char *name;
    section_fn run;
    const char *about;
};

void begin(const char *name);
bool check(bool ok, const char *name, const char *fmt = nullptr, ...)
    __attribute__((format(printf, 3, 4)));
void note(const char *name, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));
void info(const char *name, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));
void skip(const char *name, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));
bool check_error(std::int32_t result, int expected_errno, const char *name);
bool check_error_f(double result, int expected_errno, const char *name);
bool check_near(double value, double expected, double tolerance,
                const char *name);
bool check_range(double value, double low, double high, const char *name);

bool supported(const char *name);
bool is_bromine();

bool wait_for(bool (*condition)(), std::uint32_t timeout_ms);
std::uint32_t first_empty_port();
bool second_empty_port(std::uint8_t *first, std::uint8_t *second);

void run_all();

void test_boot();
void test_time();
void test_tasks();
void test_notify();
void test_task_cpp();
void test_sync();
void test_sync_cpp();
void test_fpu();
void test_libc();
void test_cpp();
void test_c_api();
void test_vfs();
void test_serial();
void test_usd();
void test_registry();
void test_smart_ports();
void test_devices_cpp();
void test_adi();
void test_adi_cpp();
void test_system();
void test_screen();

} // namespace suite

extern "C" int suite_c_api(char *detail, std::size_t size);
