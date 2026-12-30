#include "../../firmware/src/board.c"
#include <stdio.h>

/* Independent slow GPIO transport for the vendor's rising-edge serial timing. */
typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
    const char *name;
} Signal;
enum { CS, LCD_RESET, DC, CLK, MOSI, COUNT };
static const Signal signals[COUNT] = {
    {GPIOB, GPIO_PIN_12, "CS PB12"},
    {GPIOC, GPIO_PIN_7, "RES PC7"},
    {GPIOC, GPIO_PIN_6, "DC PC6"},
    {GPIOB, GPIO_PIN_13, "CLK PB13"},
    {GPIOB, GPIO_PIN_15, "SDA PB15"}
};

static void probe_inputs(void)
{
    /* Weak pulls only. A fixed level may also mean an external pull resistor. */
    for (unsigned i = 0; i < COUNT; i++) {
        const Signal *s = &signals[i];
        GPIO_InitTypeDef cfg = {.Pin=s->pin, .Mode=GPIO_MODE_INPUT, .Pull=GPIO_PULLDOWN};
        HAL_GPIO_Init(s->port, &cfg);
        HAL_Delay(3);
        bool low_read = HAL_GPIO_ReadPin(s->port, s->pin);
        cfg.Pull = GPIO_PULLUP;
        HAL_GPIO_Init(s->port, &cfg);
        HAL_Delay(3);
        bool high_read = HAL_GPIO_ReadPin(s->port, s->pin);
        char line[80];
        snprintf(line, sizeof(line), "%s weak down/up: %d/%d\r\n", s->name, low_read, high_read);
        board_log(line);
    }
}

#include "../../firmware/src/lcd.c"

int main(void)
{
    board_init();
    board_log("LCD GPIO diagnostic\r\n");
    probe_inputs();
    lcd_bus_init();
    if (!lcd_init()) {
        fatal_error();
    }
    board_log("Slow GPIO drawing RGB bands\r\n");
    lcd_fill_rect(0,0,128,53,0xF800);
    lcd_fill_rect(0,53,128,54,0x07E0);
    lcd_fill_rect(0,107,128,53,0x001F);
    board_log("RGB bands sent\r\n");
    bool toggle=false;
    while (true) {
        toggle=!toggle;
        board_led(toggle);
        lcd_fill_rect(54,70,20,20,toggle ? 0xFFFF : 0);
        board_log("GPIO LCD alive\r\n");
        HAL_Delay(950);
    }
}
