#include "board.h"

#if !defined(POCKETF4_BOARD_CHECK)
#include "lcd.h"
#endif

#if defined(POCKETF4_LCD_CHECK)
#include "gfx.h"
#include <stdio.h>
#endif

#if defined(POCKETF4_SNAKE)
#include "game.h"
#endif

#if !defined(POCKETF4_BOARD_CHECK)
static void wait_after_display_error(void)
{
    board_log("ERROR: LCD transfer failed. Press RESET to retry.\r\n");
    while (true) {
        board_led((HAL_GetTick() % 200U) < 100U);
        __WFI();
    }
}

static void log_buttons(uint8_t pressed)
{
    static const char *const names[] = {
        "KEY UP\r\n", "KEY DOWN\r\n", "KEY LEFT\r\n",
        "KEY RIGHT\r\n", "KEY START\r\n",
    };
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        if ((pressed & (1U << i)) != 0) {
            board_log(names[i]);
        }
    }
}
#endif

#if defined(POCKETF4_LCD_CHECK)
static bool benchmark_fill(const char *name, uint16_t w, uint16_t h)
{
    uint32_t byte_start = lcd_bytes_sent();
    uint32_t cycle_start = DWT->CYCCNT;
    if (!lcd_fill_rect(0, 0, w, h, 0)) {
        return false;
    }
    uint32_t cycles = DWT->CYCCNT - cycle_start;
    uint32_t bytes = lcd_bytes_sent() - byte_start;
    char report[96];
    snprintf(report, sizeof(report), "BENCH %s: %lu SPI bytes, %lu cycles, %lu us\r\n",
             name, (unsigned long)bytes, (unsigned long)cycles,
             (unsigned long)(cycles / (SystemCoreClock / 1000000U)));
    board_log(report);
    return true;
}

static bool display_pattern(void)
{
    const uint16_t black = 0x0000;
    const uint16_t white = 0xFFFF;
    const uint16_t red = 0xF800;
    const uint16_t green = 0x07E0;
    const uint16_t blue = 0x001F;

    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    return benchmark_fill("full 128x160", LCD_WIDTH, LCD_HEIGHT) &&
           benchmark_fill("tile 16x16", 16, 16) &&
           gfx_outline(0, 0, LCD_WIDTH, LCD_HEIGHT, white) &&
           lcd_fill_rect(2, 2, 4, 4, red) &&
           lcd_fill_rect(122, 2, 4, 4, green) &&
           lcd_fill_rect(2, 154, 4, 4, blue) &&
           lcd_fill_rect(122, 154, 4, 4, white) &&
           gfx_text(16, 7, "POCKETF4 LCD", 1, white, black) &&
           lcd_fill_rect(8, 24, 112, 30, red) &&
           lcd_fill_rect(8, 65, 112, 30, green) &&
           lcd_fill_rect(8, 106, 112, 30, blue) &&
           gfx_text(46, 35, "RED", 2, white, red) &&
           gfx_text(34, 76, "GREEN", 2, black, green) &&
           gfx_text(40, 117, "BLUE", 2, white, blue) &&
           gfx_text(28, 145, "128 X 160", 1, white, black);
}
#endif

int main(void)
{
    board_init();

#if defined(POCKETF4_BOARD_CHECK)
    board_log("\r\nPocketF4 BOARD CHECK | HSI 16 MHz | USART2 115200 8N1\r\n");
#elif defined(POCKETF4_LCD_CHECK)
    board_log("\r\nPocketF4 LCD CHECK | SPI2 mode 3 | 2 MHz\r\n");
    if (!lcd_init() || !display_pattern()) {
        wait_after_display_error();
    }
    board_log("SPI sent. Check red, green, blue, four corners and white border on the panel.\r\n");
#elif defined(POCKETF4_SNAKE)
    board_log("\r\nPocketF4 SNAKE | START to play or pause.\r\n");
    if (!lcd_init()) {
        wait_after_display_error();
    }
    game_init(HAL_GetTick());
    if (!lcd_transport_ok()) {
        wait_after_display_error();
    }
    board_log("Snake menu sent to LCD (GPIO serial).\r\n");
#endif

#if !defined(POCKETF4_SNAKE)
    uint32_t last_log = HAL_GetTick();
#endif
    while (true) {
        uint32_t now = HAL_GetTick();
        board_led((now % 1000U) < 500U);

#if !defined(POCKETF4_BOARD_CHECK)
        uint8_t pressed = board_buttons_poll(now);
        if (pressed != 0) {
            log_buttons(pressed);
        }
#endif

#if defined(POCKETF4_SNAKE)
        game_update(now, pressed);
        if (!lcd_transport_ok()) {
            wait_after_display_error();
        }
#else
        if (now - last_log >= 1000U) {
            last_log = now;
#if defined(POCKETF4_BOARD_CHECK)
            board_log("BOARD alive\r\n");
#else
            board_log("LCD CHECK alive | press a button to test\r\n");
#endif
        }
#endif
        __WFI();
    }
}
