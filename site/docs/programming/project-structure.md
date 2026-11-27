Project structure {#project-structure}
=================

A new project looks like this:

```
my-robot/
    bin/                build output, safe to delete
    firmware/           the kernel and libraries, as archives and linker scripts
    include/
        api.h           includes every kernel header
        main.h          your program's main header
        pros/           the kernel headers
        liblvgl/        LVGL headers, from the liblvgl template
    src/
        main.cpp        your program
    Makefile            your build settings
    common.mk           the build rules, owned by the kernel template
    project.pros        the project file, see the tools section
    compile_commands.json   written by each build, for editors
```

## Your files and the template's files

Each template marks its files as either system files or user files. System
files belong to the template and are replaced when it is updated: everything in
`firmware/`, `include/pros/`, `include/api.h` and `common.mk`. User files are
created once and then yours: `src/main.cpp`, `include/main.h` and the
`Makefile`. Updating the kernel never overwrites them.

Don't edit the system files. Your change would be lost on the next update, and
other people building your project wouldn't get it.

## Adding source files

Put `.c` and `.cpp` files anywhere under `src/`, in subfolders if you like.
The build finds them on its own; there is no list to maintain. Put headers
under `include/`. Every source file should start with:

```cpp
#include "main.h"
```

`main.h` includes `api.h`, which includes the whole kernel API. Add your own
headers to `main.h` if every file needs them, or include them only where they
are used.

`main.h` defines `PROS_USE_SIMPLE_NAMES` before it includes `api.h`. That lets
you write `ANALOG_LEFT_Y` instead of `pros::E_CONTROLLER_ANALOG_LEFT_Y`, and
similarly for other constants. Remove it if the short names clash with your
own. (`main.h` also defines `PROS_USE_LITERALS`, which no kernel header reads;
see @ref conventions for how literals work.)

## The build

`bromine make` (or **Build** in VS Code) compiles each file under `src/` into
`bin/`, then links the result with the kernel and libraries in `firmware/`.
Only files that changed, or whose headers changed, are compiled again.

With hot/cold linking on, which is the default, the build produces two images:

- `bin/cold.package.bin`: the kernel and libraries. It changes only when a
  template is installed or updated.
- `bin/hot.package.bin`: your code. This is what changes on every build.

With hot/cold linking off, it produces one `bin/monolith.bin`. See
@ref uploading for why the split matters.

The `.elf` files next to them have the same contents with debugging
information. The crash lookup in @ref debugging uses them.

## Makefile settings

The `Makefile` holds the settings you may want to change. The rest of the
build is in `common.mk`.

| Variable | Default | What it does |
| --- | --- | --- |
| `USE_PACKAGE` | `1` | `1` for hot/cold linking, `0` for one monolith image |
| `EXCLUDE_COLD_LIBRARIES` | empty | Library archives to link into the hot image instead of the cold one |
| `EXTRA_CFLAGS` | empty | Extra flags for C files |
| `EXTRA_CXXFLAGS` | empty | Extra flags for C++ files |
| `WARNFLAGS` | empty | Extra warning flags for both |
| `IS_LIBRARY` | `0` | `1` to build a library template; see @ref creating-templates |

For example, to turn on more warnings and treat them as errors:

```make
WARNFLAGS+=-Wextra -Werror
```

C files are compiled as C23 (`gnu2x`) and C++ files as C++23 (`gnu++23`),
optimized for size (`-Os`) and with debugging information (`-g`).

## What to put in version control

Commit `src/`, `include/`, `firmware/`, `Makefile`, `common.mk` and
`project.pros`. Leave out `bin/` and `compile_commands.json`. New projects come
with a `.gitignore` that leaves those out, along with `.vscode/` and `.cache/`.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
