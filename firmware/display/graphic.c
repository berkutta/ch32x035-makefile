#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "font_5x7.h"
#include "graphic.h"
#include "oled.h"

void graphic_clear(void)
{
    for (uint8_t y = 0U; y < OLED_HEIGHT; y++)
    {
        for (uint8_t x = 0U; x < OLED_WIDTH; x++)
        {
            oled_draw_pixel(x, y, false);
        }
    }
}

void graphic_putc_5x7(uint8_t x, uint8_t y, char character)
{
    if ((character < ' ') || (character > '~'))
    {
        return;
    }

    for (uint8_t column = 0U; column < 5U; column++)
    {
        const uint8_t pattern =
            font_5x7[(((uint8_t)character - ' ') * 5U) + column];

        for (uint8_t bit = 0U; bit < 8U; bit++)
        {
            oled_draw_pixel((uint8_t)(x + column),
                            (uint8_t)(y + bit),
                            (pattern & (uint8_t)(1U << bit)) != 0U);
        }
    }
}

void graphic_puts_5x7(uint8_t x, uint8_t y, const char *text)
{
    uint8_t cursor_x = x;

    if (text == NULL)
    {
        return;
    }

    while (*text != '\0')
    {
        graphic_putc_5x7(cursor_x, y, *text++);
        cursor_x = (uint8_t)(cursor_x + 6U);
    }
}
