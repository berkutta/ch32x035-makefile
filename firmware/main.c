#include <stdint.h>
#include <stdio.h>

#include "board.h"
#include "debug.h"

int main(void)
{
    uint32_t heartbeat = 1;

    SystemCoreClockUpdate();
    Delay_Init();
    USART_Printf_Init(BOARD_UART_BAUDRATE);

    printf("\r\nCH32X035 UART milestone\r\n");
    printf("SystemClk:%lu\r\n", (unsigned long)SystemCoreClock);
    printf("ChipID:%08lx\r\n", (unsigned long)DBGMCU_GetCHIPID());
    printf("USART1 TX: PB10, %lu baud, 8N1\r\n",
           (unsigned long)BOARD_UART_BAUDRATE);

    while (1)
    {
        printf("heartbeat %lu\r\n", (unsigned long)heartbeat++);
        Delay_Ms(BOARD_HEARTBEAT_PERIOD_MS);
    }
}
