# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
KERNEL = ROOT / "kernel"
WORK = ROOT / "build" / "tests" / "abi"
ACCEPTED = ROOT / "tests" / "analysis" / "abi.json"
PREFIX = "arm-none-eabi-"
FLAGS = (
    "-mcpu=cortex-a9 -mfpu=neon-fp16 -mfloat-abi=hard -mthumb -w "
    "-D_POSIX_THREADS -D_UNIX98_THREAD_MUTEX_ATTRIBUTES -D_POSIX_TIMERS "
    "-D_POSIX_MONOTONIC_CLOCK"
).split()
HEADERS = ("main", "pros/apix", "pros/link", "pros/serial", "pros/device", "pros/ai_vision")
TEMPLATES = """
template class pros::MutexVar<int>;
template class pros::MutexVarLock<int>;
"""
ENTRY = re.compile(r"^ <([0-9a-f]+)><[0-9a-f]+>: Abbrev Number: \d+ \((DW_TAG_\w+)\)")
ATTRIBUTE = re.compile(r"^\s+<[0-9a-f]+>\s+(DW_AT_\w+)\s*: (.*)$")
SCOPES = ("DW_TAG_structure_type", "DW_TAG_class_type", "DW_TAG_union_type",
          "DW_TAG_enumeration_type", "DW_TAG_namespace")
FIELDS = ("DW_TAG_member", "DW_TAG_inheritance", "DW_TAG_enumerator")


def output(*command, cwd=None):
    result = subprocess.run(command, capture_output=True, text=True, cwd=cwd, check=False)
    if result.returncode != 0:
        sys.exit(f"{command[0]} failed:\n{result.stderr[-3000:]}")
    return result.stdout


def symbols(archive, option):
    lines = output(PREFIX + "nm", "-g", option, str(archive)).splitlines()
    return {line.split()[-1] for line in lines if len(line.split()) >= 2}


def entries(text):
    current = None
    for line in text.splitlines():
        match = ENTRY.match(line)
        if match:
            if current:
                yield current
            current = (int(match[1], 16), match[2], {})
            continue
        match = ATTRIBUTE.match(line)
        if match and current:
            value = match[2].strip()
            if value.startswith("(indirect string"):
                value = value.split("): ", 1)[1]
            current[2][match[1]] = re.sub(r"^\(\w+\) *", "", value)
    if current:
        yield current


def layouts(text):
    found, scope = {}, []
    for depth, tag, attributes in entries(text):
        del scope[depth:]
        scope += [""] * (depth - len(scope))
        name = attributes.get("DW_AT_name", "")
        path = "::".join(part for part in scope if part)
        if tag in SCOPES:
            scope.append(name or attributes.get("DW_AT_linkage_name", "?"))
            if "DW_AT_byte_size" in attributes:
                found[f"{path}::{scope[-1]}"] = attributes["DW_AT_byte_size"]
            continue
        scope.append("")
        if tag in FIELDS:
            place = attributes.get(
                "DW_AT_data_member_location", attributes.get("DW_AT_const_value")
            )
            if place is not None:
                found[f"{path}::{name or tag}"] = place
    return found


def describe(include, name, language):
    source = WORK / f"{name}.{language}"
    extension, standard, compiler = (
        (".hpp", "gnu++23", "g++") if language == "cpp" else (".h", "gnu2x", "gcc")
    )
    lines = [
        f'#include "{header}{suffix}"'
        for header in HEADERS
        for suffix in (".h", extension)
        if (include / f"{header}{suffix}").exists()
    ]
    text = "\n".join(dict.fromkeys(lines)) + "\n" + (TEMPLATES if language == "cpp" else "")
    source.write_text(text, encoding="utf-8")
    target = source.with_suffix(f".{language}.o")
    command = [PREFIX + compiler, *FLAGS, f"-std={standard}", f"-I{include}", "-g"]
    command += ["-gdwarf-4", "-fno-eliminate-unused-debug-types", "-c", source.name]
    command += ["-o", target.name, f"-fdump-lang-class={name}.class"] if language == "cpp" else [
        "-o", target.name]
    output(*command, cwd=WORK)
    debug = output(PREFIX + "readelf", "--debug-dump=info", str(target))
    vtables = {}
    if language == "cpp":
        dump = (WORK / f"{name}.class").read_text(encoding="utf-8")
        for match in re.finditer(r"(?ms)^Vtable for (pros\S*)\n(.*?)^$", dump):
            vtables[f"vtable {match[1]}"] = match[2]
    return layouts(debug) | vtables


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--pros", type=Path, required=True)
    parser.add_argument("--library", type=Path, action="append", default=[])
    arguments = parser.parse_args()
    WORK.mkdir(parents=True, exist_ok=True)
    pros = arguments.pros.resolve()
    accepted = json.loads(ACCEPTED.read_text(encoding="utf-8"))
    problems, used = [], set()

    def report(name, text):
        rule = next((rule for rule in accepted if re.fullmatch(rule, name)), None)
        if rule is None:
            problems.append(text)
        else:
            used.add(rule)

    missing = symbols(pros / "firmware" / "libpros.a", "--defined-only")
    missing -= symbols(KERNEL / "bin" / "libpros.a", "--defined-only")
    headers = "\n".join(
        path.read_text(encoding="utf-8") for path in (pros / "include").rglob("*.h*")
        if "liblvgl" not in path.parts
    )
    public = set(re.findall(r"\w+", re.sub(r"(?s)/\*.*?\*/|//[^\n]*", "", headers)))
    libraries = {
        library.name: symbols(library, "--undefined-only") for library in arguments.library
    }
    for name in sorted(missing):
        users = [library for library, needed in libraries.items() if name in needed]
        if name in public or name.startswith("_ZN4pros") or users:
            report(name, f"missing symbol {name} {' '.join(users)}")

    count = 0
    for language in ("c", "cpp"):
        left = describe(pros / "include", "pros", language)
        right = describe(KERNEL / "include", "bromine", language)
        count += len(left)
        for name in sorted(left):
            if right.get(name) != left[name]:
                text = f"{language} {name}: PROS {left[name]}, Bromine {right.get(name)}"
                report(name, text)
    problems += [f"stale accepted entry {rule}" for rule in accepted if rule not in used]
    print("\n".join(problems))
    print(f"{len(missing)} unexported names, {count} layout facts, {len(problems)} problems")
    sys.exit(1 if problems else 0)


if __name__ == "__main__":
    main()
