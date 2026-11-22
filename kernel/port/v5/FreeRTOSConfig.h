/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

uint32_t vexSystemWatchdogGet(void);
void vInitialiseTimerForRunTimeStats(void);
void rtos_tick_interrupt_config(void);
void rtos_tick_interrupt_clear(void);
void vAssertCalled(const char *pcFile, unsigned long ulLine);

#ifdef __cplusplus
}
#endif

#define configCPU_CLOCK_HZ 100000000UL
#define configPERIPHERAL_CLOCK_HZ 33333000UL
#define configTICK_RATE_HZ ((TickType_t)1000)
#define configTICK_TYPE_WIDTH_IN_BITS TICK_TYPE_WIDTH_32_BITS
#define configUSE_PREEMPTION 1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 1
#define configUSE_TICKLESS_IDLE 0
#define configIDLE_SHOULD_YIELD 1
#define configMAX_PRIORITIES 16
#define configMINIMAL_STACK_SIZE ((unsigned short)250)
#define configSTACK_DEPTH_TYPE size_t
#define configMAX_TASK_NAME_LEN 32
#define configENABLE_BACKWARD_COMPATIBILITY 0

#define configSUPPORT_STATIC_ALLOCATION 1
#define configSUPPORT_DYNAMIC_ALLOCATION 1
#define configKERNEL_PROVIDED_STATIC_MEMORY 1
#define configTOTAL_HEAP_SIZE 0x100000

#define configUSE_IDLE_HOOK 0
#define configUSE_TICK_HOOK 0
#define configUSE_MALLOC_FAILED_HOOK 1
#define configCHECK_FOR_STACK_OVERFLOW 2

#define configUSE_MUTEXES 1
#define configUSE_RECURSIVE_MUTEXES 1
#define configUSE_COUNTING_SEMAPHORES 1
#define configUSE_QUEUE_SETS 0
#define configQUEUE_REGISTRY_SIZE 8
#define configUSE_TASK_NOTIFICATIONS 1
#define configUSE_APPLICATION_TASK_TAG 0
#define configNUM_THREAD_LOCAL_STORAGE_POINTERS 1
#define configUSE_NEWLIB_REENTRANT 1

#define configUSE_TIMERS 1
#define configTIMER_TASK_PRIORITY (configMAX_PRIORITIES - 1)
#define configTIMER_QUEUE_LENGTH 5
#define configTIMER_TASK_STACK_DEPTH (configMINIMAL_STACK_SIZE * 2)

#define configUSE_TRACE_FACILITY 1
#define configUSE_STATS_FORMATTING_FUNCTIONS 1
#define configGENERATE_RUN_TIME_STATS 1
#define portCONFIGURE_TIMER_FOR_RUN_TIME_STATS()                               \
    vInitialiseTimerForRunTimeStats()
#define portGET_RUN_TIME_COUNTER_VALUE() vexSystemWatchdogGet()

#define configUSE_TASK_FPU_SUPPORT 2
#define configTASK_RETURN_ADDRESS NULL

#define configINTERRUPT_CONTROLLER_BASE_ADDRESS 0xF8F01000
#define configINTERRUPT_CONTROLLER_CPU_INTERFACE_OFFSET (-0xF00)
#define configUNIQUE_INTERRUPT_PRIORITIES 32
#define configMAX_API_CALL_INTERRUPT_PRIORITY 18

#define configSETUP_TICK_INTERRUPT() rtos_tick_interrupt_config()
#define configCLEAR_TICK_INTERRUPT() rtos_tick_interrupt_clear()

#define configASSERT(x)                                                        \
    do                                                                         \
    {                                                                          \
        if ((x) == 0)                                                          \
        {                                                                      \
            vAssertCalled(__FILE__, __LINE__);                                 \
        }                                                                      \
    } while (0)

#define INCLUDE_vTaskPrioritySet 1
#define INCLUDE_uxTaskPriorityGet 1
#define INCLUDE_vTaskDelete 1
#define INCLUDE_vTaskSuspend 1
#define INCLUDE_xTaskDelayUntil 1
#define INCLUDE_vTaskDelay 1
#define INCLUDE_xTimerPendFunctionCall 1
#define INCLUDE_eTaskGetState 1
#define INCLUDE_xTaskAbortDelay 1
#define INCLUDE_xTaskGetHandle 1
#define INCLUDE_xTaskGetCurrentTaskHandle 1
#define INCLUDE_xTaskGetSchedulerState 1
#define INCLUDE_xSemaphoreGetMutexHolder 1
#define INCLUDE_uxTaskGetStackHighWaterMark 1

#endif
