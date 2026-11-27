Task notifications {#notifications}
==================

A notification wakes a task that is waiting for something to happen. It is
the lightest way for one task to signal another: no shared variable, no mutex,
and the waiting task uses no time until it is woken.

## Waiting and waking

```cpp
#include "main.h"

pros::Task* catapult_task = nullptr;

void catapult() {
    pros::Motor motor(7);
    while (true) {
        pros::Task::notify_take(true, TIMEOUT_MAX);
        motor.move_relative(360, 100);
        pros::delay(800);
    }
}

void initialize() {
    catapult_task = new pros::Task(catapult, "Catapult");
}

void opcontrol() {
    pros::Controller master(pros::E_CONTROLLER_MASTER);
    while (true) {
        if (master.get_digital_new_press(DIGITAL_R1)) {
            catapult_task->notify();
        }
        pros::delay(20);
    }
}
```

The catapult task sleeps in pros::Task::notify_take until the driver presses
R1. `notify()` wakes it, it fires once, and goes back to waiting. A press
while it is still firing is remembered and handled as soon as it waits again.

`notify_take(clear_on_exit, timeout)`:

- returns the task's notification value, or 0 if `timeout` milliseconds passed
  with no notification (`TIMEOUT_MAX` waits forever);
- with `clear_on_exit` true, resets the value to 0, so several notifications
  that arrived together count as one;
- with it false, subtracts one, so each notification is handled separately.

`notify_take` always works on the task that calls it, which is why it is a
static function.

## Sending a value

Every task has a 32-bit notification value. `notify()` adds one to it.
`notify_ext(value, action, &previous)` changes it in other ways:

| Action | Effect on the value |
| --- | --- |
| `NOTIFY_ACTION_INCR` | Add one (what `notify()` does) |
| `NOTIFY_ACTION_BITS` | OR in `value`, to set flags |
| `NOTIFY_ACTION_OWRITE` | Replace it with `value` |
| `NOTIFY_ACTION_NO_OWRITE` | Replace it only if the task has no notification waiting; returns 0 if one was waiting |
| `NOTIFY_ACTION_NONE` | Leave it alone, but still wake the task |

Pass `nullptr` for `previous` if you don't need the old value.

With bits, one task can wait for several kinds of event:

```cpp
#include "main.h"

constexpr std::uint32_t BALL_SEEN = 1 << 0;
constexpr std::uint32_t STOP = 1 << 1;

pros::Task* sorter = nullptr;

void sort_balls() {
    while (true) {
        std::uint32_t events = pros::Task::notify_take(true, TIMEOUT_MAX);
        if (events & STOP) {
            return;
        }
        if (events & BALL_SEEN) {
            printf("Ball\n");
        }
    }
}

void initialize() {
    sorter = new pros::Task(sort_balls, "Sorter");
}

void opcontrol() {
    sorter->notify_ext(BALL_SEEN, NOTIFY_ACTION_BITS, nullptr);
    pros::delay(100);
    sorter->notify_ext(STOP, NOTIFY_ACTION_BITS, nullptr);
}
```

`notify_clear()` clears a notification that is waiting without handling it.

## Being told when a task ends

`join()` waits until another task has finished. The C function
`task_notify_when_deleting(target, task, value, action)` goes further: it
sends a notification to `task` when `target` is deleted, which is useful for
cleaning up after a task you don't control. It is declared in `pros/apix.h`,
which `main.h` doesn't include.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
