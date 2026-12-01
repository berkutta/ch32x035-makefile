#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

#include "board.h"
#include "debug.h"
#include "display/graphic.h"
#include "display/oled.h"
#include "hal/i2c.h"

static void heartbeat_task(void *parameters)
{
    TickType_t last_wake_time = xTaskGetTickCount();
    uint32_t heartbeat = 1;
    bool display_available = false;

    (void)parameters;

    hal_i2c_init();
    printf("i2c scan start\r\n");

    for (uint8_t address = 0x03U; address <= 0x77U; address++)
    {
        if (hal_i2c_probe(address) == HAL_I2C_OK)
        {
            printf("i2c device 0x%02x\r\n", (unsigned int)address);

            if (address == OLED_ADDRESS)
            {
                display_available = oled_init();
                printf(display_available ?
                       "ssd1306 init ok\r\n" :
                       "ssd1306 init failed\r\n");
            }
        }
    }

    printf("i2c scan done\r\n");

    if (display_available)
    {
        for (uint8_t y = 0U; y < OLED_HEIGHT; y++)
        {
            for (uint8_t x = 0U; x < OLED_WIDTH; x++)
            {
                oled_draw_pixel(x, y, true);
            }
        }

        if (!oled_update())
        {
            printf("display test failed\r\n");
            display_available = false;
        }

        vTaskDelay(pdMS_TO_TICKS(BOARD_DISPLAY_TEST_MS));
        graphic_clear();

        if (!oled_update())
        {
            printf("display clear failed\r\n");
            display_available = false;
        }
    }
    else
    {
        printf("0x%02x not found; uart heartbeat continues\r\n",
               (unsigned int)OLED_ADDRESS);
    }

    while (1)
    {
        char status[24];

        if (display_available)
        {
            graphic_clear();
            graphic_puts_5x7(0U, 2U, "CH32X035");
            graphic_puts_5x7(0U, 14U, "FreeRTOS V11.3.3");
            (void)snprintf(status,
                           sizeof(status),
                           "heartbeat %lu",
                           (unsigned long)heartbeat);
            graphic_puts_5x7(0U, 26U, status);
            (void)snprintf(status,
                           sizeof(status),
                           "tick %lu",
                           (unsigned long)xTaskGetTickCount());
            graphic_puts_5x7(0U, 38U, status);
            graphic_puts_5x7(0U, 54U, "I2C 0x3C");

            if (!oled_update())
            {
                printf("display update failed\r\n");
                display_available = false;
            }
        }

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

    printf("\r\nCH32X035 FreeRTOS display milestone\r\n");
    printf("FreeRTOS Kernel Version:%s\r\n", tskKERNEL_VERSION_NUMBER);
    printf("SystemClk:%lu\r\n", (unsigned long)SystemCoreClock);
    printf("ChipID:%08lx\r\n", (unsigned long)DBGMCU_GetCHIPID());
    printf("USART1 TX: PB10, %lu baud, 8N1\r\n",
           (unsigned long)BOARD_UART_BAUDRATE);
    printf("I2C1: PC18=SDA, PC19=SCL, %lu Hz\r\n",
           (unsigned long)BOARD_I2C_CLOCK_HZ);

    configASSERT(xTaskCreate(heartbeat_task,
                             "heartbeat",
                             BOARD_HEARTBEAT_STACK_WORDS,
                             NULL,
                             2,
                             NULL) == pdPASS);

    vTaskStartScheduler();

    printf("scheduler returned unexpectedly\r\n");
    taskDISABLE_INTERRUPTS();
    while (1)
    {
    }
}
