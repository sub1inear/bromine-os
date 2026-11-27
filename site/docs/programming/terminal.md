Printing and the terminal {#terminal}
=========================

While the brain is connected to a computer, by USB or through a controller,
your program's standard streams are connected to the brain terminal:

- `stdout` (`printf`, `puts`, `std::cout`) shows up as normal text;
- `stderr` (`fprintf(stderr, ...)`, `std::cerr`) shows up in red;
- `stdin` (`scanf`, `fgets`, `std::cin`) receives the lines you type.

Open the terminal with **Terminal** in the Brain view, or with `bromine
terminal`.

## Printing

```cpp
#include "main.h"

void opcontrol() {
    pros::Imu imu(10);
    std::uint32_t start = pros::millis();
    while (true) {
        printf("%lu ms: heading %.1f\n", (unsigned long)(pros::millis() - start), imu.get_heading());
        pros::delay(100);
    }
}
```

Output is buffered by line: text appears when you print a newline. Call
`fflush(stdout)` to send a partial line.

The connection is fast, but printing every few milliseconds from several tasks
adds up. Printing every 50 to 100 ms is enough to watch values change, and
keeps the terminal readable.

C++ streams work too. Include `<iostream>` and use `std::cout` and `std::cerr`
as usual. The sensor classes (pros::Imu, pros::Distance, pros::Optical,
pros::Rotation, pros::Gps) and most ADI classes can be printed directly, which
prints all their readings at once:

```cpp
#include "main.h"
#include <iostream>

void opcontrol() {
    pros::Imu imu(10);
    while (true) {
        std::cout << imu << std::endl;
        pros::delay(500);
    }
}
```

## Reading input

Lines you type in the terminal are sent to `stdin` when you press Enter.
Reading blocks the calling task until a line arrives, so read from a task of
its own if the rest of the program has to keep running:

```cpp
#include "main.h"

int target_speed = 0;

void read_commands() {
    char line[64];
    while (fgets(line, sizeof(line), stdin) != nullptr) {
        int speed;
        if (sscanf(line, "speed %d", &speed) == 1) {
            target_speed = speed;
            printf("Speed set to %d\n", speed);
        }
    }
}

void initialize() {
    pros::Task commands(read_commands, "Commands");
}

void opcontrol() {
    pros::Motor flywheel(5);
    while (true) {
        flywheel.move_velocity(target_speed);
        pros::delay(20);
    }
}
```

Type `speed 400` in the terminal to change the flywheel's speed while the
program runs.

## Saving output

`bromine terminal --output log.txt` writes everything to a file as well as
the screen. `bromine --json terminal` prints each piece of output as a JSON
object with its stream name, which is easy to read from a script.

## Streams

Under the hood the brain sends several streams over one serial connection, each
framed so the terminal can tell them apart. `stdout` is the `sout` stream,
`stderr` is `serr`, and kernel messages use `kdbg`. You can open your own
streams as files named `/ser/<name>`. The functions in `pros/apix.h`, which
`main.h` doesn't include, control the format:

- `serctl(SERCTL_DISABLE_COBS, NULL)` turns the framing off, so the serial
  port carries your bytes unchanged. Use this when the brain talks to a program
  of your own on the computer instead of the Bromine terminal. Open the
  terminal with `--raw` to see such output.
- `fdctl(fileno(stdout), SERCTL_NOBLKWRITE, NULL)` makes writes to that file
  return straight away when the output buffer is full, dropping the text,
  instead of waiting for room. `SERCTL_BLKWRITE` turns waiting back on.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
