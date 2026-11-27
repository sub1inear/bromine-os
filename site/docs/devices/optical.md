Optical sensor {#optical}
==============

The V5 Optical Sensor sees the color and brightness of whatever is close in
front of it, how close it is, and hand gestures. Robots use it to sort game
pieces by color. pros::Optical reads it.

## Color

```cpp
#include "main.h"

void opcontrol() {
    pros::Optical eye(6);
    eye.set_led_pwm(100);
    while (true) {
        double hue = eye.get_hue();
        bool close = eye.get_proximity() > 200;
        if (close && (hue < 30 || hue > 330)) {
            printf("Red\n");
        } else if (close && hue > 180 && hue < 260) {
            printf("Blue\n");
        }
        pros::delay(20);
    }
}
```

| Function | Range |
| --- | --- |
| `get_hue()` | 0 to 360 degrees around the color wheel: red near 0, green near 120, blue near 240 |
| `get_saturation()` | 0 to 1: how strong the color is |
| `get_brightness()` | 0 to 1 |
| `get_proximity()` | 0 to 255; higher is closer |
| `get_rgb()` | Red, green, blue and brightness as a struct |
| `get_raw()` | The unprocessed clear, red, green and blue readings |

Hue is the most reliable way to tell colors apart, because it changes less
with distance and lighting than the RGB values do. Print the hue of each game
piece under your robot's lighting and pick the thresholds from what you see.

The sensor has a white LED for lighting the object. `set_led_pwm(0 to 100)`
sets its brightness. Turning it up makes readings steadier from one field to
the next.

`set_integration_time(ms)` changes how long each reading collects light, from
3 to 712 ms. Shorter is faster but noisier. The default suits most robots.

## Gestures

```cpp
#include "main.h"

void opcontrol() {
    pros::Optical eye(6);
    eye.enable_gesture();
    while (true) {
        pros::c::optical_direction_e_t gesture = eye.get_gesture();
        if (gesture == pros::c::UP) {
            printf("Up\n");
        } else if (gesture == pros::c::DOWN) {
            printf("Down\n");
        }
        pros::delay(50);
    }
}
```

`enable_gesture()` switches the sensor to gesture mode and
`disable_gesture()` switches it back. Color, brightness and proximity aren't
available while gestures are on. `get_gesture()` returns `UP`, `DOWN`, `LEFT`,
`RIGHT` or `NO_GESTURE`.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
