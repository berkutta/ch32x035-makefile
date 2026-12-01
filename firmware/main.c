#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

#include "board.h"
#include "debug.h"

#define HEARTBEAT_TASK_PRIORITY  2
#define HEARTBEAT_TASK_STACK     512

static void heartbeat_task(void *parameters)
{
    TickType_t last_wake_time = xTaskGetTickCount();
    uint32_t heartbeat = 1;

    (void)parameters;

    while (1)
    {
        printf("freertos heartbeat %lu, tick %lu\r\n",
               (unsigned long)heartbeat++,
               (unsigned long)xTaskGetTickCount());
        vTaskDelayUntil(&last_wake_time,
                        pdMS_TO_TICKS(BOARD_HEARTBEAT_PERIOD_MS));
    }
}

int main(void)
{
    SystemCoreClockUpdate();
    USART_Printf_Init(BOARD_UART_BAUDRATE);

    printf("\r\nCH32X035 FreeRTOS milestone\r\n");
    printf("FreeRTOS Kernel Version:%s\r\n", tskKERNEL_VERSION_NUMBER);
    printf("SystemClk:%lu\r\n", (unsigned long)SystemCoreClock);
    printf("ChipID:%08lx\r\n", (unsigned long)DBGMCU_GetCHIPID());
    printf("USART1 TX: PB10, %lu baud, 8N1\r\n",
           (unsigned long)BOARD_UART_BAUDRATE);

    configASSERT(xTaskCreate(heartbeat_task,
                             "heartbeat",
                             HEARTBEAT_TASK_STACK,
                             NULL,
                             HEARTBEAT_TASK_PRIORITY,
                             NULL) == pdPASS);

    vTaskStartScheduler();

    printf("scheduler returned unexpectedly\r\n");
    taskDISABLE_INTERRUPTS();
    while (1)
    {
    }
}
