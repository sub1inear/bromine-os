/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "main.h"
#include "system/compile_info.h"
#include "system/cpp_support.h"
#include "system/hot.h"
#include "system/port.h"
#include "v5_api.h"

#define HOT_MAGIC_0 0x52616368u
#define HOT_MAGIC_1 0x8CEF7310u
#define COLD_LINK_ADDRESS 0x03800000u

struct hot_table system_hot_table;

__attribute__((section(".hot_magic"), used))
const uint32_t hot_magic[2] = {HOT_MAGIC_0, HOT_MAGIC_1};

static const volatile uint32_t *const hot_magic_address = hot_magic;

extern uint8_t __sbss_start[], __sbss_end[];
extern uint8_t __bss_start[], __bss_end[];
extern const uint8_t __exidx_start[], __exidx_end[];
extern void (*const __preinit_array_start[])(void);
extern void (*const __preinit_array_end[])(void);
extern void (*const __init_array_start[])(void);
extern void (*const __init_array_end[])(void);

static int compile_timestamp(void) { return _PROS_COMPILE_TIMESTAMP_INT; }

static void run_constructors(void (*const *start)(void),
                             void (*const *end)(void))
{
    for (void (*const *constructor)(void) = start; constructor < end;
         constructor++)
    {
        (*constructor)();
    }
}

__attribute__((section(".hot_init"))) void
install_hot_table(struct hot_table *const table)
{
    table->compile_timestamp = _PROS_COMPILE_TIMESTAMP;
    table->compile_directory = _PROS_COMPILE_DIRECTORY;
    table->functions = (struct user_function_table){
        .initialize = initialize,
        .competition_initialize = competition_initialize,
        .autonomous = autonomous,
        .opcontrol = opcontrol,
        .disabled = disabled,
        .cpp_initialize = cpp_initialize,
        .cpp_competition_initialize = cpp_competition_initialize,
        .cpp_autonomous = cpp_autonomous,
        .cpp_opcontrol = cpp_opcontrol,
        .cpp_disabled = cpp_disabled,
    };

    memset(__sbss_start, 0, (size_t)(__sbss_end - __sbss_start));
    memset(__bss_start, 0, (size_t)(__bss_end - __bss_start));

    set_compile_timestamp_source(compile_timestamp);
    unwind_register_hot_exidx(__exidx_start, __exidx_end);

    run_constructors(__preinit_array_start, __preinit_array_end);
    run_constructors(__init_array_start, __init_array_end);
}

static bool hot_image_present(void)
{
    return vexSystemLinkAddrGet() == COLD_LINK_ADDRESS &&
           hot_magic_address[0] == HOT_MAGIC_0 &&
           hot_magic_address[1] == HOT_MAGIC_1;
}

void hot_table_install(void)
{
    set_compile_timestamp_source(compile_timestamp);
    if (hot_image_present())
    {
        install_hot_table(&system_hot_table);
    }
}
