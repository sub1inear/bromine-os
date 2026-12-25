# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.

import re
import sys
from pathlib import Path

HEADERS = {
    "motors": (1, 2),
    "rotation": (2, 4),
    "imu": (3, 6),
    "distance": (4, 7),
    "optical": (5, 16),
    "gps": (6, 20),
    "vision": (7, 11),
    "ai_vision": (8, 29),
    "link": (9, 8),
    "serial": (10, 129),
    "ext_adi": (11, 12),
    "adi": (22, None),
    "misc": (0, None),
    "device": (1, None),
}
MOTOR_SETTINGS = ("motor_set_reversed", "motor_is_reversed")
EMPTY_PORT = 19
SKIPPED = {"usd_is_installed", "usd_list_files", "competition_get_status"}
ENDLESS = re.compile("Receive|Read|Peek|GenericRadioLink")
TEXT = re.compile("controller_(print|set_text|clear|rumble)")
SCALAR = re.compile(r"u?int\d+_t|double|float|bool")
BASE = {
    "integer": ["2", "0", "1", "-1", "50", "300", "100000"],
    "real": ["1.5", "0.0", "-90.25", "400.0", "-1e9", "NAN", "INFINITY"],
    "length": ["2", "0", "1", "8"],
    "adi": ["1", "2", "'c'", "'H'", "0", "9", "'z'"],
}
FUNCTION = re.compile(r"((?:const )?[a-z_0-9]+(?:\*| )+)([a-z_0-9]+)\(([^(){}]*)\)$")


