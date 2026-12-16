#pragma once
#include "gb_world.h"

enum { GB_WIDTH = 240, GB_HEIGHT = 320, GB_ROWS = 40, GB_AUTO_MS = 8000 };
typedef enum { GB_LAND, GB_MENU, GB_LIVING, GB_ANCESTORS, GB_BOOK, GB_ARCHIVE, GB_HELP, GB_CONFIRM } gb_page_t;
typedef enum { GB_UP, GB_DOWN, GB_OK, GB_HOLD, GB_DOUBLE } gb_key_t;
typedef enum {
    ITEM_YEAR, ITEM_DECADE, ITEM_AUTO, ITEM_LIVING, ITEM_ANCESTORS,
    ITEM_BOOK, ITEM_ARCHIVE, ITEM_SAVE, ITEM_HELP, ITEM_RETURN, ITEM_COUNT
} gb_item_t;

typedef struct {
    gb_world_t world;
    uint8_t automatic;
} gb_save_t;

typedef struct {
    gb_save_t state;
    gb_page_t page;
    gb_spell_t spell, effect;
    unsigned row, menu;
    int battery;
    bool save_failed, dirty, save_now, manual_change;
    uint32_t now, next_auto, next_prayer, dirty_since, last_edit, effect_at, note_until;
    bool has_effect;
    char note[96];
} gb_session_t;

void gb_begin(gb_session_t *s, const gb_save_t *saved, uint32_t now);
void gb_key(gb_session_t *s, gb_key_t k);
void gb_tick(gb_session_t *s, uint32_t now);
void gb_saved(gb_session_t *s, bool ok);
bool gb_save_due(const gb_session_t *s);
const char *gb_menu_item(const gb_session_t *s, unsigned index);
unsigned gb_page_count(const gb_session_t *s);
bool gb_visible_note(const gb_session_t *s);

