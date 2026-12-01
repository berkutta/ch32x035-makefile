#ifndef BOARD_H
#define BOARD_H

#define BOARD_UART_BAUDRATE          115200U
#define BOARD_HEARTBEAT_PERIOD_MS    1000U
#define BOARD_HEARTBEAT_STACK_WORDS  768U

/*
 * PC18 = SDA and PC19 = SCL, using GPIO_PartialRemap3_I2C1.
 * These pins also carry the serial debug function, so that function is
 * disabled before configuring I2C1.  Use external SDA/SCL pull-ups.
 */
#define BOARD_I2C_SDA_PIN            GPIO_Pin_18
#define BOARD_I2C_SCL_PIN            GPIO_Pin_19
#define BOARD_I2C_CLOCK_HZ           100000U
#define BOARD_I2C_TIMEOUT_MS         20U

#define BOARD_DISPLAY_TEST_MS        300U

#endif
