Brain screen {#screen}
============

The pros::screen functions draw directly on the brain's 480 by 272 pixel
screen and read touches. They need no template and suit simple graphics, such
as a field map or a gauge.

## Drawing

Shapes use the current pen color; erasing uses the eraser color.

```cpp
#include "main.h"

void initialize() {
    pros::screen::set_eraser(pros::Color::black);
    pros::screen::erase();

    pros::screen::set_pen(pros::Color::red);
    pros::screen::fill_rect(10, 10, 110, 60);

    pros::screen::set_pen(pros::Color::white);
    pros::screen::draw_circle(240, 136, 40);
    pros::screen::draw_line(0, 271, 479, 0);

    pros::screen::print(pros::E_TEXT_MEDIUM, 5, "Battery %.0f%%", pros::battery::get_capacity());
}
```

(0, 0) is the top-left corner. Coordinates are inclusive, so `fill_rect(10, 10,
110, 60)` fills from (10, 10) to (110, 60).

| Function | Draws |
| --- | --- |
| `draw_pixel(x, y)` | One pixel |
| `draw_line(x0, y0, x1, y1)` | A line |
| `draw_rect`, `fill_rect` | A rectangle outline or a filled one, from corner to corner |
| `draw_circle`, `fill_circle` | A circle outline or a filled one, from the center and radius |
| `erase()` | The whole screen in the eraser color |
| `erase_pixel`, `erase_line`, `erase_rect`, `erase_circle` | The same shapes in the eraser color |
| `scroll(line, lines)`, `scroll_area(...)` | Moves part of the screen up |
| `copy_area(x0, y0, x1, y1, buffer, stride)` | Copies a block of pixels from a buffer to the screen |

Colors are any pros::Color value (there are about 140 named ones), or a
`0xRRGGBB` number.

## Text

```cpp
#include "main.h"

void opcontrol() {
    pros::screen::print(pros::E_TEXT_LARGE, 1, "Driver control");
    pros::screen::print(pros::E_TEXT_SMALL, 10, 200, "Bottom left");
}
```

With a line number, text goes on that line; with an x and y, at that point.
The sizes are `E_TEXT_SMALL`, `E_TEXT_MEDIUM`, `E_TEXT_LARGE`, and
`E_TEXT_MEDIUM_CENTER` and `E_TEXT_LARGE_CENTER`, which center the line.

## Touch

pros::screen::touch_status returns where the screen was last touched and
whether it is still held:

```cpp
#include "main.h"

void opcontrol() {
    while (true) {
        pros::screen_touch_status_s_t touch = pros::screen::touch_status();
        if (touch.touch_status == pros::E_TOUCH_PRESSED || touch.touch_status == pros::E_TOUCH_HELD) {
            pros::screen::set_pen(pros::Color::yellow);
            pros::screen::fill_circle(touch.x, touch.y, 4);
        }
        pros::delay(20);
    }
}
```

`press_count` and `release_count` count presses since the program started.

pros::screen::touch_callback runs a function when the screen is pressed,
released or held:

```cpp
#include "main.h"

void tapped() {
    pros::screen_touch_status_s_t touch = pros::screen::touch_status();
    printf("Tap at %d, %d\n", touch.x, touch.y);
}

void initialize() {
    pros::screen::touch_callback(tapped, pros::E_TOUCH_PRESSED);
}
```

Callbacks run in a kernel task, checked every 10 ms. Keep them short.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
