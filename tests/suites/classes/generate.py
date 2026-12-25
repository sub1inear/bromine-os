# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.

import re
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "devices"))

from generate import HEADERS, TEXT, choices, plain, responses

SMART = {
    "motors": "Motor",
    "rotation": "Rotation",
    "imu": "Imu",
    "distance": "Distance",
    "optical": "Optical",
    "gps": "Gps",
    "vision": "Vision",
    "ai_vision": "AIVision",
    "link": "Link",
    "serial": "Serial",
    "device": "Device",
}
ARGUMENTS = {"Link": ', "test", pros::E_LINK_TX', "Serial": ", 9600"}
GROUPS = {
    "correct": "{1, -13}",
    "reversed": "{-1, 13}",
    "part_empty": "{1, 19}",
    "wrong_type": "{2, 13}",
    "none": "{}",
    "port_23": "{1, 23}",
}
ONE_WIRE = {
    "Port": ", pros::E_ADI_ANALOG_IN",
    "AnalogIn": "",
    "AnalogOut": "",
    "DigitalOut": ", true",
    "DigitalIn": "",
    "Motor": "",
    "Gyro": ", 2.0",
    "Potentiometer": ", pros::E_ADI_POT_V2",
    "Led": ", 4",
    "Pneumatics": ", true",
}
TWO_WIRE = {"Encoder": ", true", "Ultrasonic": ""}
MOTOR_PORTS = (1, 13, 14)
NESTED = ("Color", "Code", "Object")
SKIPPED = {"operator", "convert_args"}
BY_HAND = {("motor_group", "set_reversed_all")}


def bodies(text):
    for match in re.finditer(r"(?<!enum )\bclass (\w+)(?: : ([^{;]*))?\s*\{", text):
        depth, end = 1, match.end()
        while depth:
            depth += {"{": 1, "}": -1}.get(text[end], 0)
            end += 1
        yield match[1], match[2] or "", text[match.end() : end - 1]


def without_blocks(text):
    previous = None
    while previous != text:
        previous = text
        text = re.sub(r"(\w|\)|\s)\{[^{}]*\}\s*;?", r"\1;", text)
    return text


def split_parameters(text):
    parts, depth, current = [], 0, ""
    for character in text:
        depth += {"<": 1, "(": 1, ">": -1, ")": -1}.get(character, 0)
        if character == "," and depth == 0:
            parts.append(current)
            current = ""
        else:
            current += character
    parts.append(current)
    return [part.strip() for part in parts if part.strip() not in ("", "void")]


def methods(name, text):
    access = "private"
    found, used = [], []
    for statement in without_blocks(text).split(";"):
        statement = " ".join(statement.split())
        while label := re.match(r"(public|private|protected):\s*", statement):
            access = label[1]
            statement = statement[label.end() :]
        if access != "public":
            continue
        inherited = re.fullmatch(r"using \w+::(\w+)", statement)
        if inherited:
            used.append(inherited[1])
            continue
        if statement.startswith(("template", "friend", "using")):
            continue
        match = re.match(
            r"(static |virtual |explicit )*(.*?)\b(\w+)\((.*)\)( const)?( override)?( = 0)?$",
            statement,
        )
        if not match or match[3] == name or any(s in statement for s in SKIPPED):
            continue
        parameters = []
        for parameter in split_parameters(match[4]):
            parameter = parameter.split("=")[0].strip()
            words = re.match(r"(.*?[\s*&])(\w+)$", parameter)
            parameters.append(
                (words[1].strip(), words[2]) if words else (parameter, "value")
            )
        found.append((statement.startswith("static"), match[3], parameters))
    return found, used


def values(kind, name, function):
    kind = kind.replace("std::", "").replace("pros::", "").strip()
    bare = kind.replace("const", "").replace("&", "").strip()
    vector = re.fullmatch(r"vector<(.*)>", bare)
    if vector:
        items = values(vector[1], name, function)
        element = kind[kind.index("<") + 1 : kind.rindex(">")]
        element = f"std::{element}" if element.startswith(("int", "uint")) else element
        return [
            f"std::vector<{element}>{{{', '.join(items[:count])}}}"
            for count in (2, 1, 3, 0)
        ]
    if bare == "AbstractMotor":
        return ["other"]
    if bare in NESTED:
        return [f"filled<pros::AIVision::{bare}>()"]
    if bare == "string":
        return ['std::string("ab")']
    if bare == "char*" or bare == "char *":
        return ['"ab"' if "const" in kind else "reinterpret_cast<char *>(scratch)"]
    if bare == "DeviceType":
        return [f"static_cast<pros::DeviceType>({n})" for n in (2, 0, 6, 255)]
    if re.fullmatch(r"(Motor|Aivision)\w+", bare):
        return [f"static_cast<pros::{bare}>({n})" for n in (1, 0, 2, 3, 99)]
    if bare == "port" or name == "port":
        return ["static_cast<std::int8_t>(1)", "static_cast<std::int8_t>(13)"]
    if name == "index":
        return ["0", "1", "2", "255"]
    kind = re.sub(r"\bconst$", "", kind).strip()
    return choices(kind, name, function)


