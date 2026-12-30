#ifndef POCKETF4_GAME_H
#define POCKETF4_GAME_H

#include <stdint.h>

enum {
    BUTTON_UP = 1u << 0u,
    BUTTON_DOWN = 1u << 1u,
    BUTTON_LEFT = 1u << 2u,
    BUTTON_RIGHT = 1u << 3u,
    BUTTON_START = 1u << 4u
};

void game_init(uint32_t now);
/* Each set bit represents one debounced press event. */
void game_update(uint32_t now, uint8_t pressed_mask);

#endif
