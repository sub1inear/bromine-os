Files and the microSD card {#filesystem}
==========================

Programs can read and write files on a microSD card in the brain, using the
ordinary C and C++ file functions. The card must be formatted as FAT32.

## Paths

Files on the card start with `/usd/`:

```cpp
#include "main.h"

void initialize() {
    FILE* file = fopen("/usd/settings.txt", "r");
    if (file == nullptr) {
        printf("No settings file\n");
        return;
    }
    char line[64];
    while (fgets(line, sizeof(line), file) != nullptr) {
        printf("%s", line);
    }
    fclose(file);
}
```

Without `/usd/` a path doesn't refer to the card. There is no current
directory to resolve relative paths against.

## Writing

```cpp
#include "main.h"

void autonomous() {
    FILE* log = fopen("/usd/auton.csv", "w");
    if (log == nullptr) {
        return;
    }
    pros::Imu imu(10);
    std::uint32_t start = pros::millis();
    while (pros::millis() - start < 15000) {
        fprintf(log, "%lu,%f\n", (unsigned long)(pros::millis() - start), imu.get_heading());
        pros::delay(50);
    }
    fclose(log);
}
```

Writes are buffered. Data reaches the card when the buffer fills, when you call
`fflush`, or when you close the file. If the program stops or the brain turns
off with the file still open, the last part is lost, so close files you are
done with, or `fflush` them every so often.

Modes work as in standard C: `"r"`, `"w"` (create or empty), `"a"` (append),
plus `"b"` for binary and `"+"` to read and write.

`std::ifstream` and `std::ofstream` work the same way:

```cpp
#include "main.h"

#include <fstream>
#include <string>

void initialize() {
    std::ofstream out("/usd/notes.txt");
    out << "Hello from the brain\n";
    out.close();

    std::ifstream in("/usd/notes.txt");
    std::string text;
    std::getline(in, text);
    printf("%s\n", text.c_str());
}
```

## Checking for a card

pros::usd::is_installed returns 1 if a card is in the slot:

```cpp
#include "main.h"

void initialize() {
    if (!pros::usd::is_installed()) {
        printf("Insert a microSD card to save logs\n");
    }
}
```

## Listing files

pros::usd::list_files writes the names of the files (not folders) in a
folder into a buffer, one per line. Its path doesn't take the `/usd/`
prefix; use `"/"` for the top of the card:

```cpp
#include "main.h"

void initialize() {
    char names[512] = {};
    if (pros::usd::list_files("/", names, sizeof(names)) == PROS_ERR) {
        printf("Could not list files\n");
        return;
    }
    printf("%s\n", names);
}
```

## Limitations

- Folders can be read from, written to and listed, but the program can't
  create them: `mkdir`, `chdir` and `getcwd` fail with `ENOSYS`. Create
  folders from a computer.
- File operations take time and wait on the card. Don't open or write files
  from a fast control loop; collect data in memory and write it in a separate
  task, or at the end of the period.
- Files on the card are separate from the brain's internal flash, where
  programs are stored. `bromine v5 ls-files` and `v5 read-file` work on the
  flash, not the card.

## Other files

The kernel also understands two other kinds of path:

- `/ser/<name>` opens a stream to the brain terminal. `/ser/sout` and
  `/ser/serr` are `stdout` and `stderr`. See @ref terminal.
- `/dev/<port>` opens a smart port as a generic serial device, so you can
  `fread` and `fwrite` it. See @ref serial.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
