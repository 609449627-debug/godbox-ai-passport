#include "gb_world.h"

#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(gb_world_t) <= 3584, "Keep checkpoints smaller than one NVS page");

enum {
    E_MILL, E_CAMP, E_BIRTH, E_ARRIVAL, E_ILL, E_WELL, E_ADULT, E_ELDER,
    E_DEATH, E_DISEASE, E_ERA, E_CITY, E_IDEA, E_DISCOVERY, E_SIGNAL, E_RELIC,
    E_BLESS, E_INSPIRE, E_PUNISH, E_HEAL, E_COUNT
};
enum { NORMAL, BUSY, AFRAID };
static const char *const eras[] = {
    "原始部落", "农耕村落", "河谷王国", "蒸汽时代", "电气都市", "星际文明"
};
static const char *const breakthroughs[] = {
    "播下第一粒小麦", "修筑第一条石渠", "发明活字印刷", "铺设第一条铁路", "发射第一颗卫星", "建成轨道船坞"
};
static const char *const jobs[GB_ERAS][6] = {
    {"猎人", "采集者", "石匠", "巫医", "织工", "渔人"},
    {"农夫", "果农", "木匠", "药师", "织工", "渔夫"},
    {"骑手", "学者", "石匠", "医师", "铁匠", "商人"},
    {"机械师", "教师", "铁路工", "医生", "技师", "船长"},
    {"工程师", "教授", "建筑师", "医生", "电工", "飞行员"},
    {"领航员", "天文学家", "造舰师", "星医", "工程师", "宇航员"}
};

// Every name comes from these fixed UTF-8 inventories, including after reload.
static const char first[] = "青松云山禾南知月星小林阿竹海白雨夏晚秋川春望木景清冬石若向江安初";
static const char last[] = "梨河杏月晓桥舟远满澄风音宁禾露泉青芽树生羽白雪田安鹿歌野夏阳朵山";
static const char initial[][7] = {"阿禾", "小满", "桃桃", "谷雨", "木生", "阿青", "小舟", "鹿鸣"};
_Static_assert(sizeof(first) == 32 * 3 + 1 && sizeof(last) == 32 * 3 + 1, "Name inventory");

static int bound(int x, int low, int high) {
    return x < low ? low : (x > high ? high : x);
}

// Match the prototype's deterministic 32-bit stream. UI animation and prayer
// rotation do not consume it, so saving or changing frame rate cannot alter births.
static uint32_t roll(gb_world_t *w, uint32_t n) {
    w->rng = w->rng * 1664525u + 1013904223u;
    return (uint32_t)(((uint64_t)w->rng * n) >> 32);
}

int gb_era(const gb_world_t *w) {
    if (w->extinct) return -1;
    return w->tech >= 500 ? 5 : (int)(w->tech / 100);
}

const char *gb_era_name(int era) {
    return era < 0 || era >= GB_ERAS ? "文明废墟" : eras[era];
}

const char *gb_role(const gb_world_t *w, const gb_person_t *p) {
    int s = gb_era(w);
    if (p->end) return p->died_sick ? "病逝" : "寿终";
    if (p->age < 3) return "婴儿";
    if (p->age < 12) return "儿童";
    if (p->age < 18) return "少年";
    if (p->age >= 60) return "长者";
    return s >= 0 && p->trade < 6 ? jobs[s][p->trade] : "居民";
}

static int workers(const gb_world_t *w) {
    int count = 0;
    for (int i = 0; i < w->pop; ++i) {
        const gb_person_t *p = &w->folk[i];
        count += !p->sick && p->age >= 18 && p->age < 60;
    }
    return count;
}

int gb_rate(const gb_world_t *w) {
    if (w->extinct || w->freeze) return 0;
    int n = workers(w);
    return (1 + (n > 0) + (n >= 4) + (w->heart >= 65 && w->grain)) * (w->boost ? 3 : 1);
}

