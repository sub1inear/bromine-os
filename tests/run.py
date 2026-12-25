# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.

import argparse
import bisect
import concurrent.futures
import fnmatch
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TESTS = ROOT / "tests"
WORK = ROOT / "build" / "tests"
KERNEL = ROOT / "kernel"
LIBLVGL = KERNEL / "liblvgl"
EMULATOR = TESTS / "emulator"
EMULATOR_ELF = WORK / "emulator" / "emulator.elf"
COLD_ADDRESS = "0x03800000"
HOT_ADDRESS = "0x07800000"
KERNELS = ("bromine", "pros")
LAYOUTS = ("mono", "hot")
DEFAULT_LIMIT_MS = 60000
DEFAULT_TIMEOUT_S = 300
HANG_QUIET_S = 2.0
EXPECTED_HANG_TIMEOUT_S = 4
REPORTED_HANG_TIMEOUT_S = 12
HANG_JOBS = 4
BOOT_JOBS = 4
BACKGROUND_CALLS = re.compile(
    r"vex(System|Serial|Tasks|Background|CompetitionStatus|TouchDataGet"
    r"|DeviceGetStatus|DeviceGetByIndex)"
)
POLL_S = 0.05
SANITIZERS = "-fsanitize=undefined -fsanitize-trap=undefined"
EMULATOR_FLAGS = (
    "-mcpu=cortex-a9 -mfpu=neon-fp16 -mfloat-abi=softfp -marm "
    "-mno-unaligned-access -O2 -g -std=gnu2x -Wall -Wextra -D_GNU_SOURCE "
    "-nostartfiles --specs=nosys.specs -Wl,--no-warn-rwx-segments"
).split()
RESULT = re.compile(r"^(PASS|FAIL|SKIP|DATA|DONE) +(\S+)(?: +(.*))?$")


def run(command, log, **options):
    with open(log, "w", encoding="utf-8", errors="replace") as output:
        return subprocess.run(
            command, stdout=output, stderr=subprocess.STDOUT, **options
        ).returncode


def require(code, log, what):
    if code != 0:
        text = log.read_text(encoding="utf-8", errors="replace")
        sys.exit(f"{what} failed:\n{text[-4000:]}")


def make_command():
    command = ["make"]
    shell = os.environ.get("TEST_SHELL")
    if shell:
        command.append(f"SHELL={shell}")
    return command


def build_emulator():
    WORK.joinpath("emulator").mkdir(parents=True, exist_ok=True)
    table = WORK / "emulator" / "table.c"
    log = WORK / "emulator.log"
    require(
        run([sys.executable, "-I", EMULATOR / "table.py", KERNEL / "sdk", table], log),
        log,
        "emulator table",
    )
    sources = sorted(EMULATOR.glob("*.c")) + [EMULATOR / "start.S", table]
    command = ["arm-none-eabi-gcc", *EMULATOR_FLAGS]
    command += [f"-I{EMULATOR}", f"-I{KERNEL / 'sdk' / 'include'}"]
    command += ["-T", EMULATOR / "emulator.ld", *sources, "-o", EMULATOR_ELF]
    require(run(command, log), log, "emulator build")


def sanitize_kernel():
    global KERNEL, WORK, EMULATOR_ELF
    WORK = WORK / "sanitized"
    EMULATOR_ELF = WORK / "emulator" / "emulator.elf"
    copy = WORK / "kernel"
    for source in KERNEL.iterdir():
        if source.name not in ("bin", "liblvgl", "scripts"):
            copy_new(source, copy / source.name)
    KERNEL = copy


def build_kernel(sanitize):
    log = WORK / "kernel.log"
    command = [*make_command(), "-C", KERNEL, "library", "-j8"]
    if sanitize:
        command += [f"EXTRA_CFLAGS={SANITIZERS}"]
        command += [f"EXTRA_CXXFLAGS={SANITIZERS} -D_PROS_KERNEL_SUPPRESS_LLEMU_WARNING"]
    require(run(command, log), log, "kernel build")


