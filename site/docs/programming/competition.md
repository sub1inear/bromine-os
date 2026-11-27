Competition modes {#competition}
=================

You don't write a `main` function. The kernel calls five functions from
`main.h` at the right times, and you fill them in. Each runs in its own task.

| Function | Runs when | Task name |
| --- | --- | --- |
| `initialize()` | Once, as soon as the program starts | `User Initialization (PROS)` |
| `competition_initialize()` | The brain connects to field control or a competition switch while disabled | `User Comp. Init. (PROS)` |
| `disabled()` | The robot is disabled by field control or a competition switch | `User Disabled (PROS)` |
| `autonomous()` | The autonomous period starts | `User Autonomous (PROS)` |
| `opcontrol()` | Driver control starts, or right after `initialize` with nothing connected | `User Operator Control (PROS)` |

If you leave one out, the kernel uses an empty one.

## The order things happen in

1. The program starts and the kernel runs `initialize()`. Nothing else of
   yours runs until it returns. Use it to set up devices, calibrate the
   inertial sensor and start background tasks.
2. The kernel checks the competition state every 2 ms and starts the function
   that matches it:
   - not connected to anything: `opcontrol()`;
   - disabled: `disabled()`, or `competition_initialize()` if the brain has
     just been connected while disabled;
   - autonomous: `autonomous()`;
   - driver control: `opcontrol()`.
3. When the state changes, the kernel deletes the task running the old
   function and starts the new one, even if the old one hasn't returned.

When one of these functions returns, its task ends and nothing replaces it
until the state changes again. That's why `opcontrol` is normally a loop that
never returns.

## Tasks you start yourself

Only the task the kernel started is deleted on a state change. Tasks you
create with pros::Task keep running. A task started in `autonomous` that drives
the robot will keep driving it into driver control unless you stop it:

```cpp
#include "main.h"

pros::Task* intake_task = nullptr;

void run_intake() {
    pros::Motor intake(8);
    while (true) {
        intake.move(127);
        pros::delay(10);
    }
}

void autonomous() {
    intake_task = new pros::Task(run_intake);
    pros::delay(3000);
}

void opcontrol() {
    if (intake_task != nullptr) {
        intake_task->remove();
        delete intake_task;
        intake_task = nullptr;
    }
    while (true) {
        pros::delay(20);
    }
}
```

Tasks started in `initialize` are the right place for things that should run
for the whole match, such as position tracking. See @ref multitasking.

## Testing without a field

With nothing connected, the program goes straight to `opcontrol`. To test
`autonomous`, plug in a competition switch, or call it yourself from
`opcontrol` while you develop:

```cpp
#include "main.h"

void autonomous() {
    pros::Motor left(1);
    left.move_relative(1000, 100);
}

void opcontrol() {
    pros::Controller master(pros::E_CONTROLLER_MASTER);
    while (true) {
        if (master.get_digital_new_press(DIGITAL_X)) {
            autonomous();
        }
        pros::delay(20);
    }
}
```

Remove the shortcut before a competition.

## Reading the state

The pros::competition namespace tells you the current state from any task:

```cpp
#include "main.h"

void opcontrol() {
    while (true) {
        if (pros::competition::is_connected()) {
            printf("Field control: %d\n", pros::competition::is_field_control());
        }
        pros::delay(500);
    }
}
```

`is_autonomous()`, `is_disabled()`, `is_field_control()` and
`is_competition_switch()` return 1 or 0. `get_status()` returns all of them
as bits: `COMPETITION_DISABLED`, `COMPETITION_AUTONOMOUS`,
`COMPETITION_CONNECTED` and `COMPETITION_SYSTEM` (set for field control).

## Rules of thumb

- Keep `initialize` short. Until it returns, `disabled`, `autonomous` and
  `opcontrol` can't start. If you calibrate the inertial sensor there, that
  takes about two seconds.
- Use `competition_initialize` for anything that needs the driver at the
  field, such as an autonomous selector on the screen. It only runs when a
  competition system is connected. See @ref autonomous-selector.
- Put a pros::delay in every loop so other tasks get to run.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
