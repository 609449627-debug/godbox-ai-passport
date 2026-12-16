// Hand-drawn GODBOX pixel atlas. Regenerate with tools/godbox_art/export.cjs.
#pragma once

#include <stdbool.h>
#include <stdint.h>

// Each entry is a contiguous row-major RGB565 tile in memory-mapped flash.
// The display driver swaps bytes once, when submitting its transfer buffer.
enum {
    GB_ART_KEY = 0xf81f,
    GB_ART_SCENE_W = 240, GB_ART_SCENE_H = 320,
    GB_ART_WALKER_W = 18, GB_ART_WALKER_H = 22,
    GB_ART_PORTRAIT_W = 36, GB_ART_PORTRAIT_H = 36,
    GB_ART_TREE_W = 19, GB_ART_TREE_H = 25,
    GB_ART_SHEEP_W = 16, GB_ART_SHEEP_H = 12,
    GB_ART_ICON_W = 28, GB_ART_ICON_H = 28,

    // Offsets in 16-bit pixels.
    GB_ART_WALKERS = 7 * GB_ART_SCENE_W * GB_ART_SCENE_H,
    GB_ART_PORTRAITS = GB_ART_WALKERS + 12 * 4 * 2 * 2 * 5 * GB_ART_WALKER_W * GB_ART_WALKER_H,
    GB_ART_TREES = GB_ART_PORTRAITS + 12 * 4 * 3 * GB_ART_PORTRAIT_W * GB_ART_PORTRAIT_H,
    GB_ART_SHEEP = GB_ART_TREES + 6 * GB_ART_TREE_W * GB_ART_TREE_H,
    GB_ART_ICONS = GB_ART_SHEEP + 2 * 3 * GB_ART_SHEEP_W * GB_ART_SHEEP_H,
    GB_ART_BYTES = 2 * (GB_ART_ICONS + 14 * GB_ART_ICON_W * GB_ART_ICON_H),
};

// On a host the renderer may point GB_ART_DATA at a test buffer.
#ifdef GB_ART_HOST
extern const uint16_t *gb_host_art;
#define GB_ART_DATA gb_host_art
#endif
#ifndef GB_ART_DATA
extern const uint16_t gb_art_pixels[] __asm__("_binary_gb_art_bin_start");
#define GB_ART_DATA gb_art_pixels
#endif

// -1 for ruins, then six eras starting with the first camp at 0.
static inline const uint16_t *gb_art_scene(int stage)
{
    unsigned index = stage >= 0 && stage <= 5 ? (unsigned)stage + 1 : 0;
    return GB_ART_DATA + index * GB_ART_SCENE_W * GB_ART_SCENE_H;
}

static inline unsigned gb_art_person(unsigned id, unsigned age)
{
    unsigned group = age < 3 ? 0 : age < 18 ? 1 : age < 60 ? 2 : 3;
    return (id % 12) * 4 + group;
}

// Feet at (9,20). Negative dir faces left. Idle 0, walk 1/2, work 3/4.
static inline const uint16_t *gb_art_walker(unsigned id, unsigned age, bool sick,
                                            int dir, unsigned frame)
{
    unsigned index = ((gb_art_person(id, age) * 2 + sick) * 2 + (dir >= 0)) * 5 + frame % 5;
    return GB_ART_DATA + GB_ART_WALKERS + index * GB_ART_WALKER_W * GB_ART_WALKER_H;
}

static inline const uint16_t *gb_art_portrait(unsigned id, unsigned age, bool sick, bool dead)
{
    unsigned index = gb_art_person(id, age) * 3 + (dead ? 2 : sick ? 1 : 0);
    return GB_ART_DATA + GB_ART_PORTRAITS + index * GB_ART_PORTRAIT_W * GB_ART_PORTRAIT_H;
}

// Tree trunk ends at (9,24).
static inline const uint16_t *gb_art_tree(unsigned n)
{
    return GB_ART_DATA + GB_ART_TREES + (n % 6) * GB_ART_TREE_W * GB_ART_TREE_H;
}

// Feet at (8,10), directions as above.
static inline const uint16_t *gb_art_sheep(int dir, unsigned frame)
{
    unsigned index = (dir >= 0) * 3 + frame % 3;
    return GB_ART_DATA + GB_ART_SHEEP + index * GB_ART_SHEEP_W * GB_ART_SHEEP_H;
}

// Judgment, rain, fruit, harvest, meteor, lightning, frost, drought, night,
// wisdom, divine punishment, cure, destruction, dawn.
static inline const uint16_t *gb_art_icon(unsigned n)
{
    return GB_ART_DATA + GB_ART_ICONS + (n % 14) * GB_ART_ICON_W * GB_ART_ICON_H;
}
