Clawbot {#clawbot}
=======

This walkthrough programs a clawbot: a two-motor drivetrain, an arm that lifts
and a claw that grabs. It fits the VEX V5 Clawbot kit, and any robot with the
same parts.

## Wiring

| Part | Port |
| --- | --- |
| Left drive motor | 1 |
| Right drive motor | 10, reversed |
| Arm motor | 8 |
| Claw motor | 3 |
| Arm limit switch (pressed when the arm is all the way down) | A |

If your robot is wired differently, change the numbers in the code. If a motor
spins the wrong way, flip the sign of its port.

## Step 1: drive

Create a project (see @ref first-project) and replace `src/main.cpp` with:

```cpp
#include "main.h"

pros::Controller master(pros::E_CONTROLLER_MASTER);
pros::Motor left_drive(1, pros::v5::MotorGears::green);
pros::Motor right_drive(-10, pros::v5::MotorGears::green);

void opcontrol() {
    while (true) {
        int forward = master.get_analog(ANALOG_LEFT_Y);
        int turn = master.get_analog(ANALOG_RIGHT_X);
        left_drive.move(forward + turn);
        right_drive.move(forward - turn);
        pros::delay(20);
    }
}
```

The devices are globals, so every function in the file can use them. The loop
reads the joysticks 50 times a second and sets the motors. Adding `turn` to one
side and subtracting it from the other makes the robot spin in place when only
the right stick moves.

Build and upload it, then drive around. If the robot drives backwards, swap
the signs of both drive ports; if it turns the wrong way, swap the `+` and `-`.

## Step 2: the arm

The arm goes up while R1 is held and down while R2 is held. It should hold its
position otherwise, instead of falling:

```cpp
#include "main.h"

pros::Controller master(pros::E_CONTROLLER_MASTER);
pros::Motor left_drive(1, pros::v5::MotorGears::green);
pros::Motor right_drive(-10, pros::v5::MotorGears::green);
pros::Motor arm(8, pros::v5::MotorGears::red);
pros::adi::DigitalIn arm_limit('A');

void initialize() {
    arm.set_brake_mode(pros::v5::MotorBrake::hold);
}

void opcontrol() {
    while (true) {
        int forward = master.get_analog(ANALOG_LEFT_Y);
        int turn = master.get_analog(ANALOG_RIGHT_X);
        left_drive.move(forward + turn);
        right_drive.move(forward - turn);

        if (master.get_digital(DIGITAL_R1)) {
            arm.move(100);
        } else if (master.get_digital(DIGITAL_R2) && !arm_limit.get_value()) {
            arm.move(-100);
        } else {
            arm.brake();
        }

        pros::delay(20);
    }
}
```

The arm motor uses the red (100 RPM) cartridge for torque. With the `hold`
brake mode, `brake()` keeps the arm where it is. The limit switch stops the arm
from being driven down into the robot.

## Step 3: the claw

The claw opens and closes with L1 and L2. A claw holding an object would stall
its motor at full power, which overheats it, so the current is limited:

```cpp
#include "main.h"

pros::Controller master(pros::E_CONTROLLER_MASTER);
pros::Motor left_drive(1, pros::v5::MotorGears::green);
pros::Motor right_drive(-10, pros::v5::MotorGears::green);
pros::Motor arm(8, pros::v5::MotorGears::red);
pros::Motor claw(3, pros::v5::MotorGears::green);
pros::adi::DigitalIn arm_limit('A');

void initialize() {
    arm.set_brake_mode(pros::v5::MotorBrake::hold);
    claw.set_brake_mode(pros::v5::MotorBrake::hold);
    claw.set_current_limit(1200);
}

void opcontrol() {
    while (true) {
        int forward = master.get_analog(ANALOG_LEFT_Y);
        int turn = master.get_analog(ANALOG_RIGHT_X);
        left_drive.move(forward + turn);
        right_drive.move(forward - turn);

        if (master.get_digital(DIGITAL_R1)) {
            arm.move(100);
        } else if (master.get_digital(DIGITAL_R2) && !arm_limit.get_value()) {
            arm.move(-100);
        } else {
            arm.brake();
        }

        if (master.get_digital(DIGITAL_L1)) {
            claw.move(80);
        } else if (master.get_digital(DIGITAL_L2)) {
            claw.move(-80);
        } else {
            claw.brake();
        }

        pros::delay(20);
    }
}
```

## Step 4: an autonomous routine

Autonomous drives forward, picks something up and backs away. Distances use
the motors' built-in position control, in degrees of wheel rotation:

```cpp
#include "main.h"

#include <cmath>

pros::Controller master(pros::E_CONTROLLER_MASTER);
pros::Motor left_drive(1, pros::v5::MotorGears::green, pros::v5::MotorUnits::degrees);
pros::Motor right_drive(-10, pros::v5::MotorGears::green, pros::v5::MotorUnits::degrees);
pros::Motor arm(8, pros::v5::MotorGears::red, pros::v5::MotorUnits::degrees);
pros::Motor claw(3, pros::v5::MotorGears::green);

void wait_until_settled(pros::Motor& motor, std::uint32_t timeout) {
    std::uint32_t start = pros::millis();
    while (std::fabs(motor.get_target_position() - motor.get_position()) > 5 &&
           pros::millis() - start < timeout) {
        pros::delay(10);
    }
}

void drive(double degrees, std::int32_t speed) {
    left_drive.move_relative(degrees, speed);
    right_drive.move_relative(degrees, speed);
    wait_until_settled(left_drive, 3000);
}

void autonomous() {
    claw.move(-80);
    pros::delay(400);
    claw.brake();

    drive(720, 100);

    claw.move(80);
    pros::delay(600);
    claw.brake();

    arm.move_relative(200, 60);
    wait_until_settled(arm, 2000);

    drive(-720, 100);
}
```

Each step waits until the motor gets within 5 degrees of its target, or a
timeout passes, so a stuck robot doesn't stop the routine forever. Combine
this with the code from step 3 (one `main.cpp` with all the globals,
`initialize`, `autonomous` and `opcontrol`), and test it from a competition
switch, or by calling `autonomous()` from a button as in @ref competition.

## Where to go next

- Replace the timed claw moves with a check of `claw.get_current_draw()` to
  stop when the claw closes on something.
- Use an inertial sensor for turns (see @ref imu).
- Show the battery level and arm position on the screen with LLEMU
  (see @ref llemu).
- Add a way to pick between several autonomous routines:
  @ref autonomous-selector.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
