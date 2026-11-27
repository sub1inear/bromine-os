Troubleshooting {#troubleshooting}
===============

Start with **Bromine: Check Installation** in VS Code, or `bromine doctor` in a
terminal. It checks the CLI, the toolchain, the project, connected devices and
the depots, and says what is wrong for most problems below.

## Setup

**The extension's setup fails or hangs.** It needs to download a few hundred
megabytes from GitHub, Arm and xPack the first time. Check the network,
then run **Bromine: Install CLI and Toolchain**. **Bromine: Show Output** has
the details of what failed.

**`bromine make` says the toolchain is not installed.** Run `bromine toolchain
install`. To use a toolchain on your `PATH` instead, set
`BROMINE_SYSTEM_TOOLCHAIN=1`.

## Building

**Every line has red squiggles but the build works.** The editor hasn't found
`compile_commands.json`. Build once so it exists. With Microsoft's C/C++
extension, check that `bromine.configureIntelliSense` is on and that you
haven't set `C_Cpp.default.compileCommands` to something else. With clangd,
make sure the C/C++ extension's IntelliSense is turned off so the two don't
fight.

**`undefined reference to` a function you wrote.** The file that defines it
isn't being compiled (is it under `src/`?), or it is defined in a `.c` file and
called from C++ without `extern "C"`. See @ref c-and-cpp.

**`undefined reference to` a library function.** The library's template isn't
installed in this project, or it was built for a kernel version the project
doesn't have. `bromine conductor info-project` lists what is installed.

**Strange errors after switching kernels or updating a library.** Old object
files are left in `bin/`. Run `bromine make clean`, then build again.

## Connecting

**No brain found.** Check that the brain is on, the cable carries data (some
USB cables only charge), and nothing else has the port open: close other
terminals, the PROS extension and VEXcode. On Linux, check you are in the
`dialout` group (see @ref installing). `bromine lsusb` lists what the computer
sees.

**Upload works by USB but not through the controller.** The controller must be
paired with the brain and both must be on. Radio uploads are slower; keep
hot/cold linking on so most uploads only send the hot image. See
@ref uploading.

**The terminal shows nothing.** Make sure the program is running and prints
whole lines (ending in `\n`). Only one program can have the brain's serial port
open at a time.

## Running

**The program starts but the robot doesn't move.** Check the port numbers in
the code against where things are plugged in. Device functions return
`PROS_ERR` and set `errno` to `ENODEV` when the port has nothing, or the wrong
device, on it; print the result to see. See @ref conventions.

**A motor runs the wrong way.** Make its port negative, or call
`set_reversed(true)`.

**The robot keeps doing something from autonomous during driver control.** A
task you started in `autonomous` is still running. Tasks you create aren't
stopped when the competition mode changes. See @ref competition.

**Everything else stops while one part of the program runs.** A loop without a
pros::delay is keeping other tasks from running. See @ref multitasking.

**The brain shows `Fatal error`.** See @ref debugging.

**The controller screen doesn't update.** The controller accepts a new line of
text only every 50 ms or so, and drops updates sent faster. Update it from a
loop with at least a 50 ms delay. See @ref controller.

## Templates

**A library doesn't show up.** Refresh the Templates view, or run `bromine
conductor query-templates --force-refresh`. Check that its depot is listed in
`bromine conductor query-depots`, and that the library supports the project's
kernel version.

**The depots and cache are in a bad state.** **Reset Conductor** in the
Templates view (or `bromine conductor reset`) forgets everything and restores
the default depots. Templates download again the next time they are needed.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
