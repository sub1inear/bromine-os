Timing {#timing}
======

## Waiting

pros::delay pauses the calling task for a number of milliseconds and lets
other tasks run in the meantime:

```cpp
#include "main.h"

void autonomous() {
    pros::Motor claw(3);
    claw.move(-60);
    pros::delay(500);
    claw.move(0);
}
```

The scheduler runs at 1 kHz, so 1 ms is the shortest delay and every delay is
a whole number of milliseconds.

## Loops that run at a fixed rate

A loop with `pros::delay(10)` at the end runs a little slower than every 10 ms,
because the work in the loop takes time as well. For control loops where the
period matters, such as a PID controller, use pros::Task::delay_until. It
waits until a fixed time after the previous wake-up, so the work time doesn't
add up:

```cpp
#include "main.h"

void opcontrol() {
    pros::Motor arm(8);
    double target = 90;
    std::uint32_t now = pros::millis();
    while (true) {
        double error = target - arm.get_position();
        arm.move_voltage((std::int32_t)(error * 100));
        pros::Task::delay_until(&now, 10);
    }
}
```

`now` is updated on each call. Set it with pros::millis right before the loop.

## Clocks

| Function | Returns |
| --- | --- |
| pros::millis | Milliseconds since the program started, as `std::uint32_t` |
| pros::micros | Microseconds since the program started, as `std::uint64_t` |
| pros::Clock::now | A `std::chrono` time point in milliseconds |

`millis()` wraps around after about 49 days, which won't happen during a
match. Subtract two readings to measure a duration:

```cpp
#include "main.h"

void autonomous() {
    std::uint32_t start = pros::millis();
    pros::Motor intake(8);
    intake.move(127);
    while (pros::millis() - start < 1500) {
        pros::delay(10);
    }
    intake.move(0);
}
```

pros::Clock works with `<chrono>`, which makes units harder to mix up:

```cpp
#include "main.h"

#include <chrono>

using namespace std::chrono_literals;

void autonomous() {
    auto deadline = pros::Clock::now() + 2s;
    while (pros::Clock::now() < deadline) {
        pros::delay(10);
    }
}
```

## Timeouts

Functions that wait, such as pros::Mutex::take and pros::Task::notify_take,
take a timeout in milliseconds. `TIMEOUT_MAX` means wait forever.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
