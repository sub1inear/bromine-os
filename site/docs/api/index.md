API reference {#api}
=============

The reference is generated from the kernel headers. The documentation comments
come from PROS 4, with factual errors corrected.

## Modules

Functions, classes and constants are grouped by device or feature, once for
each language:

- @ref c-api (functions that take a port number, such as `motor_move(1, 127)`,
  declared in the `pros/*.h` headers)
- @ref cpp-api (classes and namespaces such as pros::Motor and
  pros::competition, declared in the `pros/*.hpp` headers)

Both are complete, and C++ code can use either (the C functions are in
pros::c). See @ref c-and-cpp for how they relate, and @ref conventions for the
ports, units and error values they share.

## Other indexes

- **Namespaces** lists pros and its nested namespaces.
- **Classes** lists every class and struct.
- **Files** lists the headers, for finding what to include. `main.h` includes
  everything, so you rarely need to include a header yourself.

The search box at the top of every page finds functions, classes and pages by
name.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
