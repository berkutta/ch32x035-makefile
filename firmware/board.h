#ifndef BOARD_H
#define BOARD_H

#define BOARD_UART_BAUDRATE          115200U
#define BOARD_HEARTBEAT_PERIOD_MS    1000U
#define BOARD_HEARTBEAT_STACK_WORDS  768U
#define BOARD_HEARTBEAT_PRIORITY     2U

/*
 * The display task owns all I2C and SSD1306 access, including the wirecube
 * animation.  It runs below the heartbeat task so slow I2C transfers can
 * never delay the UART heartbeat.
 */
#define BOARD_DISPLAY_STACK_WORDS    1024U
#define BOARD_DISPLAY_PRIORITY       1U
#define BOARD_DISPLAY_TEST_MS        300U

/*
 * PC18 = SDA and PC19 = SCL, using GPIO_PartialRemap3_I2C1.
 * These pins also carry the serial debug function, so that function is
 * disabled before configuring I2C1.  Use external SDA/SCL pull-ups.
 */
#define BOARD_I2C_SDA_PIN            GPIO_Pin_18
#define BOARD_I2C_SCL_PIN            GPIO_Pin_19
#define BOARD_I2C_CLOCK_HZ           1000000U
#define BOARD_I2C_TIMEOUT_MS         20U

#endif