const char *gb_spell_name(const gb_world_t *w, gb_spell_t s) {
    static const char *const names[GB_SPELL_COUNT] = {
        "神判", "智慧之光", "天罚停滞", "治愈之泉", "降雨", "种树", "五谷丰登",
        "流星雨", "落雷", "霜冻", "旱灾", "入夜", "灭世"
    };
    if (w->extinct) return "创世";
    if (s == GB_JUDGE) {
        if (w->verdict) return "来年祷告";
        return w->prayers >= w->quota ? "神判赐福" : "神判降罚";
    }
    if (s == GB_TREE && w->trees == 6) return "采果";
    if (s == GB_TIME && w->night) return "破晓";
    return (unsigned)s < GB_SPELL_COUNT ? names[s] : "";
}

const char *gb_spell_hint(const gb_world_t *w, gb_spell_t s) {
    if (w->extinct) return "从四位先民重新开始";
    switch (s) {
        case GB_JUDGE:
            if (w->verdict) return "开启下一年祷告";
            return w->prayers >= w->quota ? "粮+16 加速五年" : "粮-6 停滞五年";
        case GB_WISDOM: return "知识+8 五年三倍速";
        case GB_PUNISH: return "文明停滞五年";
        case GB_HEAL: return "治病并护佑三年";
        case GB_RAIN: return w->drought ? "解除旱情" : "灌溉农田增加粮食";
        case GB_TREE:
            if (w->ice) return "需流星雨解冻";
            return w->trees < 6 ? "果树越多收成越好" : "采摘鲜果 粮+6";
        case GB_HARVEST: return "粮+10 加速五年";
        case GB_STAR: return "融化冰霜 民心+10";
        case GB_THUNDER: return "粮-5 停滞五年";
        case GB_FROST: return "冰封果园 停滞五年";
        case GB_DROUGHT: return "庄稼绝收 停滞五年";
        case GB_TIME: return w->night ? "天亮后推进一年" : "点亮万家灯火";
        case GB_DESTROY: return "文明消失 仅留史册";
        default: return "";
    }
}

// Copy names at event time: residents eventually leave even the ancestor list.
static void record(gb_world_t *w, int kind, int value, const char *name, const char *other) {
    if (w->log_count < GB_MAX_EVENTS) ++w->log_count;
    memmove(w->log + 1, w->log, (w->log_count - 1) * sizeof(w->log[0]));
    gb_event_t *e = &w->log[0];
    *e = (gb_event_t){.year = w->year, .kind = kind, .value = value};
    if (name) memcpy(e->name, name, sizeof(e->name));
    if (other) memcpy(e->other, other, sizeof(e->other));
}

void gb_event_text(const gb_event_t *e, char *out, size_t size) {
    if (!out || !size) return;
    char text[64];
    const char *line = text;
    switch (e->kind) {
        case E_MILL: line = "风车湾建起首座风车"; break;
        case E_CAMP: line = "四位先民点燃篝火"; break;
        case E_BIRTH: snprintf(text, sizeof(text), "%s家迎来%s", e->name, e->other); break;
        case E_ARRIVAL: snprintf(text, sizeof(text), "%s从海上迁来", e->name); break;
        case E_ILL: snprintf(text, sizeof(text), "%s患病待治", e->name); break;
        case E_WELL: snprintf(text, sizeof(text), "%s恢复健康", e->name); break;
        case E_ADULT: snprintf(text, sizeof(text), "%s成年", e->name); break;
        case E_ELDER: snprintf(text, sizeof(text), "%s成为长者", e->name); break;
        case E_DEATH:
        case E_DISEASE:
            snprintf(text, sizeof(text), "%s%s 享年%u岁", e->name,
                     e->kind == E_DEATH ? "寿终" : "病逝", (unsigned)e->value);
            break;
        case E_ERA: snprintf(text, sizeof(text), "迈入%s", gb_era_name(e->value)); break;
        case E_CITY: line = "建成一座太空城"; break;
        case E_IDEA: line = breakthroughs[e->value % GB_ERAS]; break;
        case E_DISCOVERY: line = "世界只有240x320格"; break;
        case E_SIGNAL: line = "向屏幕外发出第一封信"; break;
        case E_RELIC: snprintf(text, sizeof(text), "出土%s的石片", e->name); break;
        case E_BLESS: line = "神赐丰收 加速五年"; break;
        case E_INSPIRE: line = "智慧降临 加速五年"; break;
        case E_PUNISH: line = "天罚降临 停滞五年"; break;
        case E_HEAL: line = "治愈病人 护佑三年"; break;
        default: line = ""; break;
    }
    size_t n = strlen(line);
    if (n >= size) {
        n = size - 1;
        while (n && ((unsigned char)line[n] & 0xc0) == 0x80) --n;
    }
    memcpy(out, line, n);
    out[n] = 0;
}

