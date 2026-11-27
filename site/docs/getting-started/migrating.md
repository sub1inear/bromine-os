Moving from PROS {#migrating}
================

Bromine reads and writes PROS projects as they are, so moving over is mostly a
matter of switching the kernel template. Your source files, `project.pros`
settings and libraries stay where they are.

## What stays the same

- **Your code.** The kernel has every header, function, class and constant
  that PROS 4.2.3 ships, with the same signatures. Code that compiles against
  PROS compiles against Bromine.
- **Libraries.** A library built against PROS 4 headers links against the
  Bromine kernel without being rebuilt. LemLib, EZ-Template, robodash, ARMS and
  OkapiLib are in Bromine's default depots.
- **Project files.** `project.pros`, the `Makefile` and `common.mk` keep their
  PROS format. You can open the project in the PROS extension again later.
- **Commands.** Every `pros` command and flag has a `bromine` equivalent with
  the same name, so `pros mu --slot 2` becomes `bromine mu --slot 2`. The `pros`
  shim (see @ref installing) runs Bromine when you type `pros`.

## Switch the kernel

In VS Code:

1. Open the project. Bromine reads it with the PROS kernel still in place.
2. Open the Templates view in the Bromine sidebar and expand the **kernel**
   card.
3. Click **Switch to Bromine Kernel**.

The switch replaces the `kernel` template with the newest Bromine one and, if
the project has PROS's `liblvgl`, replaces that too. Files you own
(`src/main.cpp`, your headers) are not touched.

From a terminal, find the newest Bromine kernel and apply it:

```sh
bromine conductor query-templates kernel
bromine conductor apply kernel@4.2.3+bromine.1 --force-apply
bromine conductor apply liblvgl@9.2.0+bromine.1 --force-apply
```

Use the version numbers `query-templates` printed. Bromine versions carry a
`+bromine.N` suffix, so they are easy to tell apart from PROS's.

Then rebuild the whole project once:

```sh
bromine make clean
bromine make
```

## Your existing PROS setup

The first time Bromine runs it reads pros-cli's settings, if they exist, and
imports your depots and downloaded templates. It never changes pros-cli's
files, and it skips PROS's own kernel depot so a PROS kernel never shadows a
Bromine one. After that the two keep separate settings.

## Going back

Switching back works the same way in reverse: apply a PROS kernel with
`pros c apply kernel@4.2.3 --force-apply` from pros-cli. Nothing in the project
is specific to Bromine except the kernel and `liblvgl` templates.

## What is different

Bromine fixes PROS bugs where no documented behavior depends on them. Most of
the fixes are in edge cases: error codes that were off by one, crashes on
long `printf` output, LLEMU calls racing the display task. They don't change
working programs.

A few things you will notice:

- The brain terminal and the start-up banner say "Bromine OS". Fatal errors on
  the screen and in the terminal use one consistent wording and include a stack
  trace that the extension turns into links to your code. See @ref debugging.
- Uploads are faster. The CLI uses larger transfer windows, compresses the
  program, and skips the cold image when the brain already has it.
- Firmware updates and battery medic are not available. Both need VEX's
  closed-source `vexcom` tool, which Bromine does not download or run. Use
  VEXcode or the PROS extension for those.
- Cortex (the older VEX microcontroller) projects are refused.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
