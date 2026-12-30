#ifndef POCKETF4_LCD_H
#define POCKETF4_LCD_H

#include <stdbool.h>
#include <stdint.h>

#define LCD_WIDTH 128
#define LCD_HEIGHT 160

bool lcd_init(void);
bool lcd_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565);
bool lcd_blit(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *pixels);
uint32_t lcd_bytes_sent(void);
bool lcd_transport_ok(void);

#endif
