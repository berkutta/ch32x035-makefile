#ifndef OLED_H
#define OLED_H

#include <stdbool.h>
#include <stdint.h>

#define OLED_ADDRESS          0x3cU
#define OLED_WIDTH            128U
#define OLED_HEIGHT           64U

bool oled_init(void);
void oled_draw_pixel(uint8_t x, uint8_t y, bool on);
bool oled_update(void);

#endif
