/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

    .syntax unified
    .arch armv7-a
    .fpu neon
    .arm
    .text
    .align 2
    .global register_check
    .type register_check, %function
register_check:
    push {r4-r11, lr}
    vpush {d8-d15}
    vmrs r2, fpscr
    push {r2, r3}
    bic r2, r2, #(3 << 22)
    and r3, r0, #3
    orr r2, r2, r3, lsl #22
    vmsr fpscr, r2
    .irp k, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    eor r2, r0, #((\k + 1) << 16)
    mvn r3, r2
    vmov d\k, r2, r3
    .endr
    .irp k, 2,3,4,5,6,7,8,9,10,11,12,14
    eor r\k, r0, #(\k << 24)
    .endr
1:
    .irp k, 2,3,4,5,6,7,8,9,10,11,12,14
    eor r\k, r\k, #(\k << 24)
    cmp r\k, r0
    movne r0, #\k
    bne 9f
    eor r\k, r\k, #(\k << 24)
    .endr
    .irp k, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    vmov r2, r3, d\k
    eor r2, r2, #((\k + 1) << 16)
    cmp r2, r0
    movne r0, #(100 + \k)
    bne 9f
    mvn r3, r3
    eor r3, r3, #((\k + 1) << 16)
    cmp r3, r0
    movne r0, #(100 + \k)
    bne 9f
    .endr
    vmrs r2, fpscr
    ubfx r2, r2, #22, #2
    and r3, r0, #3
    cmp r2, r3
    movne r0, #200
    bne 9f
    eor r2, r0, #(2 << 24)
    eor r3, r0, #(3 << 24)
    subs r1, r1, #1
    bne 1b
    mov r0, #0
9:
    pop {r2, r3}
    vmsr fpscr, r2
    vpop {d8-d15}
    pop {r4-r11, pc}
    .size register_check, . - register_check

    .global undefined_arm_instruction
    .type undefined_arm_instruction, %function
undefined_arm_instruction:
    .inst 0xe7f000f0
    bx lr
    .size undefined_arm_instruction, . - undefined_arm_instruction
