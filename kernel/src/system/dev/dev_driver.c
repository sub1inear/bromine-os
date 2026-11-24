/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>

#include "FreeRTOS.h"

#include "kapi.h"
#include "pros/serial.h"
#include "system/dev/dev.h"
#include "system/vfs.h"

#define DEV_PREFIX "/dev"
#define PORT_DIGITS_MAX 2
#define DECIMAL_BASE 10
#define POLL_DELAY_MS 2

struct dev_file
{
    uint8_t port;
    bool nonblocking;
};

static ssize_t dev_read(void *arg, uint8_t *buffer, size_t length)
{
    const struct dev_file *file = arg;
    if (length == 0)
    {
        return 0;
    }
    for (;;)
    {
        int32_t received = serial_read(file->port, buffer, (int32_t)length);
        if (received == PROS_ERR)
        {
            return -1;
        }
        if (received > 0)
        {
            return received;
        }
        if (file->nonblocking)
        {
            errno = EAGAIN;
            return -1;
        }
        task_delay(POLL_DELAY_MS);
    }
}

static ssize_t dev_write(void *arg, const uint8_t *buffer, size_t length)
{
    const struct dev_file *file = arg;
    size_t written = 0;
    while (written < length)
    {
        int32_t sent = serial_write(file->port, (uint8_t *)buffer + written,
                                    (int32_t)(length - written));
        if (sent == PROS_ERR)
        {
            return written > 0 ? (ssize_t)written : -1;
        }
        written += (size_t)sent;
        if (file->nonblocking)
        {
            break;
        }
        if (written < length)
        {
            task_delay(POLL_DELAY_MS);
        }
    }
    if (written == 0 && length != 0)
    {
        errno = EAGAIN;
        return -1;
    }
    return (ssize_t)written;
}

static int dev_close(void *arg)
{
    vPortFree(arg);
    return 0;
}

static int dev_fstat(void *arg, struct stat *stat)
{
    (void)arg;
    stat->st_mode = S_IFCHR;
    return 0;
}

static int dev_isatty(void *arg)
{
    (void)arg;
    return 0;
}

static off_t dev_lseek(void *arg, off_t offset, int whence)
{
    (void)arg;
    (void)offset;
    (void)whence;
    errno = ESPIPE;
    return -1;
}

static int32_t dev_ctl(void *arg, uint32_t action, void *extra_arg)
{
    const struct dev_file *file = arg;
    switch (action)
    {
    case DEVCTL_FIONREAD:
        return serial_get_read_avail(file->port);
    case DEVCTL_FIONWRITE:
        return serial_get_write_free(file->port);
    case DEVCTL_SET_BAUDRATE:
        return serial_set_baudrate(file->port, (int32_t)(intptr_t)extra_arg);
    default:
        errno = EINVAL;
        return PROS_ERR;
    }
}

static const struct vfs_driver dev_driver = {
    .read = dev_read,
    .write = dev_write,
    .close = dev_close,
    .fstat = dev_fstat,
    .isatty = dev_isatty,
    .lseek = dev_lseek,
    .ctl = dev_ctl,
};

static bool parse_port(const char *path, uint8_t *port)
{
    uint8_t value = 0;
    size_t digits = 0;
    for (; path[digits] != '\0'; digits++)
    {
        if (digits == PORT_DIGITS_MAX)
        {
            errno = ENAMETOOLONG;
            return false;
        }
        if (path[digits] < '0' || path[digits] > '9')
        {
            errno = ENOENT;
            return false;
        }
        value = value * DECIMAL_BASE + (uint8_t)(path[digits] - '0');
    }
    *port = value;
    return true;
}

static int dev_open(const char *path, int flags, int mode)
{
    (void)mode;
    if (*path == '/')
    {
        path++;
    }
    if (*path == '\0')
    {
        return STDOUT_FILENO;
    }
    uint8_t port;
    if (!parse_port(path, &port) || serial_enable(port) == PROS_ERR)
    {
        return -1;
    }

    struct dev_file *file = pvPortMalloc(sizeof(*file));
    if (file == NULL)
    {
        errno = ENOMEM;
        return -1;
    }
    *file = (struct dev_file){
        .port = port,
        .nonblocking = (flags & O_NONBLOCK) != 0,
    };
    int descriptor = vfs_add_entry(&dev_driver, file);
    if (descriptor < 0)
    {
        vPortFree(file);
    }
    return descriptor;
}

void dev_initialize(void) { vfs_mount(DEV_PREFIX, dev_open); }