def build_liblvgl():
    log = WORK / "liblvgl.log"
    require(
        run(["make", "-C", LIBLVGL, "library", "-j8"], log),
        log,
        "liblvgl build",
    )


def copy_new(source, destination):
    if source.is_dir():
        for child in source.iterdir():
            copy_new(child, destination / child.name)
        return
    if destination.exists() and destination.read_bytes() == source.read_bytes():
        return
    destination.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, destination)


def stage(suite, kernel, layout, arguments, templates):
    pros, pros_liblvgl = arguments.pros, arguments.pros_liblvgl
    project = WORK / "projects" / f"{suite.name}-{kernel}-{layout}"
    if kernel == "bromine":
        base, makefile = KERNEL, KERNEL / "template-Makefile"
        copy_new(KERNEL / "bin" / "libpros.a", project / "firmware" / "libpros.a")
    else:
        base, makefile = pros, pros / "Makefile"
        copy_new(pros / "firmware" / "libpros.a", project / "firmware" / "libpros.a")
    for script in ("v5.ld", "v5-common.ld", "v5-hot.ld"):
        copy_new(base / "firmware" / script, project / "firmware" / script)
    for archive in ("libc.a", "libm.a"):
        source = base / "firmware" / archive
        if not source.exists():
            source = pros / "firmware" / archive
        copy_new(source, project / "firmware" / archive)
    copy_new(base / "include", project / "include")
    rules = project / "common.mk"
    if rules.exists() and rules.read_bytes() != (base / "common.mk").read_bytes():
        shutil.rmtree(project / "bin", ignore_errors=True)
    copy_new(base / "common.mk", project / "common.mk")
    project.joinpath("bin").mkdir(exist_ok=True)
    copy_new(TESTS / "support", project / "include")
    copy_new(EMULATOR / "control.h", project / "include" / "control.h")
    copy_new(KERNEL / "sdk" / "include", project / "include")
    if "liblvgl" in templates:
        if kernel == "bromine":
            library, headers = LIBLVGL / "bin", LIBLVGL / "bin" / "include"
        else:
            library, headers = pros_liblvgl / "firmware", pros_liblvgl / "include"
        copy_new(library / "liblvgl.a", project / "firmware" / "liblvgl.a")
        copy_new(headers, project / "include")
    for name in templates:
        if name != "liblvgl":
            template = arguments.template[name]
            copy_new(template / "firmware", project / "firmware")
            copy_new(template / "include", project / "include")
    if (suite / "include").exists():
        copy_new(suite / "include", project / "include")
    copy_new(suite / "src", project / "src")
    names = {path.relative_to(suite / "src") for path in (suite / "src").rglob("*")}
    generator = suite / "generate.py"
    if generator.exists():
        text = subprocess.run(
            [sys.executable, "-I", generator, KERNEL, EMULATOR],
            capture_output=True, text=True, check=True,
        ).stdout
        target = project / "src" / "generated.cpp"
        if not target.exists() or target.read_text(encoding="utf-8") != text:
            target.write_text(text, encoding="utf-8", newline="\n")
        names.add(Path("generated.cpp"))
    for path in (project / "src").rglob("*"):
        if path.is_file() and path.relative_to(project / "src") not in names:
            path.unlink()
    text = makefile.read_text(encoding="utf-8")
    package = "1" if layout == "hot" else "0"
    text = re.sub(r"(?m)^USE_PACKAGE:=.*$", f"USE_PACKAGE:={package}", text)
    target = project / "Makefile"
    if not target.exists() or target.read_text(encoding="utf-8") != text:
        target.write_text(text, encoding="utf-8", newline="\n")
    return project


def decode_serial(data):
    streams = []
    for frame in data.split(b"\0"):
        out, index = bytearray(), 0
        while index < len(frame):
            code = frame[index]
            out += frame[index + 1 : index + code]
            index += code
            if code < 0xFF and index < len(frame):
                out.append(0)
        if len(out) >= 4:
            streams.append((bytes(out[:4]), bytes(out[4:])))
    return streams


