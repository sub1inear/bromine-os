/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#pragma once

#include <cmath>

#include "main.h"
#include "report.hpp"

#define FULL_TURN 360.0

inline void arrived(const char *name, double x, double y, double theta,
                    double want_x, double want_y, double want_theta,
                    double inches, double degrees)
{
    char text[REPORT_LINE_MAX];
    double turn = std::remainder(theta - want_theta, FULL_TURN);
    report::check(std::hypot(x - want_x, y - want_y) < inches &&
                      std::fabs(turn) < degrees,
                  name, "(%.2f, %.2f, %.2f; want %.1f, %.1f, %.1f)", x, y,
                  theta, want_x, want_y, want_theta);
    std::snprintf(text, sizeof text, "pose.%s", name);
    report::data(text, "%.3f %.3f %.3f", x, y, theta);
}
