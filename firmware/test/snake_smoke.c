#include "game.h"
#include "gfx.h"
#include "lcd.h"
#include "snake.h"

#include <assert.h>
#include <stdio.h>

static uint16_t pixels[LCD_HEIGHT][LCD_WIDTH];
static uint32_t pixels_written;

bool lcd_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    assert(w != 0u && h != 0u && x + w <= LCD_WIDTH && y + h <= LCD_HEIGHT);
    for (uint16_t row = y; row < y + h; ++row) {
        for (uint16_t col = x; col < x + w; ++col) {
            pixels[row][col] = color;
        }
    }
    pixels_written += (uint32_t)w * h;
    return true;
}

bool lcd_blit(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *colors)
{
    assert(w != 0u && h != 0u && x + w <= LCD_WIDTH && y + h <= LCD_HEIGHT);
    for (uint16_t row = 0; row < h; ++row) {
        for (uint16_t col = 0; col < w; ++col) {
            pixels[y + row][x + col] = colors[row * w + col];
        }
    }
    pixels_written += (uint32_t)w * h;
    return true;
}

static void set_position(Snake *snake, const SnakePoint *tail_to_head,
                         uint16_t length, SnakeDirection direction)
{
    *snake = (Snake){.length = length, .head_index = length - 1u,
                     .direction = direction, .next_direction = direction,
                     .random_state = 1u};
    for (uint16_t i = 0; i < length; ++i) {
        SnakePoint point = tail_to_head[i];
        snake->body[i] = point;
        snake->occupied[point.y][point.x] = true;
    }
}

static void expect_head(const Snake *snake, uint8_t x, uint8_t y)
{
    SnakePoint head = snake_head(snake);
    assert(head.x == x && head.y == y);
}

static void test_growth_and_turns(void)
{
    Snake snake;
    snake_reset(&snake, 0);
    expect_head(&snake, 6, 6);
    assert(snake.length == 3u && snake.has_food);
    assert(!snake.occupied[snake.food.y][snake.food.x]);

    snake.food = (SnakePoint){7, 6};
    snake_turn(&snake, SNAKE_LEFT);
    SnakeStep step = snake_step(&snake);
    assert(step.status == SNAKE_ATE);
    assert(snake.length == 4u && snake.occupied[6][4]);
    expect_head(&snake, 7, 6);
    assert(snake.has_food && !snake.occupied[snake.food.y][snake.food.x]);

    snake.has_food = false;
    snake_turn(&snake, SNAKE_UP);
    snake_turn(&snake, SNAKE_LEFT);
    assert(snake_step(&snake).status == SNAKE_MOVED);
    expect_head(&snake, 7, 5);
    for (uint8_t i = 0; i < 5u; ++i) {
        assert(snake_step(&snake).status == SNAKE_MOVED);
    }
    assert(snake_step(&snake).status == SNAKE_COLLISION);
    expect_head(&snake, 7, 0);
}

static void test_tail_and_self_collision(void)
{
    Snake snake;
    const SnakePoint around_tail[] = {{1, 1}, {1, 2}, {2, 2}, {2, 1}};
    set_position(&snake, around_tail, 4, SNAKE_UP);
    snake_turn(&snake, SNAKE_LEFT);
    assert(snake_step(&snake).status == SNAKE_MOVED);
    expect_head(&snake, 1, 1);
    assert(snake.occupied[1][1] && snake.length == 4u);

    const SnakePoint around_body[] = {{3, 1}, {3, 2}, {2, 2}, {1, 2}, {1, 1}, {2, 1}};
    set_position(&snake, around_body, 6, SNAKE_RIGHT);
    snake_turn(&snake, SNAKE_DOWN);
    assert(snake_step(&snake).status == SNAKE_COLLISION);
    expect_head(&snake, 2, 1);
    assert(snake.occupied[1][3] && snake.length == 6u);
}

