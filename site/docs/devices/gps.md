GPS sensor {#gps}
==========

The V5 GPS (Game Positioning System) Sensor finds the robot's position on the
field by looking at the coded strips around the field walls with a camera.
pros::Gps reads it. Positions are in meters, with (0, 0) at the center of the
field.

## Setting up

Tell the sensor where it is mounted, relative to the robot's center of
turning, so it reports the robot's position rather than its own:

```cpp
#include "main.h"

pros::Gps gps(12, -0.10, 0.05);

void opcontrol() {
    while (true) {
        pros::gps_status_s_t status = gps.get_position_and_orientation();
        printf("x %.2f y %.2f heading %.1f error %.3f\n", status.x, status.y, gps.get_heading(), gps.get_error());
        pros::delay(100);
    }
}
```

The two numbers after the port are the sensor's x and y offset from the center
of turning, in meters. Other constructors also take a starting position and
heading, and `initialize_full`, `set_offset` and `set_position` change them
later.

## Readings

| Function | Returns |
| --- | --- |
| `get_position()`, `get_position_x()`, `get_position_y()` | Position in meters |
| `get_heading()` | Heading, 0 to 360 degrees |
| `get_position_and_orientation()` | Position, pitch, roll and yaw in one struct |
| `get_error()` | Estimated error of the position, in meters |
| `get_gyro_rate()`, `get_accel()` | Rotation rate and acceleration from its internal sensors |

## How well it works

The sensor needs to see the field strips. Mount it high enough that robots and
game pieces don't block its view, and facing a wall for as much of the match as
you can. When it can't see a strip it estimates from its internal sensors and
`get_error()` grows. Many teams combine it with tracking wheels: trust the
tracking wheels over short moves, and use the GPS to correct them when
`get_error()` is small.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
