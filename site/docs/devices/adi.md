Three-wire ports (ADI) {#adi}
======================

The eight three-wire ports on the side of the brain, labeled A to H, are the
ADI (analog and digital interface) ports. They connect simpler devices: limit
switches, bumpers, potentiometers, line trackers, the old optical shaft
encoders, the ultrasonic rangefinder, LED strips and pneumatic solenoids.

All of them are in the pros::adi namespace. Ports are given as `'A'` to `'H'`
(lowercase works, and so do 1 to 8).

## Switches and bumpers

pros::adi::DigitalIn reads a limit switch, bumper or other on/off input.
`get_value()` returns 1 while pressed; `get_new_press()` returns 1 once per
press.

```cpp
#include "main.h"

void opcontrol() {
    pros::adi::DigitalIn limit('B');
    pros::Motor lift(10);
    while (true) {
        if (limit.get_value()) {
            lift.move(0);
            lift.tare_position();
        } else {
            lift.move(-40);
        }
        pros::delay(10);
    }
}
```

`pros::adi::Button` is the same class under another name.

## Pneumatics

pros::adi::Pneumatics drives a solenoid. Give it the port and whether the
piston starts extended:

```cpp
#include "main.h"

pros::adi::Pneumatics clamp('A', false);

void opcontrol() {
    pros::Controller master(pros::E_CONTROLLER_MASTER);
    while (true) {
        if (master.get_digital_new_press(DIGITAL_L1)) {
            clamp.toggle();
        }
        pros::delay(20);
    }
}
```

`extend()`, `retract()` and `toggle()` move it, and `is_extended()` says where
it is. If your solenoid is plumbed so that the piston extends when the signal
is off, pass `true` as the third argument (`extended_is_low`).

pros::adi::DigitalOut is the general form: `set_value(true)` or
`set_value(false)` on any three-wire port.

## Potentiometers and other analog sensors

pros::adi::Potentiometer reads a potentiometer's angle in degrees:

```cpp
#include "main.h"

void opcontrol() {
    pros::adi::Potentiometer pot('C', pros::E_ADI_POT_V2);
    while (true) {
        printf("Angle: %.1f\n", pot.get_angle());
        pros::delay(100);
    }
}
```

Use `pros::E_ADI_POT_V2` for the newer potentiometer V2 and
`pros::E_ADI_POT_EDR` (the default) for the older one.

pros::adi::AnalogIn reads any analog sensor, such as a line tracker, as a raw
value from 0 to 4095. Analog sensors drift a little, so calibrate them once at
start-up while the sensor sees its resting value:

```cpp
#include "main.h"

pros::adi::AnalogIn line('D');

void initialize() {
    line.calibrate();
}

void opcontrol() {
    while (true) {
        printf("Line: %ld\n", (long)line.get_value_calibrated());
        pros::delay(50);
    }
}
```

`calibrate()` takes about half a second and blocks while it runs.
`get_value_calibrated()` returns the reading minus the resting value. The names
`LineSensor`, `LightSensor` and `Accelerometer` are aliases for `AnalogIn`.

## Encoders

pros::adi::Encoder reads the optical shaft encoder, which uses two ports next to
each other (A and B, C and D, and so on). It counts 360 ticks per turn:

```cpp
#include "main.h"

void opcontrol() {
    pros::adi::Encoder wheel('E', 'F');
    while (true) {
        printf("Ticks: %ld\n", (long)wheel.get_value());
        pros::delay(50);
    }
}
```

Pass `true` as a third argument to count the other way. `reset()` sets it back
to zero. For new robots, the V5 Rotation Sensor (see @ref rotation) is more
precise and uses a smart port instead.

## Ultrasonic rangefinder

pros::adi::Ultrasonic takes its output (ping) port and input (echo) port.
`get_value()` returns the distance in tenths of a millimeter (10000 is one
meter), or 0 if nothing is in range.

## LED strips

pros::adi::Led drives an addressable LED strip on one port:

```cpp
#include "main.h"

pros::adi::Led strip('G', 30);

void opcontrol() {
    strip.set_all(0x0000FF);
    pros::delay(1000);
    for (int i = 0; i < strip.length(); i++) {
        strip[i] = i % 2 == 0 ? 0xFF0000 : 0x00FF00;
    }
    strip.update();
}
```

Colors are `0xRRGGBB`. `set_all`, `set_pixel`, `clear_pixel` and `clear_all`
send the change straight away. Writing through `strip[i]` only changes the
buffer; call `update()` to send it.

## Legacy motors

pros::adi::Motor drives a VEX 393 motor through a motor controller 29,
with `set_value(-127 to 127)`.

## The ADI expander

The three-wire expander adds eight more ports on a smart port. Every ADI class
takes a pair of the smart port and the three-wire port instead of a single
port:

```cpp
#include "main.h"

pros::adi::DigitalIn bumper({15, 'A'});
pros::adi::Encoder side({15, 'C', 'D'});
pros::adi::Pneumatics wings({15, 'H'}, false);
```

Everything else works the same. The C functions for the expander are
`ext_adi_*`; see the ADI Expander reference.

## Setting a port up by hand

pros::adi::Port configures a port as any type in `adi_port_config_e_t` and
reads or writes it raw. The classes above are easier; use it only for a device
they don't cover.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
