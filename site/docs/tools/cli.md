Command-line reference {#cli}
======================

The CLI is called `bromine`. It has the same commands, aliases and flags as
pros-cli 3.5, plus a few of its own. Run `bromine <command> --help` for the
full list of options of any command.

[TOC]

## Options for every command

| Option | What it does |
| --- | --- |
| `--json` | Print one JSON object per line instead of text. Never asks questions; takes the default answer. |
| `--verbose` | Print more detail |
| `--debug` | Print debugging detail, including file names during uploads |
| `-l`, `--log LEVEL` | Logging level: `DEBUG`, `INFO`, `WARNING`, `ERROR` or `CRITICAL` |
| `-V`, `--version` | Print the version |

Commands that work on a project look for `project.pros` in the current folder.
Pass `--project DIR` to use another one.

## Building

### make

Aliases: `build`, `m`.

```sh
bromine make
bromine make clean
bromine make all
```

Runs `make` in the project with the pinned toolchain. Anything after `make` is
passed on to `make` as targets or variables. With no target, `make` builds the
default goal, `quick`, which compiles only what changed. `all` cleans first.

Every build also writes `compile_commands.json` for editors.

### make-upload, make-upload-terminal

Aliases: `mu` and `mut`.

```sh
bromine mu
bromine mut --slot 3
```

Build, then upload. `mut` also opens the terminal afterwards. They take the
same options as `upload`, plus `-m ARG` (repeatable) to pass an argument to
`make`.

### build-compile-commands

The same build as `make`, with pros-cli's options for writing the compile
database: `--compile-commands FILE` (or `-` for stdout), `--sandbox` to build
into a temporary folder, and `--suppress-output`.

## Uploading

### upload

Alias: `u`.

```sh
bromine upload
bromine upload --slot 2 --name "Skills" --after run
bromine upload bin/monolith.bin COM5
```

Uploads the project, or the program file you name, to a brain. The port is
found automatically when one brain is connected; otherwise pass it after the
path. A port that belongs to a V5 controller uploads over the radio.

| Option | Default | What it does |
| --- | --- | --- |
| `--slot N` | 1 | Program slot, 1 to 8 |
| `--name NAME` | project name | Name shown on the brain |
| `--description TEXT` | `Made with PROS` | Description shown on the brain |
| `--icon ICON` | `pros` | One of `pros`, `pizza`, `planet`, `alien`, `ufo`, `robot`, `clawbot`, `question`, `X`, `power` |
| `--after ACTION` | `screen` | `run` starts the program, `screen` shows its screen, `none` does nothing |
| `--no-compress-bin` | | Upload without compressing |

Settings saved in the project's `upload_options` (see @ref project-file) are
used when you don't give the option on the command line.

### upload-terminal

Alias: `ut`. Upload, then open the terminal.

### lsusb

Aliases: `ls-usb`, `ls-devices`, `lsdev`, `list-usb`, `list-devices`. Lists
connected brains and controllers and their serial ports.

### terminal

```sh
bromine terminal
bromine terminal COM7 --output log.txt
```

Opens a terminal to the program on the brain. Output is shown as it arrives,
`stderr` in red. Each line you type is sent to the program's `stdin` when you
press Enter. Ctrl+C closes it.

| Option | What it does |
| --- | --- |
| `--raw` | Print the bytes without decoding the PROS stream format |
| `--hex` | Print the bytes as hexadecimal |
| `--no-banner` | Don't ask the program for its start-up banner |
| `--output FILE` | Also append everything to a file |

## Talking to the brain

All `v5` commands take an optional port as their last argument.

| Command | What it does |
| --- | --- |
| `v5 status` | VEXos version and other system information |
| `v5 ls-programs` | The program in each slot, with name, description, icon and size |
| `v5 run [SLOT]` | Start the program in a slot (default 1) |
| `v5 stop` | Stop the running program |
| `v5 rm-program SLOT` | Remove the program in a slot |
| `v5 rm-all` | Remove every user program |
| `v5 capture [FILE]` | Save the screen as a PNG (`-` writes it to stdout) |
| `v5 set-variable NAME VALUE` | Set `teamnumber` or `robotname` |
| `v5 read-variable NAME` | Read `teamnumber` or `robotname` |
| `v5 ls-files` | List files on the brain's flash |
| `v5 read-file NAME [PORT] [OUTFILE]` | Copy a file from the brain |
| `v5 write-file FILE` | Copy a file to the brain |
| `v5 rm-file NAME` | Remove a file from the brain's flash |
| `v5 cat-metadata NAME` | Print a file's metadata |

## Projects and templates

All of these are under `conductor`, which can be shortened to `c`.

| Command | What it does |
| --- | --- |
| `c new-project PATH [TARGET] [VERSION]` | Create a project. Aliases: `new`, `create-project` |
| `c info-project` | List the project's templates; `--ls-upgrades` adds available updates |
| `c query-templates [QUERY]` | List templates from depots and the local cache |
| `c install NAME[@VERSION]` | Add a library. Aliases: `i`, `in` |
| `c upgrade [NAME]` | Update one template, or all of them. Alias: `u` |
| `c uninstall NAME` | Remove a template from the project |
| `c apply NAME@VERSION` | Install or update a template, whichever applies |
| `c fetch NAME@VERSION` | Download a template into the cache without installing it. Alias: `download` |
| `c purge-template [QUERY]` | Remove templates from the cache |
| `c create-template PATH NAME VERSION` | Package files as a template zip |
| `c query-depots` | List depots; `--url` shows their addresses |
| `c add-depot NAME URL` | Add a depot |
| `c remove-depot NAME` | Remove a depot |
| `c reset` | Forget every depot and cached template, then restore the defaults |

@ref templates explains these with examples, and @ref creating-templates
covers `create-template`.

## Bromine's own commands

### toolchain

```sh
bromine toolchain install
bromine toolchain list
bromine toolchain path
```

`install` downloads the pinned Arm GNU Toolchain (and GNU Make on Windows),
checks each archive's SHA-256 and unpacks it into your user data folder.
`--force` reinstalls, `--prune` removes versions that are no longer pinned.
`list` shows what is pinned and installed, and `path` prints the folders that
hold the executables.

### doctor

Checks the CLI, each toolchain component, the compiler and `make` exactly as a
build would find them, the project, connected devices, each depot and which
`pros` your `PATH` runs. It fails only when a check has an error.

### shim

`bromine shim install` puts a `pros` executable next to `bromine` (or in
`--dir DIR`) that runs Bromine. Scripts and tools that call `pros` then use
Bromine. Run as `pros`, it reports itself as pros-cli 3.5.6 so tools that check
the version keep working. It never replaces a real pros-cli `pros`, and
`bromine shim uninstall` removes only the shim.

## Machine-readable output

`--json` prints one object per line. Each has a `type`:

- `message`: a `level` and `text` that would otherwise be printed;
- `progress`: a `task` with `done` and `total` counts;
- `output`: a `stream` (`stdout`, `stderr`, or a brain stream) and its `text`;
- `result`: a command's outcome, with a `kind` and `data`.

`--machine-output` produces pros-cli's format instead, for tools written
against it.

## Environment variables

| Variable | What it does |
| --- | --- |
| `BROMINE_HOME` | Keep settings, templates and caches in this one folder |
| `BROMINE_SYSTEM_TOOLCHAIN` | Set to `1` to use `make` and `arm-none-eabi-gcc` from `PATH` |

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
