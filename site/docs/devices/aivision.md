AI Vision sensor {#aivision}
================

The AI Vision Sensor finds colors, color codes, AprilTags and, with its built-in
model, game objects. pros::AIVision reads it.

## Choosing what to detect

The sensor can look for several kinds of thing at once. Turn on the ones you
need:

```cpp
#include "main.h"

pros::AIVision eyes(13);

void initialize() {
    eyes.enable_detection_types(pros::AivisionModeType::colors, pros::AivisionModeType::tags);
    eyes.set_tag_family(pros::AivisionTagFamily::tag_21H7);
}
```

`enable_detection_types` and `disable_detection_types` take any number of
`pros::AivisionModeType` values: `colors`, `tags`, `objects` (game objects
from the model), `color_merge` (join nearby blobs of one color) and `all`.

## Colors

A color is a target RGB value with how far the hue and saturation may vary:

```cpp
#include "main.h"

pros::AIVision eyes(13);

void initialize() {
    pros::AIVision::Color red = {.id = 1, .red = 200, .green = 30, .blue = 40, .hue_range = 10, .saturation_range = 0.3};
    eyes.set_color(red);
    eyes.enable_detection_types(pros::AivisionModeType::colors);
}
```

Up to seven colors (ids 1 to 7). `hue_range` can be 1 to 40 degrees and
`saturation_range` 0.1 to 1. Two to five colors next to each other can be
combined into a code with `set_code`.

## Reading objects

```cpp
#include "main.h"

pros::AIVision eyes(13);

void opcontrol() {
    while (true) {
        for (const pros::AIVision::Object& object : eyes.get_all_objects()) {
            if (pros::AIVision::is_type(object, pros::AivisionDetectType::color)) {
                printf("Color %d at x %d, width %d\n", object.id, object.object.color.xoffset, object.object.color.width);
            } else if (pros::AIVision::is_type(object, pros::AivisionDetectType::tag)) {
                printf("Tag %d\n", object.id);
            } else if (pros::AIVision::is_type(object, pros::AivisionDetectType::object)) {
                printf("Game object %d, score %d\n", object.id, object.object.element.score);
            }
        }
        pros::delay(50);
    }
}
```

`get_object_count()` and `get_object(i)` read the objects one at a time
instead. Check an object's type with pros::AIVision::is_type before reading
its details, because the details are stored differently for each type:

| Type | Field | Contents |
| --- | --- | --- |
| Color or code | `object.color` | `xoffset`, `yoffset` (top-left corner), `width`, `height`, `angle` in tenths of a degree |
| Tag | `object.tag` | The four corners, `x0`, `y0` to `x3`, `y3` |
| Game object | `object.element` | `xoffset`, `yoffset`, `width`, `height` and `score`, how confident the model is |

For tags, `id` is the tag's number. For game objects, `get_class_name(id)`
returns the name the model gives that kind of object.

`start_awb()` runs automatic white balance, and `reset()` puts the sensor back
to its defaults.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
