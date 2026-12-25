/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "suite.hpp"

#include "pros/apix.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

#define PATH_LENGTH 64

#define STREAM_ID(a, b, c, d)                                                  \
    ((uint32_t)(a) | ((uint32_t)(b) << 8) | ((uint32_t)(c) << 16) |            \
     ((uint32_t)(d) << 24))
#define LONG_WRITE_BYTES 5000
#define SERIAL_LINES 200
#define USD_PATH "/usd/brain-test.dat"
#define USD_TEXT_PATH "/usd/brain-test.txt"
#define USD_BINARY_BYTES (64 * 1024)
#define USD_LIST_BYTES 512

namespace suite
{

void test_c_api()
{
    begin("c_api");
    char detail[160];
    int failures = suite_c_api(detail, sizeof detail);
    check(failures == 0, "c_translation_unit", "%s", detail);
}

extern "C"
{
int _stat(const char *path, struct stat *status);
int _link(const char *existing, const char *link);
int _unlink(const char *path);
int symlink(const char *target, const char *link);
ssize_t readlink(const char *path, char *buffer, size_t length);
int truncate(const char *path, off_t length);
int chmod(const char *path, mode_t mode);
int fchmod(int file, mode_t mode);
int fchmodat(int directory, const char *path, mode_t mode, int flags);
long pathconf(const char *path, int name);
}

static bool unsupported(long result)
{
    bool ok = result == -1 && errno == ENOSYS;
    errno = 0;
    return ok;
}

static void test_unsupported()
{
    struct stat status;
    char text[PATH_LENGTH];
    errno = 0;
    check(unsupported(_stat("/usd/a", &status)), "stat_unsupported");
    check(unsupported(_link("/usd/a", "/usd/b")), "link_unsupported");
    check(unsupported(_unlink("/usd/a")), "unlink_unsupported");
    check(unsupported(symlink("/usd/a", "/usd/b")), "symlink_unsupported");
    check(unsupported(readlink("/usd/a", text, sizeof text)),
          "readlink_unsupported");
    check(unsupported(truncate("/usd/a", 0)), "truncate_unsupported");
    check(unsupported(mkdir("/usd/a", 0)), "mkdir_unsupported");
    check(unsupported(chdir("/usd")), "chdir_unsupported");
    check(getcwd(text, sizeof text) == nullptr && errno == ENOSYS,
          "getcwd_unsupported");
    check(unsupported(chmod("/usd/a", 0)), "chmod_unsupported");
    check(unsupported(fchmod(1, 0)), "fchmod_unsupported");
    check(unsupported(fchmodat(0, "/usd/a", 0, 0)), "fchmodat_unsupported");
    check(unsupported(pathconf("/usd/a", 0)), "pathconf_unsupported");
}

void test_vfs()
{
    begin("vfs");
    test_unsupported();

    const char hello[] = "INFO  vfs.write_stdout  (raw write to fd 1)\n";
    ssize_t w = write(STDOUT_FILENO, hello, sizeof hello - 1);
    check(w == (ssize_t)(sizeof hello - 1), "write_stdout", "(%d)", (int)w);
    check(isatty(STDOUT_FILENO) == 1, "isatty_stdout");
    struct stat st = {};
    check(fstat(STDOUT_FILENO, &st) == 0 && S_ISCHR(st.st_mode),
          "fstat_stdout_char_device", "(mode 0%o)", (unsigned)st.st_mode);
    errno = 0;
    check(lseek(STDOUT_FILENO, 0, SEEK_SET) == -1 && errno == ESPIPE,
          "lseek_serial_espipe", "(errno %d)", errno);

    errno = 0;
    check(write(-1, "x", 1) == -1 && errno == EBADF, "write_bad_fd",
          "(errno %d)", errno);
    errno = 0;
    check(write(100, "x", 1) == -1 && errno == EBADF, "write_unopened_fd",
          "(errno %d)", errno);
    errno = 0;
    check(pros::c::fdctl(99, SERCTL_ACTIVATE, nullptr) == -1 && errno == EBADF,
          "fdctl_bad_fd", "(errno %d)", errno);
    check(close(STDOUT_FILENO) == 0 && write(STDOUT_FILENO, "", 0) == 0,
          "close_reserved_fd_keeps_it");

    FILE *sout = fopen("/ser/sout", "w");
    check(sout != nullptr && fileno(sout) == STDOUT_FILENO, "fopen_ser_sout",
          "(fd %d)", sout ? fileno(sout) : -1);
    if (sout)
    {
        fprintf(
            sout,
            "INFO  vfs.fopen_ser_sout_write  (through a FILE on /ser/sout)\n");
        fclose(sout);
    }
    FILE *serr = fopen("/ser/serr", "w");
    check(serr != nullptr && fileno(serr) == STDERR_FILENO, "fopen_ser_serr");
    if (serr)
    {
        fprintf(serr, "INFO  vfs.serr_stream  (this line is on serr: the "
                      "terminal colours it as an error)\n");
        fclose(serr);
    }
    FILE *kdbg = fopen("/ser/kdbg", "w");
    check(kdbg != nullptr && fileno(kdbg) == 3, "fopen_ser_kdbg", "(fd %d)",
          kdbg ? fileno(kdbg) : -1);
    if (kdbg)
    {
        fclose(kdbg);
    }

    int custom = open("/ser/tst", O_WRONLY);
    check(custom >= 4, "open_custom_stream", "(fd %d)", custom);
    if (custom >= 0)
    {
        const char dropped[] = "this custom stream line is dropped because the "
                               "stream is not active\n";
        check(write(custom, dropped, sizeof dropped - 1) ==
                  (ssize_t)(sizeof dropped - 1),
              "inactive_stream_reports_written");
        check(pros::c::fdctl(custom, SERCTL_ACTIVATE, nullptr) == 0,
              "fdctl_activate_custom");
        const char sent[] = "custom stream tst line\n";
        check(
            write(custom, sent, sizeof sent - 1) == (ssize_t)(sizeof sent - 1),
            "active_stream_write", "(the terminal may show it as stream tst)");
        check(pros::c::fdctl(custom, SERCTL_DEACTIVATE, nullptr) == 0,
              "fdctl_deactivate_custom");
        errno = 0;
        check(pros::c::fdctl(custom, 9999, nullptr) == PROS_ERR &&
                  errno == EINVAL,
              "fdctl_bad_action", "(errno %d)", errno);
        check(close(custom) == 0, "close_custom_stream");
        errno = 0;
        check(write(custom, "x", 1) == -1 && errno == EBADF,
              "write_after_close_ebadf", "(errno %d)", errno);
    }
    errno = 0;
    check(open("/ser/toolong", O_WRONLY) == -1 && errno == ENAMETOOLONG,
          "stream_name_too_long", "(errno %d)", errno);
    errno = 0;
    check(pros::c::serctl(SERCTL_ACTIVATE,
                          (void *)STREAM_ID('s', 'e', 'r', 'r')) == PROS_ERR &&
              errno == EIO,
          "serctl_activate_serr_eio", "(errno %d)", errno);
    errno = 0;
    check(pros::c::serctl(12345, nullptr) == PROS_ERR && errno == EINVAL,
          "serctl_bad_action", "(errno %d)", errno);
    check(pros::c::serctl(SERCTL_ACTIVATE,
                          (void *)STREAM_ID('a', 'b', 'c', 'd')) == 0 &&
              pros::c::serctl(SERCTL_DEACTIVATE,
                              (void *)STREAM_ID('a', 'b', 'c', 'd')) == 0,
          "serctl_activate_deactivate_custom");

    if (supported("file_table_reusable_after_close"))
    {
        std::vector<int> opened;
        for (int k = 0; k < 64; k++)
        {
            int fd = open("/ser/fdt", O_WRONLY);
            if (fd < 0)
            {
                break;
            }
            opened.push_back(fd);
        }
        int exhausted_errno = errno;
        for (int fd : opened)
        {
            close(fd);
        }
        info("file_table_capacity",
             "(%u files opened before failing, errno %d)",
             (unsigned)opened.size(), exhausted_errno);
        int reopened = open("/ser/fdt", O_WRONLY);
        check(reopened >= 0, "file_table_reusable_after_close");
        close(reopened);
    }

    int dev = open("/dev/1", O_RDWR);
    info("open_dev_1", "(fd %d, errno %d %s)", dev, dev < 0 ? errno : 0,
         dev < 0 ? strerror(errno) : "");
    if (dev >= 0)
    {
        close(dev);
    }
    errno = 0;
    check(open("/dev/99", O_RDWR) == -1, "open_dev_invalid_port",
          "(errno %d %s)", errno, strerror(errno));
}

void test_serial()
{
    begin("serial");
    std::string payload(LONG_WRITE_BYTES, '\0');
    for (int k = 0; k < LONG_WRITE_BYTES; k++)
    {
        payload[k] = (k % 100 == 99) ? '\n' : (char)('a' + k % 26);
    }
    printf("INFO  serial.long_write_begin  (%d bytes of letters follow, in 50 "
           "lines of 99)\n",
           LONG_WRITE_BYTES);
    fflush(stdout);
    if (supported("write_over_frame_limit"))
    {
        ssize_t w = write(STDOUT_FILENO, payload.data(), payload.size());
        printf("INFO  serial.long_write_end\n");
        check(w == LONG_WRITE_BYTES, "write_over_frame_limit", "(%d of %d)",
              (int)w, LONG_WRITE_BYTES);
    }

    std::uint32_t start = pros::millis();
    unsigned long checksum = 0;
    for (int line = 1; line <= SERIAL_LINES; line++)
    {
        printf("SEQ %03d %s\n", line, "0123456789abcdefghijklmnopqrstuvwxyz");
        checksum += line;
    }
    fflush(stdout);
    std::uint32_t took = pros::millis() - start;
    check(true, "burst_lines",
          "(%d lines in %lu ms; the terminal must show SEQ 001 to SEQ %03d "
          "with no gaps)",
          SERIAL_LINES, (unsigned long)took, SERIAL_LINES);

    printf("INFO  serial.partial_line_");
    fflush(stdout);
    pros::delay(50);
    printf("joined  (this should read as one line)\n");

    printf("INFO  serial.utf8  (caf\xc3\xa9, \xce\xbb, \xe2\x9c\x93)\n");
    printf("INFO  serial.bytes_0x00_in_text_next_line\n");
    const char with_nul[] = {'N', 'U', 'L', ':', '[', 0, ']', '\n'};
    check(write(STDOUT_FILENO, with_nul, sizeof with_nul) ==
              (ssize_t)sizeof with_nul,
          "write_nul_byte", "(COBS must carry the zero byte)");

    fprintf(stderr, "INFO  serial.stderr_line  (on serr)\n");
    note("terminal_check",
         "(look above: 50 letter lines, SEQ 001..%03d in order, one joined "
         "line, the UTF-8 line, NUL:[.] line)",
         SERIAL_LINES);

    char nb[] = "INFO  serial.nonblocking_write\n";
    check(pros::c::fdctl(STDOUT_FILENO, SERCTL_NOBLKWRITE, nullptr) == 0,
          "noblkwrite");
    ssize_t nbw = write(STDOUT_FILENO, nb, sizeof nb - 1);
    check(pros::c::fdctl(STDOUT_FILENO, SERCTL_BLKWRITE, nullptr) == 0,
          "blkwrite");
    check(nbw == (ssize_t)(sizeof nb - 1) || (nbw == -1 && errno == EIO),
          "nonblocking_write_result", "(%d)", (int)nbw);
}

void test_usd()
{
    begin("usd");
    if (!pros::usd::is_installed())
    {
        errno = 0;
        FILE *f = fopen(USD_TEXT_PATH, "w");
        int err = errno;
        check(f == nullptr, "fopen_without_card_fails", "(errno %d %s)", err,
              strerror(err));
        if (f)
        {
            fclose(f);
        }
        check(pros::c::usd_is_installed() == 0, "usd_is_installed_c");
        skip("card_tests",
             "(no microSD card inserted; insert one and run 'run usd')");
        return;
    }
    check(pros::c::usd_is_installed() == 1, "usd_is_installed");

    FILE *f = fopen(USD_TEXT_PATH, "w");
    bool ok = f != nullptr;
    if (f)
    {
        fputs("line one\n", f);
        check(ftell(f) == 9, "ftell_after_write", "(%ld)", ftell(f));
        fclose(f);
    }
    check(ok, "fopen_write");
    f = fopen(USD_TEXT_PATH, "a");
    check(f != nullptr, "fopen_append");
    if (f)
    {
        fputs("line two\n", f);
        fclose(f);
    }
    std::string contents;
    char line[128];
    f = fopen(USD_TEXT_PATH, "r");
    check(f != nullptr, "fopen_read");
    if (f)
    {
        while (fgets(line, sizeof line, f))
        {
            contents += line;
        }
        check(contents == "line one\nline two\n", "write_append_read",
              "(%u bytes)", (unsigned)contents.size());
        fseek(f, 5, SEEK_SET);
        check(fgets(line, sizeof line, f) && strcmp(line, "one\n") == 0,
              "fseek_set");
        fseek(f, -4, SEEK_END);
        check(fgets(line, sizeof line, f) && strcmp(line, "two\n") == 0,
              "fseek_end");
        check(fgets(line, sizeof line, f) == nullptr && feof(f), "eof");
        struct stat st = {};
        check(fstat(fileno(f), &st) == 0 && st.st_size == 18, "fstat_size",
              "(%ld)", (long)st.st_size);
        fclose(f);
    }

    f = fopen("brain-test-fallback.txt", "w");
    check(f != nullptr, "fallback_mount_without_prefix");
    if (f)
    {
        fputs("fallback\n", f);
        fclose(f);
    }

    std::vector<unsigned char> data(USD_BINARY_BYTES);
    for (std::size_t k = 0; k < data.size(); k++)
    {
        data[k] = (unsigned char)(k * 31 + 7);
    }
    std::uint32_t start = pros::millis();
    f = fopen(USD_PATH, "wb");
    std::size_t wrote = f ? fwrite(data.data(), 1, data.size(), f) : 0;
    if (f)
    {
        fclose(f);
    }
    std::uint32_t write_ms = pros::millis() - start;
    std::vector<unsigned char> back(USD_BINARY_BYTES);
    start = pros::millis();
    f = fopen(USD_PATH, "rb");
    std::size_t read = f ? fread(back.data(), 1, back.size(), f) : 0;
    if (f)
    {
        fclose(f);
    }
    std::uint32_t read_ms = pros::millis() - start;
    check(wrote == data.size() && read == data.size() && back == data,
          "binary_64k_roundtrip", "(wrote %u in %lu ms, read %u in %lu ms)",
          (unsigned)wrote, (unsigned long)write_ms, (unsigned)read,
          (unsigned long)read_ms);

    errno = 0;
    f = fopen("/usd/does-not-exist.txt", "r");
    int missing = errno;
    check(f == nullptr, "open_missing_file_fails", "(errno %d %s)", missing,
          strerror(missing));
    if (f)
    {
        fclose(f);
    }
    errno = 0;
    f = fopen(USD_TEXT_PATH, "r+");
    check(f == nullptr && errno == EINVAL, "read_write_mode_rejected",
          "(errno %d)", errno);
    if (f)
    {
        fclose(f);
    }

    char listing[USD_LIST_BYTES] = "";
    std::int32_t listed = pros::c::usd_list_files("/", listing, sizeof listing);
    check(listed != PROS_ERR && strstr(listing, "brain-test.txt") != nullptr,
          "usd_list_files", "(\"%.120s\")", listing);
    errno = 0;
    char tiny[4];
    listed = pros::c::usd_list_files("/nonexistent-folder", tiny, sizeof tiny);
    info("usd_list_files_missing_folder", "(return %ld, errno %d %s)",
         (long)listed, errno, strerror(errno));

    errno = 0;
    int removed = remove(USD_TEXT_PATH);
    info("remove", "(return %d, errno %d %s; the SDK has no delete call)",
         removed, errno, strerror(errno));

    std::vector<FILE *> files;
    for (int k = 0; k < 16; k++)
    {
        char name[40];
        snprintf(name, sizeof name, "/usd/brain-test-%d.tmp", k);
        FILE *each = fopen(name, "w");
        if (!each)
        {
            break;
        }
        files.push_back(each);
    }
    info("usd_open_files_at_once", "(%u files)", (unsigned)files.size());
    for (FILE *each : files)
    {
        fclose(each);
    }
    check(!files.empty(), "usd_several_open_files");
}

} // namespace suite
