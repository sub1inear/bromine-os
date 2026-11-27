Controller {#controller}
==========

pros::Controller reads a V5 controller's joysticks and buttons, writes to its
screen and makes it rumble. A robot can have two: the master, connected to the
brain, and a partner, connected to the master.

```cpp
#include "main.h"

pros::Controller master(pros::E_CONTROLLER_MASTER);
pros::Controller partner(pros::E_CONTROLLER_PARTNER);
```

## Joysticks

`get_analog(channel)` returns -127 to 127, with 0 in the middle. The channels
are `ANALOG_LEFT_X`, `ANALOG_LEFT_Y`, `ANALOG_RIGHT_X` and `ANALOG_RIGHT_Y`.
Up and right are positive.

Joysticks rarely read exactly 0 when let go. A small dead zone stops a robot
from creeping:

```cpp
#include "main.h"

#include <cstdlib>

int deadzone(int value) {
    return std::abs(value) < 5 ? 0 : value;
}

void opcontrol() {
    pros::Controller master(pros::E_CONTROLLER_MASTER);
    pros::MotorGroup left({1, 2});
    pros::MotorGroup right({-3, -4});
    while (true) {
        int forward = deadzone(master.get_analog(ANALOG_LEFT_Y));
        int turn = deadzone(master.get_analog(ANALOG_RIGHT_X));
        left.move(forward + turn);
        right.move(forward - turn);
        pros::delay(20);
    }
}
```

This is arcade drive: one stick for forward and back, the other for turning.
Tank drive uses one stick per side instead.

## Buttons

The buttons are `DIGITAL_L1`, `DIGITAL_L2`, `DIGITAL_R1`, `DIGITAL_R2`,
`DIGITAL_UP`, `DIGITAL_DOWN`, `DIGITAL_LEFT`, `DIGITAL_RIGHT`, `DIGITAL_X`,
`DIGITAL_B`, `DIGITAL_Y` and `DIGITAL_A`.

- `get_digital(button)` returns 1 while the button is held.
- `get_digital_new_press(button)` returns 1 once for each press, the first
  time it is called after the button goes down.
- `get_digital_new_release(button)` does the same for letting go.

Use `get_digital` for things that run while held, such as an intake, and
`get_digital_new_press` for toggles:

```cpp
#include "main.h"

void opcontrol() {
    pros::Controller master(pros::E_CONTROLLER_MASTER);
    pros::Motor intake(8);
    pros::adi::Pneumatics clamp('A', false);
    while (true) {
        if (master.get_digital(DIGITAL_R1)) {
            intake.move(127);
        } else if (master.get_digital(DIGITAL_R2)) {
            intake.move(-127);
        } else {
            intake.move(0);
        }

        if (master.get_digital_new_press(DIGITAL_A)) {
            clamp.toggle();
        }
        pros::delay(20);
    }
}
```

Each press is reported once in total, not once per caller. If two tasks call
`get_digital_new_press` on the same button, only one of them sees a given
press, so check each button's presses in one place.

## The screen

The controller screen has 3 lines (0 to 2) of 15 characters (0 to 14).

```cpp
#include "main.h"

void opcontrol() {
    pros::Controller master(pros::E_CONTROLLER_MASTER);
    master.clear();
    pros::delay(50);
    std::uint32_t last_print = 0;
    while (true) {
        if (pros::millis() - last_print >= 50) {
            master.print(0, 0, "Battery %3.0f%%", pros::battery::get_capacity());
            last_print = pros::millis();
        }
        pros::delay(10);
    }
}
```

`print` takes a `printf` format; `set_text` takes a plain string.
`clear_line(line)` and `clear()` erase.

The controller takes a new line only about every 50 ms. Sending faster drops
the extra updates, so space them out as above, and keep text that doesn't
change out of the loop.

## Rumble

```cpp
#include "main.h"

void opcontrol() {
    pros::Controller master(pros::E_CONTROLLER_MASTER);
    master.rumble("-- .");
}
```

The pattern is made of `.` (short), `-` (long) and spaces (pauses), up to 8
characters. Rumble shares the 50 ms limit with the screen.

## Battery and connection

`is_connected()` returns 1 when the controller is connected.
`get_battery_capacity()` and `get_battery_level()` report its battery.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
