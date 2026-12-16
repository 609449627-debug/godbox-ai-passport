#include "gb_session.h"
#include <stdio.h>
#include <string.h>

static bool due(uint32_t now, uint32_t deadline)
{
    return (int32_t)(now - deadline) >= 0;
}

static void note(gb_session_t *s, const char *msg)
{
    snprintf(s->note, sizeof s->note, "%s", msg);
    s->note_until = s->now + 2600;
}

bool gb_visible_note(const gb_session_t *s)
{
    return s->note[0] && !due(s->now, s->note_until);
}

static void home(gb_session_t *s)
{
    s->row = 0;
    s->page = GB_LAND;
    s->next_auto = s->now + GB_AUTO_MS;
    s->next_prayer = s->now + 2900;
}

static void changed(gb_session_t *s, bool manual)
{
    if (!s->dirty) s->dirty_since = s->now;
    s->dirty = true;
    if (manual) {
        s->last_edit = s->now;
        s->manual_change = true;
    }
}

void gb_begin(gb_session_t *s, const gb_save_t *saved, uint32_t now)
{
    memset(s, 0, sizeof(*s));
    s->battery = -1;
    s->now = now;
    s->spell = GB_WISDOM;
    if (saved && saved->automatic <= 1 && gb_world_valid(&saved->world)) s->state = *saved;
    else gb_world_init(&s->state.world);
    home(s);
    note(s, "长按确定打开文明志");
    s->note_until = now + 4500;
}

bool gb_save_due(const gb_session_t *s)
{
    return s->save_now || (s->dirty && ((s->manual_change && due(s->now, s->last_edit + 1200))
        || due(s->now, s->dirty_since + 120000)));
}

void gb_saved(gb_session_t *s, bool ok)
{
    if (s->save_now || !ok) note(s, ok ? "世界已保存" : "存档失败");
    s->save_failed = !ok;
    s->save_now = false;
    s->dirty = !ok;
    s->dirty_since = s->now;
    s->manual_change = false;
}

unsigned gb_page_count(const gb_session_t *s)
{
    const gb_world_t *w = &s->state.world;
    switch (s->page) {
    case GB_LIVING: return w->pop;
    case GB_ANCESTORS: return w->gone_count;
    case GB_BOOK: return (w->log_count + 5) / 6;
    case GB_ARCHIVE: return w->archive_count;
    case GB_HELP: return 2;
    default: return 0;
    }
}

const char *gb_menu_item(const gb_session_t *s, unsigned index)
{
    static const char *const title[ITEM_COUNT] = {
        "流逝一年","快进十年","自动演化","居民名册","先人名册","编年史",
        "旧纪元","立即存档","玩法说明","返回世界"
    };
    if (index == ITEM_AUTO) return s->state.automatic ? "自动演化  开" : "自动演化  关";
    return index < ITEM_COUNT ? title[index] : "";
}

static void advance(gb_session_t *s, unsigned years, bool manual)
{
    gb_world_t *w = &s->state.world;
    int before = gb_era(w);
    uint32_t born = w->born, dead = w->dead;
    gb_advance(w, years);
    home(s);
    s->has_effect = false;
    changed(s, manual);
    char msg[96];
    if (w->extinct) {
        s->state.automatic = false;
        s->save_now = true;
        note(s, "文明落幕");
    } else if (gb_era(w) != before) {
        snprintf(msg, sizeof msg, "迈入%s", gb_era_name(gb_era(w)));
        note(s, msg);
    } else if (years > 1) {
        snprintf(msg, sizeof msg,"出生%u人 离世%u人",
                 (unsigned)(w->born-born), (unsigned)(w->dead-dead));
        note(s, msg);
    } else if (w->log_count && w->log[0].year == w->year) {
        gb_event_text(&w->log[0], msg, sizeof msg);
        note(s, msg);
    } else note(s, w->freeze ? "岁月流逝，文明停滞" : "新的一年开始了");
}

static void select_item(gb_session_t *s)
{
    s->row = 0;
    switch (s->menu) {
    case ITEM_YEAR: advance(s, 1, true); break;
    case ITEM_DECADE: advance(s, 10, true); break;
    case ITEM_AUTO:
        s->state.automatic = !s->state.automatic;
        note(s, s->state.automatic ? "自动演化 每八秒一年" : "自动演化已关闭");
        changed(s, true);
        home(s);
        break;
    case ITEM_LIVING: s->page = GB_LIVING; break;
    case ITEM_ANCESTORS: s->page = GB_ANCESTORS; break;
    case ITEM_BOOK: s->page = GB_BOOK; break;
    case ITEM_ARCHIVE: s->page = GB_ARCHIVE; break;
    case ITEM_SAVE: s->save_now = true; home(s); break;
    case ITEM_HELP: s->page = GB_HELP; break;
    default: home(s); break;
    }
}

