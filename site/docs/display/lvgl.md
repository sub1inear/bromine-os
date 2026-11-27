LVGL {#lvgl}
====

[LVGL](https://lvgl.io) is a graphics library for small screens, with buttons,
sliders, lists, charts, images and animations. The `liblvgl` template, which
new projects include, has LVGL 9 set up for the brain's screen and touch input.
The full LVGL API is documented at [docs.lvgl.io](https://docs.lvgl.io/9.2/).

## A first screen

```cpp
#include "main.h"
#include "liblvgl/lvgl.h"

lv_obj_t* status_label = nullptr;
int presses = 0;

void on_click(lv_event_t* event) {
    presses++;
    lv_label_set_text_fmt(status_label, "Pressed %d times", presses);
}

void initialize() {
    lv_obj_t* screen = lv_screen_active();

    lv_obj_t* button = lv_button_create(screen);
    lv_obj_set_size(button, 200, 60);
    lv_obj_align(button, LV_ALIGN_CENTER, 0, -30);
    lv_obj_add_event_cb(button, on_click, LV_EVENT_CLICKED, nullptr);

    lv_obj_t* button_label = lv_label_create(button);
    lv_label_set_text(button_label, "Press me");
    lv_obj_center(button_label);

    status_label = lv_label_create(screen);
    lv_label_set_text(status_label, "Not pressed yet");
    lv_obj_align(status_label, LV_ALIGN_CENTER, 0, 40);
}
```

Every widget is an `lv_obj_t*` created inside a parent, here the active
screen. Sizes and positions are in pixels on the 480 by 272 screen.

Don't use LLEMU at the same time: LLEMU draws on the same screen. Call
pros::lcd::shutdown first if it was started.

## Tasks and LVGL

LVGL draws from its own task, `Display Daemon (PROS)`, every few
milliseconds. LVGL itself isn't safe to call from several tasks at once, and
direct LVGL calls from your tasks aren't locked against that task. To stay
safe:

- build the interface in one place, such as `initialize`;
- do updates from event callbacks, which run in the display task;
- if another task must change something, keep it to small calls such as
  setting a label's text, and expect an occasional glitch rather than a
  guaranteed redraw.

## Configuration

The settings are in `include/liblvgl/lv_conf.h`, which the template owns:

- 32-bit color and a 10 MiB memory pool for LVGL objects;
- Montserrat fonts from 10 to 48 points (`lv_font_montserrat_16` and so on),
  UNSCII 8 and 16, and DejaVu Sans Mono for LLEMU;
- the dark theme;
- PNG, JPEG and GIF decoding;
- the microSD card as drive `S:`, so `"S:logo.png"` loads `/usd/logo.png`.

LVGL warnings are printed to the brain terminal.

## Images from the card

```cpp
#include "main.h"
#include "liblvgl/lvgl.h"

void initialize() {
    lv_obj_t* logo = lv_image_create(lv_screen_active());
    lv_image_set_src(logo, "S:logo.png");
    lv_obj_center(logo);
}
```

Images can also be compiled into the program with LVGL's image converter,
which avoids depending on the card. They then count toward the hot image's
8 MiB.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
