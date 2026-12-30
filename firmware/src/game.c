#include "game.h"
#include "gfx.h"
#include "lcd.h"
#include "snake.h"

enum {
    CELL_SIZE = 9,
    FIELD_WIDTH = SNAKE_COLUMNS * CELL_SIZE,
    FIELD_HEIGHT = SNAKE_ROWS * CELL_SIZE,
    FIELD_X = (LCD_WIDTH - FIELD_WIDTH) / 2,
    FIELD_Y = 28,
    FOOTER_Y = 140,
    STEP_START_MS = 240,
    STEP_MIN_MS = 100,
    STEP_ACCEL_MS = 7
};

enum {
    BG = GFX_RGB565(11, 22, 30),
    PANEL = GFX_RGB565(19, 36, 46),
    GRID = GFX_RGB565(31, 54, 63),
    TEXT = GFX_RGB565(234, 247, 234),
    MUTED = GFX_RGB565(159, 187, 189),
    BODY = GFX_RGB565(65, 180, 124),
    HEAD = GFX_RGB565(180, 245, 128),
    FOOD = GFX_RGB565(255, 162, 66)
};

typedef enum {
    GAME_MENU,
    GAME_PLAYING,
    GAME_PAUSED,
    GAME_OVER,
    GAME_WON
} GameState;

typedef struct {
    Snake snake;
    GameState state;
    uint32_t last_step_ms;
    bool start_step_clock;
} Game;

static Game game;

static uint16_t score(void)
{
    return game.snake.length - SNAKE_START_LENGTH;
}

static bool same_point(SnakePoint left, SnakePoint right)
{
    return left.x == right.x && left.y == right.y;
}

static void draw_cell(SnakePoint position)
{
    uint16_t screen_x = FIELD_X + position.x * CELL_SIZE;
    uint16_t screen_y = FIELD_Y + position.y * CELL_SIZE;
    uint16_t pixels[CELL_SIZE * CELL_SIZE];
    bool occupied = game.snake.occupied[position.y][position.x];
    bool is_head = same_point(position, snake_head(&game.snake));
    bool is_food = game.snake.has_food && same_point(position, game.snake.food);

    for (uint16_t y = 0; y < CELL_SIZE; ++y) {
        for (uint16_t x = 0; x < CELL_SIZE; ++x) {
            uint16_t color = (x == 0u || y == 0u) ? GRID : BG;
            if (occupied && x >= 1u && x <= 7u && y >= 1u && y <= 7u) {
                color = is_head ? HEAD : BODY;
            }
            if (is_food && x >= 2u && x <= 6u && y >= 2u && y <= 6u) {
                color = FOOD;
            }
            pixels[y * CELL_SIZE + x] = color;
        }
    }
    (void)lcd_blit(screen_x, screen_y, CELL_SIZE, CELL_SIZE, pixels);
}

static void draw_score(void)
{
    uint16_t value = score();
    char digits[] = {
        (char)('0' + value / 100u),
        (char)('0' + (value / 10u) % 10u),
        (char)('0' + value % 10u),
        '\0'
    };
    (void)gfx_text(LCD_WIDTH - 26u, 8, digits, 1, HEAD, PANEL);
}

static void draw_footer(const char *label, const char *hint, uint16_t accent)
{
    (void)lcd_fill_rect(0, FOOTER_Y, LCD_WIDTH, LCD_HEIGHT - FOOTER_Y, PANEL);
    (void)gfx_text(8, FOOTER_Y + 1u, label, 1, accent, PANEL);
    (void)gfx_text(8, FOOTER_Y + 11u, hint, 1, MUTED, PANEL);
}

static void draw_menu(void)
{
    (void)lcd_fill_rect(0, 0, LCD_WIDTH, LCD_HEIGHT, BG);
    (void)gfx_text(16, 15, "POCKETF4", 2, TEXT, BG);
    (void)gfx_text(34, 41, "SNAKE", 2, HEAD, BG);

    (void)lcd_fill_rect(26, 73, 74, 45, PANEL);
    (void)gfx_outline(26, 73, 74, 45, GRID);
    (void)lcd_fill_rect(38, 99, 8, 8, BODY);
    (void)lcd_fill_rect(47, 99, 8, 8, BODY);
    (void)lcd_fill_rect(56, 99, 8, 8, BODY);
    (void)lcd_fill_rect(56, 90, 8, 8, BODY);
    (void)lcd_fill_rect(56, 81, 8, 8, HEAD);
    (void)lcd_fill_rect(82, 83, 5, 5, FOOD);

    draw_footer("PRESS START", "DIRECTION KEYS MOVE", HEAD);
}

