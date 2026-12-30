#include "lcd.h"
#include "board.h"
#include <stddef.h>

enum {
    LCD_X_OFFSET = 2,
    LCD_Y_OFFSET = 1,
    CMD_SLEEP_OUT = 0x11,
    CMD_DISPLAY_ON = 0x29,
    CMD_COLUMN_ADDRESS = 0x2A,
    CMD_ROW_ADDRESS = 0x2B,
    CMD_MEMORY_WRITE = 0x2C,
    CMD_ACCESS_CONTROL = 0x36,
    CMD_PIXEL_FORMAT = 0x3A,
    PIXELS_PER_CHUNK = 128,
};

typedef struct {
    uint8_t command;
    uint8_t count;
    uint8_t data[16];
} LcdSetting;

/* ST7735S values from the ZJY180S0800TG01 vendor reference.
   The 0xC0 MADCTL value selects the vendor's second portrait orientation. */
static const LcdSetting settings[] = {
    {0xB1, 3, {0x05, 0x3C, 0x3C}},
    {0xB2, 3, {0x05, 0x3C, 0x3C}},
    {0xB3, 6, {0x05, 0x3C, 0x3C, 0x05, 0x3C, 0x3C}},
    {0xB4, 1, {0x03}},
    {0xC0, 3, {0x28, 0x08, 0x04}},
    {0xC1, 1, {0xC0}},
    {0xC2, 2, {0x0D, 0x00}},
    {0xC3, 2, {0x8D, 0x2A}},
    {0xC4, 2, {0x8D, 0xEE}},
    {0xC5, 1, {0x1A}},
    {CMD_ACCESS_CONTROL, 1, {0xC0}},
    {0xE0, 16, {0x04, 0x22, 0x07, 0x0A, 0x2E, 0x30, 0x25, 0x2A,
                0x28, 0x26, 0x2E, 0x3A, 0x00, 0x01, 0x03, 0x13}},
    {0xE1, 16, {0x04, 0x16, 0x06, 0x0D, 0x2D, 0x26, 0x23, 0x27,
                0x27, 0x25, 0x2D, 0x3B, 0x00, 0x01, 0x04, 0x13}},
    {CMD_PIXEL_FORMAT, 1, {0x05}},
};

static uint32_t bytes_sent;
static bool transport_ok;

static bool write_spi(const uint8_t *bytes, uint16_t count)
{
    if (!board_lcd_write(bytes, count)) {
        transport_ok = false;
        return false;
    }
    bytes_sent += count;
    return true;
}

static bool command_selected(uint8_t command, const uint8_t *data, uint8_t count)
{
    board_lcd_data(false);
    bool ok = write_spi(&command, 1);
    board_lcd_data(true);
    if (ok && count != 0) {
        ok = write_spi(data, count);
    }
    return ok;
}

static bool write_command(uint8_t command, const uint8_t *data, uint8_t count)
{
    board_lcd_select(true);
    bool ok = command_selected(command, data, count);
    board_lcd_select(false);
    return ok;
}

bool lcd_init(void)
{
    bytes_sent = 0;
    transport_ok = true;
#if defined(POCKETF4_LCD_GPIO)
    /* Match the power-up and reset sequence that passed on the physical panel. */
    HAL_Delay(300);
    board_lcd_reset(true);
    HAL_Delay(200);
    board_lcd_reset(false);
    HAL_Delay(300);
    if (!write_command(0x01, NULL, 0)) {
        return false;
    }
    HAL_Delay(200);
#endif
    board_lcd_reset(true);
    HAL_Delay(100);
    board_lcd_reset(false);
    HAL_Delay(100);

    if (!write_command(CMD_SLEEP_OUT, NULL, 0)) {
        return false;
    }
    HAL_Delay(120);
    for (unsigned i = 0; i < sizeof(settings) / sizeof(settings[0]); ++i) {
        if (!write_command(settings[i].command, settings[i].data, settings[i].count)) {
            return false;
        }
    }
    if (!write_command(CMD_DISPLAY_ON, NULL, 0)) {
        return false;
    }
#if defined(POCKETF4_LCD_GPIO)
    HAL_Delay(150);
    if (!write_command(0x13, NULL, 0)) {
        return false;
    }
    HAL_Delay(50);
#else
    HAL_Delay(20);
#endif
    return true;
}

static bool valid_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    return x < LCD_WIDTH && y < LCD_HEIGHT && w != 0 && h != 0 &&
           w <= LCD_WIDTH - x && h <= LCD_HEIGHT - y;
}

static bool window_selected(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    /* CASET and RASET have inclusive endpoints. This display's addresses fit in one byte. */
    const uint8_t column[] = {0, (uint8_t)(x + LCD_X_OFFSET),
                              0, (uint8_t)(x + LCD_X_OFFSET + w - 1)};
    const uint8_t row[] = {0, (uint8_t)(y + LCD_Y_OFFSET),
                           0, (uint8_t)(y + LCD_Y_OFFSET + h - 1)};
    return command_selected(CMD_COLUMN_ADDRESS, column, sizeof(column)) &&
           command_selected(CMD_ROW_ADDRESS, row, sizeof(row)) &&
           command_selected(CMD_MEMORY_WRITE, NULL, 0);
}

static bool draw_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                      const uint16_t *pixels, uint16_t color)
{
    if (!valid_rect(x, y, w, h)) {
        return false;
    }

    uint8_t bytes[2 * PIXELS_PER_CHUNK];
    uint32_t remaining = (uint32_t)w * h;
    if (pixels == NULL) {
        for (unsigned i = 0; i < sizeof(bytes); i += 2) {
            bytes[i] = (uint8_t)(color >> 8);
            bytes[i + 1] = (uint8_t)color;
        }
    }

    board_lcd_select(true);
    bool ok = window_selected(x, y, w, h);
    while (ok && remaining != 0) {
        uint16_t chunk = remaining > PIXELS_PER_CHUNK ? PIXELS_PER_CHUNK : (uint16_t)remaining;
        if (pixels != NULL) {
            for (unsigned i = 0; i < chunk; ++i) {
                uint16_t pixel = *pixels++;
                bytes[2 * i] = (uint8_t)(pixel >> 8);
                bytes[2 * i + 1] = (uint8_t)pixel;
            }
        }
        ok = write_spi(bytes, (uint16_t)(2 * chunk));
        remaining -= chunk;
    }
    board_lcd_select(false);
    return ok;
}

bool lcd_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565)
{
    return draw_rect(x, y, w, h, NULL, rgb565);
}

bool lcd_blit(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *pixels)
{
    return pixels != NULL && draw_rect(x, y, w, h, pixels, 0);
}

uint32_t lcd_bytes_sent(void)
{
    return bytes_sent;
}

bool lcd_transport_ok(void)
{
    return transport_ok;
}
