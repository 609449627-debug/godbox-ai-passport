#include "gb_draw.h"
#include "bsp_display_rounding.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

const uint16_t *gb_host_art;
static uint16_t atlas[GB_ART_BYTES / sizeof(uint16_t)];

static void load_art(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file) perror(path);
    assert(file);
    size_t bytes = fread(atlas, 1, sizeof atlas, file);
    assert(bytes == GB_ART_BYTES && fgetc(file) == EOF && !ferror(file));
    fclose(file);
    gb_host_art = atlas;
}

// Exercise the same 40-row transfers as the board. Verify each corner using
// the independent pixel test rather than reusing the renderer's span routine.
static uint32_t draw(const gb_session_t *s)
{
    enum { GUARD = GB_WIDTH, PIXELS = GB_ROWS * GB_WIDTH };
    static uint16_t buf[GUARD + PIXELS + GUARD];
    uint16_t *out = buf + GUARD;
    uint32_t hash = 2166136261u;
    assert(gb_world_valid(&s->state.world));
    for (int y = 0; y < GB_HEIGHT; y += GB_ROWS) {
        memset(buf, 0xa5, sizeof buf);
        gb_draw(s, y, out);
        for (int i = 0; i < GUARD; ++i) {
            assert(buf[i] == 0xa5a5 && out[PIXELS + i] == 0xa5a5);
        }
        unsigned painted = 0;
        for (int i = 0; i < PIXELS; ++i) {
            int x = i % GB_WIDTH, row = y + i / GB_WIDTH;
            if (bsp_display_pixel_outside_rounded_rect(x, row, GB_WIDTH, GB_HEIGHT, 30))
                assert(out[i] == 0);
            painted += out[i] != 0 && out[i] != 0xa5a5;
            hash = (hash ^ out[i]) * 16777619u;
        }
        assert(painted);
    }
    return hash;
}

static void menu(gb_session_t *s, gb_item_t item)
{
    assert(s->page == GB_LAND);
    gb_key(s, GB_HOLD);
    assert(s->page == GB_MENU);
    for (int i = 0; i < ITEM_COUNT && s->menu != (unsigned)item; ++i) gb_key(s, GB_DOWN);
    assert(s->menu == (unsigned)item && gb_menu_item(s, item)[0]);
    gb_key(s, GB_OK);
}

static void test_power_selection(void)
{
    gb_session_t s;
    gb_begin(&s, NULL, 0);
    assert(s.page == GB_LAND && s.spell == GB_WISDOM && gb_visible_note(&s));
    uint32_t first = draw(&s);
    assert(first == draw(&s));
    gb_key(&s, GB_UP);
    assert(s.spell == GB_JUDGE && !gb_visible_note(&s));
    gb_key(&s, GB_UP);
    assert(s.spell == GB_DESTROY);
    gb_key(&s, GB_DOWN);
    gb_key(&s, GB_OK);
    assert(s.state.world.verdict == 1 && s.has_effect && s.effect == GB_HARVEST);
    gb_key(&s, GB_OK);
    assert(s.state.world.year == 2 && !s.has_effect);
    gb_key(&s, GB_OK);
    assert(s.state.world.verdict == -1 && s.effect == GB_THUNDER);

    for (unsigned i = 0; i < GB_SPELL_COUNT; ++i) {
        gb_begin(&s, NULL, 0);
        gb_key(&s, GB_UP);
        for (unsigned j = 0; j < i; ++j) gb_key(&s, GB_DOWN);
        assert((unsigned)s.spell == i);
        gb_key(&s, GB_OK);
        gb_tick(&s, 350);
        draw(&s);
        if (s.spell == GB_TIME) {
            assert(s.state.world.night);
            gb_key(&s, GB_OK);
            assert(!s.state.world.night && s.state.world.year == 2);
        }
    }
    gb_begin(&s, NULL, 0);
    for (int i = 0; i < GB_ERAS; ++i) {
        s.state.world.tech = 100u * i;
        uint32_t current = draw(&s);
        assert(current != first);
        first = current;
    }
}

static void check_page(gb_session_t *s, gb_item_t item, gb_page_t page, unsigned count)
{
    menu(s, item);
    assert(s->page == page && !s->row && gb_page_count(s) == count);
    uint32_t first = draw(s);
    gb_key(s, GB_UP);
    assert(s->row == (count ? count - 1 : 0));
    if (count > 1) assert(draw(s) != first);
    gb_key(s, GB_DOWN);
    assert(!s->row);
    gb_key(s, GB_OK);
    assert(s->page == GB_MENU && s->menu == (unsigned)item);
    gb_key(s, GB_HOLD);
    assert(s->page == GB_LAND);
}

static void test_pages(void)
{
    gb_session_t s;
    gb_begin(&s, NULL, 50);
    gb_key(&s, GB_HOLD);
    assert(s.menu == ITEM_YEAR);
    gb_key(&s, GB_UP);
    assert(s.menu == ITEM_RETURN);
    draw(&s);
    gb_key(&s, GB_OK);
    check_page(&s, ITEM_ANCESTORS, GB_ANCESTORS, 0);
    check_page(&s, ITEM_ARCHIVE, GB_ARCHIVE, 0);
    check_page(&s, ITEM_HELP, GB_HELP, 2);
    gb_key(&s, GB_DOUBLE);
    assert(s.state.world.year == 2);
    menu(&s, ITEM_YEAR);
    assert(s.state.world.year == 3);
    menu(&s, ITEM_DECADE);
    assert(s.state.world.year == 13);
    gb_advance(&s.state.world, 200);
    check_page(&s, ITEM_LIVING, GB_LIVING, s.state.world.pop);
    check_page(&s, ITEM_ANCESTORS, GB_ANCESTORS, GB_MAX_PEOPLE);
    check_page(&s, ITEM_BOOK, GB_BOOK, (GB_MAX_EVENTS + 5) / 6);
}

