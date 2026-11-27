Inertial sensor {#imu}
===============

The V5 Inertial Sensor measures how the robot is turned and tilted, and its
acceleration. Most robots use it to know which way they are facing.
pros::Imu reads it.

## Calibrating

The sensor has to calibrate before its readings mean anything. Calibration
takes about two seconds, and the robot must stay completely still while it
runs. Do it in `initialize`:

```cpp
#include "main.h"

pros::Imu imu(10);

void initialize() {
    imu.reset(true);
}
```

`reset(true)` waits until calibration is done. `reset()` (or `reset(false)`)
starts it and returns straight away; check `is_calibrating()` before you rely
on the readings. Calibration also sets every angle back to zero.

## Which angle to use

| Function | Range | Use it for |
| --- | --- | --- |
| `get_heading()` | 0 to 360, wrapping around | Which way the robot faces, like a compass |
| `get_rotation()` | Unbounded; keeps counting past 360 | Turning a number of degrees, and turn controllers |
| `get_yaw()` | -180 to 180 | The same as heading, centered on zero |
| `get_pitch()`, `get_roll()` | -180 to 180 | Tilt, for example climbing a ramp |

All are in degrees. Heading and rotation increase as the robot turns
clockwise, seen from above, with the sensor mounted flat.

For turning, `get_rotation()` avoids the jump from 359 to 0:

```cpp
#include "main.h"

#include <cmath>

pros::Imu imu(10);
pros::MotorGroup left({1, 2, 3});
pros::MotorGroup right({-4, -5, -6});

void turn_to(double target) {
    while (true) {
        double error = target - imu.get_rotation();
        if (std::fabs(error) < 1) {
            break;
        }
        double power = error * 2;
        left.move(power);
        right.move(-power);
        pros::delay(10);
    }
    left.brake();
    right.brake();
}

void autonomous() {
    turn_to(90);
    turn_to(0);
}
```

This is a proportional controller only. Real turns usually need more (a
minimum power, a derivative term and a timeout); libraries such as LemLib and
EZ-Template include tuned ones.

## Zeroing

`tare_heading()`, `tare_rotation()`, `tare_yaw()`, `tare_pitch()` and
`tare_roll()` set one reading back to zero. `tare()` zeroes them all.
`set_heading(value)` and `set_rotation(value)` set a reading to a value of your
choice, for example the angle the robot starts each match at.

## Other readings

- `get_gyro_rate()`: rotation speed around each axis, in degrees per second.
- `get_accel()`: acceleration along each axis, in g.
- `get_euler()` and `get_quaternion()`: the full orientation at once.
- `get_status()`: whether it is calibrating or has an error.

`set_data_rate(ms)` changes how often the sensor sends readings, in steps of 5
ms. The default is 10 ms.

## Mounting

Mount the sensor flat and firmly, away from motors that vibrate. Small errors
add up over a match; a sensor that moves on its mount adds them quickly.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
