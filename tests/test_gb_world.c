#include "gb_world.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void check_population(const gb_world_t *w) {
    assert(gb_world_valid(w));
    for (int i = 0; i < w->pop; ++i) {
        const gb_person_t *p = &w->folk[i];
        assert(gb_role(w, p)[0] && p->age < p->limit && !p->end);
        for (int j = i + 1; j < w->pop; ++j) {
            assert(p->id != w->folk[j].id);
            assert(strcmp(p->name, w->folk[j].name));
        }
        for (int j = 0; j < w->pop; ++j) {
            const gb_person_t *parent = &w->folk[j];
            if (p->parents[0].id != parent->id && p->parents[1].id != parent->id) continue;
            assert(p->gen > parent->gen && parent->age - p->age >= 18);
            int children = 0;
            for (int k = 0; k < parent->child_count; ++k) children += parent->children[k].id == p->id;
            assert(children == 1);
        }
    }
}

static void test_start_and_time(void) {
    gb_world_t w;
    gb_world_init(&w);
    check_population(&w);
    assert(gb_era(&w) == 1 && w.year == 1 && w.tech == 124);
    assert(w.pop == 8 && w.trees == 6 && w.grain == 28 && w.heart == 70);
    assert(w.prayers == 5 && w.quota == 4 && w.max_gen == 3);
    assert(gb_rate(&w) == 3);
    for (int i = 0; i < GB_SPELL_COUNT; ++i) {
        assert(gb_spell_name(&w, (gb_spell_t)i)[0]);
        assert(gb_spell_hint(&w, (gb_spell_t)i)[0]);
    }
    assert(!gb_cast(&w, GB_SPELL_COUNT));
    assert(gb_cast(&w, GB_WISDOM));
    assert(w.boost == 5 && gb_rate(&w) == 9 && w.tech == 132);
    gb_advance(&w, 10);
    check_population(&w);
    assert(w.year == 11 && w.boost == 0 && gb_era(&w) == 2);
    assert(w.born > 0 && w.dead > 0 && w.max_gen >= 4);
    assert(w.gone_count && !strcmp(w.gone[0].name, "阿禾") && w.gone[0].age == 76);
    assert(gb_cast(&w, GB_PUNISH));
    unsigned year = w.year, tech = w.tech, age = w.folk[0].age;
    assert(w.freeze == 5 && !w.boost && !gb_rate(&w));
    gb_advance(&w, 5);
    assert(w.year == year + 5 && w.tech == tech && !w.freeze);
    assert(w.folk[0].age == age + 5);
    gb_advance(&w, 1);
    assert(w.tech > tech);
    assert(gb_cast(&w, GB_TIME) && w.night);
    assert(gb_cast(&w, GB_TIME) && !w.night && w.year == year + 7);
}

static void test_prayers(void) {
    gb_world_t w;
    gb_world_init(&w);
    assert(gb_cast(&w, GB_JUDGE) && w.verdict == 1 && w.grain == 44 && w.tech == 139 && w.boost == 5);
    assert(gb_cast(&w, GB_JUDGE) && !w.verdict && w.prayers < w.quota);
    for (int i = 0; i < 10; ++i) gb_pray(&w);
    assert(w.prayers == w.willing && w.prayers < w.quota);
    unsigned tech = w.tech, grain = w.grain;
    assert(gb_cast(&w, GB_JUDGE) && w.verdict == -1);
    assert(w.grain == grain - 6 && w.freeze == 5 && !w.boost);
    gb_advance(&w, 1);
    assert(w.prayers >= w.quota && w.tech == tech && w.freeze == 4);
    assert(gb_prayer(&w)[0] && gb_wish(&w) != GB_JUDGE);
    int speaker = w.speaker, n = w.prayers;
    assert(gb_cast(&w, gb_wish(&w)));
    assert(w.answered & (1u << speaker));
    assert(w.prayers == n + 1 && gb_wish(&w) == GB_JUDGE);
    check_population(&w);
}

