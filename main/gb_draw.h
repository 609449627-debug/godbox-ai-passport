#pragma once
#include "gb_session.h"
#include "gb_art.h"

// Absolute coordinates. Packed, host-order RGB565. Each call is clipped to
// the current GB_ROWS scanlines, so the same scene works with a small DMA slab.
#define GB_RGB(rgb) ((uint16_t)((((rgb) >> 8) & 0xf800u) | (((rgb) >> 5) & 0x07e0u) | (((rgb) >> 3) & 0x001fu)))
void gb_rect(int x, int y, int width, int height, uint16_t color);
void gb_pixel(int x, int y, uint16_t color);
void gb_line(int x, int y, int x2, int y2, uint16_t color);
void gb_sprite(int x, int y, int width, int height, const uint16_t *pixels);
void gb_tint(int x, int y, int width, int height, uint16_t color, unsigned alpha); // 0..16
void gb_motion(const gb_session_t *s, int top);
void gb_draw(const gb_session_t *s, int y, uint16_t *out);

