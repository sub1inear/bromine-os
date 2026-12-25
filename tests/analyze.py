# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.

import argparse
import concurrent.futures
import json
import os
import re
import shlex
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TESTS = ROOT / "tests"
KERNEL = ROOT / "kernel"
LIBLVGL = KERNEL / "liblvgl"
CONFIG = TESTS / "analysis"
TOOLS = ("gcc", "tidy", "cppcheck")
UPSTREAM = ("freertos/", "lvgl/", "fonts/")
COMPILE = re.compile(r'"(arm-none-eabi-g(?:cc|\+\+) -c .*?-o \S+ (\S+\.(?:c|cpp)))"; fi;')
FINDING = re.compile(r"^(.+?):(\d+):(\d+): (warning|error|style|performance|portability): (.*)$")
TEST_FLAGS = (
    "-mcpu=cortex-a9 -mfpu=neon-fp16 -mfloat-abi=hard -mthumb "
    "-Wall -Wextra -Wno-psabi"
).split()
DROPPED = re.compile(r"-(MT|MF|o)$")
COMPILER_HEADERS = re.compile(r"/lib/gcc/arm-none-eabi/[^/]+/include(-fixed)?$")
TIMEOUT_S = 300


def compile_commands(directory):
    listing = subprocess.run(
        ["make", "-C", directory, "-n", "-B", "library"],
        capture_output=True, text=True, encoding="utf-8", errors="replace",
    ).stdout
    commands = []
    for text, source in COMPILE.findall(listing):
        if source.startswith(UPSTREAM) or "/fonts/" in source:
            continue
        words, flags, skip = shlex.split(text.replace('"', "")), [], False
        for word in words[2:-1]:
            if skip or DROPPED.match(word):
                skip = not skip
                continue
            if word not in ("-MMD", "-MP", "-fdiagnostics-color"):
                if word.startswith("-iquote"):
                    word = "-I" + str(directory / word[len("-iquote"):])
                flags.append(word)
        commands.append((directory / source, flags))
    return commands


def test_commands(templates):
    commands = []
    includes = [TESTS / "support", TESTS / "emulator", KERNEL / "include"]
    includes += [KERNEL / "sdk" / "include", LIBLVGL / "bin" / "include"]
    for source in sorted(TESTS.rglob("*.c*")):
        if source.suffix not in (".c", ".cpp") or "samples" in source.parts:
            continue
        suite = source.parent.parent / "include"
        own = [suite] if suite.exists() and "suites" in source.parts else []
        standard = "gnu2x" if source.suffix == ".c" else "gnu++23"
        flags = [f"-I{path}" for path in own + includes] + TEST_FLAGS
        flags += [f"-std={standard}", "-D_POSIX_TIMERS", "-D_POSIX_MONOTONIC_CLOCK"]
        flags += ["-D_POSIX_THREADS"]
        flags += [f"-isystem{path / 'include'}" for path in templates]
        if "emulator" in source.parts:
            flags = [f for f in flags if f not in ("-mthumb", "-mfloat-abi=hard")]
            flags += ["-marm", "-mfloat-abi=softfp", "-D_GNU_SOURCE"]
        commands.append((source, flags))
    return commands


def system_includes(compiler):
    text = subprocess.run(
        [compiler, "-E", "-v", "-mcpu=cortex-a9", "-mfpu=neon-fp16",
         "-mfloat-abi=hard", "-mthumb", "-x",
         "c++" if compiler.endswith("++") else "c", os.devnull],
        capture_output=True, text=True,
    ).stderr
    block = text.split("search starts here:")[-1].split("End of search")[0]
    return [line.strip() for line in block.splitlines() if line.strip()]


def execute(command, cwd=ROOT):
    result = subprocess.run(
        command, cwd=cwd, capture_output=True, text=True,
        encoding="utf-8", errors="replace", timeout=TIMEOUT_S,
    )
    return result.returncode, result.stdout + result.stderr


def compiler_for(source):
    return "arm-none-eabi-g++" if source.suffix == ".cpp" else "arm-none-eabi-gcc"


def analyze_gcc(source, flags):
    extra = ["-fanalyzer"] if source.suffix == ".c" else []
    command = [compiler_for(source), "-c", *flags, *extra, "-O2", "-Wextra"]
    command += ["-Wformat=2", "-Wnull-dereference"]
    command += ["-Wshadow"] if source.suffix == ".c" else []
    command += ["-Wno-unused-parameter", "-Wno-deprecated-declarations", "-fdiagnostics-plain-output"]
    return execute([*command, "-o", os.devnull, source])