static void test_miracles(void) {
    gb_world_t w;
    gb_world_init(&w);
    assert(w.folk[2].sick);
    assert(gb_cast(&w, GB_HEAL) && w.heal == 3);
    for (int i = 0; i < 3; ++i) {
        gb_advance(&w, 1);
        for (int j = 0; j < w.pop; ++j) assert(!w.folk[j].sick);
    }
    assert(w.heal == 0);
    assert(gb_cast(&w, GB_FROST) && w.ice && w.freeze == 5);
    assert(!gb_cast(&w, GB_TREE));
    assert(gb_cast(&w, GB_STAR) && !w.ice);
    unsigned food = w.grain;
    assert(gb_cast(&w, GB_TREE) && w.grain == food + 6);
    assert(gb_cast(&w, GB_DROUGHT) && w.drought);
    assert(gb_cast(&w, GB_RAIN) && !w.drought && w.grain == food + 6);
    assert(gb_cast(&w, GB_RAIN) && w.grain == food + 18);
    assert(gb_cast(&w, GB_THUNDER) && w.grain == food + 13);
    assert(gb_cast(&w, GB_HARVEST) && w.grain == food + 23 && w.boost && !w.freeze);
    check_population(&w);
}

static void test_generations(void) {
    gb_world_t w;
    gb_world_init(&w);
    for (int i = 0; i < 1000; ++i) {
        gb_advance(&w, 1);
        check_population(&w);
        assert(!w.extinct);
        gb_pray(&w);
    }
    assert(w.max_gen > 10 && w.dead > 50 && w.born > 50);
    assert(gb_era(&w) == 5 && w.log_count == GB_MAX_EVENTS && w.gone_count == GB_MAX_PEOPLE);
    for (int i = 0; i < w.log_count; ++i) {
        const gb_event_t *e = &w.log[i];
        assert(!i || e->year <= w.log[i-1].year);
        char text[64], partial[5];
        gb_event_text(e, text, sizeof text);
        gb_event_text(e, partial, sizeof partial);
        size_t n = strlen(partial);
        assert(text[0] && n < sizeof partial && !memcmp(partial, text, n));
        assert(((unsigned char)text[n] & 0xc0) != 0x80);
    }
    gb_world_t copy;
    memcpy(&copy, &w, sizeof copy);
    for (int i = 0; i < 50; ++i) {
        gb_advance(&w, 1);
        gb_advance(&copy, 1);
        assert(!memcmp(&w, &copy, sizeof w));
    }
    for (int i = 0; i < 12; ++i) {
        unsigned last = w.serial;
        assert(gb_cast(&w, GB_DESTROY));
        assert(gb_world_valid(&w) && w.extinct && !w.pop && !w.tech && gb_era(&w) == -1);
        assert(w.archive[0].serial == last && !w.archive[0].natural);
        if (!i) assert(!strcmp(w.archive[0].founder, "阿禾"));
        gb_advance(&w, 1);
        gb_pray(&w);
        assert(!gb_cast(&w, GB_DESTROY));
        gb_rebirth(&w);
        assert(w.serial == last + 1 && w.pop == 4 && w.year == 1 && gb_era(&w) == 0);
        assert(w.tech == 0 && !w.dead && !w.born && !w.trees && !w.gone_count && !w.freeze);
        assert(gb_cast(&w, GB_TREE) && w.trees == 1);
        check_population(&w);
    }
    assert(w.archive_count == GB_MAX_ARCHIVES);
    assert(gb_cast(&w, GB_DROUGHT));
    gb_advance(&w, 250);
    assert(w.extinct && w.archive[0].natural && gb_world_valid(&w));
}

static void test_reject_invalid_saves(void) {
    gb_world_t w;
    gb_world_init(&w);
    assert(!gb_world_valid(NULL));
    w.folk[0].children[0].name[6] = '!';
    assert(!gb_world_valid(&w));
    gb_world_init(&w);
    memset(w.folk[0].children[2].name, '!', 7);
    assert(!gb_world_valid(&w));
    gb_world_init(&w);
    memset(w.folk[0].parents[1].name, '!', 7);
    assert(!gb_world_valid(&w));
    gb_world_init(&w);
    w.folk[2].child_count = 20;
    assert(!gb_world_valid(&w));
    gb_world_init(&w);
    w.order[1] = w.order[0];
    assert(!gb_world_valid(&w));
    gb_world_init(&w);
    w.speaker = w.pop;
    assert(!gb_world_valid(&w));
    gb_world_init(&w);
    w.freeze = 1;
    w.boost = 1;
    assert(!gb_world_valid(&w));
}

int main(void) {
    test_start_and_time();
    test_prayers();
    test_miracles();
    test_generations();
    test_reject_invalid_saves();
    printf("GODBOX world: PASS (%zu-byte checkpoint)\n", sizeof(gb_world_t));
    return 0;
}