static void store_knowledge(gb_world_t *w, unsigned points) {
    if (w->freeze || !points) return;
    uint32_t before = w->tech;
    w->tech += points > UINT32_MAX - before ? UINT32_MAX - before : points;
    if (before / 100 != w->tech / 100) {
        record(w, w->tech >= 600 ? E_CITY : E_ERA, gb_era(w), NULL, NULL);
        if (before < 500 && w->tech >= 500) record(w, E_SIGNAL, 0, NULL, NULL);
        if (before < 400 && w->tech >= 400) record(w, E_DISCOVERY, 0, NULL, NULL);
        if (before < 100 && w->archive_count) record(w, E_RELIC, 0, w->archive[0].founder, NULL);
    } else if (before % 100 < 50 && w->tech % 100 >= 50 && before < 600) {
        record(w, E_IDEA, gb_era(w), NULL, NULL);
    }
}

static void decree(gb_world_t *w, bool grace, bool major) {
    w->boost = grace ? 5 : 0;
    w->freeze = grace ? 0 : 5;
    record(w, grace ? (major ? E_BLESS : E_INSPIRE) : E_PUNISH, 0, NULL, NULL);
    if (grace) store_knowledge(w, major ? 15 : 8);
    w->season = grace ? BUSY : AFRAID;
}

static void prepare_prayers(gb_world_t *w, int season) {
    w->night = 0;
    w->verdict = 0;
    w->answered = 0;
    w->quota = (w->pop + 1) / 2;
    int total = w->quota + 1 + (w->heart >= 60) + (w->grain < 8) - (w->heart < 28 ? 2 : 0);
    int sent = w->quota - 2;
    if (season == BUSY) {
        total = w->quota - 2 + (w->heart > 80);
        sent = 1;
    } else if (season == AFRAID) {
        total = w->pop - 1;
        sent = w->quota + 1;
    }
    w->willing = bound(total, 1, w->pop);
    w->prayers = bound(sent, 1, w->willing);
    w->season = NORMAL;
    uint32_t seed = w->year * 1039u + w->pop * 23u;
    for (int i = 0; i < w->pop; ++i) w->order[i] = i;
    for (int i = w->pop - 1; i > 0; --i) {
        seed = (uint32_t)((uint64_t)seed * 16807u % 2147483647u);
        int j = (int)(seed % (i + 1));
        uint8_t tmp = w->order[i];
        w->order[i] = w->order[j];
        w->order[j] = tmp;
    }
    for (int i = 0; i < w->pop; ++i) {
        w->wishes[w->order[i]] = i == 0 && w->grain < 8 ? GB_HARVEST : GB_RAIN + (w->year - 1 + i) % 4;
    }
    w->speaker = w->order[w->prayers - 1];
}

void gb_pray(gb_world_t *w) {
    if (w->extinct) return;
    if (!w->verdict && w->prayers < w->willing) {
        w->speaker = w->order[w->prayers++];
        return;
    }
    for (int i = 0; i < w->prayers; ++i) {
        if (w->order[i] == w->speaker) {
            w->speaker = w->order[(i + 1) % w->prayers];
            return;
        }
    }
}

