Templates and depots {#templates}
====================

Everything that gets copied into a project comes as a template: the kernel,
`liblvgl`, and libraries such as LemLib. A template is a zip file with the
files to copy and a description of which ones it owns. A depot is a list of
templates and where to download them. Templates and depots use the same
formats as PROS, so PROS libraries and depots work unchanged.

## Default depots

| Depot | Templates |
| --- | --- |
| `bromine-mainline` | `kernel`, `liblvgl` |
| `lemlib` | `LemLib` |
| `ez-template` | `EZ-Template` |
| `robodash` | `robodash` |
| `arms` | `ARMS` |
| `okapilib` | `okapilib` |

The library depots are rebuilt every week from each project's own GitHub
releases, so new versions show up without anyone updating Bromine. The
templates themselves are downloaded from the library's own release, not
copied to Bromine's servers.

## Installing a library

In VS Code, find the library in the Templates view and click **Install**. To
install a particular version, expand the card, pick the version and click the
button again.

From a terminal:

```sh
bromine conductor install LemLib
bromine conductor install LemLib@0.5.6
```

A name without a version installs the newest version whose
`supported_kernels` range includes the project's kernel. Version queries use
pros-cli's syntax: `LemLib@^0.5.0`, `LemLib@>=0.5,<0.6`, `LemLib@0.5`.

## Updating

**Update** on a card, or **Update All Templates** in the view's title bar,
installs the newest version. From a terminal:

```sh
bromine conductor upgrade
bromine conductor upgrade LemLib
bromine conductor info-project --ls-upgrades
```

`upgrade` with no name updates the kernel first, then each library against the
new kernel. Updates replace the template's system files and leave its user
files alone. Pass `--force-user` to replace those too.

## Removing

Expand the card and click **Remove**, or:

```sh
bromine conductor uninstall LemLib
```

The template's system files are deleted and `make clean` runs so no stale
objects are left behind. Its user files stay unless you pass `--remove-user`.

## Templates from a file

A library that isn't in any depot usually ships a zip in its releases. Install
it straight from the file:

```sh
bromine conductor fetch ./my-library@1.0.0.zip
bromine conductor apply my-library@1.0.0
```

`fetch` copies the template into the local cache, where every project can use
it. It shows up in queries with `local` as its origin.

## Adding a depot

A depot is a URL that serves a JSON list of templates. Add one in the
Templates view with **Add Depot**, or:

```sh
bromine conductor add-depot my-team https://example.com/depot.json
bromine conductor query-depots --url
bromine conductor remove-depot my-team
```

Depots are downloaded again when the cached copy is more than a minute old. If
a depot can't be reached, the last copy is used and a warning is printed.

PROS's own kernel depot, `pros-mainline`, can be added the same way. It isn't
added by default, so a PROS kernel never replaces a Bromine one by accident.

## The local cache

Templates you have downloaded are kept in a cache shared by all projects, so
installing the same version twice doesn't download it again.

```sh
bromine conductor query-templates --no-online
bromine conductor purge-template LemLib@0.5.6
bromine conductor reset
```

`purge-template` removes templates from the cache. `reset` forgets every depot
and cached template and puts the default depots back. In VS Code, **Reset
Conductor** in the Templates view's overflow menu does the same.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
