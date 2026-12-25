/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <string.h>
#include <strings.h>

#include "internal.h"

#define SERIAL_USER_CHANNEL 1
#define SERIAL_OUTPUT_SIZE 2048
#define SERIAL_INPUT_SIZE 4096
#define NO_DATA -1
#define FILE_COUNT 64
#define FILE_NAME_MAX 64
#define FILE_SIZE_MAX 0x20000
#define HANDLE_COUNT 32

struct card_file
{
    char name[FILE_NAME_MAX];
    uint32_t size;
    uint8_t data[FILE_SIZE_MAX];
};

struct card_handle
{
    struct card_file *file;
    uint32_t position;
    bool writable;
};

static uint32_t link_address;
static int serial_file = -1;
static uint8_t output[SERIAL_OUTPUT_SIZE];
static uint32_t output_length;
static bool host_attached = true;
static uint8_t input[SERIAL_INPUT_SIZE];
static uint32_t input_head;
static uint32_t input_tail;
static struct card_file files[FILE_COUNT];
static struct card_handle handles[HANDLE_COUNT];
static bool card_inserted;
static FRESULT card_result = FR_OK;

void system_configure(uint32_t address) { link_address = address; }

uint32_t vexSystemLinkAddrGet(void) { return link_address; }

void vexSystemExitRequest(void)
{
    host_log("emulator: exit requested\n");
    host_exit(EXIT_REQUESTED);
}

void vexSystemBoot(void)
{
    host_log("emulator: reset vector reached\n");
    host_exit(EXIT_FAULT);
}

void vexSystemFIQInterrupt(void) {}

void vexTasksRun(void) { serial_flush(); }

void vexBackgroundProcessing(void) { serial_flush(); }

uint32_t vexSystemUsbStatus(void) { return host_attached ? 3 : 0; }

int32_t vex_vprintf(const char *format, va_list args)
{
    char text[SERIAL_OUTPUT_SIZE];
    int length = emulator_format(text, sizeof text, format, args);
    host_log("%s", text);
    return length;
}

int32_t vex_vsprintf(char *out, const char *format, va_list args)
{
    return emulator_format(out, SIZE_MAX >> 1, format, args);
}

int32_t vex_vsnprintf(char *out, uint32_t max_len, const char *format,
                      va_list args)
{
    return emulator_format(out, max_len, format, args);
}

void serial_initialize(void) { serial_file = host_open("serial.bin", true); }

void serial_flush(void)
{
    uint32_t lock = interrupts_lock();
    if (host_attached && output_length > 0)
    {
        host_write(serial_file, output, output_length);
        output_length = 0;
    }
    interrupts_unlock(lock);
}

EMULATOR_CALL void serial_attached(bool attached) { host_attached = attached; }

EMULATOR_CALL void serial_input(const void *data, uint32_t size)
{
    uint32_t lock = interrupts_lock();
    const uint8_t *bytes = data;
    for (uint32_t i = 0; i < size && input_head - input_tail < sizeof input;
         i++)
    {
        input[input_head++ % sizeof input] = bytes[i];
    }
    interrupts_unlock(lock);
}

int32_t vexSerialWriteFree(uint32_t channel)
{
    return channel == SERIAL_USER_CHANNEL
               ? (int32_t)(sizeof output - output_length)
               : 0;
}

int32_t vexSerialWriteBuffer(uint32_t channel, const uint8_t *data,
                             uint32_t length)
{
    if (channel != SERIAL_USER_CHANNEL)
    {
        return 0;
    }
    uint32_t lock = interrupts_lock();
    uint32_t space = sizeof output - output_length;
    uint32_t taken = length < space ? length : space;
    memcpy(output + output_length, data, taken);
    output_length += taken;
    interrupts_unlock(lock);
    return (int32_t)taken;
}

int32_t vexSerialWriteChar(uint32_t channel, uint8_t character)
{
    return vexSerialWriteBuffer(channel, &character, 1);
}

int32_t vexSerialPeekChar(uint32_t channel)
{
    return channel == SERIAL_USER_CHANNEL && input_tail != input_head
               ? input[input_tail % sizeof input]
               : NO_DATA;
}

int32_t vexSerialReadChar(uint32_t channel)
{
    int32_t character = vexSerialPeekChar(channel);
    if (character != NO_DATA)
    {
        input_tail++;
    }
    return character;
}

EMULATOR_CALL void files_card(bool inserted) { card_inserted = inserted; }

