Debugging crashes {#debugging}
=================

When a program does something the processor can't, such as reading through a
null pointer, the kernel stops it and reports what happened. This page explains
the report and how to get from it to the line of code.

## What a crash looks like

The brain's screen shows the error, the task it happened in and the first few
addresses of the stack trace:

```
Fatal error: data abort
Task: User Operator Control (PROS)
Trace: 0x07800f3c 0x07800e10 0x0380a2c4
```

The terminal, if it is open, gets the full report: the same lines, the
processor registers, the whole stack trace, and how much stack the task had
left and how much heap was in use.

The kernel reports these errors:

| Error | Usual cause |
| --- | --- |
| `data abort` | Reading or writing memory that doesn't exist: a null or dangling pointer, an array index far out of range, an object used after it was deleted |
| `prefetch abort` | Calling a function through a bad pointer, or returning to a corrupted address |
| `undefined instruction` | Jumping into data, usually from a corrupted function pointer or stack |
| `stack overflow in task <name>` | The task used more stack than it was given; see @ref multitasking |
| `kernel heap exhausted` | Too many tasks, mutexes or queues for the kernel's 1 MiB heap |

An exception that no `catch` handles doesn't stop the program. The task it was
thrown in ends, and the screen and terminal show `Error: unhandled exception in
task <name>` with the exception's message. The other tasks keep running, so a
robot can look half-alive: check the terminal if one mechanism stops
responding.

## From address to line

Each address in the trace is a place in your program, newest first. The first
one is where it crashed; the ones after are the functions that called it.

In VS Code, with the project open, addresses in the brain terminal are links.
Click one to open the file and line. If the terminal wasn't open, type an
address from the brain's screen into **Go to Address**. The Crashes view keeps
the last 20 reports so you can go back to them.

Bromine looks addresses up in the `.elf` files from the last build, so build
the same code you uploaded. Addresses from `0x07800000` up are in your code
(the hot image). Lower ones are in the kernel or a library, and the lookup
shows the function name.

Without VS Code, run `addr2line` from the toolchain yourself:

```sh
arm-none-eabi-addr2line -f -C -i -e bin/hot.package.elf 0x07800f3c
```

Use `bin/cold.package.elf` for addresses below `0x07800000`, or
`bin/monolith.elf` if hot/cold linking is off. `bromine toolchain path` prints
where `arm-none-eabi-addr2line` is.

## Common causes

- **A pointer that was never set.** Check globals and members that start as
  `nullptr` and are only set in some paths.
- **An object used after its lifetime.** A pros::Task lambda that captures a
  local variable by reference, then reads it after the function that owned it
  returned.
- **Out-of-range indexes.** Use `.at(i)` on `std::vector` and `std::array`
  while you debug; it throws instead of corrupting memory.
- **Large local arrays.** A few kilobytes on the stack of a task is fine; tens
  of kilobytes overflows the default stack. Make it `static`, global, or
  allocate it.
- **Recursion without a limit.**

## Printing as you go

For bugs that don't crash, print what the program is doing to the terminal
(see @ref terminal). Use `fprintf(stderr, ...)` for messages you want to stand
out; they show in red.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
