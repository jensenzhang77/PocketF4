#ifndef POCKETF4_BOARD_H
#define POCKETF4_BOARD_H

#include "stm32f4xx_hal.h"
#include <stdbool.h>

void board_init(void);
void board_led(bool on);
void board_log(const char *message);

bool board_lcd_write(const uint8_t *bytes, uint16_t length);
void board_lcd_select(bool selected);
void board_lcd_data(bool data);
void board_lcd_reset(bool asserted);

uint8_t board_buttons_poll(uint32_t now);

#endif
