/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <atomic>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include "main.h"
#include "pros/apix.h"
#include "pros/link.h"
#include "report.hpp"
#include "v5_apitypes.h"

#define LINK_PORT 3
#define SERIAL_PORT 5
#define EMPTY_PORT 6
#define SETTLE_MS 50
#define WIRE_CAPACITY 1024
#define LINK_OVERHEAD 4
#define FRAME_START 0x33
#define LARGE_FRAME 700
#define PAUSE_MS 40
#define BAUDRATE 9600
#define UNKNOWN_ACTION 99
#define FILE_CYCLES 200
#define FILES_TRIED 64

static std::uint8_t large[WIRE_CAPACITY + 1];
static std::uint8_t received[WIRE_CAPACITY + 1];
static std::atomic<int> late_result{0};

template <typename T>
static void result(const char *name, T value)
{
    int error = errno;
    report::data(name, "%ld errno %d", static_cast<long>(value),
                 value == static_cast<T>(PROS_ERR) ||
                         static_cast<long>(value) < 0
                     ? error
                     : 0);
    errno = 0;
}

static void send_raw(std::initializer_list<std::uint8_t> bytes)
{
    std::uint8_t data[16];
    std::copy(bytes.begin(), bytes.end(), data);
    pros::c::link_transmit_raw(LINK_PORT, data, bytes.size());
}

static void test_link()
{
    using namespace pros::c;
    char text[] = "hello";
    std::uint8_t buffer[16] = {};
    emulator()->plug(LINK_PORT - 1, kDeviceTypeGenericSerial);
    pros::delay(SETTLE_MS);
    errno = 0;
    result("link.transmit_no_link", link_transmit(LINK_PORT, text, 5));
    result("link.receive_no_link", link_receive_raw(LINK_PORT, buffer, 5));
    emulator()->plug(LINK_PORT - 1, kDeviceTypeNoSensor);
    pros::delay(SETTLE_MS);
    result("link.transmit_unconnected", link_transmit(LINK_PORT, text, 5));
    result("link.receive_unconnected", link_receive(LINK_PORT, buffer, 5));
    emulator()->plug(LINK_PORT - 1, kDeviceTypeRadioSensor);
    pros::delay(SETTLE_MS);
    result("link.init", link_init(LINK_PORT, "wire", pros::E_LINK_TX));
    emulator()->plug(LINK_PORT - 1, kDeviceTypeGenericSerial);
    pros::delay(SETTLE_MS);
    report::check(link_connected(LINK_PORT), "link.connected");
    result("link.free", link_raw_transmittable_size(LINK_PORT));
    result("link.transmit_null", link_transmit(LINK_PORT, nullptr, 5));
    result("link.receive_null", link_receive(LINK_PORT, nullptr, 5));

    report::check(link_transmit(LINK_PORT, text, 5) == 5 + LINK_OVERHEAD,
                  "link.transmit");
    result("link.waiting", link_raw_receivable_size(LINK_PORT));
    std::uint8_t raw[9] = {};
    result("link.receive_raw", link_receive_raw(LINK_PORT, raw, 9));
    report::data("link.frame", "%02x %02x %02x %02x %02x %02x %02x %02x %02x",
                 raw[0], raw[1], raw[2], raw[3], raw[4], raw[5], raw[6], raw[7],
                 raw[8]);

    link_transmit(LINK_PORT, text, 5);
    report::check(link_receive(LINK_PORT, buffer, 5) == 5 &&
                      std::memcmp(buffer, text, 5) == 0,
                  "link.round_trip");
    result("link.receive_empty", link_receive(LINK_PORT, buffer, 5));

    link_transmit(LINK_PORT, large, LARGE_FRAME);
    report::check(link_receive(LINK_PORT, received, LARGE_FRAME) ==
                          LARGE_FRAME &&
                      std::memcmp(received, large, LARGE_FRAME) == 0,
                  "link.round_trip_large");
    result("link.transmit_full",
           link_transmit(LINK_PORT, large, WIRE_CAPACITY - LINK_OVERHEAD + 1));
    result("link.transmit_exact",
           link_transmit(LINK_PORT, large, WIRE_CAPACITY - LINK_OVERHEAD));
    result("link.transmit_raw_full", link_transmit_raw(LINK_PORT, text, 1));
    if (report::supported("link.clear_large"))
    {
        report::check(link_clear_receive_buf(LINK_PORT) == WIRE_CAPACITY,
                      "link.clear_large");
    }
    else
    {
        link_receive_raw(LINK_PORT, received, WIRE_CAPACITY);
    }
    result("link.clear_empty", link_clear_receive_buf(LINK_PORT));
    result("link.receive_raw_empty", link_receive_raw(LINK_PORT, buffer, 1));

    link_transmit(LINK_PORT, text, 5);
    result("link.wrong_size", link_receive(LINK_PORT, buffer, 4));
    result("link.wrong_size_left", link_raw_receivable_size(LINK_PORT));
    link_clear_receive_buf(LINK_PORT);
    send_raw({FRAME_START, 1, 0, 'a', 0});
    result("link.wrong_checksum", link_receive(LINK_PORT, buffer, 1));
    send_raw({0, 1, 0, 'a', 0});
    result("link.wrong_start", link_receive(LINK_PORT, buffer, 1));
    result("link.wrong_start_left", link_raw_receivable_size(LINK_PORT));
    link_clear_receive_buf(LINK_PORT);
    send_raw({0});
    link_transmit(LINK_PORT, text, 5);
    result("link.noise", link_receive(LINK_PORT, buffer, 5));
    report::check(link_receive(LINK_PORT, buffer, 5) == 5 &&
                      std::memcmp(buffer, text, 5) == 0,
                  "link.frame_after_noise");
}

