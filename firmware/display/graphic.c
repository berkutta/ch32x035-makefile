#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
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

void graphic_line(int x0, int y0, int x1, int y1)
{
    /* Bresenham line algorithm. */
    const int dx = abs(x1 - x0);
    const int step_x = (x0 < x1) ? 1 : -1;
    const int dy = -abs(y1 - y0);
    const int step_y = (y0 < y1) ? 1 : -1;
    int error = dx + dy;
    int error2;

    while (1)
    {
        if ((x0 >= 0) && (x0 < (int)OLED_WIDTH) &&
            (y0 >= 0) && (y0 < (int)OLED_HEIGHT))
        {
            oled_draw_pixel((uint8_t)x0, (uint8_t)y0, true);
        }

        if ((x0 == x1) && (y0 == y1))
        {
            break;
        }

        error2 = 2 * error;

        if (error2 > dy)
        {
            error += dy;
            x0 += step_x;
        }

        if (error2 < dx)
        {
            error += dx;
            y0 += step_y;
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
