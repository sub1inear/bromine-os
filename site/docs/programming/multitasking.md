Tasks {#multitasking}
=====

A task is a function that runs at the same time as the rest of your program.
The kernel switches between tasks many times a second, so a loop that tracks
the robot's position can run alongside driver control without either one
waiting for the other. The kernel is built on FreeRTOS, and a task here is a
FreeRTOS task.

- \subpage mutexes (sharing data between tasks safely)
- \subpage notifications (waking a task up from another one)
- \subpage timing (delays, loops that run at a fixed rate, and clocks)

## Starting a task

Pass a function to pros::Task:

```cpp
#include "main.h"

void blink() {
    pros::adi::DigitalOut led('A');
    bool on = false;
    while (true) {
        on = !on;
        led.set_value(on);
        pros::delay(500);
    }
}

void initialize() {
    pros::Task blinker(blink, "Blinker");
}
```

The task starts straight away. The pros::Task object is only a handle: it can
go out of scope, as it does here when `initialize` returns, and the task keeps
running.

A lambda works too, and can capture variables:

```cpp
#include "main.h"

void initialize() {
    int period = 250;
    pros::Task ticker([period] {
        while (true) {
            printf("tick\n");
            pros::delay(period);
        }
    });
}
```

Capture by value (`[period]`), not by reference (`[&period]`), when the
variable lives on the stack of a function that returns before the task ends.

The C form takes a function with a `void*` argument, which you can use to pass
data:

```cpp
#include "main.h"

void spin(void* param) {
    pros::Motor motor((std::int8_t)(intptr_t)param);
    while (true) {
        motor.move(60);
        pros::delay(20);
    }
}

void initialize() {
    pros::Task left(spin, (void*)(intptr_t)1, "Left spinner");
    pros::Task right(spin, (void*)(intptr_t)2, "Right spinner");
}
```

## Priority and stack

The full constructor is:

```cpp
#include "main.h"

void worker() {
    while (true) {
        pros::delay(10);
    }
}

void initialize() {
    pros::Task task(worker, TASK_PRIORITY_DEFAULT, TASK_STACK_DEPTH_DEFAULT, "Worker");
}
```

- **Priority** runs from `TASK_PRIORITY_MIN` (1) to `TASK_PRIORITY_MAX` (16);
  the default is 8. Among tasks that are ready to run, the highest priority
  runs. Tasks of equal priority take turns every millisecond. Leave it at the
  default unless you have a reason. A high-priority task that never waits
  stops every lower one from running.
- **Stack depth** is in 32-bit words. The default, `TASK_STACK_DEPTH_DEFAULT`,
  is 8192 words (32 KiB), which is plenty for normal code. Large local arrays or
  deep recursion need more. `TASK_STACK_DEPTH_MIN` is 512 words. A task that
  overflows its stack stops the program with `Fatal error: stack overflow in
  task <name>`.

Tasks and their stacks come from a 1 MiB kernel heap, so around 30 tasks with
the default stack fit.

## Every loop must wait

The scheduler can only switch to another task of the same or lower priority
when the running one waits. A loop without a delay keeps other tasks at its
priority from running much and starves every lower one completely. Put a
pros::delay in every loop. 10 to 20 ms is typical for control loops; the motors
and sensors don't update faster than every 10 ms anyway.

## Controlling a task

| Function | What it does |
| --- | --- |
| `remove()` | Delete the task. It stops immediately. |
| `suspend()`, `resume()` | Pause the task and continue it later |
| `get_state()` | `E_TASK_STATE_RUNNING`, `READY`, `BLOCKED`, `SUSPENDED` or `DELETED` |
| `set_priority(p)`, `get_priority()` | Change or read its priority |
| `join()` | Wait until the task has finished |
| `get_name()` | Its name, as given to the constructor |
| pros::Task::current() | A handle to the task that is running |

A task ends when its function returns. `remove()` stops it wherever it is, so
it can leave motors running or a mutex taken. A gentler way to stop a task is
to have it check a flag or a notification and return by itself:

```cpp
#include "main.h"

#include <atomic>

std::atomic<bool> keep_intaking{true};

void initialize() {
    pros::Task intake([] {
        pros::Motor motor(8);
        while (keep_intaking) {
            motor.move(127);
            pros::delay(10);
        }
        motor.brake();
    });
}

void opcontrol() {
    pros::delay(2000);
    keep_intaking = false;
}
```

## Tasks and competition modes

The competition functions run in tasks the kernel creates and deletes as the
match moves from one period to the next. Tasks you create are not deleted with
them. See @ref competition.

## Kernel tasks

The kernel runs a few tasks of its own: `PROS System Daemon` starts the
competition functions and keeps devices updated, `Serial Daemon (PROS)` sends
terminal output, and `Display Daemon (PROS)` draws LVGL. Their names can show
up in crash reports. Don't suspend or delete them.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