def instances(key, name):
    if key == "adi":
        if name in TWO_WIRE:
            rest = TWO_WIRE[name]
            return [
                ("brain", f"('a', 'b'{rest})"),
                ("expander", f"(pros::adi::ext_adi_port_tuple_t{{11, 3, 4}}{rest})"),
                ("apart", f"('a', 'd'{rest})"),
                ("wrong_type", f"(pros::adi::ext_adi_port_tuple_t{{1, 1, 2}}{rest})"),
            ]
        rest = ONE_WIRE[name]
        return [
            ("brain", f"('c'{rest})"),
            ("expander", f"(pros::adi::ext_adi_port_pair_t{{11, 5}}{rest})"),
            ("port_9", f"(9{rest})"),
            ("wrong_type", f"(pros::adi::ext_adi_port_pair_t{{1, 1}}{rest})"),
        ]
    if key == "motor_group":
        return [
            (label, f"(std::vector<std::int8_t>{ports})")
            for label, ports in GROUPS.items()
        ]
    if key == "misc":
        return [
            ("master", "(pros::E_CONTROLLER_MASTER)"),
            ("partner", "(pros::E_CONTROLLER_PARTNER)"),
        ]
    port = HEADERS[key][0]
    rest = ARGUMENTS.get(name, "")
    cases = [("correct", port), ("empty", 19), ("wrong_type", 2 if port == 1 else 1)]
    cases += [("port_0", 0), ("port_23", 23)]
    if key == "motors":
        cases.append(("reversed", -port))
    return [(label, f"({value}{rest})") for label, value in cases]


def main():
    kernel, emulator = Path(sys.argv[1]), Path(sys.argv[2])
    include = kernel / "include" / "pros"
    sweeps, lines = [], []
    for key in [*SMART, "motor_group", "misc", "adi"]:
        classes = {}
        for name, _, body in bodies(plain(include / f"{key}.hpp")):
            found, used = methods(name, body)
            for borrowed in used:
                known = [e for c in classes.values() for e in c if e[1] == borrowed]
                found += known[:1]
            if name == "Pneumatics":
                found += [e for e in classes["Port"] if e[1] in ("set_value", "get_port")]
            classes[name] = found
        for name, found in classes.items():
            scope = "pros::adi::" if key == "adi" else "pros::"
            sweep = f"adi_{name}" if key == "adi" else name
            sweeps.append(sweep)
            lines += [f"static void sweep_{sweep}(const char *pass)", "{"]
            for label, constructor in instances(key, name):
                made = f"{scope}{name} object{constructor};"
                lines.append(
                    f'    probe(pass, "{sweep}.constructor.{label}", [] {{ {made} }});'
                )
                numbers = {}
                for static, method, parameters in found:
                    if (key, method) in BY_HAND:
                        continue
                    if static and label not in ("correct",):
                        continue
                    function = f"{sweep}_{method}".lower()
                    if key == "misc":
                        function = f"controller_{method}"
                    options = [values(k, n, function) for k, n in parameters]
                    rows = [[o[0] for o in options]]
                    if label in ("correct", "reversed", "brain", "expander", "master"):
                        for position, option in enumerate(options):
                            for alternative in option[1:]:
                                row = [o[0] for o in options]
                                row[position] = alternative
                                rows.append(row)
                    for row in rows:
                        number = numbers.get(method, 0)
                        numbers[method] = number + 1
                        call = f"{method}({', '.join(row)})"
                        setup = "" if static else f"{made} "
                        if "other" in row:
                            setup += "pros::MotorGroup other({14}); "
                        target = f"{scope}{name}::" if static else "object."
                        after = ""
                        if key == "motor_group" and method in ("append", "erase_port"):
                            after = " return object.get_port_all();"
                        else:
                            target = f"return {target}"
                        if TEXT.match(function):
                            lines.append("    pros::delay(TEXT_PERIOD_MS);")
                        lines.append(
                            f'    probe(pass, "{sweep}.{method}.{label}.{number}",'
                            f" [] {{ {setup}{target}{call};{after} }});"
                        )
            lines += ["}", ""]
    structs, answers = responses(kernel, emulator)
    plugs = [
        f"    emulator()->plug({port - 1}, {device});"
        for port, device in HEADERS.values()
        if device
    ]
    plugs += [f"    emulator()->plug({port - 1}, 2);" for port in MOTOR_PORTS[1:]]
    print('#include "probe.hpp"\n\nusing namespace pros;\n')
    print("\n".join(structs) + "\n")
    print("void answer(bool zero, bool busy)\n{\n" + "\n".join(answers) + "\n}\n")
    print("\n".join(lines))
    print("void plug_devices()\n{\n" + "\n".join(plugs) + "\n}\n")
    print("const sweep sweeps[] = {")
    print("\n".join(f'    {{"{name}", sweep_{name}}},' for name in sweeps))
    print("};\n\nconst std::size_t sweep_count = sizeof sweeps / sizeof *sweeps;")


if __name__ == "__main__":
    main()
