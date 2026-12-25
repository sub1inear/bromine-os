# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.

import argparse
import bisect
import collections
import concurrent.futures
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
KERNEL = ROOT / "kernel"
WORK = ROOT / "build" / "tests"
ACCEPTED = ROOT / "tests" / "analysis" / "uncovered.json"
SOURCES = ("src/", "port/", "sdk/src/")
LVGL_SOURCES = ("src/display.c", "src/llemu.c", "src/llemu.cpp")
LINE = re.compile(r"^(\S+)\s+(\d+)\s+(0x[0-9a-f]+)")
BLOCK = re.compile(rb"(?m)^0x([0-9a-f]+): *\r?\n((?:OBJD-[TA]: [0-9a-f]+\r?\n)+)")
INSTRUCTION_STEP = 2
HEX_DIGITS_PER_BYTE = 2
USER_START = 0x03800000
SKIPPED = ("src/main.cpp",)


def tool(name, *arguments, stdin=None):
    return subprocess.run(
        [f"arm-none-eabi-{name}", *map(str, arguments)], input=stdin,
        capture_output=True, text=True, errors="replace", check=True,
    ).stdout


def repository_path(source):
    path = source.replace("\\", "/").replace("/./", "/").removeprefix("./")
    if "/build/tests/projects/" in path:
        return None
    path = re.sub(r"^.*/kernel/(liblvgl/)?", r"\1", path)
    if path.removeprefix("liblvgl/") in LVGL_SOURCES and (KERNEL / "liblvgl" / path).exists():
        path = f"liblvgl/{path}"
    if path in SKIPPED or not (KERNEL / path).exists():
        return None
    if path.startswith(SOURCES) or path.removeprefix("liblvgl/") in LVGL_SOURCES:
        return f"kernel/{path}"
    return None


def line_table(elf):
    blocks = []
    for line in tool("objdump", "--dwarf=decodedline", elf).splitlines():
        match = LINE.match(line)
        if match:
            address, number = int(match[3], 16), int(match[2])
            if address >= USER_START and number > 0 and blocks:
                blocks[-1].append((address, number))
        elif not line or line.endswith(":"):
            blocks.append([])
    blocks = [block for block in blocks if block]
    first = "\n".join(hex(block[0][0]) for block in blocks)
    names = tool("addr2line", "-e", elf, stdin=first).splitlines()
    table = collections.defaultdict(set)
    for block, name in zip(blocks, names, strict=True):
        path = repository_path(name.split(" (")[0].rsplit(":", 1)[0])
        for address, number in block:
            table[address].add((path, number))
    return table


def measure(project):
    suite, _, layout = project.name.rsplit("-", 2)
    image = "cold.package.elf" if layout == "hot" else "monolith.elf"
    elf = project / "bin" / image
    executed = set()
    for blocks in (WORK / "output").glob(f"{suite}-bromine-{layout}/*/blocks.txt"):
        for address, dump in BLOCK.findall(blocks.read_bytes()):
            start = int(address, 16)
            digits = sum(len(line.split()[1]) for line in dump.splitlines())
            size = digits // HEX_DIGITS_PER_BYTE
            executed.update(range(start, start + size, INSTRUCTION_STEP))
    lines, hit = collections.defaultdict(set), collections.defaultdict(set)
    table = line_table(elf)
    starts = sorted(table)
    for address in starts:
        for path, number in table[address]:
            if path:
                lines[path].add(number)
    for address in executed:
        index = bisect.bisect_right(starts, address) - 1
        if index >= 0:
            for path, number in table[starts[index]]:
                if path and address - starts[index] < 256:
                    hit[path].add(number)
    return lines, hit


def ranges(numbers):
    result = []
    for number in sorted(numbers):
        if result and number - result[-1][1] <= 2:
            result[-1][1] = number
        else:
            result.append([number, number])
    return [f"{a}" if a == b else f"{a}-{b}" for a, b in result]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--all", action="store_true")
    arguments = parser.parse_args()
    projects = [
        path for path in (WORK / "projects").glob("*-bromine-*") if (path / "bin").exists()
    ]
    lines, hit = collections.defaultdict(set), collections.defaultdict(set)
    with concurrent.futures.ThreadPoolExecutor(8) as pool:
        for found, executed in pool.map(measure, projects):
            for path, numbers in found.items():
                lines[path] |= numbers
            for path, numbers in executed.items():
                hit[path] |= numbers
    accepted = json.loads(ACCEPTED.read_text(encoding="utf-8")) if ACCEPTED.exists() else []
    used, unexplained = collections.Counter(), 0
    for path in sorted(lines):
        text = (ROOT / path).read_text(encoding="utf-8").splitlines()
        missing = lines[path] - hit[path]
        left = set()
        for number in sorted(missing):
            source = text[number - 1].strip()
            rule = next(
                (index for index, entry in enumerate(accepted)
                 if entry["file"] == path and source in entry["lines"]
                 and used[index] < entry["count"]), None,
            )
            if rule is None:
                left.add(number)
            else:
                used[rule] += 1
        unexplained += len(left)
        share = 100 * (len(lines[path]) - len(missing)) / len(lines[path])
        if left or arguments.all:
            print(f"{share:5.1f}% {path}: {' '.join(ranges(left))}")
    total = sum(map(len, lines.values()))
    covered = sum(len(lines[path] & hit[path]) for path in lines)
    stale = [(e, used[i]) for i, e in enumerate(accepted) if used[i] != e["count"]]
    for entry, lines_left in stale:
        print(f"{entry['file']}: {lines_left} of {entry['count']} lines left: {entry['why']}")
    print(f"{covered} of {total} lines run, {unexplained} unexplained")
    sys.exit(1 if unexplained or stale else 0)


if __name__ == "__main__":
    main()
