/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

ENTRY(emulator_reset)

MEMORY
{
    LOW : ORIGIN = 0x00100000, LENGTH = 0x036FC000
}

SECTIONS
{
    .text : { *(.vectors) *(.text .text.*) *(.rodata .rodata.*) *(.init .fini) } > LOW
    .ARM.extab : { *(.ARM.extab*) } > LOW
    .ARM.exidx : { __exidx_start = .; *(.ARM.exidx*) __exidx_end = .; } > LOW
    .init_array : { __init_array_start = .; KEEP(*(.init_array*)) __init_array_end = .; } > LOW
    .data : ALIGN(8) { *(.data .data.*) } > LOW
    .bss (NOLOAD) : ALIGN(16384) { *(.bss .bss.* COMMON) } > LOW
    . = ALIGN(8);
    end = .;
    __heap_limit = 0x03700000;
}