static gb_spell_t request(const gb_world_t *w, int index) {
    if (w->folk[index].sick) return GB_HEAL;
    if (w->drought) return GB_RAIN;
    if (w->ice) return GB_STAR;
    return (gb_spell_t)w->wishes[index];
}

gb_spell_t gb_wish(const gb_world_t *w) {
    if (w->extinct || w->verdict || (w->answered & (1u << w->speaker))) return GB_JUDGE;
    return request(w, w->speaker);
}

const char *gb_prayer(const gb_world_t *w) {
    if (w->extinct) return "静待创世";
    if (w->verdict > 0) return "感谢神明的恩赐";
    if (w->verdict < 0) return "明年我一定会来";
    if (w->answered & (1u << w->speaker)) return "心愿实现了";
    switch (gb_wish(w)) {
        case GB_HEAL: return "愿病人早日康复";
        case GB_RAIN: return w->drought ? "田地干裂求雨" : "愿甘霖洒满田野";
        case GB_TREE: return "让孩子吃上甜果";
        case GB_HARVEST: return "愿家家有余粮";
        case GB_STAR:
            if (w->ice) return "求星雨融化冰霜";
            return gb_era(w) >= 4 ? "带我们去群星间" : "想看星星落进河里";
        default: return "";
    }
}

// Answering a request can bring even a reluctant neighbor to the shrine.
// One reply per person per year, with preference for the current speaker.
static void answer(gb_world_t *w, gb_spell_t spell) {
    if (w->verdict) return;
    for (int j = -1; j < w->prayers; ++j) {
        int i = j < 0 ? w->speaker : w->order[j];
        if ((w->answered & (1u << i)) || request(w, i) != spell) continue;
        w->answered |= 1u << i;
        w->speaker = i;
        if (w->prayers < w->pop) w->prayers++;
        if (w->willing < w->prayers) w->willing = w->prayers;
        w->heart = bound(w->heart + 3, 0, 100);
        return;
    }
}

static bool known_name(const gb_world_t *w, const char *name) {
    for (int i = 0; i < w->pop; ++i) {
        if (!memcmp(name, w->folk[i].name, 7)) return true;
    }
    for (int i = 0; i < w->gone_count; ++i) {
        if (!memcmp(name, w->gone[i].name, 7)) return true;
    }
    return false;
}

static void generate_name(gb_world_t *w, char name[7]) {
    // A full walk of the 32x32 name pool always finds a free name for 24 records.
    int start = (int)roll(w, 32) * 32;
    start += roll(w, 32);
    for (int n = 0; n < 1024; ++n) {
        int code = (start + 103 * n) % 1024;
        memcpy(name, first + 3 * (code / 32), 3);
        memcpy(name + 3, last + 3 * (code % 32), 3);
        if (memcmp(name, name + 3, 3) && !known_name(w, name)) return;
    }
}

static gb_person_t *create_person(gb_world_t *w, int age, const char *name) {
    gb_person_t *p = &w->folk[w->pop];
    *p = (gb_person_t){.id = w->next_id++, .age = age, .gen = 1};
    if (name) memcpy(p->name, name, sizeof(p->name));
    else generate_name(w, p->name);
    p->trade = roll(w, 6);
    p->limit = 68 + roll(w, 22) + gb_era(w);
    w->pop++;
    return p;
}

static void link_parent(gb_world_t *w, gb_person_t *child, gb_person_t *parent, int slot) {
    gb_relative_t *pr = &child->parents[slot], *cr = &parent->children[parent->child_count++];
    pr->id = parent->id;
    memcpy(pr->name, parent->name, sizeof(pr->name));
    cr->id = child->id;
    memcpy(cr->name, child->name, sizeof(cr->name));
    if (child->gen <= parent->gen) child->gen = parent->gen < UINT16_MAX ? parent->gen + 1 : UINT16_MAX;
    if (w->max_gen < child->gen) w->max_gen = child->gen;
}

