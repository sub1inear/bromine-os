Rotation sensor {#rotation}
===============

The V5 Rotation Sensor measures the angle and speed of a shaft through it. It
is used on tracking wheels for position tracking, and on arms and lifts to know
their angle. pros::Rotation reads it.

```cpp
#include "main.h"

void opcontrol() {
    pros::Rotation tracking(11);
    tracking.reset_position();
    while (true) {
        printf("Position %ld, angle %ld, speed %ld\n",
               (long)tracking.get_position(),
               (long)tracking.get_angle(),
               (long)tracking.get_velocity());
        pros::delay(50);
    }
}
```

## Readings

All three are in hundredths of a degree (centidegrees):

| Function | Returns |
| --- | --- |
| `get_position()` | Total rotation since the last reset; keeps counting past one turn. 36000 is one full turn. |
| `get_angle()` | Angle within one turn, 0 to 36000 |
| `get_velocity()` | Speed in centidegrees per second |

To turn a tracking wheel's position into distance:

```cpp
#include "main.h"

#include <numbers>

constexpr double WHEEL_DIAMETER = 2.75;

double travelled(pros::Rotation& sensor) {
    double turns = sensor.get_position() / 36000.0;
    return turns * WHEEL_DIAMETER * std::numbers::pi;
}

void opcontrol() {
    pros::Rotation wheel(11);
    printf("%.2f inches\n", travelled(wheel));
}
```

## Setting up

- `set_reversed(true)` counts the other way, for a sensor mounted backwards.
  `reverse()` flips the current direction and `get_reversed()` reads it.
- `reset_position()` sets the position to zero, and `set_position(value)` sets
  it to a value in centidegrees.
- `set_data_rate(ms)` changes how often the sensor reports, down to 5 ms.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
