/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

    .syntax unified
    .arm

    .section .boot, "ax"
    .global vexStartup
    .type vexStartup, %function
vexStartup:
    .reloc ., R_ARM_NONE, boot_code_signature
    ldr sp, =__stack
    mov fp, #0
    mov r7, #0
    b boot_main
    .size vexStartup, . - vexStartup

    .ltorg
