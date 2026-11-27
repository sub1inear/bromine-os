Generic devices {#generic-devices}
===============

pros::Device is the base class of every smart port device. It can tell you
what is plugged in where, which helps a program check its wiring before a match
or adapt to the robot it runs on.

## What is on a port

```cpp
#include "main.h"

void initialize() {
    for (std::uint8_t port = 1; port <= 21; port++) {
        pros::DeviceType type = pros::Device::get_plugged_type(port);
        if (type != pros::DeviceType::none) {
            printf("Port %d: type %d\n", port, (int)type);
        }
    }
}
```

The types are `motor`, `rotation`, `imu`, `distance`, `radio`, `vision`,
`adi` (an ADI expander), `optical`, `gps`, `aivision` and `serial`, plus `none`
for an empty port and `undefined` for something the kernel doesn't know.

## Checking the wiring

Every device class has `is_installed()`, which is true when a device of the
right type is on its port:

```cpp
#include "main.h"

pros::Imu imu(10);
pros::Motor intake(8);

void initialize() {
    if (!imu.is_installed()) {
        fprintf(stderr, "Inertial sensor missing on port 10\n");
    }
    if (!intake.is_installed()) {
        fprintf(stderr, "Intake motor missing on port 8\n");
    }
}
```

Print the problems to the screen as well (see @ref llemu), so the drive team
sees them before a match.

## Finding every device of a type

Each class has a static `get_all_devices()` returning a `std::vector` with one
object per connected device of that type:

```cpp
#include "main.h"

void initialize() {
    for (pros::Motor& motor : pros::Motor::get_all_devices()) {
        printf("Motor on port %d at %.0f C\n", motor.get_port(), motor.get_temperature());
    }
}
```

pros::Device::get_all_devices takes a pros::DeviceType and returns plain
pros::Device objects. Turn one into a specific class by passing it to that
class's constructor, for example `pros::Imu imu(device);`.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
