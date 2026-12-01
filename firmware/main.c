#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

#include "board.h"
#include "debug.h"
#include "display/graphic.h"
#include "display/oled.h"
#include "display/wirecube.h"
#include "hal/i2c.h"

static void heartbeat_task(void *parameters)
{
    TickType_t last_wake_time = xTaskGetTickCount();
    uint32_t heartbeat = 1U;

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

static void display_task(void *parameters)
{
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

    if (!display_available)
    {
        printf("0x%02x not found; display task idle\r\n",
               (unsigned int)OLED_ADDRESS);

        while (1)
        {
            vTaskDelay(pdMS_TO_TICKS(BOARD_HEARTBEAT_PERIOD_MS));
        }
    }

    /* Bring-up check: all pixels on, then clear before the animation. */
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
    else
    {
        vTaskDelay(pdMS_TO_TICKS(BOARD_DISPLAY_TEST_MS));
        graphic_clear();

        if (!oled_update())
        {
            printf("display clear failed\r\n");
            display_available = false;
        }
    }

    if (!display_available)
    {
        while (1)
        {
            vTaskDelay(pdMS_TO_TICKS(BOARD_HEARTBEAT_PERIOD_MS));
        }
    }

    printf("wirecube start\r\n");
    wirecube_init();

    TickType_t last_frame_ticks = xTaskGetTickCount();

    while (1)
    {
        const TickType_t now_ticks = xTaskGetTickCount();
        const uint32_t elapsed_ms =
            (uint32_t)(((uint32_t)(now_ticks - last_frame_ticks) * 1000U) /
                       configTICK_RATE_HZ);
        uint32_t fps_x100 = 0U;
        char fps_text[12];

        last_frame_ticks = now_ticks;

        if (elapsed_ms > 0U)
        {
            fps_x100 = 100000U / elapsed_ms;
        }

        (void)snprintf(fps_text,
                       sizeof(fps_text),
                       "%lu.%02lu FPS",
                       (unsigned long)(fps_x100 / 100U),
                       (unsigned long)(fps_x100 % 100U));

        graphic_clear();
        graphic_puts_5x7(75U, 5U, fps_text);
        wirecube_render();

        if (!oled_update())
        {
            printf("display update failed\r\n");
            break;
        }
    }

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(BOARD_HEARTBEAT_PERIOD_MS));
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
                             BOARD_HEARTBEAT_PRIORITY,
                             NULL) == pdPASS);
    configASSERT(xTaskCreate(display_task,
                             "display",
                             BOARD_DISPLAY_STACK_WORDS,
                             NULL,
                             BOARD_DISPLAY_PRIORITY,
                             NULL) == pdPASS);

    vTaskStartScheduler();

    printf("scheduler returned unexpectedly\r\n");
    taskDISABLE_INTERRUPTS();
    while (1)
    {
    }
}
