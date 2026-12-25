# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.

import argparse
import concurrent.futures
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
KERNEL = ROOT / "kernel"
LIBLVGL = KERNEL / "liblvgl"
WORK = ROOT / "build" / "tests" / "examples"
EXAMPLE = re.compile(r"[\\@]code(?:\{\.(\w+)\})?[ \t]*\n(.*?)[\\@]endcode", re.DOTALL)
MARGIN = re.compile(r"^[ \t]*\*? ?", re.MULTILINE)
PRELUDE = '#include "main.h"\n'
LANGUAGES = {
    "c": ("arm-none-eabi-gcc", "C_STANDARD"),
    "cpp": ("arm-none-eabi-g++", "CXX_STANDARD"),
}
DEFAULTS = {".h": "c", ".hpp": "cpp", ".dox": "cpp", ".md": "cpp"}
SETTING = re.compile(r"^(\w+)\s*[?:]?=\s*(.*)$", re.MULTILINE)


def sources():
    yield from sorted((KERNEL / "include").rglob("*.h*"))
    yield from sorted((LIBLVGL / "include" / "liblvgl").glob("llemu.h*"))
    documents = ROOT / "site" / "docs"
    for pattern in ("*.dox", "*.md"):
        for path in sorted(documents.rglob(pattern)):
            if "m.css" not in path.parts:
                yield path


def examples():
    for path in sources():
        text = path.read_text(encoding="utf-8")
        for match in EXAMPLE.finditer(text):
            line = text.count("\n", 0, match.start(2)) + 1
            language = match[1] or DEFAULTS[path.suffix]
            yield path, line, language, MARGIN.sub("", match[2])


def flags(language):
    settings = dict(SETTING.findall((KERNEL / "common.mk").read_text(encoding="utf-8")))
    _, standard = LANGUAGES[language]
    includes = [KERNEL / "include", LIBLVGL / "include", LIBLVGL / "bin" / "include"]
    return [
        *settings["MFLAGS"].split(),
        *settings["CPPFLAGS"].split(),
        "-D_PROS_INCLUDE_LIBLVGL_LLEMU_H",
        "-D_PROS_INCLUDE_LIBLVGL_LLEMU_HPP",
        f"--std={settings[standard]}",
        "-fdiagnostics-color=never",
        *(f"-I{include}" for include in includes),
    ]


def check(item):
    index, (path, line, language, code) = item
    name = path.relative_to(ROOT).as_posix()
    file = WORK / f"{index}.{language}"
    own = f'#include "{path.as_posix()}"\n' if path.suffix in (".h", ".hpp") else ""
    file.write_text(f'{PRELUDE}{own}#line {line} "{name}"\n{code}', encoding="utf-8")
    compiler, _ = LANGUAGES[language]
    command = [compiler, "-fsyntax-only", *flags(language), str(file)]
    done = subprocess.run(command, capture_output=True, text=True, check=False)
    return None if done.returncode == 0 else f"{name}:{line}\n{done.stderr.strip()}"


def main():
    parser = argparse.ArgumentParser(description="Compile every example in the documentation.")
    parser.add_argument("--jobs", type=int, default=max(2, (os.cpu_count() or 2) // 2))
    arguments = parser.parse_args()
    WORK.mkdir(parents=True, exist_ok=True)
    found = list(examples())
    with concurrent.futures.ThreadPoolExecutor(arguments.jobs) as pool:
        problems = [problem for problem in pool.map(check, enumerate(found)) if problem]
    for problem in problems:
        print(problem, end="\n\n")
    print(f"{len(found)} examples, {len(problems)} do not compile")
    return 1 if problems or not found else 0


if __name__ == "__main__":
    sys.exit(main())