static void populate(gb_world_t *w, uint32_t serial, bool settled) {
    static const uint8_t ages[] = {72, 47, 29, 24, 12, 6, 31, 61};
    static const uint8_t founders[] = {22, 25, 27, 31};
    w->serial = serial;
    w->year = w->max_gen = w->next_id = 1;
    w->rng = serial * 48761u + 18101u;
    w->tech = settled ? 124 : 0;
    w->grain = settled ? 28 : 12;
    w->trees = settled ? 6 : 0;
    w->heart = settled ? 70 : 55;
    int n = settled ? 8 : 4;
    for (int i = 0; i < n; ++i) {
        gb_person_t *p = create_person(w, settled ? ages[i] : founders[i], settled ? initial[i] : NULL);
        p->trade = i % 6;
    }
    if (settled) {
        w->folk[0].limit = 76;
        w->folk[2].sick = 1;
        link_parent(w, &w->folk[1], &w->folk[0], 0);
        link_parent(w, &w->folk[2], &w->folk[1], 0);
        link_parent(w, &w->folk[5], &w->folk[3], 0);
        link_parent(w, &w->folk[4], &w->folk[6], 0);
        record(w, E_MILL, 0, NULL, NULL);
        record(w, E_ILL, 0, w->folk[2].name, NULL);
    } else {
        record(w, E_CAMP, 0, NULL, NULL);
    }
    memcpy(w->founder, w->folk[0].name, sizeof(w->founder));
    prepare_prayers(w, NORMAL);
    if (settled) {
        w->prayers = 5;
        w->speaker = w->order[4];
    }
}

void gb_world_init(gb_world_t *w) {
    memset(w, 0, sizeof(*w));
    populate(w, 1, true);
}

static void finish(gb_world_t *w, bool natural) {
    if (w->archive_count < GB_MAX_ARCHIVES) ++w->archive_count;
    memmove(w->archive + 1, w->archive, (w->archive_count - 1) * sizeof(w->archive[0]));
    gb_archive_t *a = &w->archive[0];
    *a = (gb_archive_t){
        .serial = w->serial, .year = w->year, .total = w->next_id - 1, .born = w->born,
        .max_gen = w->max_gen, .era = gb_era(w), .natural = natural
    };
    memcpy(a->founder, w->founder, sizeof(a->founder));
    // This also erases all family links, spell effects and outstanding prayers.
    uint8_t count = w->archive_count;
    memset(w, 0, offsetof(gb_world_t, archive));
    w->serial = a->serial;
    w->year = a->year;
    w->extinct = 1;
    w->archive_count = count;
}

void gb_rebirth(gb_world_t *w) {
    if (!w->extinct) return;
    uint8_t count = w->archive_count;
    uint32_t serial = w->serial;
    memset(w, 0, offsetof(gb_world_t, archive));
    w->archive_count = count;
    populate(w, serial + 1, false);
}

static const gb_person_t *find_relative(const gb_world_t *w, uint32_t id) {
    if (!id) return NULL;
    for (int i = 0; i < w->pop; ++i) {
        if (id == w->folk[i].id) return &w->folk[i];
    }
    for (int i = 0; i < w->gone_count; ++i) {
        if (id == w->gone[i].id) return &w->gone[i];
    }
    return NULL;
}

// Check the recorded parents and grandparents. If only one parent is known
// the family record still includes the child, with the other slot left empty.
static void ancestors(const gb_world_t *w, const gb_person_t *p, uint32_t kin[7]) {
    kin[0] = p->id;
    for (int i = 0; i < 2; ++i) {
        kin[i + 1] = p->parents[i].id;
        const gb_person_t *parent = find_relative(w, kin[i + 1]);
        if (parent) {
            kin[3 + 2 * i] = parent->parents[0].id;
            kin[4 + 2 * i] = parent->parents[1].id;
        }
    }
}