def watch(process, timeout, attempt):
    chunks = []
    last_output = [time.monotonic()]

    def read():
        for line in process.stderr:
            chunks.append(line)
            last_output[0] = time.monotonic()

    reader = threading.Thread(target=read, daemon=True)
    reader.start()
    deadline = time.monotonic() + timeout
    code = None
    while time.monotonic() < deadline:
        code = process.poll()
        if code is not None:
            break
        if attempt:
            text = b"".join(chunks).decode("utf-8", errors="replace")
            tried = re.search(rf"(?m)^TRY +{re.escape(attempt)}$", text)
            decided = re.search(rf"(?m)^(PASS|FAIL) +{re.escape(attempt)}\b", text)
            quiet = time.monotonic() - last_output[0] > HANG_QUIET_S
            if decided or (tried and quiet):
                break
        time.sleep(POLL_S)
    if process.poll() is None:
        process.kill()
        process.wait()
    reader.join(timeout=5)
    return code, b"".join(chunks).decode("utf-8", errors="replace")


def emulate(project, layout, options, timeout, output, attempt=None):
    output.mkdir(parents=True, exist_ok=True)
    for name in ("serial.bin", "trace.txt"):
        output.joinpath(name).unlink(missing_ok=True)
    lines = [f"layout={layout}", *options]
    output.joinpath("options.txt").write_text("\n".join(lines) + "\n", newline="\n")

    def image(path, address):
        relative = os.path.relpath(path, output).replace(os.sep, "/")
        return ["-device", f"loader,file={relative},addr={address},force-raw=on"]

    elf = os.path.relpath(EMULATOR_ELF, output).replace(os.sep, "/")
    command = shlex.split(os.environ.get("QEMU", "qemu-system-arm"))
    command += "-machine xilinx-zynq-a9 -cpu cortex-a9 -m 256M".split()
    command += "-display none -monitor none -serial null".split()
    command += f"-icount shift={os.environ.get('ICOUNT', '3')},sleep=off".split()
    command += "-semihosting-config enable=on,target=native".split()
    command += ["-device", f"loader,file={elf},cpu-num=0"]
    if layout == "hot":
        command += image(project / "bin" / "cold.package.bin", COLD_ADDRESS)
        command += image(project / "bin" / "hot.package.bin", HOT_ADDRESS)
    else:
        command += image(project / "bin" / "monolith.bin", COLD_ADDRESS)
    if os.environ.get("TEST_COVERAGE"):
        command += ["-d", "in_asm,nochain", "-D", "blocks.txt"]
    process = subprocess.Popen(
        command,
        cwd=output,
        stdin=subprocess.DEVNULL,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.PIPE,
    )
    code, log = watch(process, timeout, attempt)
    used = re.findall(r"(?m)^USED  (\w+)$", log)
    log = re.sub(r"(?m)^USED  \w+\n", "", log)
    output.joinpath("used.txt").write_text("\n".join(used), encoding="utf-8", newline="\n")
    output.joinpath("log.txt").write_text(log, encoding="utf-8", newline="\n")
    return code, log


def attempt_hang(project, layout, name, output, extra):
    section = name.split(".", 1)[0]
    options = [f"limit={DEFAULT_LIMIT_MS}", f"section={section} ", f"try={name} "]
    options += extra
    options += [f"skip={other} " for other in known_stops() if other != name]
    code, log = emulate(project, layout, options, DEFAULT_TIMEOUT_S, output, name)
    if not re.search(rf"(?m)^TRY +{re.escape(name)}$", log):
        return "UNREACHED"
    found = re.search(rf"(?m)^(PASS|FAIL) +{re.escape(name)}\b", log)
    if found:
        return found.group(1)
    return "HANG" if code is None else "LOST"