EMULATOR_CALL void files_error(uint32_t result)
{
    card_result = (FRESULT)result;
}

static struct card_file *file_find(const char *name)
{
    name += *name == '/';
    for (size_t i = 0; i < FILE_COUNT; i++)
    {
        if (files[i].name[0] != '\0' && strcasecmp(files[i].name, name) == 0)
        {
            return &files[i];
        }
    }
    return NULL;
}

static struct card_file *file_create(const char *name)
{
    name += *name == '/';
    struct card_file *file = file_find(name);
    for (size_t i = 0; file == NULL && i < FILE_COUNT; i++)
    {
        if (files[i].name[0] == '\0' && name[0] != '\0')
        {
            file = &files[i];
            strlcpy(file->name, name, sizeof file->name);
            file->size = 0;
        }
    }
    return file;
}

static FIL *handle_open(struct card_file *file, bool writable)
{
    if (file == NULL || !card_inserted || card_result != FR_OK)
    {
        return NULL;
    }
    for (size_t i = 0; i < HANDLE_COUNT; i++)
    {
        if (handles[i].file == NULL)
        {
            handles[i] =
                (struct card_handle){.file = file, .writable = writable};
            return &handles[i];
        }
    }
    return NULL;
}

FRESULT vexFileMountSD(void)
{
    return card_inserted ? card_result : FR_NOT_READY;
}

bool vexFileDriveStatus(uint32_t drive) { return drive == 0 && card_inserted; }

FRESULT vexFileDirectoryGet(const char *path, char *buffer, uint32_t size)
{
    (void)path;
    if (!card_inserted || card_result != FR_OK)
    {
        return vexFileMountSD();
    }
    if (size > 0)
    {
        buffer[0] = '\0';
    }
    for (size_t i = 0; i < FILE_COUNT; i++)
    {
        if (files[i].name[0] != '\0')
        {
            strlcat(buffer, files[i].name, size);
            strlcat(buffer, "\n", size);
        }
    }
    return FR_OK;
}

FIL *vexFileOpen(const char *name, const char *mode)
{
    (void)mode;
    return handle_open(file_find(name), false);
}

FIL *vexFileOpenCreate(const char *name)
{
    struct card_file *file = card_inserted ? file_create(name) : NULL;
    if (file != NULL)
    {
        file->size = 0;
    }
    return handle_open(file, true);
}

FIL *vexFileOpenWrite(const char *name)
{
    struct card_handle *handle =
        handle_open(card_inserted ? file_create(name) : NULL, true);
    if (handle != NULL)
    {
        handle->position = handle->file->size;
    }
    return handle;
}

void vexFileClose(FIL *file)
{
    if (file != NULL)
    {
        ((struct card_handle *)file)->file = NULL;
    }
}

int32_t vexFileWrite(char *data, uint32_t size, uint32_t count, FIL *file)
{
    struct card_handle *handle = file;
    uint32_t length = size * count;
    uint32_t space = FILE_SIZE_MAX - handle->position;
    if (!handle->writable || card_result != FR_OK)
    {
        return 0;
    }
    length = length < space ? length : space;
    memcpy(handle->file->data + handle->position, data, length);
    handle->position += length;
    if (handle->position > handle->file->size)
    {
        handle->file->size = handle->position;
    }
    return (int32_t)(length / size);
}

int32_t vexFileRead(char *data, uint32_t size, uint32_t count, FIL *file)
{
    struct card_handle *handle = file;
    uint32_t length = size * count;
    uint32_t left = handle->file->size - handle->position;
    if (card_result != FR_OK)
    {
        return 0;
    }
    length = length < left ? length : left;
    memcpy(data, handle->file->data + handle->position, length);
    handle->position += length;
    return (int32_t)(length / size);
}

int32_t vexFileSize(FIL *file)
{
    return (int32_t)((struct card_handle *)file)->file->size;
}

int32_t vexFileTell(FIL *file)
{
    return (int32_t)((struct card_handle *)file)->position;
}

void vexFileSync(FIL *file) { (void)file; }

FRESULT vexFileSeek(FIL *file, uint32_t offset, int32_t whence)
{
    struct card_handle *handle = file;
    const uint32_t bases[] = {0, handle->position, handle->file->size};
    if (whence < 0 || whence > 2)
    {
        return FR_INVALID_PARAMETER;
    }
    uint32_t position = bases[whence] + offset;
    if (position > handle->file->size)
    {
        return FR_INVALID_PARAMETER;
    }
    handle->position = position;
    return FR_OK;
}
