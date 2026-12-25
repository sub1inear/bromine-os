# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.

import re
import sys
from pathlib import Path

SLOT_SIZE = 4
VEXIDE_SLOTS = {
    0x010: ("vexStdlibMismatchError", "ii"),
    0x020: ("vexPrivateApiDisable", "i"),
    0x140: ("vexTaskHardwareConcurrency", ""),
    0x168: ("vexSystemTimerGet", "i"),
    0x1B8: ("vexDeviceTypeGetByIndex", "i"),
    0x1D8: ("vexDeviceFlagsGetByIndex", "i"),
}
DECLARATION = re.compile(r"\b(vex\w+)\(((?:[^()]|\([^()]*\))*)\)\s*;")
JUMP = re.compile(r"JUMP\(\s*(0x[0-9a-f]+)\s*,\s*(\w+)\s*\)")


def split_arguments(text):
    parts, depth, current = [], 0, ""
    for character in text:
        depth += (character == "(") - (character == ")")
        if character == "," and depth == 0:
            parts.append(current)
            current = ""
        else:
            current += character
    parts.append(current)
    return [" ".join(part.split()) for part in parts]


def argument_kind(argument):
    if argument in ("void", ""):
        return ""
    if argument.startswith("V5_DeviceT "):
        return "D"
    if "va_list" in argument:
        return "v"
    if argument.startswith("const char *") or argument == "const uint8_t *buf":
        return "s"
    if "*" in argument:
        return "p"
    if argument.startswith("double "):
        return "d"
    if argument.startswith("float "):
        return "f"
    if "int64_t" in argument:
        return "q"
    if argument.startswith(("uint8_t ", "bool ")) or argument.startswith(
        ("V5_", "V5V", "V5M", "V5I")
    ):
        return "b"
    return "i"


def main():
    sdk = Path(sys.argv[1])
    header = (sdk / "include" / "v5_api.h").read_text()
    kinds = {
        name: "".join(argument_kind(part) for part in split_arguments(arguments))
        for name, arguments in DECLARATION.findall(header)
    }
    entries = {}
    for source in sorted((sdk / "src").glob("*.c")):
        for offset, name in JUMP.findall(source.read_text()):
            entries[int(offset, 16) // SLOT_SIZE] = name

    lines = ['#include "internal.h"', ""]
    for name in sorted(set(entries.values())):
        lines.append(f"extern __typeof__({name}) {name} __attribute__((weak));")
    lines += ["", "const struct sdk_entry sdk_table[SLOT_COUNT] = {"]
    for slot, name in sorted(entries.items()):
        lines.append(f'    [{slot}] = {{"{name}", "{kinds[name]}", (void *){name}}},')
    for offset, (name, arguments) in VEXIDE_SLOTS.items():
        if offset // SLOT_SIZE not in entries:
            lines.append(f'    [{offset // SLOT_SIZE}] = {{"{name}", "{arguments}", NULL}},')
    lines.append("};")
    Path(sys.argv[2]).write_text("\n".join(lines) + "\n")


main()
