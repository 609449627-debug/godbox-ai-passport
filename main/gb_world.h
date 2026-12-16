#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { GB_MAX_PEOPLE = 12, GB_MAX_EVENTS = 32, GB_MAX_ARCHIVES = 7, GB_ERAS = 6 };

// Display order, starting selection GB_WISDOM.
typedef enum {
    GB_JUDGE, GB_WISDOM, GB_PUNISH, GB_HEAL, GB_RAIN, GB_TREE, GB_HARVEST,
    GB_STAR, GB_THUNDER, GB_FROST, GB_DROUGHT, GB_TIME, GB_DESTROY, GB_SPELL_COUNT
} gb_spell_t;

typedef struct {
    uint32_t id;
    char name[7]; // Two CJK characters, UTF-8.
} gb_relative_t;

typedef struct {
    uint32_t id, end; // Year of death; zero if alive.
    char name[7];
    uint8_t age, limit, sick, trade, child_count, died_sick;
    uint16_t gen;
    gb_relative_t parents[2], children[3]; // id == 0 if unknown.
} gb_person_t;

typedef struct {
    uint32_t year;
    uint8_t kind, value;
    char name[7], other[7];
} gb_event_t;

typedef struct {
    uint32_t serial, year, total, born;
    uint16_t max_gen;
    uint8_t era, natural;
    char founder[7];
} gb_archive_t;

// Plain data, no pointers. Live, recently deceased and history arrays are
// contiguous, indexed from zero. Most recent entries first except live folk.
typedef struct {
    uint32_t serial, year, tech, born, dead, rng, next_id, last_birth;
    uint16_t grain, max_gen, answered;
    uint8_t pop, gone_count, log_count, archive_count;
    uint8_t trees, heart, boost, freeze, heal, ice, drought, night, extinct;
    int8_t verdict; // -1 punished, 0 open, +1 blessed
    uint8_t prayers, quota, willing, speaker; // speaker is an index into folk
    uint8_t order[GB_MAX_PEOPLE], wishes[GB_MAX_PEOPLE], season;
    char founder[7];
    gb_person_t folk[GB_MAX_PEOPLE], gone[GB_MAX_PEOPLE];
    gb_event_t log[GB_MAX_EVENTS];
    gb_archive_t archive[GB_MAX_ARCHIVES];
} gb_world_t;

void gb_world_init(gb_world_t *w);
bool gb_world_valid(const gb_world_t *w);
int gb_era(const gb_world_t *w); // 0..5, -1 for ruins; progress = tech % 100.
int gb_rate(const gb_world_t *w); // Knowledge gained next year.
const char *gb_era_name(int era);
const char *gb_role(const gb_world_t *w, const gb_person_t *p);
const char *gb_spell_name(const gb_world_t *w, gb_spell_t s);
const char *gb_spell_hint(const gb_world_t *w, gb_spell_t s);
const char *gb_prayer(const gb_world_t *w); // Current speaker, no name prefix.
gb_spell_t gb_wish(const gb_world_t *w); // Current speaker's requested action.
void gb_event_text(const gb_event_t *e, char *out, size_t size); // No year prefix.

void gb_advance(gb_world_t *w, unsigned years);
void gb_pray(gb_world_t *w); // About every three seconds while observing.
bool gb_cast(gb_world_t *w, gb_spell_t spell); // Caller must confirm GB_DESTROY.
void gb_rebirth(gb_world_t *w); // Extinct only. Preserves archives.