static bool related(const gb_world_t *w, const gb_person_t *a, const gb_person_t *b) {
    uint32_t x[7] = {0}, y[7] = {0};
    ancestors(w, a, x);
    ancestors(w, b, y);
    for (unsigned i = 0; i < 7; ++i) {
        if (!x[i]) continue;
        for (unsigned j = 0; j < 7; ++j) {
            if (x[i] == y[j]) return true;
        }
    }
    return false;
}

static void next_generation(gb_world_t *w) {
    if (w->pop == GB_MAX_PEOPLE) return;
    gb_person_t *ready[GB_MAX_PEOPLE];
    unsigned count = 0;
    for (int i = 0; i < w->pop; ++i) {
        gb_person_t *p = &w->folk[i];
        if (!p->sick && p->age >= 18 && p->age <= 45 && p->child_count < 3) ready[count++] = p;
    }
    unsigned gap = w->year - w->last_birth;
    unsigned interval = gb_era(w) > 1 ? 4 : 5;
    if (count && w->grain >= 3 && gap >= 3 &&
        (gap >= interval || w->pop < 7 || w->boost || roll(w, 10) < 6)) {
        gb_person_t *a = ready[roll(w, count)];
        unsigned matches = 0;
        for (unsigned i = 0; i < count; ++i) {
            if (!related(w, a, ready[i])) ready[matches++] = ready[i];
        }
        gb_person_t *b = matches ? ready[roll(w, matches)] : NULL;
        gb_person_t *baby = create_person(w, 0, NULL);
        link_parent(w, baby, a, 0);
        if (b) link_parent(w, baby, b, 1);
        baby->trade = b && roll(w, 2) ? b->trade : a->trade;
        w->last_birth = w->year;
        w->born++;
        w->grain -= 3;
        w->heart = bound(w->heart + 1, 0, 100);
        record(w, E_BIRTH, 0, a->name, baby->name);
    } else if ((!count || w->pop < 3) && w->pop < 8 && !(w->year % 5) && w->grain >= 2) {
        unsigned age = 18 + roll(w, 12);
        gb_person_t *u = create_person(w, age, NULL);
        record(w, E_ARRIVAL, 0, u->name, NULL);
    }
}

static bool survive(gb_world_t *w, gb_person_t *p) {
    ++p->age;
    if (p->age >= p->limit) return false;
    unsigned era = (unsigned)gb_era(w);
    if (p->sick) {
        p->sick++;
        if (p->sick >= 3 && p->age >= 60 && roll(w, 100) < 23) {
            p->died_sick = 1;
            return false;
        }
        if (p->sick >= 4 || roll(w, 100) < 25 + era * 5) {
            p->sick = 0;
            record(w, E_WELL, 0, p->name, NULL);
        }
    } else if (!w->heal) {
        // Incidence per thousand, discounted by 10% per medical era.
        unsigned risk = 35 + 80 * (p->age >= 60) + 130 * (!w->grain) + 20 * (w->ice || w->freeze);
        if (roll(w, 10000) < risk * (10 - era)) {
            p->sick = 1;
            record(w, E_ILL, 0, p->name, NULL);
        }
    }
    if (p->age == 18) record(w, E_ADULT, 0, p->name, NULL);
    if (p->age == 60) record(w, E_ELDER, 0, p->name, NULL);
    return true;
}

