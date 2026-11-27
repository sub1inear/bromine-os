# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.

import argparse
import re
import xml.etree.ElementTree as ET
from pathlib import Path

SCOPES = ("namespace", "class", "struct", "union")
NAME = re.compile(r"(<compoundname>)([^<]*)(</compoundname>)")


def strip_kind(ident):
    for kind in SCOPES:
        if ident.startswith(kind):
            return ident[len(kind):]
    return ident


def main():
    parser = argparse.ArgumentParser(description="Give classes in inline namespaces their full names")
    parser.add_argument("xml", type=Path, help="Doxygen XML output directory")
    arguments = parser.parse_args()

    names = {}
    owners = {}
    for path in arguments.xml.glob("*.xml"):
        root = ET.parse(path).getroot()
        for compound in root.iter("compounddef"):
            if compound.get("kind") not in SCOPES:
                continue
            ident = compound.get("id")
            names[ident] = (path, compound.findtext("compoundname"))
            for inner in compound.findall("innerclass"):
                child = inner.get("refid")
                if strip_kind(child).startswith(strip_kind(ident) + "_1_1"):
                    owners[child] = ident

    for child, owner in sorted(owners.items()):
        if child not in names or owner not in names:
            continue
        path, name = names[child]
        scope = names[owner][1]
        if name.startswith(scope + "::"):
            continue
        full = f"{scope}::{name.rpartition('::')[2]}"
        with open(path, encoding="utf-8", newline="") as file:
            text = file.read()
        with open(path, "w", encoding="utf-8", newline="") as file:
            file.write(NAME.sub(lambda match: match.group(1) + full + match.group(3), text, count=1))
        print(f"{name} -> {full}")


main()