static void write_later(void *)
{
    pros::delay(PAUSE_MS);
    char text[] = "late";
    late_result = pros::c::serial_write(
        SERIAL_PORT, reinterpret_cast<std::uint8_t *>(text), 4);
}

static void drain_later(void *)
{
    pros::delay(PAUSE_MS);
    late_result = pros::c::serial_read(SERIAL_PORT, received, WIRE_CAPACITY);
}

static void start(pros::task_fn_t function)
{
    late_result = 0;
    pros::c::task_create(function, nullptr, TASK_PRIORITY_DEFAULT + 1,
                         TASK_STACK_DEPTH_DEFAULT, "later");
}

static void test_serial()
{
    using namespace pros::c;
    emulator()->plug(SERIAL_PORT - 1, kDeviceTypeGenericSerial);
    pros::delay(SETTLE_MS);
    result("serial.enable", serial_enable(SERIAL_PORT));
    result("serial.peek_empty", serial_peek_byte(SERIAL_PORT));
    result("serial.read_empty", serial_read_byte(SERIAL_PORT));
    result("serial.write_byte", serial_write_byte(SERIAL_PORT, 'x'));
    result("serial.peek", serial_peek_byte(SERIAL_PORT));
    result("serial.read", serial_read_byte(SERIAL_PORT));
    serial_write(SERIAL_PORT, large, 10);
    result("serial.waiting", serial_get_read_avail(SERIAL_PORT));
    serial_flush(SERIAL_PORT);
    result("serial.flushed", serial_get_read_avail(SERIAL_PORT));
}

