Making a template {#creating-templates}
=================

A library is shared as a template: a zip holding a static library and its
headers, which other projects install with `bromine conductor`. Templates made
with Bromine install with pros-cli too, and the other way around.

## Set up the project

A library starts as an ordinary project. Create one, then put the library's
code in `src/` and its public headers in their own folder under `include/`, so
they can't clash with another library's:

```
my-library/
    include/
        my-library/
            drive.hpp
    src/
        drive.cpp
        main.cpp
    Makefile
    project.pros
```

`src/main.cpp` stays a normal program you can use to test the library on a
robot. It is left out of the archive.

Then edit the top of the `Makefile`:

```make
IS_LIBRARY:=1
LIBNAME:=my-library
VERSION:=1.0.0
EXCLUDE_SRC_FROM_LIB+=$(foreach file, $(SRCDIR)/main,$(foreach cext,$(CEXTS),$(file).$(cext)) $(foreach cxxext,$(CXXEXTS),$(file).$(cxxext)))
TEMPLATE_FILES=$(INCDIR)/$(LIBNAME)/*.h $(INCDIR)/$(LIBNAME)/*.hpp
```

- `IS_LIBRARY` makes the build produce `bin/<LIBNAME>.a` as well as the
  program.
- `LIBNAME` is the template's name. The build refuses the default, `libbest`.
- `VERSION` is the template's version. Use semantic versioning (`1.0.0`,
  `1.1.0`, `2.0.0`), because projects pick versions with ranges such as
  `^1.0.0`.
- `EXCLUDE_SRC_FROM_LIB` lists source files to leave out of the archive.
- `TEMPLATE_FILES` lists the files to ship besides the archive.

## Build the template

```sh
bromine make template
```

This builds `bin/my-library.a`, then packages it with `TEMPLATE_FILES` into
`my-library@1.0.0.zip`. The kernel range defaults to `^` followed by your
project's kernel version without the `+bromine` part, for example `^4.2.3`, so
projects on a PROS kernel can install it too.

`make template` calls the CLI by the name `bromine` when that is on your `PATH`
and `pros` otherwise. If you use the extension's copy of the CLI, which is not
on `PATH`, build the archive and package it yourself:

```sh
bromine make library
bromine conductor create-template . my-library 1.0.0 --system "include/my-library/*.hpp" --system bin/my-library.a --target v5
```

## create-template options

| Option | What it does |
| --- | --- |
| `--system PATTERN` | Files the template owns; replaced on every update. Repeatable, globs allowed |
| `--user PATTERN` | Files users edit; copied once and never replaced. Repeatable |
| `--kernels RANGE` | Kernel versions the template supports, for example `>=4.2.0` |
| `--target v5` | The platform |
| `--destination PATH` | Where to write the zip or folder |
| `--no-zip` | Write a folder instead of a zip |

## Test it

Install the zip into another project before publishing it:

```sh
cd ../test-project
bromine conductor fetch ../my-library/my-library@1.0.0.zip
bromine conductor apply my-library@1.0.0
bromine make
```

## Publish it

Attach the zip to a GitHub release. Users can install it from the file, or you
can host a depot: a JSON list of your releases, each entry giving the
template's name, version, target, supported kernels and the zip's URL. The
depots on this site are generated that way from each library's GitHub
releases. Users add yours with `bromine conductor add-depot`.

Libraries that use hot/cold linking normally go in the cold image. If yours
changes often, users can move it to the hot image by adding its archive to
`EXCLUDE_COLD_LIBRARIES` in their `Makefile`; see @ref uploading.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
