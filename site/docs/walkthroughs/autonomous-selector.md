Autonomous selector {#autonomous-selector}
===================

Most teams have more than one autonomous routine: one for each starting
position, and a skills routine. This walkthrough lets the drive team pick one
on the brain's screen before the match, using LLEMU's three buttons.

## The routines

Write each routine as its own function and list them in a table with a name
for the screen:

```cpp
#include "main.h"

void left_side() {
    printf("Running left side\n");
}

void right_side() {
    printf("Running right side\n");
}

void skills() {
    printf("Running skills\n");
}

struct Routine {
    const char* name;
    void (*run)();
};

const Routine routines[] = {
    {"Left side", left_side},
    {"Right side", right_side},
    {"Skills", skills},
};
constexpr int routine_count = sizeof(routines) / sizeof(routines[0]);
```

## Choosing

The left and right buttons step through the list. The center button confirms
the choice, so a bump to the screen during the match can't change it:

```cpp
#include "main.h"

#include <atomic>

void left_side() {}
void right_side() {}
void skills() {}

struct Routine {
    const char* name;
    void (*run)();
};

const Routine routines[] = {
    {"Left side", left_side},
    {"Right side", right_side},
    {"Skills", skills},
};
constexpr int routine_count = sizeof(routines) / sizeof(routines[0]);

std::atomic<int> selected{0};
std::atomic<bool> locked{false};

void show_selection() {
    pros::lcd::print(0, "Autonomous: %s", routines[selected].name);
    pros::lcd::set_text(1, locked ? "Locked in" : "< and > to choose, center to lock");
}

void previous() {
    if (!locked) {
        selected = (selected + routine_count - 1) % routine_count;
        show_selection();
    }
}

void lock() {
    locked = !locked;
    show_selection();
}

void next() {
    if (!locked) {
        selected = (selected + 1) % routine_count;
        show_selection();
    }
}

void initialize() {
    pros::lcd::initialize();
    pros::lcd::register_btn0_cb(previous);
    pros::lcd::register_btn1_cb(lock);
    pros::lcd::register_btn2_cb(next);
    show_selection();
}

void competition_initialize() {
    locked = false;
    show_selection();
}

void autonomous() {
    routines[selected].run();
}
```

How it fits together:

- `initialize` starts LLEMU and registers one function per button. The button
  functions run in the display task, so they only change two variables and
  redraw the text. The variables are `std::atomic` because the display task
  writes them and the autonomous task reads them.
- `competition_initialize` runs when the robot is connected to the field or a
  competition switch, so the selection is unlocked again before each match.
- `autonomous` runs whichever routine is selected.

## Remembering the choice

The selection is lost when the program restarts. To keep it between runs,
write it to the microSD card when it is locked, and read it back in
`initialize` (see @ref filesystem):

```cpp
#include "main.h"

int load_selection() {
    FILE* file = fopen("/usd/auton.txt", "r");
    int value = 0;
    if (file != nullptr) {
        if (fscanf(file, "%d", &value) != 1) {
            value = 0;
        }
        fclose(file);
    }
    return value;
}

void save_selection(int value) {
    FILE* file = fopen("/usd/auton.txt", "w");
    if (file != nullptr) {
        fprintf(file, "%d\n", value);
        fclose(file);
    }
}
```

Check the loaded value is in range before using it as an index.

## Testing

Upload, then press the buttons on the screen and watch the text change. To run
the chosen routine without a field, plug in a competition switch and switch it
to autonomous. The terminal prints which routine started.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