static void test_dev()
{
    using namespace pros::c;
    char buffer[16] = {};
    errno = 0;
    int file = open("/dev/5", O_RDWR);
    report::check(file >= 0, "dev.open");
    report::check(write(file, "hello", 5) == 5, "dev.write");
    result("dev.waiting", fdctl(file, DEVCTL_FIONREAD, nullptr));
    result("dev.free", fdctl(file, DEVCTL_FIONWRITE, nullptr));
    report::check(read(file, buffer, sizeof buffer) == 5 &&
                      std::memcmp(buffer, "hello", 5) == 0,
                  "dev.read");
    result("dev.baudrate", fdctl(file, DEVCTL_SET_BAUDRATE,
                                 reinterpret_cast<void *>(BAUDRATE)));
    emulator_call call = {};
    report::check(emulator()->last("vexDeviceGenericSerialBaudrate", &call) &&
                      call.words[1] == BAUDRATE,
                  "dev.baudrate_sent");
    result("dev.unknown_action", fdctl(file, UNKNOWN_ACTION, nullptr));
    result("dev.seek", lseek(file, 0, SEEK_SET));
    result("dev.isatty", isatty(file));
    struct stat status = {};
    result("dev.fstat", fstat(file, &status));
    report::check(S_ISCHR(status.st_mode), "dev.character_device");

    start(write_later);
    std::uint32_t before = pros::millis();
    report::check(read(file, buffer, sizeof buffer) == 4 &&
                      std::memcmp(buffer, "late", 4) == 0 &&
                      pros::millis() - before >= PAUSE_MS - 2,
                  "dev.read_waits");
    start(drain_later);
    report::check(write(file, large, sizeof large) ==
                      static_cast<int>(sizeof large),
                  "dev.write_waits");
    serial_flush(SERIAL_PORT);
    if (report::supported("dev.read_nothing"))
    {
        report::check(read(file, buffer, 0) == 0, "dev.read_nothing");
    }
    result("dev.write_nothing", write(file, buffer, 0));
    result("dev.close", close(file));

    file = open("/dev/05", O_RDWR | O_NONBLOCK);
    report::check(file >= 0, "dev.open_nonblocking");
    result("dev.nonblocking_read_empty", read(file, buffer, sizeof buffer));
    result("dev.nonblocking_write", write(file, large, sizeof large));
    result("dev.nonblocking_write_full", write(file, large, 1));
    emulator()->plug(SERIAL_PORT - 1, kDeviceTypeMotorSensor);
    pros::delay(SETTLE_MS);
    result("dev.read_wrong_device", read(file, buffer, sizeof buffer));
    result("dev.write_wrong_device", write(file, buffer, 1));
    emulator()->plug(SERIAL_PORT - 1, kDeviceTypeGenericSerial);
    pros::delay(SETTLE_MS);
    serial_flush(SERIAL_PORT);
    close(file);

    std::FILE *stream = std::fopen("/dev/5", "r+");
    report::check(stream != nullptr, "dev.fopen");
    std::setvbuf(stream, nullptr, _IONBF, 0);
    std::fprintf(stream, "value %d\n", 42);
    std::fflush(stream);
    char line[16] = {};
    std::fgets(line, sizeof line, stream);
    report::check(std::strcmp(line, "value 42\n") == 0, "dev.stdio");
    std::fclose(stream);

    result("dev.open_long_name", open("/dev/123", O_RDWR));
    result("dev.open_letters", open("/dev/ab", O_RDWR));
    result("dev.open_port_zero", open("/dev/0", O_RDWR));
    result("dev.open_port_22", open("/dev/22", O_RDWR));
    report::check(open("/dev", O_RDWR) == STDOUT_FILENO, "dev.open_directory");
}

static void test_dev_cycles()
{
    int opened = 0;
    for (int i = 0; i < FILE_CYCLES; i++)
    {
        int file = open("/dev/5", O_RDWR);
        opened += file >= 0 && close(file) == 0;
    }
    report::check(opened == FILE_CYCLES, "dev.reopen", "(%d)", opened);

    if (!report::supported("dev.table_full"))
    {
        return;
    }
    int files[FILES_TRIED];
    int count = 0;
    errno = 0;
    while (count < FILES_TRIED && (files[count] = open("/dev/5", O_RDWR)) >= 0)
    {
        count++;
    }
    bool full = count < FILES_TRIED && errno == ENFILE;
    for (int i = 0; i < count; i++)
    {
        close(files[i]);
    }
    int file = open("/dev/5", O_RDWR);
    report::check(full && file >= 0, "dev.table_full");
    close(file);
}

static void run_tests(void *)
{
    for (std::size_t i = 0; i < sizeof large; i++)
    {
        large[i] = static_cast<std::uint8_t>(i * 7 + 1);
    }
    test_link();
    test_serial();
    test_dev();
    test_dev_cycles();
    report::finish();
}

void initialize()
{
    pros::c::task_create(run_tests, nullptr, TASK_PRIORITY_DEFAULT,
                         TASK_STACK_DEPTH_DEFAULT, "wire tests");
}

void disabled() {}

void competition_initialize() {}

void autonomous() {}

void opcontrol() {}
