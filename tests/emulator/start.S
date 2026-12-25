/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

    .syntax unified
    .arm

    .equ MODE_FIQ, 0x11
    .equ MODE_IRQ, 0x12
    .equ MODE_SVC, 0x13
    .equ MODE_ABT, 0x17
    .equ MODE_UND, 0x1b
    .equ MODE_SYS, 0x1f
    .equ MASK_ALL, 0xc0
    .equ MODE_STACK_SIZE, 0x4000
    .equ MAIN_STACK_SIZE, 0x100000
    .equ CP10_CP11_FULL, 0xf00000
    .equ FPEXC_ENABLE, 0x40000000
    .equ SLOT_COUNT, 1024
    .equ SAVED_TARGET, 16

    .section .vectors, "ax"
    .align 5
    .global emulator_vectors
emulator_vectors:
    b emulator_reset
    b undefined_entry
    b svc_entry
    b prefetch_entry
    b data_entry
    b .
    b irq_entry
    b fiq_entry

    .macro set_stack mode, top
    msr cpsr_c, #(\mode | MASK_ALL)
    ldr sp, =\top
    .endm

    .global emulator_reset
emulator_reset:
    set_stack MODE_FIQ, fiq_stack_top
    set_stack MODE_IRQ, irq_stack_top
    set_stack MODE_SVC, svc_stack_top
    set_stack MODE_ABT, abt_stack_top
    set_stack MODE_UND, und_stack_top
    set_stack MODE_SYS, main_stack_top
    ldr r0, =emulator_vectors
    mcr p15, 0, r0, c12, c0, 0
    mrc p15, 0, r0, c1, c0, 2
    orr r0, r0, #CP10_CP11_FULL
    mcr p15, 0, r0, c1, c0, 2
    isb
    mov r0, #FPEXC_ENABLE
    vmsr fpexc, r0
    b emulator_main

    .macro fault_entry label, kind, offset
\label:
    sub r1, lr, #\offset
    mov r0, #\kind
    b emulator_fault
    .endm

    fault_entry undefined_entry, 0, 4
    fault_entry svc_entry, 1, 4
    fault_entry prefetch_entry, 2, 4
    fault_entry data_entry, 3, 8
    fault_entry irq_entry, 4, 4
    fault_entry fiq_entry, 5, 4

    .text
    .global sdk_thunks
    .align 3
sdk_thunks:
    .set slot, 0
    .rept SLOT_COUNT
    movw ip, #slot
    b sdk_enter
    .set slot, slot + 1
    .endr

sdk_enter:
    push {r0-r3, ip, lr}
    mov r0, ip
    mov r1, sp
    bl sdk_dispatch
    str r0, [sp, #SAVED_TARGET]
    pop {r0-r3, ip, lr}
    cmp ip, #0
    bxeq lr
    bx ip

    .bss
    .align 3
    .macro mode_stack name
    .space MODE_STACK_SIZE
\name:
    .endm
    mode_stack fiq_stack_top
    mode_stack irq_stack_top
    mode_stack svc_stack_top
    mode_stack abt_stack_top
    mode_stack und_stack_top
    .space MAIN_STACK_SIZE
main_stack_top:
