#include "board.h"
#include <string.h>

static UART_HandleTypeDef uart;

static void pin_output(GPIO_TypeDef *port, uint16_t pin)
{
    GPIO_InitTypeDef config = {
        .Pin = pin,
        .Mode = GPIO_MODE_OUTPUT_PP,
        .Pull = GPIO_NOPULL,
        .Speed = GPIO_SPEED_FREQ_LOW,
    };
    HAL_GPIO_Init(port, &config);
}

static void pin_alternate(GPIO_TypeDef *port, uint16_t pins, uint8_t alternate)
{
    GPIO_InitTypeDef config = {
        .Pin = pins,
        .Mode = GPIO_MODE_AF_PP,
        .Pull = GPIO_NOPULL,
        .Speed = GPIO_SPEED_FREQ_MEDIUM,
        .Alternate = alternate,
    };
    HAL_GPIO_Init(port, &config);
}

static void fatal_error(void)
{
    while (true) {
        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
        HAL_Delay(100);
    }
}

#if !defined(POCKETF4_BOARD_CHECK)
#if !defined(POCKETF4_LCD_GPIO)
static SPI_HandleTypeDef spi;
#endif

void board_lcd_select(bool selected)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, selected ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

void board_lcd_data(bool data)
{
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, data ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void board_lcd_reset(bool asserted)
{
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, asserted ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

bool board_lcd_write(const uint8_t *bytes, uint16_t length)
{
#if defined(POCKETF4_LCD_GPIO)
    /* The panel samples MOSI on the rising edge. Leave SCK high between bytes. */
    for (uint16_t i = 0; i < length; ++i) {
        for (unsigned mask = 0x80; mask != 0; mask >>= 1) {
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15,
                              (bytes[i] & mask) != 0 ? GPIO_PIN_SET : GPIO_PIN_RESET);
            for (unsigned delay = 0; delay < 12; ++delay) {
                __NOP();
            }
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_SET);
            for (unsigned delay = 0; delay < 12; ++delay) {
                __NOP();
            }
        }
    }
    return true;
#else
    return HAL_SPI_Transmit(&spi, bytes, length, 40) == HAL_OK;
#endif
}

static void lcd_bus_init(void)
{
    board_lcd_select(false);
    board_lcd_data(true);
    board_lcd_reset(false);
    pin_output(GPIOB, GPIO_PIN_12);
    pin_output(GPIOC, GPIO_PIN_6 | GPIO_PIN_7);
#if defined(POCKETF4_LCD_GPIO)
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13 | GPIO_PIN_15, GPIO_PIN_SET);
    pin_output(GPIOB, GPIO_PIN_13 | GPIO_PIN_15);
#else
    __HAL_RCC_SPI2_CLK_ENABLE();
    pin_alternate(GPIOB, GPIO_PIN_13 | GPIO_PIN_15, GPIO_AF5_SPI2);

    spi.Instance = SPI2;
    spi.Init.Mode = SPI_MODE_MASTER;
    spi.Init.Direction = SPI_DIRECTION_1LINE;
    spi.Init.DataSize = SPI_DATASIZE_8BIT;
    spi.Init.CLKPolarity = SPI_POLARITY_HIGH;
    spi.Init.CLKPhase = SPI_PHASE_2EDGE;
    spi.Init.NSS = SPI_NSS_SOFT;
    spi.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;
    spi.Init.FirstBit = SPI_FIRSTBIT_MSB;
    spi.Init.TIMode = SPI_TIMODE_DISABLE;
    spi.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    if (HAL_SPI_Init(&spi) != HAL_OK) {
        board_log("ERROR SPI2 init\r\n");
        fatal_error();
    }
#endif
}

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
    bool candidate;
    bool stable;
    uint32_t changed_at;
} Button;

/* Order matches the mask consumed by game_update(). */
static Button buttons[] = {
    {.port = GPIOA, .pin = GPIO_PIN_9},   /* UP, D8 */
    {.port = GPIOB, .pin = GPIO_PIN_5},   /* DOWN, D4 */
    {.port = GPIOB, .pin = GPIO_PIN_10},  /* LEFT, D6 */
    {.port = GPIOA, .pin = GPIO_PIN_8},   /* RIGHT, D7 */
    {.port = GPIOA, .pin = GPIO_PIN_10},  /* START, D2 */
};

static void buttons_init(void)
{
    for (unsigned i = 0; i < sizeof(buttons) / sizeof(buttons[0]); ++i) {
        GPIO_InitTypeDef config = {
            .Pin = buttons[i].pin,
            .Mode = GPIO_MODE_INPUT,
            .Pull = GPIO_PULLUP,
        };
        HAL_GPIO_Init(buttons[i].port, &config);
    }
}

uint8_t board_buttons_poll(uint32_t now)
{
    uint8_t pressed = 0;
    for (unsigned i = 0; i < sizeof(buttons) / sizeof(buttons[0]); ++i) {
        Button *button = &buttons[i];
        bool down = HAL_GPIO_ReadPin(button->port, button->pin) == GPIO_PIN_RESET;
        if (down != button->candidate) {
            button->candidate = down;
            button->changed_at = now;
        }
        if (button->stable != button->candidate && now - button->changed_at >= 25U) {
            button->stable = button->candidate;
            if (button->stable) {
                pressed |= (uint8_t)(1U << i);
            }
        }
    }
    return pressed;
}
#endif

void board_init(void)
{
    /* Reset clock tree is HSI at 16 MHz. Keeping it avoids external MCO dependencies. */
    HAL_Init();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    pin_output(GPIOA, GPIO_PIN_5);

    __HAL_RCC_USART2_CLK_ENABLE();
    pin_alternate(GPIOA, GPIO_PIN_2 | GPIO_PIN_3, GPIO_AF7_USART2);
    uart.Instance = USART2;
    uart.Init.BaudRate = 115200;
    uart.Init.WordLength = UART_WORDLENGTH_8B;
    uart.Init.StopBits = UART_STOPBITS_1;
    uart.Init.Parity = UART_PARITY_NONE;
    uart.Init.Mode = UART_MODE_TX_RX;
    uart.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    uart.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&uart) != HAL_OK) {
        fatal_error();
    }

#if !defined(POCKETF4_BOARD_CHECK)
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    buttons_init();
    lcd_bus_init();
#endif
}

void board_led(bool on)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void board_log(const char *message)
{
    HAL_UART_Transmit(&uart, (const uint8_t *)message, (uint16_t)strlen(message), 100);
}

void SysTick_Handler(void)
{
    HAL_IncTick();
}
