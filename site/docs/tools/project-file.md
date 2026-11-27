project.pros {#project-file}
============

Every project has a `project.pros` file at its root. It marks the folder as a
project and records which templates are installed and how uploads are
configured. Bromine reads and writes it in the same format as pros-cli, so the
file works with both. Keys Bromine doesn't use are kept as they are.

In VS Code the file opens in a settings form (see @ref extension). The form
covers every field you would normally change; you rarely need to edit the JSON.

## Layout

```json
{
    "py/object": "pros.conductor.project.Project",
    "py/state": {
        "project_name": "my-robot",
        "target": "v5",
        "templates": {
            "kernel": {
                "name": "kernel",
                "version": "4.2.3+bromine.1",
                "target": "v5",
                "supported_kernels": null,
                "metadata": { "origin": "bromine-mainline" },
                "system_files": ["firmware/libpros.a", "include/api.h"],
                "user_files": ["src/main.cpp", "include/main.h"]
            }
        },
        "upload_options": {
            "slot": 2,
            "icon": "robot",
            "description": "Competition code",
            "after": "run"
        },
        "use_early_access": false
    }
}
```

The `py/object` and `py/state` wrapping comes from the Python library pros-cli
uses to store the file. Keep it as it is.

The kernel entry above is shortened: a real file lists every file of every
template, and pros-cli adds `py/object` and `location` keys to each entry.

## Fields

- `project_name` is the name shown on the brain when the upload doesn't give
  `--name`.
- `target` is always `v5`. Bromine refuses `cortex` projects.
- `templates` has one entry per installed template, keyed by name. Don't edit
  these by hand; use the Templates view or `bromine conductor`. The template
  owns its `system_files` and replaces them on every update. Its `user_files`
  are created once and then left alone, so your changes to them survive
  updates.
- `upload_options` holds defaults for `bromine upload`. An option on the
  command line always wins over the value here.
- `use_early_access` is kept for pros-cli. Bromine has no early-access channel
  and ignores it.

## Upload options

| Key | Values | Meaning |
| --- | --- | --- |
| `slot` | 1 to 8 | Program slot on the brain |
| `icon` | `pros`, `pizza`, `planet`, `alien`, `ufo`, `robot`, `clawbot`, `question`, `X`, `power` | Program icon |
| `description` | text | Program description |
| `after` | `run`, `screen`, `none` | What the brain does when the upload finishes |
| `port` | a serial port name | Always upload through this port |

Other keys under `upload_options` are ignored, as pros-cli ignores them.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
