/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "FreeRTOS.h"
#include "stream_buffer.h"
#include "task.h"

#include "common/cobs.h"
#include "kapi.h"
#include "rtos/scheduler.h"
#include "system/dev/ser.h"
#include "system/messages.h"
#include "system/vfs.h"
#include "v5_api.h"

#define SER_PREFIX "/ser"
#define STREAM_NAME_MAX 4
#define MAX_ACTIVE_STREAMS 16
#define BITS_PER_BYTE 8
#define OUTPUT_STORAGE_SIZE SER_USB_BUFFER_SIZE
#define OUTPUT_CAPACITY (OUTPUT_STORAGE_SIZE - 1)
#define OUTPUT_TRIGGER_LEVEL 1
#define FRAME_DELIMITER 0
#define FRAME_PAYLOAD_MAX 2000
#define FRAME_SIZE_MAX (COBS_MAX_ENCODED_LENGTH(FRAME_PAYLOAD_MAX) + 1)
#define INPUT_FOLLOW_TIMEOUT_MS 1
#define DIRECT_WRITE_TIMEOUT_US 50000

#define STREAM_ID(a, b, c, d)                                                  \
    ((uint32_t)(a) | (uint32_t)(b) << BITS_PER_BYTE |                          \
     (uint32_t)(c) << (2 * BITS_PER_BYTE) |                                    \
     (uint32_t)(d) << (3 * BITS_PER_BYTE))

#define STREAM_STDIN STREAM_ID('s', 'i', 'n', 'p')
#define STREAM_STDOUT STREAM_ID('s', 'o', 'u', 't')
#define STREAM_STDERR STREAM_ID('s', 'e', 'r', 'r')
#define STREAM_KDBG STREAM_ID('k', 'd', 'b', 'g')

_Static_assert(FRAME_SIZE_MAX <= OUTPUT_CAPACITY,
               "serial frames must fit in the output buffer");

struct ser_file
{
    uint32_t stream_id;
    bool nonblocking;
};

struct reserved_name
{
    const char *name;
    int file;
};

static struct ser_file reserved_files[VFS_RESERVED_FILES] = {
    [STDIN_FILENO] = {.stream_id = STREAM_STDIN},
    [STDOUT_FILENO] = {.stream_id = STREAM_STDOUT},
    [STDERR_FILENO] = {.stream_id = STREAM_STDERR},
    [KDBG_FILENO] = {.stream_id = STREAM_KDBG},
};

static const struct reserved_name reserved_names[] = {
    {"sin", STDIN_FILENO},
    {"sout", STDOUT_FILENO},
    {"serr", STDERR_FILENO},
    {"kdbg", KDBG_FILENO},
};

static uint32_t active_streams[MAX_ACTIVE_STREAMS];
static size_t active_stream_count;
static bool cobs_enabled = true;

static static_sem_s_t read_mutex_buffer;
static static_sem_s_t write_mutex_buffer;
static mutex_t read_mutex;
static mutex_t write_mutex;

static StaticStreamBuffer_t output_buffer;
static uint8_t output_storage[OUTPUT_STORAGE_SIZE];
static StreamBufferHandle_t output;
static uint8_t frame[FRAME_SIZE_MAX];
static uint8_t flush_buffer[SER_USB_BUFFER_SIZE];
static volatile size_t flush_in_flight;

static const char dropped_report[] =
    MESSAGE_ERROR "serial output was dropped\n";
static struct ser_file dropped_report_file = {
    .stream_id = STREAM_KDBG,
    .nonblocking = true,
};

static bool is_guaranteed(uint32_t stream_id)
{
    return stream_id == STREAM_STDERR;
}

static bool is_active(uint32_t stream_id)
{
    for (size_t i = 0; i < active_stream_count; i++)
    {
        if (active_streams[i] == stream_id)
        {
            return true;
        }
    }
    return false;
}

static int32_t activate_stream(uint32_t stream_id)
{
    int32_t result = 0;
    vTaskSuspendAll();
    if (!is_active(stream_id))
    {
        if (active_stream_count < MAX_ACTIVE_STREAMS)
        {
            active_streams[active_stream_count++] = stream_id;
        }
        else
        {
            result = PROS_ERR;
        }
    }
    xTaskResumeAll();
    if (result != 0)
    {
        errno = ENOMEM;
    }
    return result;
}

static int32_t deactivate_stream(uint32_t stream_id)
{
    vTaskSuspendAll();
    for (size_t i = 0; i < active_stream_count; i++)
    {
        if (active_streams[i] == stream_id)
        {
            active_streams[i] = active_streams[--active_stream_count];
            break;
        }
    }
    xTaskResumeAll();
    return 0;
}

