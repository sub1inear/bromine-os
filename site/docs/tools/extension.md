VS Code extension {#extension}
=================

The extension activates when the workspace has a `project.pros`. It adds a
Bromine icon to the activity bar, a status bar item, buttons in the editor
title bar and a set of commands, all prefixed **Bromine:** in the command
palette.

## The sidebar

The sidebar has four views. Each piece of information appears in one place
only.

### Project

The active project's name, or a list of projects if the workspace has more
than one (click one to make it active). Below it are **Build & Upload**, then
**Build**, **Upload** and **Clean**, then **Run** and **Stop**. After a build
the view shows when the project was built and how large the hot and cold
images are, or the monolith if the project doesn't use hot/cold linking. It
warns once the hot image passes 90% of its 8 MiB limit.

The title bar has **Project Settings** (see below) and **New Project**. The
overflow menu has **Go to Address**, **Check Installation**, **Get Started**
and **Documentation**.

While a command runs, **Build & Upload** turns into **Cancel**.

### Brain

One block per connected brain, refreshed every few seconds while the view is
open. Each block shows:

- the VEXos version;
- the team number and robot name, which you can edit in place: click the
  value, type, and press Enter (Escape puts the old value back);
- the eight program slots, with run and remove buttons when you hover over a
  slot;
- **Terminal** and **Screenshot** buttons, and **Upload Here** when more than
  one brain is connected.

When nothing is connected the view offers **Check Installation**.

### Crashes

This view appears only after a program crashes while the brain terminal is
open. It lists the last 20 crash reports, newest first. Click an address to
open the line of code it points to. **Clear** in the title bar empties the
list. See @ref debugging.

### Templates

Every template the project's depots offer, one card per name, with a search
box and **All**, **Installed** and **Updates** filters. Each card has one
button on the right: **Install**, **Update**, a check mark when the installed
version is current, or **Switch to Bromine** on a PROS kernel. Expand a card to
pick another version, remove the template or open its homepage.

The title bar has **Update All Templates**, **Refresh** and **Add Depot**;
**Reset Conductor** is in the overflow menu. See @ref templates.

## Status bar and editor

The status bar shows the active project, whether a brain is connected, and a
build-and-upload button. The editor title bar has **Build & Upload**, **Run**
and **Stop** while a project file is open.

Long commands show a progress notification you can cancel. A build that fails
with compiler errors doesn't show a notification: the errors are in the
Problems panel and the editor, and the status bar shows how many there are.

## Project settings

`project.pros` opens in a settings form instead of a text editor. It has the
project name, description, upload slot, icon and what the brain does after an
upload. Changes are saved as soon as you make them. The templates are listed
read-only; use the Templates view to change them. **Open as JSON** shows the
file as text.

## IntelliSense

Every build writes `compile_commands.json` in the project folder. clangd finds
it with no settings. For Microsoft's C/C++ extension, Bromine sets
`C_Cpp.default.compileCommands` in the workspace to point at it, unless you
have set it yourself. New source files get entries straight away so they don't
show errors before the next build. Turn this off with
`bromine.configureIntelliSense`.

## Brain terminal

**Terminal** in the Brain view (or **Bromine: Open Brain Terminal**) opens a
terminal panel connected to the brain. Program output appears as it is
printed, `stderr` in red. Type a line and press Enter to send it to the
program's `stdin`. Ctrl+C or closing the panel disconnects. See @ref terminal.

Crash addresses printed in any terminal become links to the line of code
while a project is open.

## Tasks

The extension provides a `bromine` task type for `tasks.json`, so builds can be
bound to keys or run before debugging:

```json
{
    "version": "2.0.0",
    "tasks": [
        {
            "type": "bromine",
            "command": "buildUpload",
            "label": "Build and upload",
            "group": "build"
        }
    ]
}
```

`command` is one of `build`, `clean`, `upload`, `buildUpload` or
`buildUploadTerminal`. Add `"project"` with a folder path to pick a project in
a workspace with several. Build tasks use the `$bromine-gcc` problem matcher.

## Commands

| Command | What it does |
| --- | --- |
| Build, Upload, Build & Upload, Clean | Run `make`, upload, or both, for the active project |
| Run, Stop | Start the program in the project's slot, or stop whatever program is running |
| Open Brain Terminal | Open the terminal panel |
| Capture Brain Screen | Save a PNG of the brain's screen |
| New Project | Create a project with the newest Bromine kernel |
| Install Template, Uninstall Template, Update All Templates | Change the project's templates |
| Refresh Templates, Add Depot, Reset Conductor | Manage depots and the template cache |
| Select Project | Choose the active project in a workspace with several |
| Project Settings | Open the `project.pros` form |
| Go to Address | Look up a crash address by hand |
| Remove Program | Delete a program from a slot |
| Check Installation | Run `bromine doctor` and show the results |
| Install CLI and Toolchain | Run the first-time setup again |
| Show Output | Open the Bromine output channel |
| Open Documentation | Open these pages in a browser |
| Get Started | Open the walkthrough |

## Settings

| Setting | Default | What it does |
| --- | --- | --- |
| `bromine.cli.path` | empty | Use your own `bromine` executable instead of the downloaded one |
| `bromine.configureIntelliSense` | on | Point the C/C++ extension at `compile_commands.json` |
| `bromine.build.saveFiles` | on | Save modified project files before building |
| `bromine.upload.openTerminal` | off | Open the brain terminal after an upload |

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
