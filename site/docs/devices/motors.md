Motors {#motors}
======

pros::Motor controls one V5 or EXP smart motor. pros::MotorGroup controls
several as one, which is how drivetrains are usually written. Both have the
same functions.

## Creating a motor

```cpp
#include "main.h"

pros::Motor arm(8, pros::v5::MotorGears::red, pros::v5::MotorUnits::degrees);
pros::Motor intake(-9);
```

- The first argument is the port. A negative port reverses the motor, so
  positive speeds spin it the other way. That is easier than remembering which
  motors need negative numbers in the code.
- The second is the gear cartridge: `red` (100 RPM), `green` (200 RPM) or
  `blue` (600 RPM). Also spelled `rpm_100`, `ratio_36_to_1` and so on. It sets
  the speed range for velocity commands. Leave it out to keep whatever the
  motor is set to. The motor can't tell which cartridge is in it.
- The third is the unit for positions: `degrees`, `rotations` or `counts`
  (raw encoder ticks). Leave it out to keep the current setting, which starts
  as degrees.

## Moving

There are four ways to command a motor, from simplest to most controlled.

| Function | Argument | Use it for |
| --- | --- | --- |
| `move(power)` | -127 to 127 | Driving from a joystick |
| `move_voltage(mv)` | -12000 to 12000 millivolts | Your own control loop, where you want the exact voltage |
| `move_velocity(rpm)` | RPM, up to the cartridge's limit | Holding a speed under changing load, such as a flywheel |
| `move_absolute(position, rpm)`, `move_relative(distance, rpm)` | Position in the motor's units, and a top speed | Moving to a position, such as an arm or lift |

`move` and `move_voltage` set the voltage and let the speed follow the load.
`move_velocity` and the position moves use the motor's built-in controller,
which adjusts the voltage to hit the target.

To stop, call `brake()`, or `move(0)`. What the motor does then depends on its
brake mode:

| Mode | Behavior |
| --- | --- |
| `pros::v5::MotorBrake::coast` | Spins freely to a stop |
| `pros::v5::MotorBrake::brake` | Stops quickly, then can be turned by hand |
| `pros::v5::MotorBrake::hold` | Stops and actively holds its position |

```cpp
#include "main.h"

void initialize() {
    pros::Motor lift(10);
    lift.set_brake_mode(pros::v5::MotorBrake::hold);
}
```

## Moving to a position

The position moves return straight away; the motor keeps working in the
background. To wait until it gets there, check its position:

```cpp
#include "main.h"

#include <cmath>

void autonomous() {
    pros::Motor arm(8, pros::v5::MotorGears::red, pros::v5::MotorUnits::degrees);
    arm.tare_position();
    arm.move_absolute(90, 60);
    while (std::fabs(arm.get_position() - 90) > 2) {
        pros::delay(10);
    }
    printf("Arm is up\n");
}
```

Add a time limit in real code, in case something blocks the arm.

`tare_position()` makes the current position zero. `set_zero_position(p)`
makes the current position `p` instead.

## Reading the motor

| Function | Returns |
| --- | --- |
| `get_position()` | Position in the motor's units |
| `get_actual_velocity()` | Speed in RPM |
| `get_target_position()`, `get_target_velocity()` | The last target you set |
| `get_voltage()` | Voltage applied, in millivolts |
| `get_current_draw()` | Current, in milliamps |
| `get_torque()` | Torque, in newton-meters |
| `get_power()` | Power, in watts |
| `get_temperature()` | Temperature in degrees Celsius |
| `get_efficiency()` | Efficiency, 0 to 100 percent |
| `is_over_temp()`, `is_over_current()` | 1 when the motor is limiting itself |

V5 motors reduce their own power when they get hot, and `is_over_temp()`
reports it. Print `get_temperature()` if a mechanism gets weaker as the match
goes on.

## Limits

`set_current_limit(ma)` caps the current, up to 2500 mA for a V5 motor.
Lower limits are useful when one mechanism shouldn't take power from the
drivetrain. `set_voltage_limit(mv)` caps the voltage.

## Motor groups

A pros::MotorGroup takes a list of ports and controls them together:

```cpp
#include "main.h"

pros::MotorGroup left_drive({1, -2, 3}, pros::v5::MotorGears::blue);
pros::MotorGroup right_drive({-4, 5, -6}, pros::v5::MotorGears::blue);

void opcontrol() {
    pros::Controller master(pros::E_CONTROLLER_MASTER);
    while (true) {
        left_drive.move(master.get_analog(ANALOG_LEFT_Y));
        right_drive.move(master.get_analog(ANALOG_RIGHT_Y));
        pros::delay(20);
    }
}
```

Commands such as `move` and `set_brake_mode_all` go to every motor. Readings
such as `get_position()` come from the first motor unless you pass an index:
`get_position(2)` reads the third. The functions ending in `_all` return a
`std::vector` with one value per motor:

```cpp
#include "main.h"

void opcontrol() {
    pros::MotorGroup drive({1, 2, 3});
    for (double temperature : drive.get_temperature_all()) {
        printf("%.0f ", temperature);
    }
    printf("\n");
}
```

Groups can be combined with `+=` or `append()`, and a port removed with
`erase_port()`.

## The C API

Every function has a C version that takes the port: `motor_move(1, 127)`,
`motor_get_position(1)`, `motor_set_brake_mode(1, E_MOTOR_BRAKE_HOLD)`. In C a
negative port reverses the command too. See the C Motors reference.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
