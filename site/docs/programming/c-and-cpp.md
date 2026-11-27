C and C++ {#c-and-cpp}
=========

The kernel has a C API and a C++ API with the same features. New projects use
C++, and most examples in these pages are C++, but you can write a whole
program in C, or mix the two.

## The two APIs side by side

| C++ | C |
| --- | --- |
| `pros::Motor left(1);` then `left.move(100);` | `motor_move(1, 100);` |
| `pros::Imu imu(10);` then `imu.get_heading();` | `imu_get_heading(10);` |
| `pros::Controller master(pros::E_CONTROLLER_MASTER);` then `master.get_analog(ANALOG_LEFT_Y);` | `controller_get_analog(E_CONTROLLER_MASTER, E_CONTROLLER_ANALOG_LEFT_Y);` |
| `pros::delay(20);` | `delay(20);` |
| `pros::Task task(fn);` | `task_create(fn, NULL, TASK_PRIORITY_DEFAULT, TASK_STACK_DEPTH_DEFAULT, "");` |

The C++ classes are thin wrappers that call the C functions with their port.
C functions take the port as their first argument. In C++ the C functions are
available as pros::c, for example `pros::c::motor_move(1, 100)`.

C++ has a few things C doesn't: pros::MotorGroup, the literals, the RAII
mutex helpers (pros::MutexVar) and tasks from lambdas.

## Writing in C

Rename `src/main.cpp` to `src/main.c`, or add new `.c` files next to it. The
competition functions are declared `extern "C"` in `main.h`, so the kernel finds
them whichever language they are written in. See @ref c-project for a complete
C program.

## Mixing C and C++ files

A project can have both. The thing to watch is name mangling: C++ changes
function names when it compiles them so overloads can coexist, and C doesn't.
A C++ file calling a function defined in a C file has to be told the function
is C.

Declare shared functions in a header, wrapped like this:

```cpp
#ifndef DRIVE_H
#define DRIVE_H

#ifdef __cplusplus
extern "C" {
#endif

void drive_set(int left, int right);

#ifdef __cplusplus
}
#endif

#endif
```

Include the header from both the `.c` file that defines `drive_set` and the
`.cpp` files that call it. Going the other way, a C++ function you want to call
from C must be declared in such a header and must not be overloaded or a
member function.

## Choosing

Use C++ unless you have a reason not to. Motor groups, the libraries the
community uses (LemLib, EZ-Template) and most examples you'll find are C++.
C makes sense when you are porting code written in C or prefer it.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
