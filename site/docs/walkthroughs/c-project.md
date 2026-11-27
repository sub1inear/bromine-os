A project in C {#c-project}
===============

The kernel's C API covers everything the C++ API does, apart from the few
C++-only extras listed in @ref c-and-cpp. This walkthrough writes a tank-drive
program with an intake in plain C.

## Set up

Create a project as usual, then rename `src/main.cpp` to `src/main.c`. The build
compiles `.c` files as C23. `main.h` works from C as it is.

## The program

```c
#include "main.h"

#define LEFT_FRONT 1
#define LEFT_BACK 2
#define RIGHT_FRONT 3
#define RIGHT_BACK 4
#define INTAKE 8
#define DRIVE_LOOP_MS 20

static void set_drive(int left, int right) {
    motor_move(LEFT_FRONT, left);
    motor_move(LEFT_BACK, left);
    motor_move(-RIGHT_FRONT, right);
    motor_move(-RIGHT_BACK, right);
}

void initialize(void) {
    motor_set_gearing(LEFT_FRONT, E_MOTOR_GEAR_GREEN);
    motor_set_gearing(LEFT_BACK, E_MOTOR_GEAR_GREEN);
    motor_set_gearing(RIGHT_FRONT, E_MOTOR_GEAR_GREEN);
    motor_set_gearing(RIGHT_BACK, E_MOTOR_GEAR_GREEN);
    motor_set_brake_mode(INTAKE, E_MOTOR_BRAKE_COAST);
}

void autonomous(void) {
    set_drive(80, 80);
    delay(1000);
    set_drive(0, 0);
}

void opcontrol(void) {
    while (true) {
        int left = controller_get_analog(E_CONTROLLER_MASTER, E_CONTROLLER_ANALOG_LEFT_Y);
        int right = controller_get_analog(E_CONTROLLER_MASTER, E_CONTROLLER_ANALOG_RIGHT_Y);
        set_drive(left, right);

        if (controller_get_digital(E_CONTROLLER_MASTER, E_CONTROLLER_DIGITAL_R1)) {
            motor_move(INTAKE, 127);
        } else if (controller_get_digital(E_CONTROLLER_MASTER, E_CONTROLLER_DIGITAL_R2)) {
            motor_move(INTAKE, -127);
        } else {
            motor_move(INTAKE, 0);
        }

        delay(DRIVE_LOOP_MS);
    }
}
```

What is different from C++:

- Every motor function takes the port, and a negative port reverses that call
  only. Here the right side is reversed by passing `-RIGHT_FRONT` and
  `-RIGHT_BACK`.
- Settings that C++ passes to a constructor, such as the gear cartridge, are
  separate calls. `initialize` sets them once.
- Constants keep their full names: `E_CONTROLLER_MASTER`,
  `E_MOTOR_BRAKE_COAST`. The short names from `PROS_USE_SIMPLE_NAMES`
  (`CONTROLLER_MASTER`, `DIGITAL_R1`) work in C too.
- `delay` replaces pros::delay, and `true` comes from C23 (or `<stdbool.h>`).

## A task in C

Tasks take a function with a `void*` argument:

```c
#include "main.h"

static void blink(void* param) {
    (void)param;
    adi_port_set_config('A', E_ADI_DIGITAL_OUT);
    bool on = false;
    while (true) {
        on = !on;
        adi_digital_write('A', on);
        delay(500);
    }
}

void initialize(void) {
    task_create(blink, NULL, TASK_PRIORITY_DEFAULT, TASK_STACK_DEPTH_DEFAULT, "Blink");
}
```

`task_create` returns a `task_t` handle for `task_delete`, `task_notify` and
the other task functions in the RTOS reference.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
