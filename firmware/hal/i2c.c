#include <stddef.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"

#include "board.h"
#include "ch32x035.h"
#include "hal/i2c.h"

#define I2C_TIMEOUT_TICKS  pdMS_TO_TICKS(BOARD_I2C_TIMEOUT_MS)

static bool wait_i2c_event(uint32_t event)
{
    TickType_t start_ticks = xTaskGetTickCount();

    while (I2C_CheckEvent(I2C1, event) != READY)
    {
        if ((I2C_GetFlagStatus(I2C1, I2C_FLAG_AF) != RESET) ||
            (I2C_GetFlagStatus(I2C1, I2C_FLAG_ARLO) != RESET) ||
            (I2C_GetFlagStatus(I2C1, I2C_FLAG_BERR) != RESET))
        {
            I2C_ClearFlag(I2C1,
                          I2C_FLAG_AF | I2C_FLAG_ARLO | I2C_FLAG_BERR);
            return false;
        }

        if ((xTaskGetTickCount() - start_ticks) >= I2C_TIMEOUT_TICKS)
        {
            return false;
        }

        if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
        {
            taskYIELD();
        }
    }

    return true;
}

static bool wait_bus_idle(void)
{
    TickType_t start_ticks = xTaskGetTickCount();

    while (I2C_GetFlagStatus(I2C1, I2C_FLAG_BUSY) != RESET)
    {
        if ((xTaskGetTickCount() - start_ticks) >= I2C_TIMEOUT_TICKS)
        {
            return false;
        }

        if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
        {
            taskYIELD();
        }
    }

    return true;
}

static bool finish_transfer(void)
{
    TickType_t start_ticks = xTaskGetTickCount();

    I2C_GenerateSTOP(I2C1, ENABLE);

    while ((I2C1->CTLR1 & I2C_CTLR1_STOP) != 0)
    {
        if ((xTaskGetTickCount() - start_ticks) >= I2C_TIMEOUT_TICKS)
        {
            return false;
        }

        if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
        {
            taskYIELD();
        }
    }

    return true;
}

void hal_i2c_init(void)
{
    GPIO_InitTypeDef gpio_configuration = {0};
    I2C_InitTypeDef i2c_configuration = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC |
                           RCC_APB2Periph_AFIO,
                           ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);

    /*
     * PC18 and PC19 are also the serial debug pins.  This project has no
     * WCH-Link on those pins during operation, so disable that function
     * before assigning both pins to I2C1 partial mapping 3.
     */
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_Disable, ENABLE);
    GPIO_PinRemapConfig(GPIO_PartialRemap3_I2C1, ENABLE);

    gpio_configuration.GPIO_Pin = BOARD_I2C_SDA_PIN | BOARD_I2C_SCL_PIN;
    gpio_configuration.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio_configuration.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOC, &gpio_configuration);

    i2c_configuration.I2C_ClockSpeed = BOARD_I2C_CLOCK_HZ;
    i2c_configuration.I2C_Mode = I2C_Mode_I2C;
    i2c_configuration.I2C_DutyCycle = I2C_DutyCycle_2;
    i2c_configuration.I2C_OwnAddress1 = 0x55;
    i2c_configuration.I2C_Ack = I2C_Ack_Enable;
    i2c_configuration.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    I2C_Init(I2C1, &i2c_configuration);

    I2C_AcknowledgeConfig(I2C1, ENABLE);
    I2C_Cmd(I2C1, ENABLE);
}

hal_i2c_result_t hal_i2c_probe(uint8_t seven_bit_address)
{
    if (seven_bit_address > 0x7fU)
    {
        return HAL_I2C_INVALID_ARGUMENT;
    }

    if (!wait_bus_idle())
    {
        return HAL_I2C_TIMEOUT;
    }

    I2C_GenerateSTART(I2C1, ENABLE);
    if (!wait_i2c_event(I2C_EVENT_MASTER_MODE_SELECT))
    {
        (void)finish_transfer();
        return HAL_I2C_TIMEOUT;
    }

    I2C_Send7bitAddress(I2C1,
                        (uint8_t)(seven_bit_address << 1),
                        I2C_Direction_Transmitter);
    if (!wait_i2c_event(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED))
    {
        (void)finish_transfer();
        return HAL_I2C_NACK;
    }

    (void)finish_transfer();
    return HAL_I2C_OK;
}

hal_i2c_result_t hal_i2c_write(uint8_t seven_bit_address,
                               uint8_t control,
                               const uint8_t *data,
                               size_t length)
{
    size_t index;

    if ((data == NULL) || (length == 0U) || (seven_bit_address > 0x7fU))
    {
        return HAL_I2C_INVALID_ARGUMENT;
    }

    if (!wait_bus_idle())
    {
        return HAL_I2C_TIMEOUT;
    }

    I2C_GenerateSTART(I2C1, ENABLE);
    if (!wait_i2c_event(I2C_EVENT_MASTER_MODE_SELECT))
    {
        (void)finish_transfer();
        return HAL_I2C_TIMEOUT;
    }

    I2C_Send7bitAddress(I2C1,
                        (uint8_t)(seven_bit_address << 1),
                        I2C_Direction_Transmitter);
    if (!wait_i2c_event(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED))
    {
        (void)finish_transfer();
        return HAL_I2C_NACK;
    }

    I2C_SendData(I2C1, control);
    if (!wait_i2c_event(I2C_EVENT_MASTER_BYTE_TRANSMITTING))
    {
        (void)finish_transfer();
        return HAL_I2C_TIMEOUT;
    }

    for (index = 0U; index < length; index++)
    {
        I2C_SendData(I2C1, data[index]);
        if (!wait_i2c_event(I2C_EVENT_MASTER_BYTE_TRANSMITTING))
        {
            (void)finish_transfer();
            return HAL_I2C_TIMEOUT;
        }
    }

    if (!wait_i2c_event(I2C_EVENT_MASTER_BYTE_TRANSMITTED))
    {
        (void)finish_transfer();
        return HAL_I2C_TIMEOUT;
    }

    if (!finish_transfer())
    {
        return HAL_I2C_TIMEOUT;
    }

    return HAL_I2C_OK;
}
