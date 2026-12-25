/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <atomic>
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>

#include "main.h"
#include "pros/apix.h"
#include "report.hpp"
#include "system.hpp"

#define INPUT_WAIT_MS 60
#define ABSENT_MS 300
#define LINE_LENGTH 64
#define COMMAND_WAIT_MS 100
#define STREAMS_TRIED 17
#define WRITES_TRIED 2000
#define STREAM_ID 0x31747374
#define SECOND_STREAM_ID 0x32747374

static std::atomic<int> lines_written{0};
static std::atomic<bool> writer_stop{false};
static std::atomic<bool> writer_done{false};
static char received[LINE_LENGTH];
static std::atomic<int> received_length{0};

static void read_line(void *)
{
    int length = read(STDIN_FILENO, received, sizeof received - 1);
    received[length < 0 ? 0 : length] = '\0';
    received_length = length;
}

static bool input_reads(const char *sent, std::size_t size, const char *want)
{
    received_length = 0;
    received[0] = '\0';
    pros::task_t reader =
        pros::c::task_create(read_line, nullptr, TASK_PRIORITY_DEFAULT,
                             TASK_STACK_DEPTH_DEFAULT, "reader");
    pros::delay(2);
    emulator()->serial_input(sent, size);
    pros::delay(INPUT_WAIT_MS);
    bool finished = received_length != 0;
    if (!finished)
    {
        emulator()->serial_input("\n", 1);
        pros::c::task_join(reader);
    }
    bool ok = finished && std::strcmp(received, want) == 0;
    if (!ok)
    {
        std::printf("wrong input: sent %s got %s\n", sent, received);
    }
    return ok;
}

static void write_lines(void *)
{
    while (!writer_stop)
    {
        std::printf("line %d of the absent host test\n", lines_written.load());
        lines_written++;
    }
    writer_done = true;
}

static void test_input()
{
    report::check(input_reads("hello\n", 6, "hello\n"), "system.read_line");
    report::check(input_reads("p\n", 2, "p\n"), "system.read_prefix_start");
    report::check(input_reads("pRx\n", 4, "pRx\n"),
                  "system.read_unknown_command");
    report::check(input_reads("pq\n", 3, "pq\n"), "system.read_broken_prefix");
    report::check(input_reads("pRahi\n", 6, "hi\n"),
                  "system.command_removed_from_input");
}

static void test_commands()
{
    std::printf("BEFORE_COMMANDS\n");
    pros::delay(COMMAND_WAIT_MS);
    int stream = open("/ser/tst1", 1);
    report::check(stream >= 0, "system.open_custom_stream");
    write(stream, "STREAM_OFF\n", 11);
    const char enable[] = {'p', 'R', 'e', 't', 's', 't', '1'};
    emulator()->serial_input(enable, sizeof enable);
    pros::delay(COMMAND_WAIT_MS);
    write(stream, "STREAM_ON\n", 10);
    const char disable[] = {'p', 'R', 'd', 't', 's', 't', '1'};
    emulator()->serial_input(disable, sizeof disable);
    pros::delay(COMMAND_WAIT_MS);
    write(stream, "STREAM_OFF_AGAIN\n", 17);
    close(stream);
}

static void test_streams()
{
    int file = open("/ser", O_WRONLY);
    report::check(file == STDOUT_FILENO, "system.open_serial_root");
    int accepted = 0;
    errno = 0;
    for (std::uintptr_t id = 1; id <= STREAMS_TRIED; id++)
    {
        accepted += pros::c::serctl(SERCTL_ACTIVATE,
                                    reinterpret_cast<void *>(id)) != PROS_ERR;
    }
    report::data("system.streams_accepted", "%d, errno %d", accepted, errno);
    for (std::uintptr_t id = 1; id <= STREAMS_TRIED; id++)
    {
        pros::c::serctl(SERCTL_DEACTIVATE, reinterpret_cast<void *>(id));
    }
}

static void test_absent_host()
{
    pros::delay(COMMAND_WAIT_MS);
    emulator()->serial_attached(false);
    pros::c::serctl(SERCTL_ACTIVATE, (void *)SECOND_STREAM_ID);
    int file = open("/ser/tst2", O_WRONLY);
    pros::c::fdctl(file, SERCTL_NOBLKWRITE, nullptr);
    int writes = 0;
    errno = 0;
    while (writes < WRITES_TRIED && write(file, "filler\n", 7) == 7)
    {
        writes++;
    }
    report::check(writes < WRITES_TRIED && errno == EIO,
                  "serial.nonblocking_write_fails_when_full",
                  "(%d writes, errno %d)", writes, errno);
    pros::task_t writer =
        pros::c::task_create(write_lines, nullptr, TASK_PRIORITY_DEFAULT - 1,
                             TASK_STACK_DEPTH_DEFAULT, "writer");
    pros::delay(ABSENT_MS);
    int written = lines_written;
    std::uint32_t start = pros::millis();
    pros::delay(ABSENT_MS);
    report::check(pros::millis() - start == ABSENT_MS,
                  "system.tasks_run_without_host");
    report::check(lines_written == written, "system.writer_waits_without_host",
                  "(%d then %d lines)", written, lines_written.load());
    errno = 0;
    report::check(write(file, "x", 1) == -1 && errno == EACCES,
                  "serial.nonblocking_write_fails_when_locked", "(errno %d)",
                  errno);
    pros::c::fdctl(file, SERCTL_BLKWRITE, nullptr);
    pros::c::serctl(SERCTL_DEACTIVATE, (void *)SECOND_STREAM_ID);
    close(file);
    emulator()->serial_attached(true);
    pros::delay(ABSENT_MS);
    report::check(lines_written > written, "system.writer_resumes_with_host",
                  "(%d then %d lines)", written, lines_written.load());
    writer_stop = true;
    pros::c::task_join(writer);
    report::check(writer_done, "system.writer_finishes");
    std::printf("LAST_LINE %d\n", lines_written.load() - 1);
    pros::delay(ABSENT_MS);
}

void test_serial()
{
    test_input();
    test_commands();
    test_streams();
    test_absent_host();
}