static void test_ring_and_full_board(void)
{
    Snake snake;
    const SnakePoint straight[] = {{4, 6}, {5, 6}, {6, 6}};
    set_position(&snake, straight, 3, SNAKE_RIGHT);
    for (uint16_t i = 0; i < 3u; ++i) {
        snake.body[SNAKE_CAPACITY - 3u + i] = straight[i];
    }
    snake.head_index = SNAKE_CAPACITY - 1u;
    assert(snake_step(&snake).status == SNAKE_MOVED);
    assert(snake.head_index == 0u && !snake.occupied[6][4]);
    expect_head(&snake, 7, 6);

    SnakePoint path[SNAKE_CAPACITY];
    uint16_t offset = 0;
    for (uint8_t y = 0; y < SNAKE_ROWS; ++y) {
        for (uint8_t col = 0; col < SNAKE_COLUMNS; ++col) {
            uint8_t x = y % 2u == 0u ? col : SNAKE_COLUMNS - 1u - col;
            path[offset++] = (SnakePoint){x, y};
        }
    }
    set_position(&snake, path, SNAKE_CAPACITY - 1u, SNAKE_LEFT);
    snake.has_food = true;
    snake.food = path[SNAKE_CAPACITY - 1u];
    assert(snake_step(&snake).status == SNAKE_WON);
    assert(snake.length == SNAKE_CAPACITY && !snake.has_food);
    expect_head(&snake, 0, SNAKE_ROWS - 1u);
}

static uint16_t cell_center(uint8_t x, uint8_t y)
{
    return pixels[28u + y * 9u + 4u][10u + x * 9u + 4u];
}

static void test_game_and_graphics(void)
{
    const uint16_t head_color = GFX_RGB565(180, 245, 128);
    uint32_t start = UINT32_MAX - 100u;
    game_init(start);
    game_update(start, BUTTON_START);
    assert(cell_center(6, 6) == head_color);

    const uint32_t step_ms = 500u;
    uint32_t before = pixels_written;
    uint32_t after_draw = start + 75u;
    game_update(after_draw, 0);
    game_update(after_draw + step_ms - 1u, 0);
    assert(pixels_written == before);
    uint32_t first_move = after_draw + step_ms;
    game_update(first_move, 0);
    assert(cell_center(7, 6) == head_color);
    assert(pixels_written > before && pixels_written - before < 600u);

    game_update(first_move + 1u, BUTTON_START);
    before = pixels_written;
    uint32_t resume = first_move + 1000u;
    game_update(resume - 1u, BUTTON_UP);
    assert(pixels_written == before && cell_center(7, 6) == head_color);
    game_update(resume, BUTTON_START);
    uint32_t after_resume = resume + 1u;
    game_update(after_resume, BUTTON_UP);
    assert(cell_center(7, 6) == head_color);
    uint32_t turn = after_resume + step_ms;
    game_update(turn, 0);
    assert(cell_center(7, 5) == head_color);
    for (uint32_t distance = 1u; distance <= 6u; ++distance) {
        game_update(turn + distance * step_ms, 0);
    }
    assert(cell_center(7, 0) == head_color);
    before = pixels_written;
    uint32_t restart = turn + 7u * step_ms;
    game_update(restart - 1u, BUTTON_DOWN);
    assert(pixels_written == before);
    game_update(restart, BUTTON_START);
    assert(cell_center(6, 6) == head_color);

    before = pixels_written;
    assert(!gfx_text(117, 0, "X", 2, 0xFFFF, 0));
    assert(!gfx_outline(127, 159, 2, 1, 0xFFFF));
    assert(pixels_written == before);
    assert(gfx_text(116, 144, "A", 2, 0xFFFF, 0));
    assert(pixels[144][118] == 0xFFFF && pixels[144][116] == 0);
}

int main(void)
{
    test_growth_and_turns();
    test_tail_and_self_collision();
    test_ring_and_full_board();
    test_game_and_graphics();
    puts("PocketF4 Snake smoke checks passed");
    return 0;
}
