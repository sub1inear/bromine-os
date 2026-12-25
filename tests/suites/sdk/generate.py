# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.

import re
import sys
from pathlib import Path

DEFINITION = re.compile(r"(?m)^[a-zA-Z][^\n;=()]*?\b(vex\w+|vex_v\w+)\(([^{;]*?)\)\s*\{")

source = (Path(sys.argv[1]) / "sdk" / "src" / "jumptable.c").read_text(encoding="utf-8")
names = [name for name, arguments in DEFINITION.findall(source) if "..." not in arguments]
print('#include "forward.hpp"\n\nvoid forward_all()\n{')
for name in names:
    print(f'    forward("{name}", {name});')
print("}")