def known_stops():
    known = json.loads((TESTS / "deviations.json").read_text(encoding="utf-8"))
    stops = {name: "HANG" for name in known["hangs"]}
    return stops | {name: "LOST" for name in known["lost"]}


def sdk_calls(path, ignored):
    calls, current = {}, None
    if not path.exists():
        return calls
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        if line.startswith("# "):
            current = calls.setdefault(line[2:], [])
        elif current is not None and " " in line:
            call = line.split(" ", 1)[1]
            if (
                not BACKGROUND_CALLS.match(call)
                and not (ignored and re.match(ignored, call))
                and call not in current[-1:]
            ):
                current.append(call)
    return {f"calls.{name}": "; ".join(value) for name, value in calls.items()}


def symbol_options(project, layout, names):
    if not names:
        return []
    image = "cold.package.elf" if layout == "hot" else "monolith.elf"
    listing = subprocess.run(
        ["arm-none-eabi-nm", project / "bin" / image],
        capture_output=True, text=True, check=True,
    ).stdout
    found = re.findall(r"(?m)^([0-9a-f]+) \w (\S+)$", listing)
    return [f"{name}=0x{address}" for address, name in found if name in names]


def trace_names(project, layout, serial):
    section = re.search(r"Stack trace[^\n]*\n((?:  0x[0-9a-f]+\n)+)", serial)
    if not section:
        return []
    images = ["hot", "cold"] if layout == "hot" else ["monolith"]
    symbols = []
    for image in images:
        listing = subprocess.run(
            ["arm-none-eabi-nm", "-C", "-n", project / "bin" / f"{image}.package.elf"
             if layout == "hot" else project / "bin" / "monolith.elf"],
            capture_output=True, text=True, check=True,
        ).stdout
        for line in listing.splitlines():
            fields = line.split(None, 2)
            if len(fields) == 3 and fields[1] in "tTwW" and fields[2][0] != "$":
                symbols.append((int(fields[0], 16) & ~1, fields[2]))
    symbols.sort()
    names = []
    for address in re.findall(r"0x[0-9a-f]+", section.group(1)):
        index = bisect.bisect_right(symbols, (int(address, 16), "\x7f")) - 1
        names.append(symbols[index][1] if index >= 0 else address)
    return names


def boot_patterns(boot, key, kernel, layout):
    patterns = boot.get(key, {})
    return patterns.get(f"{kernel}-{layout}", patterns.get(kernel, []))


