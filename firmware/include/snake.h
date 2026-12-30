#ifndef POCKETF4_SNAKE_H
#define POCKETF4_SNAKE_H

#include <stdbool.h>
#include <stdint.h>

enum {
    SNAKE_COLUMNS = 12,
    SNAKE_ROWS = 12,
    SNAKE_CAPACITY = SNAKE_COLUMNS * SNAKE_ROWS,
    SNAKE_START_LENGTH = 3
};

typedef struct {
    uint8_t x;
    uint8_t y;
} SnakePoint;

typedef enum {
    SNAKE_UP,
    SNAKE_DOWN,
    SNAKE_LEFT,
    SNAKE_RIGHT
} SnakeDirection;

typedef enum {
    SNAKE_MOVED,
    SNAKE_ATE,
    SNAKE_COLLISION,
    SNAKE_WON
} SnakeStatus;

typedef struct {
    SnakeStatus status;
    SnakePoint old_head;
    SnakePoint old_tail;
    SnakePoint new_head;
} SnakeStep;

typedef struct {
    SnakePoint body[SNAKE_CAPACITY];
    bool occupied[SNAKE_ROWS][SNAKE_COLUMNS];
    uint16_t head_index;
    uint16_t length;
    SnakePoint food;
    bool has_food;
    SnakeDirection direction;
    SnakeDirection next_direction;
    uint32_t random_state;
} Snake;

void snake_reset(Snake *snake, uint32_t seed);
void snake_turn(Snake *snake, SnakeDirection direction);
SnakeStep snake_step(Snake *snake);
SnakePoint snake_head(const Snake *snake);

#endif
