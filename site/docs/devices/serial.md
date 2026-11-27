Generic serial {#serial}
==============

Any smart port can be used as a plain serial port, to talk to hardware that
isn't a VEX device: a microcontroller, a custom sensor board, or another
computer. pros::Serial reads and writes it. The smart port carries RS-485
signal levels, so most hardware needs an adapter in between.

`main.h` doesn't include the serial header, so include `pros/serial.hpp` (or
`pros/serial.h` from C) yourself:

```cpp
#include "main.h"
#include "pros/serial.hpp"

pros::Serial port(15, 115200);

void opcontrol() {
    std::uint8_t request[] = {'P', 'I', 'N', 'G', '\n'};
    port.write(request, sizeof(request));
    pros::delay(20);
    while (port.get_read_avail() > 0) {
        printf("%c", (char)port.read_byte());
    }
    pros::delay(100);
}
```

## Functions

| Function | What it does |
| --- | --- |
| `set_baudrate(baud)` | Change the speed; the constructor sets it too |
| `write(buffer, length)`, `write_byte(byte)` | Queue bytes to send; returns how many were queued |
| `get_write_free()` | How many bytes the output buffer has room for |
| `get_read_avail()` | How many bytes have arrived and are waiting |
| `read(buffer, length)`, `read_byte()` | Take bytes that have arrived; `read_byte` returns -1 when none are waiting |
| `peek_byte()` | Look at the next byte without taking it |
| `flush()` | Throw away everything in the buffers |

Reading never waits for data; check `get_read_avail()` or read in a loop with a
delay, ideally in a task of its own.

## As a file

The same port can also be opened as a file named after its number, which is
handy with code written for C streams:

```cpp
#include "main.h"

void initialize() {
    FILE* port = fopen("/dev/15", "w");
    if (port != nullptr) {
        fprintf(port, "hello\n");
        fclose(port);
    }
}
```

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