static void year_step(gb_world_t *w) {
    int rate = gb_rate(w);
    int yield = 2 * workers(w) + 1 + gb_era(w) + (w->ice ? 0 : (w->trees + 1) / 2);
    int harvest = w->drought ? 0 : bound(yield, 0, w->pop + 2);
    ++w->year;
    w->grain = bound(w->grain + harvest - w->pop, 0, 999);
    if (!w->grain) w->heart = bound(w->heart - 3, 0, 100);
    int live = 0;
    for (int i = 0; i < w->pop; ++i) {
        gb_person_t *p = &w->folk[i];
        if (survive(w, p)) {
            if (live != i) w->folk[live] = *p;
            ++live;
        } else {
            p->end = w->year;
            p->sick = 0;
            ++w->dead;
            if (w->gone_count < GB_MAX_PEOPLE) ++w->gone_count;
            memmove(w->gone + 1, w->gone, (w->gone_count - 1) * sizeof(*p));
            w->gone[0] = *p;
            record(w, p->died_sick ? E_DISEASE : E_DEATH, p->age, p->name, NULL);
        }
    }
    if (!live) {
        finish(w, true);
        return;
    }
    bool loss = live != w->pop;
    w->pop = live;
    next_generation(w);
    if (loss && w->heart) --w->heart;
    // Only technological development is frozen. Food, births, illness and
    // deaths must keep advancing even during a five-year punishment.
    store_knowledge(w, rate);
    if (w->freeze) --w->freeze;
    if (w->boost) --w->boost;
    if (w->heal) --w->heal;
}

void gb_advance(gb_world_t *w, unsigned years) {
    if (w->extinct || !years) return;
    int season = years > 1 ? NORMAL : w->season;
    while (years-- && !w->extinct) {
        if (w->year == UINT32_MAX || w->next_id == UINT32_MAX) {
            finish(w, true);
            return;
        }
        year_step(w);
    }
    if (!w->extinct) prepare_prayers(w, season);
}

bool gb_cast(gb_world_t *w, gb_spell_t spell) {
    if (w->extinct || (unsigned)spell >= GB_SPELL_COUNT) return false;
    if (spell == GB_TREE && w->ice) return false;
    if (spell >= GB_HEAL && spell <= GB_STAR) answer(w, spell);
    int food = 0, mood = 0;
    switch (spell) {
        case GB_JUDGE:
            if (w->verdict) {
                gb_advance(w, 1);
                return true;
            }
            w->verdict = w->prayers >= w->quota ? 1 : -1;
            food = w->verdict > 0 ? 16 : -6;
            mood = w->verdict * 8;
            decree(w, w->verdict > 0, true);
            break;
        case GB_WISDOM:
            mood = 4;
            decree(w, true, false);
            break;
        case GB_PUNISH:
            mood = -7;
            decree(w, false, false);
            break;
        case GB_HEAL: {
            int healed = 0;
            for (int i = 0; i < w->pop; ++i) {
                healed += (w->folk[i].sick != 0);
                w->folk[i].sick = 0;
            }
            w->heal = 3;
            mood = healed ? 5 : 1;
            record(w, E_HEAL, healed, NULL, NULL);
            break;
        }
        case GB_RAIN:
            food = w->drought ? 0 : 6 + w->trees;
            w->drought = 0;
            break;
        case GB_TREE:
            if (w->trees < 6) ++w->trees;
            else food = 6;
            break;
        case GB_HARVEST:
            food = 10;
            decree(w, true, false);
            break;
        case GB_STAR:
            w->ice = 0;
            mood = 10;
            break;
        case GB_THUNDER:
            food = -5;
            decree(w, false, false);
            break;
        case GB_FROST:
            w->ice = 1;
            mood = -6;
            decree(w, false, false);
            break;
        case GB_DROUGHT:
            w->drought = 1;
            mood = -5;
            decree(w, false, false);
            break;
        case GB_TIME:
            if (w->night) gb_advance(w, 1);
            else w->night = 1;
            return true;
        case GB_DESTROY:
            finish(w, false);
            return true;
        default: return false;
    }
    w->grain = bound(w->grain + food, 0, 999);
    w->heart = bound(w->heart + mood, 0, 100);
    return true;
}

static bool valid_name(const char name[7]) {
    if (name[6] != 0) return false;
    for (unsigned i = 0; i < sizeof(initial) / sizeof(initial[0]); ++i)
        if (!memcmp(name, initial[i], 7)) return true;
    bool a = false, b = false;
    for (int i = 0; i < 32; ++i) {
        a |= !memcmp(name, first + 3*i, 3);
        b |= !memcmp(name + 3, last + 3*i, 3);
    }
    return a && b;
}

