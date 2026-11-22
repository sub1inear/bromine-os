/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

    .syntax unified
    .arm

    .section .freertos_vectors, "ax"
    .align 5
    .global _freertos_vector_table
_freertos_vector_table:
    ldr pc, boot_address
    b undefined_instruction_handler
    ldr pc, swi_address
    b prefetch_abort_handler
    b data_abort_handler
    nop
    ldr pc, irq_address

fiq_handler:
    stmdb sp!, {r0-r3, r12, lr}
    vpush {d0-d7}
    vpush {d16-d31}
    vmrs r0, fpscr
    vmrs r1, fpexc
    push {r0, r1}
    bl vexSystemFIQInterrupt
    pop {r0, r1}
    vmsr fpexc, r1
    vmsr fpscr, r0
    vpop {d16-d31}
    vpop {d0-d7}
    ldmia sp!, {r0-r3, r12, lr}
    subs pc, lr, #4

boot_address:
    .word vexSystemBoot
swi_address:
    .word FreeRTOS_SWI_Handler
irq_address:
    .word FreeRTOS_IRQ_Handler

    .macro enter_fault
    dsb
    ldr sp, =fault_stack_top
    push {r0-r12}
    mrs r0, spsr
    .endm

    .macro report_fault name
    push {r0, lr}
    stmdb sp, {sp, lr}^
    sub sp, sp, #8
    mov r0, sp
    ldr r1, =\name
    bic sp, sp, #7
    bl fatal_exception
    b .
    .endm

undefined_instruction_handler:
    enter_fault
    tst r0, #0x20
    subeq lr, lr, #4
    subne lr, lr, #2
    report_fault undefined_instruction_name

prefetch_abort_handler:
    enter_fault
    sub lr, lr, #4
    report_fault prefetch_abort_name

data_abort_handler:
    enter_fault
    sub lr, lr, #8
    report_fault data_abort_name

    .ltorg

    .text
    .global vPortInstallFreeRTOSVectorTable
    .type vPortInstallFreeRTOSVectorTable, %function
vPortInstallFreeRTOSVectorTable:
    ldr r0, =_freertos_vector_table
    mcr p15, 0, r0, c12, c0, 0
    dsb
    isb
    bx lr
    .size vPortInstallFreeRTOSVectorTable, . - vPortInstallFreeRTOSVectorTable

    .section .rodata.fault_names, "a"
undefined_instruction_name:
    .asciz "UNDEFINED INSTRUCTION EXCEPTION"
prefetch_abort_name:
    .asciz "PREFETCH ABORT EXCEPTION"
data_abort_name:
    .asciz "DATA ABORT EXCEPTION"

    .bss
    .align 3
fault_stack:
    .space 0x2000
fault_stack_top:
