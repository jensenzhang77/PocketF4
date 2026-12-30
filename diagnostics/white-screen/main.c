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

static void drive(unsigned index, bool high)
{
    const Signal *s = &signals[index];
    HAL_GPIO_WritePin(s->port, s->pin, high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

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

static bool pin_fault;
static void checked_drive(unsigned index, bool high)
{
    const Signal *s = &signals[index];
    drive(index, high);
    for (unsigned delay=0; delay<12; ++delay) __NOP();
    if ((HAL_GPIO_ReadPin(s->port, s->pin) == GPIO_PIN_SET) != high) {
        pin_fault = true;
        HAL_GPIO_DeInit(s->port, s->pin);
        board_log("PIN LEVEL ERROR ");
        board_log(s->name);
        board_log("\r\n");
        fatal_error();
    }
}

void board_lcd_select(bool selected) { checked_drive(CS, !selected); }
void board_lcd_data(bool data) { checked_drive(DC, data); }
void board_lcd_reset(bool asserted) { checked_drive(LCD_RESET, !asserted); }

static HAL_StatusTypeDef slow_send(const uint8_t *data, uint16_t length)
{
    for (unsigned i=0; i<length; ++i) {
        for (unsigned mask=128; mask; mask >>= 1) {
            checked_drive(CLK, false);
            checked_drive(MOSI, (data[i] & mask) != 0);
            checked_drive(CLK, true);
        }
    }
    return pin_fault ? HAL_ERROR : HAL_OK;
}
#define HAL_SPI_Transmit(handle, data, length, timeout) slow_send(data, length)
#include "../../firmware/src/lcd.c"
#undef HAL_SPI_Transmit

int main(void)
{
    board_init();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    board_log("LCD GPIO diagnostic\r\n");
    probe_inputs();
    for (unsigned i=0; i<COUNT; i++) {
        drive(i, true);
        pin_output(signals[i].port, signals[i].pin);
    }
    HAL_Delay(300);
    board_lcd_reset(true);
    HAL_Delay(200);
    board_lcd_reset(false);
    HAL_Delay(300);
    if (!write_command(0x01, NULL, 0)) fatal_error();
    HAL_Delay(200);
    if (!lcd_init()) fatal_error();
    HAL_Delay(150);
    write_command(0x13, NULL, 0);
    HAL_Delay(50);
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