def execute(suite, kernel, layout, arguments, deviations):
    label = f"{suite.name}-{kernel}-{layout}"
    settings_file = suite / "suite.json"
    settings = json.loads(settings_file.read_text()) if settings_file.exists() else {}
    missing = [
        name
        for name in settings.get("templates", [])
        if name != "liblvgl" and name not in arguments.template
    ]
    if missing:
        return label, [f"needs --template {name}=PATH" for name in missing], {}, []
    if layout not in settings.get("layouts", LAYOUTS):
        return label, None, {}, []
    if kernel not in settings.get("kernels", KERNELS):
        return label, None, {}, []
    project = stage(
        suite, kernel, layout, arguments, settings.get("templates", []),
    )
    log = WORK / "logs" / f"{label}.log"
    log.parent.mkdir(parents=True, exist_ok=True)
    if run([*make_command(), "-C", project, "-j4"], log) != 0:
        text = log.read_text(encoding="utf-8", errors="replace")
        text = re.sub(r"\x1b\[[0-9;]*[mK]", "", text)
        errors = re.findall(r"(?m)^.*(?:[Ee]rror: |undefined reference|multiple definition).*$", text)
        detail = "\n      ".join(errors[:12]) or text[-1000:]
        return label, [f"build failed\n      {detail}"], {}, []

    failures, values, notes = [], {}, []
    boots = [
        boot
        for boot in settings.get("boots", [{"name": "run"}])
        if kernel in boot.get("kernels", KERNELS)
        and f"{kernel}-{layout}" in boot.get("targets", [f"{kernel}-{layout}"])
    ]

    symbols = symbol_options(project, layout, settings.get("symbols"))

    def start(boot):
        options = [f"limit={boot.get('limit', DEFAULT_LIMIT_MS)}"]
        options += settings.get("options", []) + boot.get("options", []) + symbols
        options += [f"section={name} " for name in arguments.section]
        if arguments.trace or boot.get("trace"):
            options.append("trace=on")
        if kernel == "pros":
            options += [f"skip={name} " for name in known_stops()]
        expected = boot.get("exit", 0)
        if isinstance(expected, dict):
            expected = expected.get(f"{kernel}-{layout}", expected.get(kernel, 0))
        timeout = int(os.environ.get("TEST_TIMEOUT", DEFAULT_TIMEOUT_S))
        if expected == "hang":
            reported = boot_patterns(boot, "serial", kernel, layout)
            timeout = REPORTED_HANG_TIMEOUT_S if reported else EXPECTED_HANG_TIMEOUT_S
        output = WORK / "output" / label / boot["name"]
        code, text = emulate(project, layout, options, timeout, output)
        return boot, expected, output, code, text

    with concurrent.futures.ThreadPoolExecutor(BOOT_JOBS) as pool:
        finished = list(pool.map(start, boots))
    for boot, expected, output, code, text in finished:
        prefix = "" if boot["name"] == "run" else f"{boot['name']}:"
        serial_file = output / "serial.bin"
        frames = decode_serial(serial_file.read_bytes()) if serial_file.exists() else []
        serial = b"".join(payload for _, payload in frames).decode("utf-8", "replace")
        output.joinpath("serial.txt").write_text(serial, encoding="utf-8", newline="\n")
        done = False
        for line in text.splitlines():
            match = RESULT.match(line)
            if not match:
                continue
            kind, name, detail = match.groups()
            if kind == "DONE":
                done = True
            elif kind == "DATA":
                values[prefix + name] = detail or ""
            else:
                values[prefix + name] = kind
                if kind == "FAIL" and (
                    kernel == "bromine" or name not in deviations.get("fails", {})
                ):
                    failures.append(f"{prefix}{name} {detail or ''}")
        values |= sdk_calls(output / "trace.txt", settings.get("ignored_calls"))
        if code is None and expected == "hang":
            notes.append(f"{boot['name']} hangs as recorded")
            if len(boots) == 1:
                values = {}
        elif code is None:
            failures.append(f"{prefix}hung, last output: {text[-300:]!r}")
        elif boot.get("report") is None and (code != expected and not done):
            failures.append(f"{prefix}exit code {code}, want {expected}: {text[-300:]!r}")
        plain = re.sub(r"\x1b\[[0-9;]*[A-Za-z]", "", serial)
        for pattern in boot_patterns(boot, "serial", kernel, layout):
            if not re.search(pattern, plain, re.S):
                failures.append(f"{prefix}serial output lacks {pattern!r}")
        raw = serial_file.read_bytes().decode("latin-1") if serial_file.exists() else ""
        for pattern in boot_patterns(boot, "raw", kernel, layout):
            if not re.search(pattern, raw, re.S):
                failures.append(f"{prefix}raw serial output lacks {pattern!r}")
        trace_file = output / "trace.txt"
        calls = trace_file.read_text(errors="replace") if trace_file.exists() else ""
        for pattern in boot_patterns(boot, "calls", kernel, layout):
            if not re.search(pattern, calls, re.S):
                failures.append(f"{prefix}SDK calls lack {pattern!r}")
        for pattern in boot_patterns(boot, "serial_lacks", kernel, layout):
            if re.search(pattern, plain, re.S):
                failures.append(f"{prefix}serial output has {pattern!r}")
        if kernel == "bromine" and "frames" in boot:
            names = trace_names(project, layout, plain)
            remaining = iter(names)
            if not all(any(want in name for name in remaining) for want in boot["frames"]):
                failures.append(f"{prefix}stack trace is {names}, want {boot['frames']}")
    notes.insert(0, f"{sum(v == 'PASS' for v in values.values())} passed")
    skipped = [name for name, value in values.items() if value == "SKIP"]
    stops = known_stops()
    attempts = [name for name in skipped if name in stops]
    if kernel == "pros" and attempts:
        with concurrent.futures.ThreadPoolExecutor(HANG_JOBS) as pool:
            outcomes = pool.map(
                lambda name: attempt_hang(
                    project, layout, name, WORK / "output" / label / name,
                    settings.get("options", []),
                ),
                attempts,
            )
            values.update(zip(attempts, outcomes, strict=True))
        confirmed = [name for name in attempts if values[name] == stops[name]]
        notes.append(f"{len(confirmed)} of {len(attempts)} known stops confirmed")
        failures += [
            f"{name} is recorded as {stops[name]} in PROS but gave {values[name]}"
            for name in attempts
            if values[name] != stops[name]
        ]
    return label, failures, values, notes


