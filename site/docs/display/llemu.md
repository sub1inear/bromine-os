LLEMU {#llemu}
=====

LLEMU (Legacy LCD Emulator) shows eight lines of text with three buttons along
the bottom of the screen. It imitates the small LCD that VEX's older Cortex
system used, and it's the quickest way to show what a program is doing.

LLEMU comes with the `liblvgl` template, which new projects include. In a
project without it, code that uses LLEMU gets a compiler warning saying so;
install `liblvgl` (see @ref templates) to make it work.

## Showing text

```cpp
#include "main.h"

void initialize() {
    pros::lcd::initialize();
    pros::lcd::set_text(0, "Robot ready");
}

void opcontrol() {
    pros::Imu imu(10);
    while (true) {
        pros::lcd::print(1, "Heading: %.1f", imu.get_heading());
        pros::lcd::print(2, "Battery: %.0f%%", pros::battery::get_capacity());
        pros::delay(50);
    }
}
```

Call pros::lcd::initialize once before anything else. Lines are numbered 0 to
7. `set_text` shows a string and `print` takes a `printf` format.
`clear_line(line)` empties one line and `clear()` all of them.
`set_text_align(pros::lcd::Text_Align::CENTER)` (or `LEFT`, `RIGHT`) aligns
the text you set after the call.

LLEMU calls are safe from any task.

## Buttons

The three buttons along the bottom can run a function when pressed:

```cpp
#include "main.h"

int selected = 0;

void next() {
    selected = (selected + 1) % 3;
    pros::lcd::print(3, "Autonomous %d", selected);
}

void initialize() {
    pros::lcd::initialize();
    pros::lcd::register_btn2_cb(next);
    pros::lcd::print(3, "Autonomous %d", selected);
}
```

`register_btn0_cb`, `register_btn1_cb` and `register_btn2_cb` set the
functions for the left, center and right buttons. The function runs in the
display task, so keep it short: change a variable and update the text, then
return.

`read_buttons()` returns which buttons are held right now, as the bits
`LCD_BTN_LEFT`, `LCD_BTN_CENTER` and `LCD_BTN_RIGHT`.

@ref autonomous-selector builds a full autonomous selector with these buttons.

## Turning it off

pros::lcd::shutdown removes LLEMU from the screen, for example before drawing
your own interface with LVGL. `is_initialized()` says whether it is showing.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