static bool valid_person(const gb_world_t *w, const gb_person_t *p, bool dead) {
    if (!p->id || p->id >= w->next_id || !valid_name(p->name) || !p->gen || p->gen > w->max_gen ||
        p->child_count > 3 || p->sick > 3 || p->trade >= 6 || p->limit < 68 || p->limit > 94 ||
        p->died_sick > 1 || p->age > p->limit || p->end > w->year || (!!p->end) != dead ||
        (!dead && (p->died_sick || p->age >= p->limit)) || (dead && p->sick)) return false;
    // The family view prints unused slots as empty strings. Check these too,
    // even when the identifier or child count marks them as absent.
    for (int i = 0; i < 2; ++i) {
        const gb_relative_t *r = &p->parents[i];
        if (!r->id) {
            if (r->name[0]) return false;
        } else if (r->id == p->id || r->id >= w->next_id || !valid_name(r->name)) return false;
    }
    for (int i = 0; i < 3; ++i) {
        const gb_relative_t *r = &p->children[i];
        if (i >= p->child_count) {
            if (r->id || r->name[0]) return false;
        } else if (!r->id || r->id == p->id || r->id >= w->next_id || !valid_name(r->name)) return false;
    }
    return true;
}

// The storage wrapper handles integrity/version. Validate indices, UTF-8
// inventories and counters before any restored record reaches a draw call.
bool gb_world_valid(const gb_world_t *w) {
    if (!w || !w->serial || !w->year || w->extinct > 1 || w->archive_count > GB_MAX_ARCHIVES ||
        w->pop > GB_MAX_PEOPLE || w->gone_count > GB_MAX_PEOPLE || w->log_count > GB_MAX_EVENTS ||
        w->grain > 999 || w->heart > 100 || w->trees > 6 || w->ice > 1 || w->drought > 1 ||
        w->night > 1 || w->boost > 5 || w->freeze > 5 || (w->boost && w->freeze) || w->heal > 3 ||
        w->verdict < -1 || w->verdict > 1 || w->season > AFRAID) return false;
    for (int i = 0; i < w->archive_count; ++i) {
        const gb_archive_t *a = &w->archive[i];
        if (!a->year || !a->serial || a->era >= GB_ERAS || a->natural > 1 || !a->total ||
            !a->max_gen || !valid_name(a->founder)) return false;
    }
    if (w->extinct) {
        return w->archive_count && w->archive[0].serial == w->serial &&
               !w->pop && !w->gone_count && !w->log_count && !w->prayers && !w->tech && !w->speaker;
    }
    if (!w->pop || w->next_id <= w->pop || w->last_birth > w->year || !valid_name(w->founder) ||
        w->quota != (w->pop + 1) / 2 || w->willing > w->pop || w->prayers > w->willing ||
        !w->prayers || w->speaker >= w->pop || w->gone_count > w->dead ||
        w->dead != w->next_id - 1 - w->pop || w->born >= w->next_id) return false;
    uint16_t seen = 0;
    for (int i = 0; i < w->pop; ++i) {
        unsigned id = w->order[i];
        if (id >= w->pop || (seen & (1u << id)) ||
            w->wishes[i] < GB_RAIN || w->wishes[i] > GB_STAR ||
            !valid_person(w, &w->folk[i], false)) return false;
        seen |= 1u << id;
        if (i + 1 == w->prayers && (!(seen & (1u << w->speaker)) || (w->answered & ~seen))) return false;
    }
    for (int i = 0; i < w->gone_count; ++i)
        if (!valid_person(w, &w->gone[i], true)) return false;
    for (int i = 0; i < w->log_count; ++i) {
        const gb_event_t *e = &w->log[i];
        if (!e->year || e->year > w->year || e->kind >= E_COUNT ||
            (e->name[0] && !valid_name(e->name)) || (e->other[0] && !valid_name(e->other))) return false;
    }
    return true;
}
