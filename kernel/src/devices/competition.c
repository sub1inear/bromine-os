/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "pros/misc.h"
#include "v5_api.h"

#define STATUS_FIELD_MASK (COMPETITION_CONNECTED | COMPETITION_SYSTEM)

static uint8_t status_matches(uint8_t mask, uint8_t expected)
{
    return (competition_get_status() & mask) == expected;
}

uint8_t competition_get_status(void) { return (uint8_t)vexCompetitionStatus(); }

uint8_t competition_is_disabled(void)
{
    return status_matches(COMPETITION_DISABLED, COMPETITION_DISABLED);
}

uint8_t competition_is_connected(void)
{
    return status_matches(COMPETITION_CONNECTED, COMPETITION_CONNECTED);
}

uint8_t competition_is_autonomous(void)
{
    return status_matches(COMPETITION_AUTONOMOUS, COMPETITION_AUTONOMOUS);
}

uint8_t competition_is_field(void)
{
    return status_matches(STATUS_FIELD_MASK, STATUS_FIELD_MASK);
}

uint8_t competition_is_switch(void)
{
    return status_matches(STATUS_FIELD_MASK, COMPETITION_CONNECTED);
}