static uint32_t stream_id_from_name(const char *name, size_t length)
{
    uint32_t stream_id = 0;
    for (size_t i = 0; i < length; i++)
    {
        stream_id |= (uint32_t)(uint8_t)name[i] << (i * BITS_PER_BYTE);
    }
    return stream_id;
}

static bool output_send(const uint8_t *data, size_t length, bool blocking)
{
    if (!blocking && xStreamBufferSpacesAvailable(output) < length)
    {
        return false;
    }
    return xStreamBufferSend(output, data, length,
                             blocking ? portMAX_DELAY : 0) == length;
}

static bool write_chunk(uint32_t stream_id, const uint8_t *data, size_t length,
                        bool blocking)
{
    if (!cobs_enabled)
    {
        return output_send(data, length, blocking);
    }
    size_t frame_length = cobs_encode(frame, stream_id, data, length);
    frame[frame_length++] = FRAME_DELIMITER;
    return output_send(frame, frame_length, blocking);
}

static ssize_t ser_read(void *arg, uint8_t *buffer, size_t length)
{
    (void)arg;
    if (!mutex_take(read_mutex, TIMEOUT_MAX))
    {
        errno = EACCES;
        return -1;
    }
    size_t count = 0;
    uint32_t timeout = TIMEOUT_MAX;
    while (count < length && ser_input_read(&buffer[count], timeout))
    {
        timeout = INPUT_FOLLOW_TIMEOUT_MS;
        if (buffer[count++] == '\n')
        {
            break;
        }
    }
    mutex_give(read_mutex);
    return (ssize_t)count;
}

static ssize_t ser_write(void *arg, const uint8_t *buffer, size_t length)
{
    const struct ser_file *file = arg;
    if (!is_guaranteed(file->stream_id) && !is_active(file->stream_id))
    {
        return (ssize_t)length;
    }

    bool blocking = !file->nonblocking && scheduler_is_running();
    if (!mutex_take(write_mutex, blocking ? TIMEOUT_MAX : 0))
    {
        errno = EACCES;
        return -1;
    }
    size_t written = 0;
    while (written < length)
    {
        size_t chunk = length - written;
        if (chunk > FRAME_PAYLOAD_MAX)
        {
            chunk = FRAME_PAYLOAD_MAX;
        }
        if (!write_chunk(file->stream_id, buffer + written, chunk, blocking))
        {
            break;
        }
        written += chunk;
    }
    mutex_give(write_mutex);

    if (written == 0 && length != 0)
    {
        errno = EIO;
        return -1;
    }
    return (ssize_t)written;
}

static int ser_close(void *arg)
{
    vPortFree(arg);
    return 0;
}

static int ser_fstat(void *arg, struct stat *stat)
{
    (void)arg;
    stat->st_mode = S_IFCHR;
    return 0;
}

static int ser_isatty(void *arg)
{
    (void)arg;
    return 1;
}

static off_t ser_lseek(void *arg, off_t offset, int whence)
{
    (void)arg;
    (void)offset;
    (void)whence;
    errno = ESPIPE;
    return -1;
}

static int32_t ser_ctl(void *arg, uint32_t action, void *extra_arg)
{
    (void)extra_arg;
    struct ser_file *file = arg;
    switch (action)
    {
    case SERCTL_ACTIVATE:
        return is_guaranteed(file->stream_id)
                   ? 0
                   : activate_stream(file->stream_id);
    case SERCTL_DEACTIVATE:
        return is_guaranteed(file->stream_id)
                   ? 0
                   : deactivate_stream(file->stream_id);
    case SERCTL_BLKWRITE:
        file->nonblocking = false;
        return 0;
    case SERCTL_NOBLKWRITE:
        file->nonblocking = true;
        return 0;
    default:
        errno = EINVAL;
        return PROS_ERR;
    }
}

static const struct vfs_driver ser_driver = {
    .read = ser_read,
    .write = ser_write,
    .close = ser_close,
    .fstat = ser_fstat,
    .isatty = ser_isatty,
    .lseek = ser_lseek,
    .ctl = ser_ctl,
};

static int ser_open(const char *path, int flags, int mode)
{
    (void)flags;
    (void)mode;
    if (*path == '/')
    {
        path++;
    }
    if (*path == '\0')
    {
        return STDOUT_FILENO;
    }
    size_t length = strnlen(path, STREAM_NAME_MAX + 1);
    if (length > STREAM_NAME_MAX)
    {
        errno = ENAMETOOLONG;
        return -1;
    }
    for (size_t i = 0; i < sizeof(reserved_names) / sizeof(*reserved_names);
         i++)
    {
        if (strcmp(path, reserved_names[i].name) == 0)
        {
            return reserved_names[i].file;
        }
    }

    struct ser_file *file = pvPortMalloc(sizeof(*file));
    if (file == NULL)
    {
        errno = ENOMEM;
        return -1;
    }
    *file = (struct ser_file){.stream_id = stream_id_from_name(path, length)};
    int result = vfs_add_entry(&ser_driver, file);
    if (result < 0)
    {
        vPortFree(file);
    }
    return result;
}