def tolerance_rules(label):
    file = TESTS / "suites" / label.rsplit("-", 2)[0] / "suite.json"
    settings = json.loads(file.read_text()) if file.exists() else {}
    return settings.get("tolerances", {})


def boots_elsewhere(label, name):
    file = TESTS / "suites" / label.rsplit("-", 2)[0] / "suite.json"
    settings = json.loads(file.read_text()) if file.exists() else {}
    other = label.split("-bromine-")[1]
    reference = f"pros-{other}"
    return any(
        name.startswith(boot["name"] + ":")
        and reference not in boot.get("targets", [reference])
        for boot in settings.get("boots", [])
    )


def within_budget(label, name, left, right):
    file = TESTS / "suites" / label.rsplit("-", 2)[0] / "suite.json"
    settings = json.loads(file.read_text()) if file.exists() else {}
    for pattern, (factor, slack) in settings.get("budgets", {}).items():
        if re.fullmatch(pattern, name):
            return float(left) <= float(right) * factor + slack
    return False


def close(rules, name, left, right):
    for pattern, tolerance in rules.items():
        if re.fullmatch(pattern, name):
            pairs = list(zip(left.split(), right.split(), strict=False))
            return len(left.split()) == len(right.split()) and all(
                abs(float(a) - float(b)) <= tolerance for a, b in pairs
            )
    return False


def compare(results, deviations):
    differences = []
    known = {}
    for group in ("fails", "hangs", "lost", "values"):
        known |= deviations[group]
    known |= {rule["name"]: rule["why"] for rule in deviations["differences"]}
    patterns = {rule["name"] for rule in deviations["differences"]}
    used = set()
    for label, (_, bromine, _) in results.items():
        if "-bromine-" not in label:
            continue
        other = results.get(label.replace("-bromine-", "-pros-"))
        if other is None or not other[1]:
            continue
        if any("hung" in failure for failure in other[0]):
            continue
        rules = tolerance_rules(label)
        for name in sorted(bromine.keys() | other[1].keys()):
            left, right = bromine.get(name, "absent"), other[1].get(name, "absent")
            if left == right or boots_elsewhere(label, name):
                continue
            key = name.split(":", 1)[-1] if ":serial:" not in name else name
            if "absent" not in (left, right) and (
                close(rules, key, left, right) or within_budget(label, key, left, right)
            ):
                continue
            match = next(
                (
                    entry
                    for entry in known
                    if entry not in patterns
                    and (name == entry or fnmatch.fnmatchcase(key, entry))
                ),
                None,
            )
            if match is None and "SKIP" in (left, right):
                match = next((e for e in known if key.startswith(e)), None)
            for rule in deviations["differences"]:
                if (
                    re.fullmatch(rule["name"], key)
                    and re.search(rule["bromine"], left)
                    and re.search(rule["pros"], right)
                ):
                    match = rule["name"]
                    break
            if match is None:
                differences.append(f"{label}: {name}: bromine {left}, pros {right}")
            else:
                used.add(match)
    return differences, sorted(set(known) - used)


