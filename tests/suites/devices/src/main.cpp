/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "probe.hpp"

#define REGISTRY_SETTLE_MS 10

unsigned char scratch[SCRATCH_BYTES];

#define RATE_CALLS 20
#define VISION_PORT 7
#define VISION_OBJECTS 4

static bool objects_at(const pros::vision_object_s_t *objects, int first,
                       int second)
{
    return objects[0].left_coord == first * 10 &&
           objects[1].left_coord == second * 10 &&
           objects[2].signature == VISION_OBJECT_ERR_SIG;
}

static void vision_objects()
{
    pros::vision_object_s_t objects[VISION_OBJECTS] = {};
    answer(false, false);
    report::check(pros::c::vision_read_by_size(VISION_PORT, 3, VISION_OBJECTS,
                                               objects) == 2 &&
                      objects_at(objects, 3, 4),
                  "devices.vision_read_by_size_skips");
    report::check(pros::c::vision_read_by_sig(VISION_PORT, 1, 1, VISION_OBJECTS,
                                              objects) == 2 &&
                      objects_at(objects, 2, 4),
                  "devices.vision_read_by_sig_skips");
    report::check(pros::c::vision_get_by_sig(VISION_PORT, 1, 2).left_coord ==
                      30,
                  "devices.vision_get_by_sig_skips");
    report::check(pros::c::vision_get_by_size(VISION_PORT, 4).left_coord == 40,
                  "devices.vision_get_by_size_index");
    pros::vision_object_s_t largest =
        pros::c::vision_get_by_size(VISION_PORT, 0);
    report::check(largest.y_middle_coord ==
                      largest.top_coord + largest.height / 2,
                  "devices.vision_middle_inside_object", "(%d, top %d)",
                  largest.y_middle_coord, largest.top_coord);
}

static int text_result(pros::controller_id_e_t id)
{
    return pros::c::controller_set_text(id, 0, 0, "text") == 1;
}

static void controller_sharing()
{
    const pros::controller_id_e_t master = pros::E_CONTROLLER_MASTER;
    const pros::controller_id_e_t partner = pros::E_CONTROLLER_PARTNER;
    emulator()->controller(0, 1);
    emulator()->controller(1, 1);
    pros::delay(200);
    int first = text_result(master);
    int second = text_result(partner);
    pros::delay(30);
    int third = text_result(master);
    pros::delay(30);
    int fourth = text_result(master);
    int fifth = text_result(partner);
    report::data("controller_rate.shared", "%d %d %d %d %d", first, second,
                 third, fourth, fifth);

    pros::delay(200);
    emulator()->controller(0, 0);
    int offline = text_result(master);
    emulator()->controller(0, 1);
    int after_offline = text_result(master);
    pros::delay(200);
    int clear = pros::c::controller_clear(master) == 1;
    int after_clear = text_result(master);
    pros::delay(200);
    int line = pros::c::controller_clear_line(master, 1) == 1;
    int rumble = pros::c::controller_rumble(master, ".") == 1;
    report::data("controller_rate.failures", "%d %d %d %d %d %d", offline,
                 after_offline, clear, after_clear, line, rumble);
}

static void controller_rate(std::uint32_t status)
{
    emulator()->controller(0, status);
    for (std::uint32_t period : {1, 5, 9, 10, 11, 25, 49, 50, 51, 100})
    {
        pros::delay(200);
        std::uint32_t before = emulator()->count("vexControllerTextSet");
        int accepted = 0;
        for (int i = 0; i < RATE_CALLS; i++)
        {
            accepted += pros::c::controller_set_text(pros::E_CONTROLLER_MASTER,
                                                     0, 0, "text") == 1;
            pros::delay(period);
        }
        char name[NAME_MAX_LENGTH];
        std::snprintf(name, sizeof name, "controller_rate.status_%lu.%lu_ms",
                      (unsigned long)status, (unsigned long)period);
        report::data(name, "%d %lu", accepted,
                     (unsigned long)(emulator()->count("vexControllerTextSet") -
                                     before));
    }
}

void initialize()
{
    if (report::option_names("section", "controller_rate"))
    {
        controller_rate(1);
        controller_rate(2);
        controller_sharing();
        report::finish();
    }
    plug_devices();
    emulator()->controller(0, 1);
    pros::delay(REGISTRY_SETTLE_MS);
    for (std::size_t i = 0; i < sweep_count; i++)
    {
        if (!report::selected(sweeps[i].name))
        {
            continue;
        }
        answer(false, false);
        sweeps[i].run("reading");
        answer(true, false);
        sweeps[i].run("zero");
        answer(false, true);
        sweeps[i].run("busy");
    }
    if (report::option_names("section", "vision"))
    {
        vision_objects();
    }
    report::finish();
}

void disabled() {}

void competition_initialize() {}

void autonomous() {}

void opcontrol() {}
