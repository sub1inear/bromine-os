Installing Bromine {#installing}
==================

There are two ways to install Bromine. Most people should use the VS Code
extension, which sets everything up on its own. The CLI on its own is for
people who use another editor, build from scripts, or work over SSH.

## With VS Code

1. Install [Visual Studio Code](https://code.visualstudio.com/).
2. Open the Extensions view (`Ctrl+Shift+X`, or `Cmd+Shift+X` on macOS), search
   for **Bromine** and install the extension published by `sublinear`. If you
   were given a `.vsix` file from a GitHub release instead, run
   **Extensions: Install from VSIX...** from the command palette and pick it.
3. Open a folder that has a `project.pros` in it, or run **Bromine: New
   Project**. The extension activates and starts its setup.

The first setup downloads two things into the extension's own storage:

- the `bromine` CLI, checked against a SHA-256 hash built into the extension;
- the pinned Arm GNU Toolchain (and, on Windows, GNU Make), downloaded from Arm
  and xPack and checked the same way.

It takes a few minutes the first time and shows a progress notification while
it runs. Nothing is added to your system `PATH` and no installer runs. If setup
fails, for example because you were offline, run **Bromine: Install CLI and
Toolchain** to try again.

To check the result, run **Bromine: Check Installation**. It lists the CLI
version, each toolchain component, the open project, connected devices and
whether each depot can be reached.

Other extensions that help:

- **clangd** or Microsoft's **C/C++** extension, for code completion and error
  squiggles. Bromine writes `compile_commands.json` on every build and points
  either one at it. See @ref extension.

You can keep the PROS extension installed, but disable it in workspaces where
you use Bromine so the two don't both try to build on save or open the same
serial port.

## CLI only

The CLI is one executable with no dependencies. Download the archive for your
platform from the [GitHub releases](https://github.com/sub1inear/bromine-os/releases)
(look for a release tagged `cli-v...`):

| Platform | Archive |
| --- | --- |
| Windows x64 | `bromine-<version>-x86_64-pc-windows-msvc.zip` |
| macOS, Apple silicon | `bromine-<version>-aarch64-apple-darwin.tar.gz` |
| macOS, Intel | `bromine-<version>-x86_64-apple-darwin.tar.gz` |
| Linux x64 | `bromine-<version>-x86_64-unknown-linux-musl.tar.gz` |
| Linux arm64 | `bromine-<version>-aarch64-unknown-linux-musl.tar.gz` |

`SHA256SUMS` in the same release has the hash of each archive. Unpack the
archive somewhere on your `PATH`, then install the toolchain:

```sh
bromine toolchain install
bromine doctor
```

`toolchain install` downloads the same pinned toolchain the extension uses into
your user data directory. `bromine make` finds it there, so you don't need to
put `arm-none-eabi-gcc` on `PATH`. If you would rather use a toolchain you
installed yourself, set `BROMINE_SYSTEM_TOOLCHAIN=1` and Bromine runs `make` and
the compiler from `PATH` instead.

To use a CLI you downloaded yourself from the extension, set
`bromine.cli.path` to its full path.

## Linux serial access

On Linux your user needs permission to open the brain's serial ports. On most
distributions that means being in the `dialout` group (`uucp` on Arch):

```sh
sudo usermod -aG dialout $USER
```

Log out and back in afterwards.

## The pros command

Scripts, Makefiles and habits that call `pros` can keep working. This command
puts a `pros` executable next to `bromine` that runs Bromine:

```sh
bromine shim install
```

It never replaces a real pros-cli install, and `bromine shim uninstall` removes
only the shim. See @ref cli for details.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
