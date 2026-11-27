Uploading {#uploading}
=========

## Program slots

The brain holds eight programs, in slots 1 to 8. An upload replaces whatever
was in the slot. Choose the slot, name, description and icon in the project
settings form, in `upload_options` in `project.pros`, or on the command line:

```sh
bromine mu --slot 2 --name "Skills" --icon robot
```

`bromine v5 ls-programs` lists what is in each slot. The Brain view in VS Code
shows the same and can run or remove each one.

After an upload the brain shows the program's screen, ready to run. Use
`--after run` (or set "After upload" to run in the project settings) to start
it straight away, or `--after none` to leave the brain where it was.

## Through a controller

A V5 controller paired with the brain can carry the upload over the radio. Plug
the controller into the computer by USB, turn on the brain, and pair them as
you would to drive. Bromine finds the controller like a brain and uploads
through it; the Brain view and `bromine lsusb` list it as a controller.

Radio uploads are much slower than USB, which is where hot/cold linking helps
most. The terminal works over the radio as well, so you can read output from a
robot on the field.

## Hot/cold linking

A Bromine program is split in two:

- The **cold image** has the kernel and your libraries. It is the larger of the
  two and changes only when a template is installed or updated.
- The **hot image** has your code. It is usually small and changes on every
  build.

On upload, Bromine checks whether the brain already has the cold image it
needs. If it does, only the hot image is sent. After the first upload, each
one takes a fraction of the time.

The brain can keep cold images for a few projects at once. When more than three
are in use, Bromine offers to remove the ones used least recently, along with
the programs that need them.

Hot/cold linking is on by default (`USE_PACKAGE:=1` in the `Makefile`). Turn it
off with `USE_PACKAGE:=0` to build one `bin/monolith.bin` instead. You'd only do
that to work around a library that doesn't support it.

### The 8 MiB limit

The hot image has 8 MiB of space. The Project view in VS Code shows how much
is used after each build and warns at 90%. If you run out, look for large
arrays or images compiled into your code. Libraries are in the cold image and
don't count, unless you move them.

### Moving a library to the hot image

If you are working on a library at the same time as the robot code, every
change to it means a new cold image. Moving it to the hot image keeps uploads
fast while it changes:

```make
EXCLUDE_COLD_LIBRARIES:=$(FWDIR)/my-library.a
```

Move it back once it settles down.

## Compression

Programs are compressed before they are sent, when the brain's VEXos is 1.0.5
or newer, which is every version in use today. `--no-compress-bin` turns it
off.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
