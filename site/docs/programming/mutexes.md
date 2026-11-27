Sharing data between tasks {#mutexes}
==========================

When two tasks use the same variable, one can read it while the other is
halfway through changing it. With a single `int` or `bool` that rarely matters,
but a structure such as a robot pose (x, y and heading) can be read with the
new x and the old y. A mutex prevents that: only one task can hold it at a time,
and the others wait.

## Mutexes

```cpp
#include "main.h"

#include <cmath>

struct Pose {
    double x = 0;
    double y = 0;
    double heading = 0;
};

Pose pose;
pros::Mutex pose_mutex;

void track() {
    pros::Imu imu(10);
    pros::Rotation wheel(11);
    double last = 0;
    while (true) {
        double travelled = wheel.get_position() / 36000.0 * 8.64;
        double heading = imu.get_heading();
        double radians = heading * M_PI / 180;
        pose_mutex.take();
        pose.x += (travelled - last) * std::sin(radians);
        pose.y += (travelled - last) * std::cos(radians);
        pose.heading = heading;
        pose_mutex.give();
        last = travelled;
        pros::delay(10);
    }
}

Pose get_pose() {
    pose_mutex.take();
    Pose copy = pose;
    pose_mutex.give();
    return copy;
}

void initialize() {
    pros::Task tracker(track, "Tracker");
}

void opcontrol() {
    while (true) {
        Pose current = get_pose();
        printf("%.1f %.1f %.1f\n", current.x, current.y, current.heading);
        pros::delay(100);
    }
}
```

The tracking task reads a rotation sensor on a 2.75 inch wheel (8.64 inches
around; the sensor counts hundredths of a degree) and an inertial sensor, and
updates the pose while it holds the mutex. `get_pose` copies the pose under the
same mutex, so it always sees a consistent set of values.

`take()` waits as long as it has to. `take(timeout)` waits at most `timeout`
milliseconds and returns `false` if it didn't get the mutex. Hold a mutex for
as short a time as possible, and never call pros::delay while holding one.

pros::Mutex also has `lock()`, `unlock()` and `try_lock()`, so it works with
the standard C++ lock helpers, which release the mutex when they go out of
scope even if the code returns early:

```cpp
#include "main.h"

#include <mutex>

int shots_fired = 0;
pros::Mutex shots_mutex;

void record_shot() {
    std::lock_guard<pros::Mutex> lock(shots_mutex);
    shots_fired++;
}

void opcontrol() {
    record_shot();
}
```

A pros::Mutex can be a global. It is set up the first time it is used, so it
works even from the constructors of other globals.

## Variables with their own mutex

pros::MutexVar keeps a variable and its mutex together, so the variable can't
be used without taking the mutex:

```cpp
#include "main.h"

pros::MutexVar<int> target_speed(0);

void flywheel() {
    pros::Motor motor(5);
    while (true) {
        int speed = *target_speed.lock();
        motor.move_velocity(speed);
        pros::delay(10);
    }
}

void initialize() {
    pros::Task task(flywheel, "Flywheel");
}

void opcontrol() {
    *target_speed.lock() = 450;
}
```

`lock()` waits for the mutex and returns a guard that releases it when the
guard is destroyed, at the end of the statement here. Use `->` or `*` on the
guard to reach the value. `try_lock(timeout)` returns an empty `std::optional`
when the mutex isn't free in time.

## Recursive mutexes

A normal mutex can't be taken twice by the same task: the second `take()`
waits forever for the task itself to give it. pros::RecursiveMutex can be taken
again by the task that holds it, and is released when it has been given as
many times as it was taken. Use it when a function that takes the mutex calls
another one that takes it too.

## Atomic values

For a single number or flag, `std::atomic` from `<atomic>` is simpler than a
mutex and never waits:

```cpp
#include "main.h"

#include <atomic>

std::atomic<int> rings_scored{0};

void opcontrol() {
    rings_scored++;
    printf("%d\n", rings_scored.load());
}
```

## Deadlocks

If task A holds mutex 1 and waits for mutex 2 while task B holds mutex 2 and
waits for mutex 1, both wait forever. Avoid it by taking mutexes in the same
order everywhere, or by never holding two at once.

<!--
This Source Code Form is subject to the terms of the Mozilla Public
License, v. 2.0. If a copy of the MPL was not distributed with this
file, You can obtain one at https://mozilla.org/MPL/2.0/.
-->
