Distance sensor {#distance}
===============

The V5 Distance Sensor measures the distance to the nearest object in front of
it with a laser. pros::Distance reads it.

```cpp
#include "main.h"

void autonomous() {
    pros::Distance front(5);
    pros::MotorGroup drive({1, 2, -3, -4});
    drive.move(60);
    while (front.get_distance() > 150) {
        pros::delay(10);
    }
    drive.brake();
}
```

This drives forward until something is 150 mm away.

## Readings

| Function | Returns |
| --- | --- |
| `get_distance()` | Distance in millimeters. `get()` is the same. |
| `get_confidence()` | How sure the sensor is, 0 to 63, where 63 is the most confident. Only measured beyond 200 mm; closer than that it reports 10. |
| `get_object_size()` | A rough size of the object, 0 to 400. An 18 by 30 inch grey card reads about 75 in normal room light. |
| `get_object_velocity()` | How fast the object is approaching or moving away, in meters per second |

The sensor works best on flat, light-colored surfaces facing it. Dark, shiny or
angled surfaces reflect less and may read farther away than they are, or not at
all. Check `get_confidence()` when a reading beyond 200 mm matters.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
