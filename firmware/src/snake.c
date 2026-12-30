#include "snake.h"

static bool same_point(SnakePoint first, SnakePoint second)
{
    return first.x == second.x && first.y == second.y;
}

static SnakePoint snake_tail(const Snake *snake)
{
    uint16_t index = (snake->head_index + SNAKE_CAPACITY + 1u - snake->length)
                     % SNAKE_CAPACITY;
    return snake->body[index];
}

SnakePoint snake_head(const Snake *snake)
{
    return snake->body[snake->head_index];
}

static uint32_t random_next(Snake *snake)
{
    uint32_t value = snake->random_state;
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    snake->random_state = value;
    return value;
}

static void place_food(Snake *snake)
{
    uint16_t empty_cells = SNAKE_CAPACITY - snake->length;
    snake->has_food = false;
    if (empty_cells == 0u) {
        return;
    }

    uint32_t selected = random_next(snake) % empty_cells;
    for (uint8_t y = 0; y < SNAKE_ROWS; ++y) {
        for (uint8_t x = 0; x < SNAKE_COLUMNS; ++x) {
            if (!snake->occupied[y][x]) {
                if (selected == 0u) {
                    snake->food = (SnakePoint){x, y};
                    snake->has_food = true;
                    return;
                }
                --selected;
            }
        }
    }
}

void snake_reset(Snake *snake, uint32_t seed)
{
    *snake = (Snake){0};
    snake->random_state = seed == 0u ? UINT32_C(0x9E3779B9) : seed;
    snake->length = SNAKE_START_LENGTH;
    snake->head_index = SNAKE_START_LENGTH - 1u;
    snake->direction = SNAKE_RIGHT;
    snake->next_direction = SNAKE_RIGHT;

    for (uint8_t i = 0; i < SNAKE_START_LENGTH; ++i) {
        uint8_t x = SNAKE_COLUMNS / 2 - (SNAKE_START_LENGTH - 1u - i);
        uint8_t y = SNAKE_ROWS / 2;
        snake->body[i] = (SnakePoint){x, y};
        snake->occupied[y][x] = true;
    }
    place_food(snake);
}

void snake_turn(Snake *snake, SnakeDirection direction)
{
    static const SnakeDirection opposite[] = {
        [SNAKE_UP] = SNAKE_DOWN,
        [SNAKE_DOWN] = SNAKE_UP,
        [SNAKE_LEFT] = SNAKE_RIGHT,
        [SNAKE_RIGHT] = SNAKE_LEFT
    };

    /* Accept one turn between steps so fast inputs cannot reverse into the body. */
    if ((unsigned int)direction <= SNAKE_RIGHT &&
        direction != opposite[snake->direction] &&
        snake->next_direction == snake->direction) {
        snake->next_direction = direction;
    }
}

SnakeStep snake_step(Snake *snake)
{
    static const int8_t dx[] = {[SNAKE_LEFT] = -1, [SNAKE_RIGHT] = 1};
    static const int8_t dy[] = {
        [SNAKE_UP] = -1, [SNAKE_DOWN] = 1, [SNAKE_RIGHT] = 0
    };

    SnakeStep step = {
        .status = SNAKE_COLLISION,
        .old_head = snake_head(snake),
        .old_tail = snake_tail(snake)
    };
    SnakeDirection direction = snake->next_direction;
    int x = step.old_head.x + dx[direction];
    int y = step.old_head.y + dy[direction];
    if (x < 0 || x >= SNAKE_COLUMNS || y < 0 || y >= SNAKE_ROWS) {
        return step;
    }

    SnakePoint next = {(uint8_t)x, (uint8_t)y};
    bool eating = snake->has_food && same_point(next, snake->food);
    if (snake->occupied[y][x] && (eating || !same_point(next, step.old_tail))) {
        return step;
    }

    if (!eating) {
        snake->occupied[step.old_tail.y][step.old_tail.x] = false;
    }
    snake->head_index = (snake->head_index + 1u) % SNAKE_CAPACITY;
    snake->body[snake->head_index] = next;
    snake->occupied[y][x] = true;
    snake->direction = direction;
    step.new_head = next;
    step.status = SNAKE_MOVED;

    if (eating) {
        ++snake->length;
        place_food(snake);
        step.status = snake->has_food ? SNAKE_ATE : SNAKE_WON;
    }
    return step;
}