def report_guesses(results):
    guesses = json.loads((EMULATOR / "guesses.json").read_text(encoding="utf-8"))
    lines, resting = [], set()
    for guess in guesses:
        suites = set()
        for label in results:
            for path in (WORK / "output" / label).glob("*/used.txt"):
                if any(re.fullmatch(guess["functions"], name) for name in path.read_text().split()):
                    suites.add(label.rsplit("-", 2)[0])
        if suites:
            lines.append(f"{guess['assumes']}\n    {' '.join(sorted(suites))}\n")
            resting |= suites
    WORK.joinpath("guesses.txt").write_text("".join(lines), encoding="utf-8", newline="\n")
    print(f"{len(resting)} suites rest on {len(lines)} emulator guesses, see {WORK / 'guesses.txt'}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("suites", nargs="*")
    parser.add_argument("--kernel", choices=KERNELS, action="append")
    parser.add_argument("--layout", choices=LAYOUTS, action="append")
    parser.add_argument("--pros", type=Path, required=True)
    parser.add_argument("--pros-liblvgl", type=Path)
    parser.add_argument("--template", action="append", default=[], metavar="NAME=PATH")
    parser.add_argument("--sanitize", action="store_true")
    parser.add_argument("--coverage", action="store_true")
    parser.add_argument("--jobs", type=int, default=max(2, (os.cpu_count() or 2) // 2))
    parser.add_argument("--trace", action="store_true")
    parser.add_argument("--section", action="append", default=[])
    arguments = parser.parse_args()
    arguments.pros = arguments.pros.resolve()
    arguments.template = {
        name: Path(path) for name, path in (entry.split("=", 1) for entry in arguments.template)
    }

    if arguments.sanitize:
        sanitize_kernel()
        arguments.kernel = ["bromine"]
    if arguments.coverage:
        os.environ["TEST_COVERAGE"] = "1"
        arguments.kernel = ["bromine"]
    WORK.mkdir(parents=True, exist_ok=True)
    build_emulator()
    build_kernel(arguments.sanitize)
    build_liblvgl()
    deviations = json.loads((TESTS / "deviations.json").read_text(encoding="utf-8"))
    suites = [
        path
        for path in sorted((TESTS / "suites").iterdir())
        if not arguments.suites or path.name in arguments.suites
    ]
    results = {}
    with concurrent.futures.ThreadPoolExecutor(arguments.jobs) as pool:
        futures = [
            pool.submit(execute, suite, kernel, layout, arguments, deviations)
            for suite in suites
            for kernel in arguments.kernel or KERNELS
            for layout in arguments.layout or LAYOUTS
        ]
        for future in concurrent.futures.as_completed(futures):
            label, failures, values, notes = future.result()
            if failures is None:
                continue
            results[label] = (failures, values, notes)
            status = "FAIL" if failures else "ok"
            print(f"{status:5} {label}: {', '.join(notes)}", flush=True)
            for failure in failures:
                print(f"      {failure}", flush=True)

    report_guesses(results)
    differences, unused = compare(results, deviations)
    for difference in differences:
        print(f"DIFF  {difference}")
    if not arguments.suites and not arguments.kernel and not arguments.layout:
        for name in unused:
            print(f"STALE deviation {name} was not observed")
            differences.append(name)
    seen = {
        name.split(":", 1)[-1]
        for _, values, _ in results.values()
        for name in values
    }
    for name in deviations["undecided"]:
        if any(fnmatch.fnmatchcase(value, name) for value in seen):
            print(f"OPEN  {name}: not an approved deviation")
            differences.append(name)
    broken = any(failures for failures, _, _ in results.values())
    print("failed" if broken or differences else "passed")
    sys.exit(1 if broken or differences or not results else 0)


if __name__ == "__main__":
    main()
