Frequently asked questions {#faq}
==========================

## Can I use LemLib, EZ-Template or another PROS library?

Yes. Libraries built for PROS 4 link against the Bromine kernel unchanged.
LemLib, EZ-Template, robodash, ARMS and OkapiLib are in the default depots, so
they show up in the Templates view and in `bromine conductor query-templates`.
For any other library, add its depot or install its zip; see @ref templates.

## Do I need to uninstall PROS?

No. Bromine keeps its own settings and toolchain. The two can be installed at
the same time, but disable the PROS extension in workspaces where you use
Bromine so only one of them talks to the brain.

## Where does Bromine keep its files?

In your platform's usual folders for settings, data and cache files. Set the
`BROMINE_HOME` environment variable to keep all of them in one folder
instead. The extension keeps its copy of the CLI in VS Code's storage for the
extension.

## Does Bromine collect telemetry?

No. There is no telemetry, analytics or crash reporting in the CLI or the
extension. The network is used only to download the CLI, the toolchain,
depots and templates.

## Why is my program different from VEXcode's?

Bromine follows the PROS API, which is not the VEXcode API. Device classes,
units and the competition functions have different names. The pages under
@ref devices show the Bromine way to use each device.

## Can I update the brain's firmware with Bromine?

No. Firmware updates and battery medic need VEX's closed-source `vexcom`
tool, which Bromine doesn't download or run. Use VEXcode or the PROS extension
for those.

## Which C and C++ versions can I use?

The project builds as C23 (`gnu2x`) and C++23 (`gnu++23`) with GCC 14, as
PROS 4 does. The C and C++ standard libraries are newlib and libstdc++. You
can change the flags in your `Makefile`; see @ref project-structure.

## How do I report a bug?

Open an issue at
[github.com/sub1inear/bromine-os](https://github.com/sub1inear/bromine-os/issues).
Include what you did, what happened, and the output from **Bromine: Show
Output** or the CLI with `--debug`.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