static void use_power(gb_session_t *s)
{
    gb_world_t *w = &s->state.world;
    if (w->extinct) {
        gb_rebirth(w);
        s->spell = GB_WISDOM;
        s->state.automatic = false;
        changed(s, true);
        s->save_now = true;
        home(s);
        return;
    }
    if (s->spell == GB_DESTROY) {
        s->row = 0;
        s->page = GB_CONFIRM;
        return;
    }
    if ((s->spell == GB_JUDGE && w->verdict) || (s->spell == GB_TIME && w->night)) {
        advance(s, 1, true);
        return;
    }
    gb_spell_t effect = s->spell;
    if (effect == GB_JUDGE) effect = w->prayers >= w->quota ? GB_HARVEST : GB_THUNDER;
    int old_era = gb_era(w);
    int old_food = w->grain;
    if (!gb_cast(w, s->spell)) {
        note(s, w->ice && s->spell == GB_TREE ? "用流星雨解冻果园" : "神迹未生效");
        return;
    }
    changed(s, true);
    s->effect = effect;
    s->effect_at = s->now;
    s->has_effect = true;
    s->next_auto = s->now + GB_AUTO_MS;
    s->next_prayer = s->now + 2900;
    char msg[96];
    if (gb_era(w) != old_era) {
        snprintf(msg, sizeof msg, "迈入%s", gb_era_name(gb_era(w)));
        note(s, msg);
    } else if (effect == GB_HEAL) note(s,"疾病消退，庇护三年");
    else if (effect == GB_STAR) note(s, "星光洒落，冰霜消融");
    else if (effect == GB_TIME) note(s,"夜幕降临，万家灯火");
    else if (effect == GB_TREE && old_food == w->grain) note(s, "果园生长");
    else if (old_food != w->grain) {
        snprintf(msg, sizeof msg, "粮食%+d %s", (int)w->grain-old_food,
                 w->freeze ? "停滞中" : w->boost ? "加速中" : "");
        note(s, msg);
    } else note(s, gb_spell_hint(w, s->spell));
}

void gb_key(gb_session_t *s, gb_key_t k)
{
    if (k == GB_HOLD) {
        if (s->page == GB_LAND) {
            s->page = GB_MENU;
            s->menu = s->state.world.extinct ? ITEM_ARCHIVE : ITEM_YEAR;
        } else home(s);
        return;
    }
    if (s->page == GB_CONFIRM) {
        if (k == GB_UP || k == GB_DOWN) s->row = k == GB_DOWN;
        else if (k == GB_OK) {
            if (s->row) {
                gb_cast(&s->state.world, GB_DESTROY);
                s->state.automatic = false;
                s->has_effect = false;
                s->save_now = true;
                changed(s, true);
            }
            home(s);
        }
        return;
    }
    if (s->page == GB_LAND) {
        if (k == GB_OK) use_power(s);
        else if (!s->state.world.extinct) {
            if (k == GB_DOUBLE) advance(s, 1, true);
            else {
                s->spell = (s->spell + (k == GB_UP ? GB_SPELL_COUNT-1 : 1)) % GB_SPELL_COUNT;
                s->note[0] = 0;
            }
        }
        return;
    }
    bool nav = k == GB_DOWN || k == GB_UP;
    if (s->page == GB_MENU) {
        if (nav) {
            do {
                s->menu = (s->menu + (k == GB_UP ? ITEM_COUNT-1 : 1)) % ITEM_COUNT;
            } while (s->state.world.extinct && s->menu < ITEM_ARCHIVE);
        } else if (k == GB_OK) select_item(s);
        return;
    }
    unsigned n = gb_page_count(s);
    if (nav && n) s->row = (s->row + (k == GB_UP ? n-1 : 1)) % n;
    else if (k == GB_OK) s->page = GB_MENU;
}

void gb_tick(gb_session_t *s, uint32_t now)
{
    s->now = now;
    if (due(now, s->note_until)) s->note[0] = 0;
    if (s->has_effect && due(now, s->effect_at + 3000)) s->has_effect = false;
    if (s->page != GB_LAND || s->state.world.extinct) return;
    if (s->state.automatic && due(now, s->next_auto)) advance(s, 1, false);
    else if (due(now, s->next_prayer)) {
        gb_pray(&s->state.world);
        s->next_prayer = now + 2900;
    }
}
