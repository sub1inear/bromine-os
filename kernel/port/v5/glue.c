/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "FreeRTOS.h"
#include "task.h"

#include "system/port.h"

#include "v5_api.h"

extern void FreeRTOS_Tick_Handler(void);

void rtos_initialize(void)
{
    vexSystemTimerStop();
    portDISABLE_INTERRUPTS();
    vPortInstallFreeRTOSVectorTable();
}

static void tick_handler(void *data)
{
    (void)data;
    FreeRTOS_Tick_Handler();
}

void rtos_tick_interrupt_config(void)
{
    vexSystemTimerReinitForRtos(portLOWEST_USABLE_INTERRUPT_PRIORITY
                                    << portPRIORITY_SHIFT,
                                tick_handler);
}

void rtos_tick_interrupt_clear(void) { vexSystemTimerClearInterrupt(); }

void vApplicationFPUSafeIRQHandler(uint32_t ulICCIAR)
{
    vexSystemApplicationIRQHandler(ulICCIAR);
}

void vInitialiseTimerForRunTimeStats(void) { vexSystemWatchdogReinitRtos(); }