static void test_clock(void)
{
    gb_session_t s;
    uint32_t start = UINT32_MAX - 2000;
    gb_begin(&s, NULL, start);
    gb_tick(&s, start + 2899);
    assert(s.state.world.prayers == 5);
    gb_tick(&s, start + 2900);
    assert(s.state.world.prayers == 6 && gb_visible_note(&s));
    gb_tick(&s, start + 4500);
    assert(!gb_visible_note(&s));
    menu(&s, ITEM_AUTO);
    assert(s.state.automatic);
    gb_tick(&s, start + 4500 + GB_AUTO_MS);
    assert(s.state.world.year == 2);
    menu(&s, ITEM_LIVING);
    gb_world_t paused = s.state.world;
    gb_tick(&s, s.now + 3 * GB_AUTO_MS);
    assert(!memcmp(&paused, &s.state.world, sizeof paused));
    gb_key(&s, GB_HOLD);
    gb_tick(&s, s.now + GB_AUTO_MS - 1);
    assert(s.state.world.year == 2);
    gb_tick(&s, s.now + 1);
    assert(s.state.world.year == 3);
    menu(&s, ITEM_AUTO);
    gb_tick(&s, s.now + GB_AUTO_MS);
    assert(!s.state.automatic && s.state.world.year == 3);
}

static void test_saves(uint32_t start)
{
    gb_session_t s;
    gb_begin(&s, NULL, start);
    gb_key(&s, GB_OK);
    assert(s.dirty && !gb_save_due(&s));
    gb_tick(&s, start + 1199);
    assert(!gb_save_due(&s));
    gb_tick(&s, start + 1200);
    assert(gb_save_due(&s));
    gb_saved(&s, true);
    assert(!s.dirty && !gb_save_due(&s));
    menu(&s, ITEM_SAVE);
    assert(gb_save_due(&s));
    gb_saved(&s, false);
    assert(s.save_failed && s.dirty && !gb_save_due(&s));
    draw(&s);
    menu(&s, ITEM_AUTO);
    gb_saved(&s, true);
    gb_save_t saved = s.state;
    gb_begin(&s, &saved, start);
    assert(s.state.automatic && s.state.world.boost == 5);
    gb_tick(&s, start + GB_AUTO_MS);
    assert(s.dirty && !gb_save_due(&s));
    gb_tick(&s, start + GB_AUTO_MS + 119999);
    assert(!gb_save_due(&s));
    gb_tick(&s, start + GB_AUTO_MS + 120000);
    assert(gb_save_due(&s));
    saved.world.pop = GB_MAX_PEOPLE + 1;
    gb_begin(&s, &saved, start);
    assert(s.state.world.pop == 8 && !s.state.automatic);
}

static void test_destruction(void)
{
    gb_session_t s;
    gb_begin(&s, NULL, 0);
    menu(&s, ITEM_AUTO);
    gb_key(&s, GB_UP);
    gb_key(&s, GB_UP);
    gb_key(&s, GB_OK);
    assert(s.page == GB_CONFIRM && !s.row);
    uint32_t cancel = draw(&s);
    gb_tick(&s, 2 * GB_AUTO_MS);
    gb_key(&s, GB_OK);
    assert(s.page == GB_LAND && s.state.world.year == 1 && !s.state.world.extinct);
    gb_key(&s, GB_OK);
    gb_key(&s, GB_DOWN);
    assert(s.row && draw(&s) != cancel);
    gb_key(&s, GB_HOLD);
    assert(!s.state.world.extinct);
    gb_key(&s, GB_OK);
    gb_key(&s, GB_DOWN);
    gb_key(&s, GB_OK);
    assert(s.page == GB_LAND && s.state.world.extinct && !s.state.automatic && gb_save_due(&s));
    gb_saved(&s, true);
    gb_key(&s, GB_DOUBLE);
    gb_tick(&s, s.now + 3 * GB_AUTO_MS);
    assert(s.state.world.extinct && s.state.world.year == 1);
    draw(&s);
    check_page(&s, ITEM_ARCHIVE, GB_ARCHIVE, 1);
    gb_key(&s, GB_HOLD);
    gb_key(&s, GB_UP);
    assert(s.menu == ITEM_RETURN);
    gb_key(&s, GB_DOWN);
    assert(s.menu == ITEM_ARCHIVE);
    draw(&s);
    gb_key(&s, GB_HOLD);
    gb_key(&s, GB_OK);
    assert(!s.state.world.extinct && s.state.world.serial == 2 && s.state.world.archive_count == 1);
    assert(s.state.world.pop == 4 && s.spell == GB_WISDOM && gb_save_due(&s));
    draw(&s);
}

int main(int argc, char **argv)
{
    load_art(argc > 1 ? argv[1] : "assets/images/godbox/gb_art.bin");
    test_power_selection();
    test_pages();
    test_clock();
    test_saves(0);
    test_saves(UINT32_MAX - 500);
    test_saves(UINT32_MAX - 20000);
    test_destruction();
    puts("GODBOX session, page rendering and rounded strips: PASS");
    return 0;
}
