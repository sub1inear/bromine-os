/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "pros/misc.hpp"

namespace pros::usd
{

std::int32_t is_installed(void) { return pros::c::usd_is_installed(); }

std::int32_t list_files(const char *path, char *buffer, std::int32_t len)
{
    return pros::c::usd_list_files(path, buffer, len);
}

} // namespace pros::usd