static void draw_field(void)
{
    (void)lcd_fill_rect(0, 0, LCD_WIDTH, LCD_HEIGHT, BG);
    (void)lcd_fill_rect(0, 0, LCD_WIDTH, 23, PANEL);
    (void)gfx_text(8, 8, "SCORE", 1, TEXT, PANEL);
    draw_score();

    (void)gfx_outline(FIELD_X - 1u, FIELD_Y - 1u, FIELD_WIDTH + 2u, FIELD_HEIGHT + 2u, GRID);
    for (uint16_t column = 0; column < SNAKE_COLUMNS; ++column) {
        (void)lcd_fill_rect(FIELD_X + column * CELL_SIZE, FIELD_Y, 1, FIELD_HEIGHT, GRID);
    }
    for (uint16_t row = 0; row < SNAKE_ROWS; ++row) {
        (void)lcd_fill_rect(FIELD_X, FIELD_Y + row * CELL_SIZE, FIELD_WIDTH, 1, GRID);
    }

    for (uint8_t y = 0; y < SNAKE_ROWS; ++y) {
        for (uint8_t x = 0; x < SNAKE_COLUMNS; ++x) {
            if (game.snake.occupied[y][x]) {
                draw_cell((SnakePoint){x, y});
            }
        }
    }
    if (game.snake.has_food) {
        draw_cell(game.snake.food);
    }
    draw_footer("START TO PAUSE", "DIRECTION KEYS MOVE", TEXT);
}

static void start_round(uint32_t now)
{
    snake_reset(&game.snake, now);
    game.state = GAME_PLAYING;
    draw_field();
    game.start_step_clock = true;
}

static void handle_start(uint32_t now)
{
    switch (game.state) {
    case GAME_MENU:
    case GAME_OVER:
    case GAME_WON:
        start_round(now);
        break;
    case GAME_PLAYING:
        game.state = GAME_PAUSED;
        draw_footer("PAUSED", "START TO RESUME", FOOD);
        break;
    case GAME_PAUSED:
        game.state = GAME_PLAYING;
        draw_footer("START TO PAUSE", "DIRECTION KEYS MOVE", TEXT);
        game.start_step_clock = true;
        break;
    }
}

static void handle_direction(uint8_t pressed_mask)
{
    static const struct {
        uint8_t button;
        SnakeDirection direction;
    } controls[] = {
        {BUTTON_UP, SNAKE_UP}, {BUTTON_DOWN, SNAKE_DOWN},
        {BUTTON_LEFT, SNAKE_LEFT}, {BUTTON_RIGHT, SNAKE_RIGHT}
    };

    for (unsigned int i = 0; i < sizeof controls / sizeof controls[0]; ++i) {
        if ((pressed_mask & controls[i].button) != 0u) {
            snake_turn(&game.snake, controls[i].direction);
        }
    }
}

static void draw_step(SnakeStep step)
{
    if (step.status == SNAKE_COLLISION) {
        game.state = GAME_OVER;
        draw_footer("GAME OVER", "START TO RETRY", FOOD);
        return;
    }

    draw_cell(step.old_head);
    draw_cell(step.new_head);
    if (step.status == SNAKE_MOVED && !same_point(step.old_tail, step.new_head)) {
        draw_cell(step.old_tail);
    }
    if (step.status == SNAKE_ATE || step.status == SNAKE_WON) {
        draw_score();
        if (game.snake.has_food) {
            draw_cell(game.snake.food);
        }
    }
    if (step.status == SNAKE_WON) {
        game.state = GAME_WON;
        draw_footer("BOARD COMPLETE", "START TO RETRY", HEAD);
    }
}

void game_init(uint32_t now)
{
    game.state = GAME_MENU;
    game.last_step_ms = now;
    draw_menu();
}

void game_update(uint32_t now, uint8_t pressed_mask)
{
    if ((pressed_mask & BUTTON_START) != 0u) {
        handle_start(now);
        return;
    }
    if (game.state != GAME_PLAYING) {
        return;
    }

    handle_direction(pressed_mask);
    if (game.start_step_clock) {
        /* The first tick after drawing gives the player a full movement interval. */
        game.last_step_ms = now;
        game.start_step_clock = false;
        return;
    }
    uint32_t speedup = score() * STEP_ACCEL_MS;
    uint32_t interval = speedup < STEP_START_MS - STEP_MIN_MS
                            ? STEP_START_MS - speedup : STEP_MIN_MS;
    if (now - game.last_step_ms >= interval) {
        game.last_step_ms = now;
        draw_step(snake_step(&game.snake));
    }
}