def analyze_tidy(source, flags, includes):
    own = [f for f in flags if f.startswith(("-I", "-isystem", "-D", "-std", "--std"))]
    command = ["clang-tidy", "--quiet", f"--config-file={CONFIG / 'clang-tidy.yaml'}"]
    command += [source, "--", "--target=arm-none-eabi", "-mcpu=cortex-a9"]
    command += ["-mfpu=neon-fp16", "-nostdlibinc"]
    command += [f for f in flags if f in ("-mthumb", "-marm") or "float-abi" in f]
    if source.suffix == ".c" and "<stdatomic.h>" in source.read_text(encoding="utf-8"):
        command.append("-ffreestanding")
    if "emulator" in source.parts:
        command.append("-DEMULATOR_CALL=")
    command += ["-DFMT_CONSTEVAL=", "-Wno-unknown-attributes", "-Wno-ignored-attributes", *own]
    for path in includes[source.suffix]:
        command += ["-idirafter", path] if not COMPILER_HEADERS.search(path) else []
    return execute(command)


def analyze_cppcheck(sources):
    command = shlex.split(os.environ.get("CPPCHECK", "cppcheck"))
    command += ["--quiet", "--enable=warning,performance,portability"]
    command += ["--inconclusive", "--std=c++23", "--std=c23", "--platform=unix32"]
    command += [f"--suppressions-list={(CONFIG / 'cppcheck.txt').relative_to(ROOT).as_posix()}"]
    command += ["--template={file}:{line}:{column}: {severity}: {message} [{id}]"]
    command += ["-j", str(os.cpu_count() or 2)]
    command += ["-D__arm__", "-D__GNUC__=14", "-Ikernel/include", "-Ikernel/sdk/include"]
    command += ["-Ikernel/port/v5", "-Ikernel/freertos/include"]
    command += [source.relative_to(ROOT).as_posix() for source in sources]
    return execute(command)


def findings(output):
    for line in output.splitlines():
        match = FINDING.match(line)
        if match:
            path = Path(match[1])
            path = path if path.is_absolute() else ROOT / path
            try:
                name = path.resolve().relative_to(ROOT).as_posix()
            except ValueError:
                continue
            if name.startswith(("kernel/freertos", "kernel/liblvgl/lvgl", "kernel/liblvgl/bin")):
                continue
            yield f"{name}:{match[2]}: {match[5]}"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("tools", nargs="*", default=TOOLS)
    parser.add_argument("--template", type=Path, action="append", default=[])
    parser.add_argument("--jobs", type=int, default=max(2, (os.cpu_count() or 2) // 2))
    arguments = parser.parse_args()
    commands = compile_commands(KERNEL) + compile_commands(LIBLVGL) + test_commands(arguments.template)
    if not commands or not any(KERNEL / "src" in s.parents for s, _ in commands):
        sys.exit("no kernel sources found")
    includes = {
        ".c": system_includes("arm-none-eabi-gcc"),
        ".cpp": system_includes("arm-none-eabi-g++"),
    }
    found, broken = {}, []
    with concurrent.futures.ThreadPoolExecutor(arguments.jobs) as pool:
        jobs = {}
        for tool in arguments.tools:
            if tool == "cppcheck":
                sources = [source for source, _ in commands]
                jobs[pool.submit(analyze_cppcheck, sources)] = (tool, "all")
                continue
            for source, flags in commands:
                if tool == "gcc":
                    job = pool.submit(analyze_gcc, source, flags)
                else:
                    job = pool.submit(analyze_tidy, source, flags, includes)
                jobs[job] = (tool, source.relative_to(ROOT).as_posix())
        for job in concurrent.futures.as_completed(jobs):
            tool, name = jobs[job]
            code, output = job.result()
            lines = list(findings(output))
            for line in lines:
                found.setdefault((tool, line), None)
            if code != 0 and not lines:
                broken.append(f"{tool} failed on {name}: {output[-400:]}")
    accepted = json.loads((CONFIG / "accepted.json").read_text(encoding="utf-8"))
    accepted = [entry for entry in accepted if entry["tool"] in arguments.tools]
    used, remaining = set(), []
    for tool, line in sorted(found):
        matches = [
            entry["finding"] for entry in accepted
            if entry["tool"] == tool and re.search(entry["finding"], line)
        ]
        used.update(matches)
        if not matches:
            remaining.append(line)
            print(f"{tool:8} {line}")
    for entry in accepted:
        if entry["finding"] not in used:
            broken.append(f"stale: {entry['finding']}")
    for line in broken:
        print(line)
    print(f"{len(commands)} files, {len(remaining)} findings, "
          f"{len(found) - len(remaining)} accepted, {len(broken)} failures")
    sys.exit(1 if remaining or broken else 0)


if __name__ == "__main__":
    main()
