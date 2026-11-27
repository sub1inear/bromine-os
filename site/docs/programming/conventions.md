API conventions {#conventions}
===============

The same patterns run through the whole kernel API. Knowing them makes the
reference easier to read.

## Namespaces

The C++ API is in the `pros` namespace. Most device classes are in
`pros::v5` and the RTOS classes in `pros::rtos`, but both are inline
namespaces, so you can write pros::Motor instead of `pros::v5::Motor`. A few
groups have namespaces of their own: pros::adi for the three-wire ports,
pros::lcd for LLEMU, pros::screen, pros::battery, pros::competition and
pros::usd.

The C API is the same functions with a prefix instead of a namespace:
`motor_move`, `imu_get_heading`, `task_delay`. In C++ they are in `pros::c`.
See @ref c-and-cpp.

## Ports

Smart ports are numbered 1 to 21, as printed on the brain. A negative port
number reverses a motor: `pros::Motor left(-1)` is the motor on port 1 running
backwards.

The three-wire (ADI) ports are named `'A'` to `'H'` (or `'a'` to `'h'`, or 1 to
8). On an ADI expander you give the smart port and the three-wire port as a
pair, such as `{2, 'A'}`. See @ref adi.

Device objects are small and can be created at file scope, outside any
function. Most constructors only record the port. Settings you pass to a
constructor, such as a motor's gearset, are sent to the device right away, so
if it isn't plugged in yet they are lost; set them again in `initialize` if
that can happen.

## Error values

Functions that can fail return a value that can't be a real reading and set
`errno` to say why.

| Return type | Error value |
| --- | --- |
| 32-bit integer | `PROS_ERR` (`INT32_MAX`) |
| `double` | `PROS_ERR_F` (infinity) |
| 8-bit integer | `PROS_ERR_BYTE` (`INT8_MAX`) |
| 16-bit integer | `PROS_ERR_2_BYTE` (`INT16_MAX`) |

Functions that only report success or failure return 1 (`PROS_SUCCESS`) or
`PROS_ERR`. The most common `errno` values are `ENXIO` (port number out of
range) and `ENODEV` (the port has a different device, or nothing, plugged in).
Each function's reference page lists its own.

```cpp
#include "main.h"

#include <cerrno>
#include <cstring>

void opcontrol() {
    pros::Distance distance(5);
    while (true) {
        std::int32_t mm = distance.get_distance();
        if (mm == PROS_ERR) {
            printf("Distance sensor error: %s\n", strerror(errno));
        } else {
            printf("Distance: %ld mm\n", (long)mm);
        }
        pros::delay(100);
    }
}
```

## Units

| Quantity | Unit |
| --- | --- |
| Time | milliseconds, except pros::c::micros |
| Motor speed | RPM at the cartridge output (100, 200 or 600 at most) |
| Motor voltage | millivolts, -12000 to 12000 |
| Motor position | degrees by default; rotations or encoder counts if you choose |
| Temperature | degrees Celsius |
| Current | milliamps |
| Distance sensor | millimeters |
| GPS position | meters, with (0, 0) at the center of the field |
| Angles | degrees |

## Simple names and literals

`main.h` defines `PROS_USE_SIMPLE_NAMES`, which adds short names for the
constants in the API, such as `DIGITAL_A` for
`pros::E_CONTROLLER_DIGITAL_A` and `NOTIFY_ACTION_INCR` for
`pros::E_NOTIFY_ACTION_INCR`.

pros::literals has user-defined literals that construct devices from a port
number:

```cpp
#include "main.h"

using namespace pros::literals;

void opcontrol() {
    pros::Motor arm = 8_mtr;
    pros::Motor reversed = 9_rmtr;
    pros::Imu imu = 10_imu;
    arm.move(50);
    reversed.move(50);
    printf("Heading: %f\n", imu.get_heading());
}
```

`_mtr` and `_rmtr` (reversed) make motors, and `_imu`, `_rot`, `_dist`, `_opt`,
`_gps`, `_vis` and `_ser` make the matching sensors.

## Thread safety

Device functions can be called from any task. Each port has a lock, so when
two tasks use the same device at once, one waits for the other. Your own variables don't get
that protection; share them between tasks with a pros::Mutex. See
@ref mutexes.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