def plain(path):
    text = re.sub(r"/\*.*?\*/", "", path.read_text(encoding="utf-8"), flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    return re.sub(r"(?m)^\s*#.*$", "", text)


def functions(text):
    for statement in " ".join(text.split()).split(";"):
        match = FUNCTION.search(statement.strip())
        if match:
            parameters = [p.strip() for p in match[3].split(",")]
            if parameters == ["void"]:
                parameters = []
            yield match[1].strip(), match[2], parameters


def choices(kind, name, function):
    pointer = "*" in kind
    if pointer:
        if "char" in kind and "const" in kind:
            return ['"ab"']
        if "class_name" in name:
            return ["reinterpret_cast<std::uint8_t *>(scratch)"]
        return [f"reinterpret_cast<{kind.replace('const', '').strip()}>(scratch)"]
    kind = kind.replace("const ", "").strip()
    if re.fullmatch(r"(ext_)?adi_(encoder|ultrasonic|gyro|potentiometer|led)_t", kind):
        return [f"saved_{kind}", "0", "-1", "PROS_ERR"]
    if name.startswith("adi_port") or (
        function.startswith("adi_") and name.startswith("port")
    ):
        values = BASE["adi"]
        return values[1:2] + values[:1] + values[2:] if name.endswith(
            ("bottom", "echo")
        ) else values
    if kind in ("double", "float"):
        finite = function.startswith("imu_set")
        return BASE["real"][:-2] if finite else BASE["real"]
    if kind == "bool":
        return ["true", "false"]
    if kind.endswith("_e_t"):
        return [f"static_cast<{kind}>({n})" for n in (1, 0, 2, 3, 99)]
    if kind == "controller_id_e_t":
        return ["E_CONTROLLER_MASTER"]
    if kind.endswith("_s_t"):
        return [f"filled<{kind}>()"]
    if name in ("length", "data_size", "buffer_length", "object_count"):
        return BASE["length"]
    bits = {"uint8_t": 0xFF, "int8_t": 0x7F, "uint16_t": 0xFFFF}.get(kind)
    values = BASE["integer"]
    if kind.startswith("uint") or bits:
        return [f"static_cast<std::{kind}>({value})" for value in values]
    return values


def structures(text):
    found = {}
    for body, name in re.findall(
        r"typedef struct[^{;]*\{([^{}]*)\}[^;]*?\b(\w+);", text
    ):
        fields = []
        for field in body.split(";"):
            words = field.replace("*", " * ").split()
            if len(words) == 2 and "[" not in field and ":" not in field:
                fields.append((words[0], words[1]))
        found[name] = fields
    return found


def responses(kernel, emulator):
    header = plain(kernel / "sdk" / "include" / "v5_api.h")
    types = structures(plain(kernel / "sdk" / "include" / "v5_apitypes.h"))
    source = "\n".join(path.read_text()
        for path in emulator.glob("*.c")
        if path.name not in ("drivetrain.c", "wire.c")
    )
    slots = set()
    for path in (kernel / "sdk" / "src").glob("*.c"):
        slots |= set(re.findall(r"JUMP\([^,]+,\s*(\w+)\s*\)", path.read_text()))
    properties = re.findall(r"MOTOR_WORD_PROPERTY\((\w+),", source)
    faked = set(re.findall(r"\b(vexDevice\w+)\(", source))
    faked |= {f"vexDeviceMotor{name}Get" for name in properties}
    pattern = re.compile(r"\b(\w+) (vexDevice\w*Get|vexBattery\w*Get)\(([^;]*)\)\s*;")
    lines, structs = [], []
    for index, (kind, name, arguments) in enumerate(pattern.findall(header)):
        if name in faked or name not in slots or ENDLESS.search(name):
            continue
        if kind == "double":
            lines.append(
                f'    respond("{name}", busy ? 1.0 : zero ? 0.0 : {10.25 + index});'
            )
        elif kind not in ("void", "V5_DeviceVisionRgb"):
            value = 5 if "Count" in name else 0 if "Status" in name else 3 + index % 90
            if kind == "bool":
                value = 1
            lines.append(
                f'    respond("{name}", busy ? 1 : zero ? 0 : {value});'
            )
        for position, argument in enumerate(arguments.split(",")):
            words = argument.replace("*", " ").replace("const", " ").split()
            if "*" in argument and words and types.get(words[0]):
                values = ", ".join(
                    f".{field} = static_cast<{base}>({3 + 2 * order})"
                    for order, (base, field) in enumerate(types[words[0]])
                    if SCALAR.fullmatch(base)
                )
                structs.append(f"static const {words[0]} data_{name} = {{{values}}};")
                structs.append(f"static const {words[0]} zero_{name} = {{}};")
                lines.append(
                    f'    emulator()->respond_data("{name}", {position},'
                    f" zero ? &zero_{name} : &data_{name}, sizeof data_{name});"
                )
    structs.append('static const char class_name[] = "ball";')
    lines.append(
        '    emulator()->respond_data("vexDeviceAiVisionClassNameGet", 2,'
        " class_name, sizeof class_name);"
    )
    return structs, lines


def port_cases(header, first):
    port, _ = HEADERS[header]
    if header in ("adi", "misc") or first is None:
        return [(None, None)]
    wrong = 2 if header == "motors" else 1
    if header == "motors":
        return [
            ("correct", port), ("reversed", -port), ("empty", EMPTY_PORT),
            ("wrong_type", wrong), ("port_0", 0), ("port_22", 22), ("port_m23", -23),
        ]
    if header == "device":
        return [("correct", port), ("empty", EMPTY_PORT), ("adi", 22), ("port_0", 0),
                ("port_23", 23), ("port_255", 255)]
    return [
        ("correct", port), ("empty", EMPTY_PORT), ("wrong_type", wrong),
        ("port_0", 0), ("port_22", 22), ("port_23", 23), ("port_255", 255),
    ]


def main():
    kernel, emulator = Path(sys.argv[1]), Path(sys.argv[2])
    include = kernel / "include" / "pros"
    lines = []
    calls = []
    for header, (port, device) in HEADERS.items():
        listed = list(functions(plain(include / f"{header}.h")))
        if header == "motors":
            extra = functions(plain(include / "apix.h"))
            listed += [entry for entry in extra if entry[1] in MOTOR_SETTINGS]
        listed.sort(key=lambda entry: "_init" not in entry[1])
        lines += [f"static void sweep_{header}(const char *pass)", "{"]
        seen = set()
        for kind, name, parameters in listed:
            if name in seen or name in SKIPPED:
                continue
            seen.add(name)
            variadic = "..." in parameters
            parameters = [p for p in parameters if p != "..."]
            split = [re.match(r"(.*?[\s*])(\w+)$", p).groups() for p in parameters]
            split = [(k.strip(), n) for k, n in split]
            takes_port = bool(split) and split[0][1] in ("port", "smart_port")
            for label, value in port_cases(header, takes_port or None):
                rest = split
                fixed = []
                if label is not None and takes_port:
                    fixed, rest = [str(value)], split[1:]
                elif header == "misc" and split and split[0][0] == "controller_id_e_t":
                    rest = split
                options = [choices(k, n, name) for k, n in rest]
                if header == "misc" and rest and rest[0][0] == "controller_id_e_t":
                    options[0] = ["E_CONTROLLER_MASTER", "E_CONTROLLER_PARTNER",
                                  "static_cast<controller_id_e_t>(7)"]
                combinations = [[o[0] for o in options]]
                if label in (None, "correct", "reversed"):
                    for position, option in enumerate(options):
                        for alternative in option[1:]:
                            row = [o[0] for o in options]
                            row[position] = alternative
                            combinations.append(row)
                for number, row in enumerate(combinations):
                    text = ", ".join(fixed + row)
                    if variadic:
                        text = text.replace('"ab"', '"%d%%", 42')
                    tag = f"{name}.{label or 'call'}.{number}"
                    save = ""
                    makes_handle = "_init" in name and kind.startswith(("adi_", "ext_adi_"))
                    if makes_handle and number == 0 and label in (None, "correct"):
                        save = f"saved_{kind} = "
                    if TEXT.match(name):
                        lines.append("    pros::delay(TEXT_PERIOD_MS);")
                    lines.append(
                        f'    probe(pass, "{tag}", [] {{ return {save}{name}({text}); }});'
                    )
        lines += ["}", ""]
        plug = f"    emulator()->plug({port - 1}, {device});" if device else ""
        calls.append((header, plug))

    handles = [
        f"static {prefix}adi_{kind}_t saved_{prefix}adi_{kind}_t;"
        for prefix in ("", "ext_")
        for kind in ("encoder", "ultrasonic", "gyro", "potentiometer", "led")
    ]
    structs, answers = responses(kernel, emulator)
    print('#include "probe.hpp"\n')
    print("using namespace pros;\nusing namespace pros::c;\n")
    print("\n".join(handles) + "\n")
    print("\n".join(structs) + "\n")
    print("void answer(bool zero, bool busy)\n{")
    print("\n".join(answers) + "\n}\n")
    print("\n".join(lines))
    print("void plug_devices()\n{")
    print("\n".join(plug for _, plug in calls if plug) + "\n}\n")
    print("const sweep sweeps[] = {")
    print("\n".join(f'    {{"{name}", sweep_{name}}},' for name, _ in calls))
    print("};\n")
    print("const std::size_t sweep_count = sizeof sweeps / sizeof *sweeps;")


if __name__ == "__main__":
    main()
