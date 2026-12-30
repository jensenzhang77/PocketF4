#ifndef POCKETF4_GFX_H
#define POCKETF4_GFX_H

#include <stdbool.h>
#include <stdint.h>

/* RGB565 in the CPU's native byte order. LCD transfers serialize high byte first. */
#define GFX_RGB565(red, green, blue) (uint16_t)( \
    (((uint16_t)(red) & 0xF8u) << 8u) | (((uint16_t)(green) & 0xFCu) << 3u) | \
    ((uint16_t)(blue) >> 3u))

bool gfx_outline(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color);

/* Fixed 6 by 8 cells. Scale is 1 or 2. Unsupported characters render as '?'. */
bool gfx_text(uint16_t x, uint16_t y, const char *text, uint8_t scale,
              uint16_t foreground, uint16_t background);

#endif
