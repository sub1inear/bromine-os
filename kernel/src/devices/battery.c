/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <math.h>

#include "devices/port.h"
#include "pros/error.h"
#include "pros/misc.h"
#include "v5_api.h"

static bool battery_claim(void) { return port_lock(PORT_INDEX_BATTERY); }

static void battery_release(void) { port_unlock(PORT_INDEX_BATTERY); }

int32_t battery_get_voltage(void)
{
    if (!battery_claim())
    {
        return PROS_ERR;
    }
    int32_t voltage = vexBatteryVoltageGet();
    battery_release();
    return voltage;
}

int32_t battery_get_current(void)
{
    if (!battery_claim())
    {
        return PROS_ERR;
    }
    int32_t current = vexBatteryCurrentGet();
    battery_release();
    return current;
}

double battery_get_temperature(void)
{
    if (!battery_claim())
    {
        return PROS_ERR_F;
    }
    double temperature = vexBatteryTemperatureGet();
    battery_release();
    return temperature;
}

double battery_get_capacity(void)
{
    if (!battery_claim())
    {
        return PROS_ERR_F;
    }
    double capacity = vexBatteryCapacityGet();
    battery_release();
    return capacity;
}
