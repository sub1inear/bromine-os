/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "internal.h"

#define REGISTER(address) (*(volatile uint32_t *)(address))
#define GIC_CPU_CONTROL REGISTER(0xF8F00100)
#define GIC_CPU_PRIORITY_MASK REGISTER(0xF8F00104)
#define GLOBAL_TIMER_LOW REGISTER(0xF8F00200)
#define GLOBAL_TIMER_HIGH REGISTER(0xF8F00204)
#define GLOBAL_TIMER_CONTROL REGISTER(0xF8F00208)
#define PRIVATE_TIMER_LOAD REGISTER(0xF8F00600)
#define PRIVATE_TIMER_CONTROL REGISTER(0xF8F00608)
#define PRIVATE_TIMER_STATUS REGISTER(0xF8F0060C)
#define WATCHDOG_LOAD REGISTER(0xF8F00620)
#define WATCHDOG_COUNTER REGISTER(0xF8F00624)
#define WATCHDOG_CONTROL REGISTER(0xF8F00628)
#define GIC_CONTROL REGISTER(0xF8F01000)
#define GIC_ENABLE(id) REGISTER(0xF8F01100 + (id) / 32 * 4)
#define GIC_PRIORITY(id) (*(volatile uint8_t *)(0xF8F01400 + (id)))
#define GIC_TARGET(id) (*(volatile uint8_t *)(0xF8F01800 + (id)))
#define GIC_SOFTWARE_INTERRUPT REGISTER(0xF8F01F00)

#define PERIPHERAL_CLOCK_HZ 100000000u
#define TICKS_PER_MS (PERIPHERAL_CLOCK_HZ / 1000)
#define TICKS_PER_US (PERIPHERAL_CLOCK_HZ / 1000000)
#define TIMER_ENABLE 0x1u
#define TIMER_AUTO_RELOAD 0x2u
#define TIMER_INTERRUPT 0x4u
#define WATCHDOG_PRESCALER (255u << 8)
#define PRIVATE_TIMER_ID 29
#define INTERRUPT_COUNT 96
#define INTERRUPT_ID_MASK 0x3FFu
#define SOFTWARE_TARGET_SELF (2u << 24)
#define PRIORITY_MASK_OPEN 0xFFu

struct interrupt_handler
{
    void (*run)(void *);
    void *data;
};

static struct interrupt_handler handlers[INTERRUPT_COUNT];

uint32_t interrupts_lock(void)
{
    uint32_t state;
    __asm__ volatile("mrs %0, cpsr\n cpsid i" : "=r"(state) : : "memory");
    return state;
}

void interrupts_unlock(uint32_t state)
{
    __asm__ volatile("msr cpsr_c, %0" : : "r"(state) : "memory");
}

uint64_t hardware_micros(void)
{
    uint32_t high, low;
    do
    {
        high = GLOBAL_TIMER_HIGH;
        low = GLOBAL_TIMER_LOW;
    } while (high != GLOBAL_TIMER_HIGH);
    return ((uint64_t)high << 32 | low) / TICKS_PER_US;
}

void hardware_interrupt(uint32_t id, uint32_t priority, void (*handler)(void *),
                        void *data)
{
    handlers[id] = (struct interrupt_handler){.run = handler, .data = data};
    GIC_PRIORITY(id) = (uint8_t)priority;
    GIC_TARGET(id) = 1;
    GIC_ENABLE(id) = 1u << (id % 32);
}

void hardware_raise(uint32_t id)
{
    __asm__ volatile("dsb" : : : "memory");
    GIC_SOFTWARE_INTERRUPT = SOFTWARE_TARGET_SELF | id;
    __asm__ volatile("dsb\n isb" : : : "memory");
}

void hardware_initialize(void)
{
    GLOBAL_TIMER_CONTROL = TIMER_ENABLE;
    GIC_CONTROL = 1;
    GIC_CPU_PRIORITY_MASK = PRIORITY_MASK_OPEN;
    GIC_CPU_CONTROL = 1;
}

void vexSystemTimerStop(void) { PRIVATE_TIMER_CONTROL = 0; }

void vexSystemTimerClearInterrupt(void) { PRIVATE_TIMER_STATUS = 1; }

int32_t vexSystemTimerReinitForRtos(uint32_t priority, void (*handler)(void *))
{
    PRIVATE_TIMER_CONTROL = 0;
    PRIVATE_TIMER_STATUS = 1;
    PRIVATE_TIMER_LOAD = TICKS_PER_MS - 1;
    hardware_interrupt(PRIVATE_TIMER_ID, priority, handler, NULL);
    PRIVATE_TIMER_CONTROL = TIMER_ENABLE | TIMER_AUTO_RELOAD | TIMER_INTERRUPT;
    return 0;
}

void vexSystemApplicationIRQHandler(uint32_t acknowledge)
{
    uint32_t id = acknowledge & INTERRUPT_ID_MASK;
    __asm__ volatile("cpsie i" : : : "memory");
    if (id < INTERRUPT_COUNT && handlers[id].run != NULL)
    {
        handlers[id].run(handlers[id].data);
    }
}

int32_t vexSystemWatchdogReinitRtos(void)
{
    WATCHDOG_LOAD = UINT32_MAX;
    WATCHDOG_CONTROL = WATCHDOG_PRESCALER | TIMER_ENABLE;
    return 0;
}

uint32_t vexSystemWatchdogGet(void) { return WATCHDOG_COUNTER; }

uint64_t vexSystemHighResTimeGet(void) { return hardware_micros(); }

uint64_t vexSystemPowerupTimeGet(void) { return hardware_micros(); }

uint32_t vexSystemTimeGet(void) { return (uint32_t)(hardware_micros() / 1000); }
