#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"

#include "board.h"
#include "hal/i2c.h"
#include "oled.h"

#define OLED_COMMAND_CONTROL      0x00U
#define OLED_DATA_CONTROL         0x40U

#define OLED_DISPLAYOFF           0xaeU
#define OLED_SETMULTIPLEX         0xa8U
#define OLED_SETDISPLAYOFFSET     0xd3U
#define OLED_SETSTARTLINE         0x40U
#define OLED_MEMORYMODE           0x20U
#define OLED_SEGREMAP             0xa0U
#define OLED_COMSCANDEC           0xc8U
#define OLED_SETCOMPINS           0xdaU
#define OLED_SETCONTRAST          0x81U
#define OLED_DISPLAYALLON_RESUME  0xa4U
#define OLED_NORMALDISPLAY        0xa6U
#define OLED_SETDISPLAYCLOCKDIV   0xd5U
#define OLED_SETPRECHARGE         0xd9U
#define OLED_SETVCOMDETECT        0xdbU
#define OLED_CHARGEPUMP           0x8dU
#define OLED_DISPLAYON            0xafU
#define OLED_COLUMNADDR           0x21U
#define OLED_PAGEADDR             0x22U

#define OLED_PAGE_COUNT           (OLED_HEIGHT / 8U)

static uint8_t oled_framebuffer[OLED_WIDTH * OLED_PAGE_COUNT];

static bool oled_write_command(uint8_t command)
{
    return hal_i2c_write(OLED_ADDRESS,
                         OLED_COMMAND_CONTROL,
                         &command,
                         1U) == HAL_I2C_OK;
}

static bool oled_write_page(uint8_t page,
                            const uint8_t *data,
                            uint8_t length)
{
    (void)page;
    return hal_i2c_write(OLED_ADDRESS,
                         OLED_DATA_CONTROL,
                         data,
                         length) == HAL_I2C_OK;
}

static bool oled_goto_page(uint8_t page)
{
    const uint8_t x = 0U;

    if (!oled_write_command(OLED_COLUMNADDR) ||
        !oled_write_command(x) ||
        !oled_write_command((uint8_t)(OLED_WIDTH - 1U)) ||
        !oled_write_command(OLED_PAGEADDR) ||
        !oled_write_command(page) ||
        !oled_write_command((uint8_t)(OLED_PAGE_COUNT - 1U)))
    {
        return false;
    }

    return true;
}

bool oled_init(void)
{
    /* Keep each command transaction bounded and report the first failure. */
    if (!oled_write_command(OLED_DISPLAYOFF) ||
        !oled_write_command(OLED_SETMULTIPLEX) ||
        !oled_write_command(0x3fU) ||
        !oled_write_command(OLED_SETDISPLAYOFFSET) ||
        !oled_write_command(0x00U) ||
        !oled_write_command(OLED_SETSTARTLINE) ||
        !oled_write_command(OLED_MEMORYMODE) ||
        !oled_write_command(0x00U) ||
        !oled_write_command(OLED_SEGREMAP | 0x01U) ||
        !oled_write_command(OLED_COMSCANDEC) ||
        !oled_write_command(OLED_SETCOMPINS) ||
        !oled_write_command(0x12U) ||
        !oled_write_command(OLED_SETCONTRAST) ||
        !oled_write_command(0xf0U) ||
        !oled_write_command(OLED_DISPLAYALLON_RESUME) ||
        !oled_write_command(OLED_NORMALDISPLAY) ||
        !oled_write_command(OLED_SETDISPLAYCLOCKDIV) ||
        !oled_write_command(0x80U) ||
        !oled_write_command(OLED_SETPRECHARGE) ||
        !oled_write_command(0xf1U) ||
        !oled_write_command(OLED_SETVCOMDETECT) ||
        !oled_write_command(0x40U) ||
        !oled_write_command(OLED_CHARGEPUMP) ||
        !oled_write_command(0x14U) ||
        !oled_write_command(OLED_DISPLAYON))
    {
        return false;
    }

    if (!oled_goto_page(0U))
    {
        return false;
    }

    for (size_t index = 0U;
         index < sizeof(oled_framebuffer) / sizeof(oled_framebuffer[0]);
         index++)
    {
        oled_framebuffer[index] = 0U;
    }

    return true;
}

void oled_draw_pixel(uint8_t x, uint8_t y, bool on)
{
    size_t byte_index;
    uint8_t bit_mask;

    if ((x >= OLED_WIDTH) || (y >= OLED_HEIGHT))
    {
        return;
    }

    byte_index = (size_t)x + ((size_t)(y / 8U) * OLED_WIDTH);
    bit_mask = (uint8_t)(1U << (y % 8U));

    if (on)
    {
        oled_framebuffer[byte_index] |= bit_mask;
    }
    else
    {
        oled_framebuffer[byte_index] &= (uint8_t)~bit_mask;
    }
}

bool oled_update(void)
{
    for (uint8_t page = 0U; page < OLED_PAGE_COUNT; page++)
    {
        const uint8_t *page_data =
            &oled_framebuffer[(size_t)page * OLED_WIDTH];

        if (!oled_write_page(page, page_data, OLED_WIDTH))
        {
            return false;
        }
    }

    return true;
}
