Vision sensor {#vision}
=============

The original V5 Vision Sensor finds blobs of color in its camera image. You
teach it up to seven colors, called signatures, and it reports where each one
is. pros::Vision reads it. For the newer AI Vision Sensor, see @ref aivision.

## Teaching it colors

Signatures are easiest to make with the VEX Vision Utility: point the sensor
at the object, draw a box around it and save the signature. The utility shows
the numbers for each signature. Copy them into
pros::Vision::signature_from_utility:

```cpp
#include "main.h"

pros::Vision camera(9);

void initialize() {
    pros::vision_signature_s_t red =
        pros::Vision::signature_from_utility(1, 8973, 11143, 10058, -2119, -1053, -1586, 5.4, 0);
    camera.set_signature(1, &red);
}
```

The arguments are the signature's id (1 to 7) followed by the values the
utility prints, in the same order. Set them from the program at start-up, so
the robot doesn't depend on what was last saved in the sensor.

## Finding objects

```cpp
#include "main.h"

pros::Vision camera(9);

void opcontrol() {
    while (true) {
        pros::vision_object_s_t biggest = camera.get_by_sig(0, 1);
        if (biggest.signature != VISION_OBJECT_ERR_SIG) {
            printf("x %d, width %d\n", biggest.x_middle_coord, biggest.width);
        }
        pros::delay(50);
    }
}
```

- `get_by_sig(n, id)` returns the `n`th largest object of a signature; 0 is
  the largest.
- `get_by_size(n)` does the same across all signatures.
- `read_by_sig` and `read_by_size` fill an array with several objects at once.
- `get_object_count()` says how many objects the sensor sees.

When there is no such object, the returned object's `signature` is
`VISION_OBJECT_ERR_SIG`.

Each object has its position (`left_coord`, `top_coord`, `x_middle_coord`,
`y_middle_coord`), size (`width`, `height`) and signature. The image is
`VISION_FOV_WIDTH` (316) by `VISION_FOV_HEIGHT` (212) pixels. By default (0, 0)
is the top-left corner; construct the sensor with `E_VISION_ZERO_CENTER`, or
call `set_zero_point`, to put it in the middle, which makes aiming simpler.

## Turning toward an object

```cpp
#include "main.h"

pros::Vision camera(9, pros::E_VISION_ZERO_CENTER);
pros::MotorGroup left({1, 2});
pros::MotorGroup right({-3, -4});

void autonomous() {
    for (int i = 0; i < 200; i++) {
        pros::vision_object_s_t target = camera.get_by_sig(0, 1);
        int turn = target.signature == VISION_OBJECT_ERR_SIG ? 0 : target.x_middle_coord / 2;
        left.move(turn);
        right.move(-turn);
        pros::delay(10);
    }
    left.brake();
    right.brake();
}
```

## Color codes

A color code is two to five signatures next to each other, such as a red
stripe beside a blue one. They are less likely to match something by accident.
`create_color_code(1, 2)` makes one, and `get_by_code` and `read_by_code` find
it.

## Other settings

`set_exposure`, `set_white_balance` and `set_auto_white_balance` adjust the
camera for the field's lighting. `set_led` sets the color of the light on the
front, and `clear_led` returns it to showing what it detects.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
