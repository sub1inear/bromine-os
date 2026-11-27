Bromine OS {#mainpage}
==========

Bromine OS is an open-source rewrite of PROS 4 for the VEX V5. It has three
parts: a kernel with the same API as PROS 4.2.3, the `bromine` command-line
tool, and a VS Code extension. Projects, libraries and templates made for PROS
4 work with it as they are.

These pages have two halves. The guides explain how to set up, write, build and
debug a robot program. The API reference lists every function, class and type
in the kernel headers, with the documentation comments from PROS.

## Guides

- \subpage getting-started (install Bromine, create a project and put it on a
  brain, or move an existing PROS project over)
- \subpage tools (the extension, every CLI command, `project.pros`, templates
  and depots)
- \subpage programming (how a program is laid out, the competition modes,
  tasks, files, printing, uploading and debugging crashes)
- \subpage devices (motors, the controller, the ADI ports and every V5
  sensor)
- \subpage display (the brain screen, the LLEMU text display and LVGL)
- \subpage walkthroughs (complete programs built up step by step)

## Reference

- \subpage api (how the reference is organised, and the C and C++ module
  lists)

If something behaves differently from PROS, or a page here is wrong, open an
issue at [github.com/sub1inear/bromine-os](https://github.com/sub1inear/bromine-os/issues).

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
