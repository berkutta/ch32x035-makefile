#ifndef GRAPHIC_H
#define GRAPHIC_H

#include <stdbool.h>
#include <stdint.h>

void graphic_clear(void);
void graphic_putc_5x7(uint8_t x, uint8_t y, char character);
void graphic_puts_5x7(uint8_t x, uint8_t y, const char *text);

#endif
