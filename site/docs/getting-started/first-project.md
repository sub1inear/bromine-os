Your first project {#first-project}
==================

This page creates a project, builds it, uploads it to a brain and reads its
output. Each step shows the extension first and then the same thing from the
command line.

## Create the project

In VS Code, run **Bromine: New Project** from the command palette, or click
**New Project** in the title bar of the Bromine sidebar. Pick an empty folder
and give the project a name. The extension creates it with the newest Bromine
kernel and opens it.

From a terminal:

```sh
bromine conductor new-project my-robot
cd my-robot
```

Either way you get the kernel template, the `liblvgl` template (which the LLEMU
text display needs) and a first build. See @ref project-structure for what each
file is.

## Look at the code

`src/main.cpp` already has a complete program. Its `opcontrol` function drives
two motor groups with the controller's joysticks:

```cpp
#include "main.h"

void opcontrol() {
    pros::Controller master(pros::E_CONTROLLER_MASTER);
    pros::MotorGroup left_mg({1, -2, 3});
    pros::MotorGroup right_mg({-4, 5, -6});

    while (true) {
        int dir = master.get_analog(ANALOG_LEFT_Y);
        int turn = master.get_analog(ANALOG_RIGHT_X);
        left_mg.move(dir - turn);
        right_mg.move(dir + turn);
        pros::delay(20);
    }
}
```

The numbers are smart port numbers; a minus sign reverses that motor. Change
them to match your robot, or leave them as they are if nothing is plugged in.
The program runs either way.

## Build

Click **Build** in the Project view, or run **Bromine: Build** from the command
palette. From a terminal:

```sh
bromine make
```

Compiler errors appear in the Problems panel and as squiggles in the editor.
When the build succeeds, the Project view shows how large the program is and
when it was built.

## Upload

Plug the brain into the computer with a USB cable and turn it on. Then click
**Build & Upload**. The program goes to slot 1 and the brain shows the program
screen. Press **Run** in the Project view, or run it from the brain.

From a terminal:

```sh
bromine mu
bromine v5 run
```

`mu` is short for `make-upload`. With more than one brain connected, use
**Upload Here** on the brain you want in the Brain view. The CLI takes the port
as an argument instead; `bromine lsusb` lists them.

To upload without a cable, see @ref uploading.

## Read the output

Anything your program prints with `printf` or `std::cout` goes to the brain
terminal. Click **Terminal** in the Brain view, or run:

```sh
bromine terminal
```

Add a line to `initialize` and upload again to try it:

```cpp
#include "main.h"

void initialize() {
    printf("Hello from the brain\n");
}
```

The terminal shows that line when the program starts. See @ref terminal for
reading input and for the colors the terminal uses.

## Next steps

- @ref competition explains when `initialize`, `autonomous` and `opcontrol`
  run.
- @ref motors and @ref controller cover the two devices every robot uses.
- @ref clawbot builds a full driver-control program for the VEX Clawbot.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
