Display {#display}
=======

The brain's touch screen is 480 by 272 pixels. There are three ways to draw on
it, from simplest to most capable:

- \subpage llemu (eight lines of text and three buttons, for status messages
  and simple menus)
- \subpage screen (lines, shapes, text and touch, drawn directly)
- \subpage lvgl (full user interfaces with buttons, lists, images and charts)

Use one at a time. LLEMU is built on LVGL, and both redraw the whole screen, so
drawing with the screen functions while either is active gets painted over.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