int32_t serctl(const uint32_t action, void *const extra_arg)
{
    uint32_t stream_id = (uint32_t)(uintptr_t)extra_arg;
    switch (action)
    {
    case SERCTL_ACTIVATE:
    case SERCTL_DEACTIVATE:
        if (is_guaranteed(stream_id))
        {
            errno = EIO;
            return PROS_ERR;
        }
        return action == SERCTL_ACTIVATE ? activate_stream(stream_id)
                                         : deactivate_stream(stream_id);
    case SERCTL_ENABLE_COBS:
        cobs_enabled = true;
        return 0;
    case SERCTL_DISABLE_COBS:
        cobs_enabled = false;
        return 0;
    default:
        errno = EINVAL;
        return PROS_ERR;
    }
}

void ser_output_flush(void)
{
    if (output == NULL)
    {
        return;
    }
    int32_t free_space = vexSerialWriteFree(SER_USB_CHANNEL);
    if (free_space <= 0)
    {
        return;
    }
    size_t limit = (size_t)free_space;
    if (limit > sizeof(flush_buffer))
    {
        limit = sizeof(flush_buffer);
    }
    size_t length = xStreamBufferReceive(output, flush_buffer, limit, 0);
    if (length == 0)
    {
        return;
    }
    flush_in_flight = length;
    int32_t written =
        vexSerialWriteBuffer(SER_USB_CHANNEL, flush_buffer, length);
    flush_in_flight = 0;
    if (written != (int32_t)length)
    {
        ser_write(&dropped_report_file, (const uint8_t *)dropped_report,
                  sizeof(dropped_report) - 1);
    }
}

void ser_output_wait(void)
{
    if (output == NULL)
    {
        return;
    }
    uint64_t start = vexSystemHighResTimeGet();
    while (xStreamBufferIsEmpty(output) != pdTRUE &&
           vexSystemHighResTimeGet() - start < DIRECT_WRITE_TIMEOUT_US)
    {
        ser_output_flush();
        vexTasksRun();
    }
}

static bool wait_for_space(size_t length)
{
    uint64_t start = vexSystemHighResTimeGet();
    int32_t free_space;
    while ((free_space = vexSerialWriteFree(SER_USB_CHANNEL)) < 0 ||
           (size_t)free_space < length)
    {
        if (vexSystemHighResTimeGet() - start >= DIRECT_WRITE_TIMEOUT_US)
        {
            return false;
        }
        vexTasksRun();
    }
    return true;
}

static void write_direct(const uint8_t *data, size_t length)
{
    if (wait_for_space(length))
    {
        vexSerialWriteBuffer(SER_USB_CHANNEL, data, (uint32_t)length);
    }
}

static void write_pending(void)
{
    if (output == NULL)
    {
        return;
    }
    size_t pending = flush_in_flight;
    if (pending > 0)
    {
        flush_in_flight = 0;
        write_direct(flush_buffer, pending);
    }
    while ((pending = xStreamBufferReceiveFromISR(
                output, flush_buffer, sizeof(flush_buffer), NULL)) > 0)
    {
        write_direct(flush_buffer, pending);
    }
}

void ser_output_drain(void)
{
    write_pending();
    wait_for_space(SER_USB_BUFFER_SIZE);
}

void ser_fatal_write(const char *text, size_t length)
{
    write_pending();

    if (length > FRAME_PAYLOAD_MAX)
    {
        length = FRAME_PAYLOAD_MAX;
    }
    if (!cobs_enabled)
    {
        write_direct((const uint8_t *)text, length);
        return;
    }
    size_t frame_length =
        cobs_encode(frame, STREAM_STDERR, (const uint8_t *)text, length);
    frame[frame_length++] = FRAME_DELIMITER;
    write_direct(frame, frame_length);
}

void ser_initialize(void)
{
    read_mutex = mutex_create_static(&read_mutex_buffer);
    write_mutex = mutex_create_static(&write_mutex_buffer);
    output =
        xStreamBufferCreateStatic(OUTPUT_STORAGE_SIZE, OUTPUT_TRIGGER_LEVEL,
                                  output_storage, &output_buffer);
    activate_stream(STREAM_STDOUT);
    for (int file = 0; file < VFS_RESERVED_FILES; file++)
    {
        vfs_set_entry(file, &ser_driver, &reserved_files[file]);
    }
    vfs_mount(SER_PREFIX, ser_open);
}
