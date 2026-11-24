/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "kapi.h"
#include "system/dev/ser.h"
#include "system/messages.h"
#include "system/vfs.h"
#include "v5_api.h"

#define EXIT_FLUSH_TIMEOUT_US 50000

extern uint8_t _heap_start[], _heap_end[];

static uint8_t *heap_top = _heap_start;

void *_sbrk(ptrdiff_t increment)
{
    if (increment > _heap_end - heap_top || increment < _heap_start - heap_top)
    {
        errno = ENOMEM;
        return (void *)-1;
    }
    void *previous_top = heap_top;
    heap_top += increment;
    return previous_top;
}

int _open(const char *path, int flags, int mode)
{
    return vfs_open(path, flags, mode);
}

ssize_t _read(int file, void *buffer, size_t length)
{
    return vfs_read(file, buffer, length);
}

ssize_t _write(int file, const void *buffer, size_t length)
{
    return vfs_write(file, buffer, length);
}

int _close(int file) { return vfs_close(file); }

int _fstat(int file, struct stat *stat) { return vfs_fstat(file, stat); }

off_t _lseek(int file, off_t offset, int whence)
{
    return vfs_lseek(file, offset, whence);
}

int _isatty(int file) { return vfs_isatty(file); }

pid_t _getpid(void) { return 1; }

int _kill(pid_t pid, int signal)
{
    (void)pid;
    (void)signal;
    errno = EINVAL;
    return -1;
}

static void wait_for_serial_drain(void)
{
    uint64_t start = vexSystemHighResTimeGet();
    while (vexSerialWriteFree(SER_USB_CHANNEL) != SER_USB_BUFFER_SIZE &&
           vexSystemHighResTimeGet() - start < EXIT_FLUSH_TIMEOUT_US)
    {
        vexBackgroundProcessing();
    }
}

void _exit(int status)
{
    fflush(NULL);
    ser_output_flush();
    vTaskSuspendAll();
    if (status != 0)
    {
        dprintf(KDBG_FILENO, MESSAGE_ERROR "program exited with status %d\n",
                status);
    }
    wait_for_serial_drain();

    vexSystemExitRequest();
    for (;;)
    {
        vexBackgroundProcessing();
    }
}

static int unsupported(void)
{
    errno = ENOSYS;
    return -1;
}

int getentropy(void *buffer, size_t length)
{
    (void)buffer;
    (void)length;
    return unsupported();
}

int _stat(const char *path, struct stat *stat)
{
    (void)path;
    (void)stat;
    return unsupported();
}

int _link(const char *existing, const char *link)
{
    (void)existing;
    (void)link;
    return unsupported();
}

int _unlink(const char *path)
{
    (void)path;
    return unsupported();
}

int symlink(const char *target, const char *link)
{
    (void)target;
    (void)link;
    return unsupported();
}

ssize_t readlink(const char *path, char *buffer, size_t length)
{
    (void)path;
    (void)buffer;
    (void)length;
    return unsupported();
}

int truncate(const char *path, off_t length)
{
    (void)path;
    (void)length;
    return unsupported();
}

int mkdir(const char *path, mode_t mode)
{
    (void)path;
    (void)mode;
    return unsupported();
}

int chdir(const char *path)
{
    (void)path;
    return unsupported();
}

char *getcwd(char *buffer, size_t length)
{
    (void)buffer;
    (void)length;
    unsupported();
    return NULL;
}

int chmod(const char *path, mode_t mode)
{
    (void)path;
    (void)mode;
    return unsupported();
}

int fchmod(int file, mode_t mode)
{
    (void)file;
    (void)mode;
    return unsupported();
}

int fchmodat(int directory, const char *path, mode_t mode, int flags)
{
    (void)directory;
    (void)path;
    (void)mode;
    (void)flags;
    return unsupported();
}

long pathconf(const char *path, int name)
{
    (void)path;
    (void)name;
    return unsupported();
}
