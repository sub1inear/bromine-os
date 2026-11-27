Link {#link}
====

Two robots, each with a V5 radio on a smart port, can send data to each other
over VEXlink. One radio is the transmitter and the other the receiver; data can
flow both ways once they are linked. pros::Link sets it up.

## Setting up

Both robots create a link with the same id, one as each type:

```cpp
#include "main.h"

pros::Link* radio = nullptr;

void initialize() {
    radio = new pros::Link(20, "team1234-pair", pros::E_LINK_TX);
}
```

```cpp
#include "main.h"

pros::Link* radio = nullptr;

void initialize() {
    radio = new pros::Link(20, "team1234-pair", pros::E_LINK_RX);
}
```

`pros::E_LINK_TX` and `pros::E_LINK_RX` are short names for
`E_LINK_TRANSMITTER` and `E_LINK_RECIEVER` (spelled that way in the API). The
id can be any string; it keeps your two robots from linking with someone
else's. Linking takes one to two seconds after the constructor; `connected()`
returns true once it has.

The last constructor argument, `ov`, defaults to true. It lets the link use the
radio even when the radio is also the one the controller connects through.
Only one link radio per brain is supported.

## Sending and receiving

`transmit` sends a message with a start byte and checksum, and `receive`
reads one. Both take a pointer and a size, so any plain struct can be sent:

```cpp
#include "main.h"

struct Message {
    std::int32_t x;
    std::int32_t y;
    std::uint8_t ready;
};

pros::Link radio(20, "team1234-pair", pros::E_LINK_TX);

void opcontrol() {
    while (true) {
        if (radio.connected()) {
            Message message = {10, 20, 1};
            radio.transmit(&message, sizeof(message));
        }
        pros::delay(50);
    }
}
```

On the other robot:

```cpp
#include "main.h"

struct Message {
    std::int32_t x;
    std::int32_t y;
    std::uint8_t ready;
};

pros::Link radio(20, "team1234-pair", pros::E_LINK_RX);

void opcontrol() {
    while (true) {
        Message message;
        if (radio.raw_receivable_size() >= sizeof(message) &&
            radio.receive(&message, sizeof(message)) == sizeof(message)) {
            printf("x %ld y %ld ready %d\n", (long)message.x, (long)message.y, message.ready);
        }
        pros::delay(10);
    }
}
```

Both robots must use the same struct definition. Messages and buffers are at
most `LINK_BUFFER_SIZE` (512) bytes, and the radio's bandwidth is limited, so
send small messages a few times a second rather than large ones constantly.

`transmit_raw` and `receive_raw` send bytes without the framing, and
`clear_receive_buf()` throws away anything waiting.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
