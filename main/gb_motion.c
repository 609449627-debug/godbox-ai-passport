// GODBOX map animations. The same timestamp is used across every DMA slice.
// All positions are integer pixels and one turn is 128 units.
#include "gb_draw.h"
#include <stdlib.h>

typedef struct { uint8_t x, y; } point_t;
enum {
    INK = GB_RGB(0x432e38), WOOD = GB_RGB(0x754337), TAN = GB_RGB(0xe3a35b),
    WARM = GB_RGB(0xffe298), CREAM = GB_RGB(0xfff6c5), SNOW = GB_RGB(0xf4ffff),
    SUN = GB_RGB(0xffdb51), RED = GB_RGB(0xf34b39), AQUA = GB_RGB(0x81fbff)
};
static const point_t orchard[] = {{91,190},{220,145},{53,228},{67,184},{37,119},{146,114}};
static const point_t fields[] = {{33,138},{198,139},{47,211}};

static int wave(unsigned phase, int radius)
{
    // One quadrant of a sine wave, scaled by 256.
    static const uint16_t q[] = {
        0,13,25,38,50,62,74,86,98,109,121,132,142,152,162,172,181,
        190,198,206,213,220,226,231,237,241,245,248,251,253,255,256,256
    };
    unsigned i = phase & 31;
    int a = (q[(phase & 32) ? 32 - i : i] * radius + 128) / 256;
    return phase & 64 ? -a : a;
}

static void diamond(int x, int y, int r, uint16_t color)
{
    for (int i = -r; i <= r; i++) {
        int half = r - abs(i);
        gb_rect(x - half, y + i, 2 * half + 1, 1, color);
    }
}

static void twinkle(int x, int y, int r, uint16_t color)
{
    gb_rect(x - r, y, 2 * r + 1, 1, color);
    gb_rect(x, y - r, 1, 2 * r + 1, color);
}

static void glow(int x, int y, uint16_t color)
{
    gb_tint(x - 7, y - 4, 15, 9, color, 2);
    gb_tint(x - 4, y - 7, 9, 15, color, 2);
    gb_tint(x - 3, y - 3, 7, 7, color, 4);
}

// Inverse rotation fills the canvas between ribs without pinholes at 45 degrees.
static void sails(uint32_t now, int top)
{
    unsigned angle = 16 + now / 118;
    int c = wave(angle + 32, 256), s = wave(angle, 256);
    for (int y = -28; y <= 28; y++) {
        if (86 + y < top || 86 + y >= top + GB_ROWS) continue;
        int u = -28 * c + y * s, v = y * c + 28 * s;
        for (int x = -28; x <= 28; x++, u += c, v -= s) {
            // Fold all four sails into a single quadrant.
            bool turn = (u < 0) != (v < 0);
            int a = (abs(turn ? v : u) + 128) >> 8;
            int b = (abs(turn ? u : v) + 128) >> 8;
            uint16_t paint;
            if ((a < 2 && b <= 27) || (b < 2 && a <= 27)) {
                paint = a == 0 || b == 0 ? TAN : WOOD;
            } else if (b >= 10 && b <= 26 && a <= 7) {
                paint = a == 7 || b == 10 || b == 26 ? INK :
                        b == 15 || b == 20 ? TAN : a == 6 ? SNOW : WARM;
            } else continue;
            gb_pixel(63 + x, 86 + y, paint);
        }
    }
    diamond(63,86,5,INK);
    gb_rect(60,83,7,7,WOOD);
    gb_rect(61,84,5,5,TAN);
    gb_rect(61,84,3,1,CREAM);
    gb_rect(63,86,2,2,INK);
}

static void waterfall(uint32_t now)
{
    for (int i = 0; i < 14; ++i) {
        int y = 66 + (now / 53 + 7 * i) % 26;
        gb_rect(115 + i, y, 1, 2 + i % 3, i % 2 ? SNOW : AQUA);
    }
    for (int i = 0; i < 7; ++i) {
        int x = 112 + 3 * i;
        int f = wave(now / 13 + 41 * i, 2);
        gb_rect(x - 1, 90 + f, 5, 4, GB_RGB(0xc6fbf1));
        gb_rect(x, 89 + f, 3, 2, SNOW);
        gb_rect(x + 1, 86 - f, 2, 1, SNOW);
        gb_rect(x, 97 - f, 2, 1, CREAM);
    }
    for (int i = 0; i < 5; ++i) {
        int d = (i * 7 + now / 90) % 32;
        gb_rect(131 - d / 2 + wave(i * 39, 4), 101 + d, 3, 1, AQUA);
    }
}

static void landmark(int era, uint32_t now, int top)
{
    if (era == 0) {
        glow(63,111,SUN);
        for (int j = -3; j <= 3; j++) {
            int h = 11 - 2 * abs(j) + wave(now / 6 + j * 22, 2);
            gb_rect(62+j,114-h,3,h,RED);
            gb_rect(63+j,116-h,1,h-2,SUN);
        }
        gb_rect(62,110,3,4,CREAM);
        for (int j = 0; j < 6; j++)
            gb_rect(63 + wave(now / 5 + j * 27,5),104 - (j*3 + now/110)%14,1,2,SUN);
    } else if (era == 1) {
        sails(now,top);
    } else if (era == 2) {
        static const point_t towers[] = {{63,60},{162,75},{190,75}};
        for (int i = 0; i < 3; ++i) {
            int x = towers[i].x, y = towers[i].y;
            gb_rect(x,y-9,1,10,INK);
            gb_rect(x,y-10,2,2,WARM);
            for (int j = 1; j <= 11; j++) {
                int a = y - 8 + wave(11*j - now/12,1);
                gb_rect(x+j,a,1,5,GB_RGB(0x922949));
                gb_rect(x+j,a,1,4,j == 4 || j == 5 ? WARM : RED);
                gb_pixel(x+j,a,GB_RGB(0xff9b48));
            }
        }
    } else if (era == 3) {
        for (int i = 0; i < 8; i++) {
            unsigned a = now / 49 + i * 16;
            int x = 75 + wave(a,10), y = 102 + wave(a + 32,10);
            gb_line(75,102,x,y,TAN);
            gb_rect(x-1,y-1,3,3,INK);
            gb_rect(x-1,y-1,2,2,WARM);
        }
        diamond(75,102,3,INK);
        diamond(75,102,2,WARM);
        for (int j = 0; j < 5; ++j) {
            int d = (now / 150 + 5 * j) % 25;
            gb_tint(47 + d/4 + wave(now/50 + j*7,2),74-d,4+d/5,3+d/6,SNOW,10-d/3);
        }
    } else if (era == 4) {
        static const point_t city[] = {{65,65},{176,77},{185,181},{56,168}};
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 3; j++)
                gb_rect(city[i].x-4+j*3,city[i].y,2,2,(now/400+i+j)%3 ? AQUA : SUN);
        if ((now/560)%2) gb_rect(63,50,4,2,RED);
    } else {
        int x = 15 + now/53 % 209, y = 69 + wave(now/54,6);
        for (int i = 0; i < 6; i++)
            gb_rect(x-12-i*2,y+wave(now/12+i*21,1),2,1,AQUA);
        gb_rect(x-5,y-6,11,6,INK);
        gb_rect(x-4,y-5,9,4,AQUA);
        gb_rect(x-2,y-5,3,1,SNOW);
        gb_rect(x-10,y-2,21,6,INK);
        gb_rect(x-9,y-1,19,4,GB_RGB(0xbfcee6));
        gb_rect(x-6,y+2,13,1,AQUA);
        gb_rect(x-6+now/125%11,y,3,1,RED);
    }
}

// Routes trace the roads in landscape.js. Each waypoint stores the cumulative
// pixel distance at the end of its segment, including the return to the start.
typedef struct { uint8_t x, y; uint16_t end; } waypoint_t;
static const waypoint_t roads[GB_MAX_PEOPLE][12] = {
    { {87,150,37}, {124,149,66}, {153,151,85}, {134,152,121}, {98,151,139}, {80,152,146} },
    { {65,122,16}, {70,137,33}, {82,149,59}, {79,175,80}, {71,194,91}, {65,203,100},
      {68,212,106}, {73,216,115}, {68,208,148}, {80,177,174}, {78,151,201}, {65,127,206} },
    { {159,148,16}, {165,133,31}, {173,120,42}, {172,131,54}, {177,142,64}, {169,148,74} },
    { {56,142,1}, {56,142,2} },
    { {43,194,19}, {62,198,29}, {72,197,51}, {82,177,70}, {81,158,89}, {62,159,123},
      {28,160,131}, {20,161,168}, {57,161,189}, {78,158,215}, {81,184,236}, {66,199,260} },
    { {171,199,24}, {156,180,48}, {157,156,70}, {178,151,97}, {205,156,110}, {193,152,143},
      {160,151,163}, {152,169,193}, {164,196,201} },
    { {71,211,14}, {83,219,19}, {80,223,27}, {74,218,33}, {70,213,48}, {70,198,63},
      {67,213,67} },
    { {185,151,24}, {209,154,38}, {223,157,68}, {193,153,84}, {177,153,92} },
    { {65,204,17}, {75,190,40}, {81,168,53}, {78,155,78}, {53,157,99}, {32,160,144},
      {77,154,174}, {82,184,200} },
    { {170,119,21}, {164,139,42}, {147,151,70}, {119,149,92}, {141,150,113}, {161,144,140} },
    { {183,201,14}, {197,201,30}, {206,214,48}, {196,199,61} },
    { {59,122,8}, {52,119,26}, {70,117,49}, {76,139,66}, {77,122,84} },
};

static point_t walker(const gb_session_t *s, int i, bool kneel)
{
    static const uint8_t counts[] = {6,12,6,2,12,9,7,5,8,6,4,5};
    static const uint8_t offsets[] = {30,109,22,0,80,47,20,8,60,33,0,12};
    const gb_person_t *p = &s->state.world.folk[i];
    const waypoint_t *r = roads[i];
    int speed = p->age < 3 ? 1 : p->sick || p->age >= 60 ? 3 : 6 + i % 5;
    uint32_t local_time = s->now;
    if (kneel) {
        // Follow the road into and out of the prayer. Hold the midpoint for
        // 1.4 seconds, then catch up before the next petitioner takes over.
        uint32_t remaining = s->next_prayer - s->now;
        int left = remaining <= 2900 ? (int)remaining : 0;
        int elapsed = 2900 - left;
        if (!left) {
            kneel = false;
        } else if (elapsed < 750 || left < 750) {
            local_time += (elapsed < 750 ? elapsed : -left) * 700 / 750;
            kneel = false;
        } else {
            local_time += 1450 - elapsed;
        }
    }
    uint32_t tick = local_time / 100;
    int n = counts[i], j = 0;
    int pos = (tick * speed / 10 + offsets[i]) % r[n - 1].end;
    while (pos >= r[j].end) ++j;
    const waypoint_t *a = &r[j], *b = &r[(j + 1) % n];
    int start = j ? r[j - 1].end : 0;
    int x = a->x + (b->x - a->x) * (pos - start) / (a->end - start);
    int y = a->y + (b->y - a->y) * (pos - start) / (a->end - start);
    int dir = b->x < a->x || i == 3 ? -1 : 1;
    static const int stride[] = {0,1,0,2};
    int frame = stride[(tick / 2 + i) % 4];
    int height = GB_ART_WALKER_H;
    if (i == 3) frame = p->age >= 18 && !p->sick ? 3 + (tick / 5) % 2 : 0;
    if (kneel) {
        gb_rect(x-6,y,13,1,SUN);
        gb_rect(x-4,y-1,9,1,CREAM);
        height = 19;
        ++y;
        frame = 0;
        dir = x > 141 ? -1 : 1;
    } else gb_tint(x-4,y,9,1,INK,6);
    gb_sprite(x-9, y-20, GB_ART_WALKER_W, height, gb_art_walker(p->id,p->age,p->sick,dir,frame));
    if (kneel && p->age >= 3) gb_rect(x + dir*2 - 1,y-5,3,2,WARM);
    return (point_t){x,y};
}

static void prayer(const gb_session_t *s, point_t speaker)
{
    const gb_world_t *w = &s->state.world;
    bool reached = w->verdict ? w->verdict > 0 : w->prayers >= w->quota;
    int y = 118 + wave(s->now / 16,1);
    uint16_t color = reached ? SUN : GB_RGB(0xff8944);
    glow(141,y,color);
    diamond(141,y,5,INK);
    diamond(141,y,4,color);
    gb_rect(140,y-2,1,4,CREAM);
    twinkle(147,y-3,1,SNOW);

    int x = speaker.x;
    y = speaker.y - 24 + wave(s->now / 12,1);
    if (!w->verdict) {
        for (int j = 0; j < 3; ++j) {
            int f = (s->now / 18 + j*42) % 128;
            int u = x + (141-x)*f/128, v = y + (118-y)*f/128 - wave(f/2,19);
            twinkle(u,v,j%2,SUN);
            gb_pixel(u,v,SNOW);
        }
    }
    gb_rect(x-7,y-4,15,9,INK);
    gb_rect(x-5,y-6,11,13,INK);
    diamond(x,y+6,2,INK);
    gb_rect(x-6,y-3,13,7,CREAM);
    gb_rect(x-4,y-5,9,11,CREAM);
    gb_rect(x-1,y+5,3,2,CREAM);
    if (w->verdict > 0 || (!w->verdict && (w->answered & (1u << w->speaker)))) {
        gb_rect(x-4,y-3,4,4,RED);
        gb_rect(x+1,y-3,4,4,RED);
        for (int j = 0; j <= 3; ++j) gb_rect(x+j-3,y+j,7-j*2,1,RED);
        gb_pixel(x-2,y-2,SNOW);
    } else if (w->verdict < 0) {
        gb_rect(x-1,y-4,3,5,RED);
        gb_rect(x-1,y+2,3,2,RED);
    } else {
        gb_rect(x-1,y-4,3,9,GB_RGB(0xe69523));
        gb_rect(x-4,y-1,9,3,GB_RGB(0xe69523));
        twinkle(x,y,2,SUN);
    }
}

static void trees(const gb_world_t *w)
{
    for (int i = 0; i < w->trees; ++i) {
        int x = orchard[i].x, y = orchard[i].y;
        gb_tint(x-6,y-1,14,3,INK,4);
        gb_sprite(x-9,y-24,GB_ART_TREE_W,GB_ART_TREE_H,gb_art_tree(i));
        if (w->ice) {
            gb_rect(x-6,y-18,13,3,GB_RGB(0xade3ff));
            gb_rect(x-4,y-20,9,3,SNOW);
            gb_rect(x+4,y-15,1,5,AQUA);
            gb_rect(x-4,y-15,2,3,SNOW);
        }
    }
    if (w->drought) {
        for (int i = 0; i < 3; i++) {
            int x = fields[i].x, y = fields[i].y;
            gb_tint(x-12,y-6,24,12,GB_RGB(0xad4725),10);
            gb_line(x-8,y-1,x-2,y+1,WOOD);
            gb_line(x-2,y+1,x+3,y-3,WOOD);
            gb_line(x+3,y-3,x+7,y,WOOD);
            gb_line(x-2,y+1,x-1,y+4,WOOD);
        }
    }
}

static void night(uint32_t now, int era, int top)
{
    // Window centers in each of the six backgrounds. Keep the narrow metal
    // frames and the spaces between window panes visible.
    static const point_t windows[GB_ERAS][8] = {
        {{47,105},{80,103},{174,113},{47,190},{180,194}},
        {{53,107},{73,107},{172,98},{179,109},{187,109},{44,174},{51,185},{176,179}},
        {{59,82},{67,82},{162,100},{190,100},{44,174},{51,185},{59,185},{176,179}},
        {{46,97},{57,97},{46,109},{164,101},{186,101},{44,174},{168,187},{190,187}},
        {{58,64},{66,74},{84,100},{173,76},{180,86},{51,177},{174,175},{185,180}},
        {{63,112},{164,112},{188,112},{38,188},{55,188},{168,193},{188,193},{63,82}}
    };
    gb_tint(0,50,240,180,GB_RGB(0x151c5d),9);
    for (int i = 0; i < 8; ++i) {
        int x = windows[era][i].x, y = windows[era][i].y;
        if (!x || y + 7 < top || y - 7 >= top + GB_ROWS) continue;
        uint16_t light = era == 5 ? AQUA : SUN;
        glow(x,y,light);
        if (era == 0) {
            for (int j = 0; j < 3; j++)
                gb_rect(x-j,y-2+j*2,1+2*j,2,j ? light : CREAM);
        } else if (era >= 4) {
            gb_rect(x,y,era == 5 ? 3 : 2,2,light);
        } else {
            gb_rect(x-1,y-2,3,4,light);
            gb_rect(x,y-2,1,4,WOOD);
            gb_rect(x-1,y,3,1,WOOD);
        }
    }
    static const point_t lamps[] = {{84,143},{142,143},{65,124},{159,137},{13,152},{142,177}};
    for (int i = 0; i < 6; ++i) {
        int x = lamps[i].x, y = lamps[i].y;
        gb_rect(x,y-12,2,13,INK);
        gb_rect(x-2,y-12,6,5,WOOD);
        glow(x+1,y-9,SUN);
        gb_rect(x-1,y-11,4,4,SUN);
        gb_rect(x,y-11,2,3,CREAM);
    }
    for (int i = 0; i < 42; ++i) {
        if (wave(i * 19 + now / 25,5) <= 1) continue;
        int x = (53*i + 29)%240 + wave(now/57 + 21*i,4);
        int y = (i*23)%162 + 58 + wave(now/49 + 19*i,3);
        gb_tint(x-1,y-1,3,3,SUN,6);
        gb_rect(x,y,1+i%2,1,CREAM);
    }
}

static void storm(unsigned ms, int top)
{
    if (top > 170) return;
    gb_sprite(168+wave(ms/25,3),52,28,28,gb_art_icon(5));
    if (ms < 320) return;
    gb_tint(186,135,22,8,INK,12);
    if (ms < 1500) {
        static const point_t bolt[] = {
            {181,71},{172,89},{184,86},{181,105},{192,102},{185,119},{195,115},{197,139}
        };
        for (int j = -2; j <= 2; j++) {
            uint16_t color = j ? (abs(j) == 1 ? SUN : GB_RGB(0xb478f3)) : SNOW;
            for (int i = 1; i < 8; i++)
                gb_line(bolt[i-1].x+j,bolt[i-1].y,bolt[i].x+j,bolt[i].y,color);
        }
    }
    for (int i = 0; i < 12; i++) {
        int a = 11*i, r = 6 + ms/100;
        int x = 197 + wave(a,r), y = 139 + wave(a+32,r*2/3);
        gb_line(x,y,x+wave(a,4),y+wave(a+32,3),SUN);
    }
    for (int j = 0; j < 8; j++) {
        int h = (ms/55 + 4*j) % 32;
        int x = 196 + wave(j*19,5) + h/5;
        gb_tint(x,138-h,4+h/6,5+h/7,GB_RGB(0x44314e),12-h/3);
    }
}

static void effects(const gb_session_t *s, int top, unsigned ms)
{
    const gb_world_t *w = &s->state.world;
    unsigned fade = ms < 2400 ? 6 : (3000 - ms) / 100;
    switch (s->effect) {
    case GB_RAIN:
        gb_tint(0,50,240,180,GB_RGB(0x1e456b),fade);
        for (int i = 0; i < 84; ++i) {
            int d = (i*27 + ms*(115+i%5*15)/1000)%173;
            int x = (i*63+310-d/4)%250;
            gb_rect(x,50+d,1,2+i%3,i%3 ? GB_RGB(0xc8f1fa) : SNOW);
            gb_pixel(x-1,53+d,AQUA);
            if (!(i%8)) gb_rect((i*41+ms/200*71)%224,87+(i*43)%138,3,1,CREAM);
        }
        break;
    case GB_TREE:
        if (w->trees) {
            point_t tree = orchard[w->trees-1];
            for (int j = 0; j < 8; ++j) {
                int a = j*16 + ms/80, d = 7 + ms/170;
                int x = tree.x+wave(a,d), y = tree.y-11+wave(a+32,d);
                if (y < 227) twinkle(x,y,1+j%2,j%2 ? SUN : CREAM);
            }
        }
        break;
    case GB_STAR:
        gb_tint(0,50,240,180,GB_RGB(0x261a6b),fade+fade/2);
        for (int i = 0; i < 30; ++i) {
            if (wave(i*21 + ms/12,4)>0)
                twinkle(7+(i*137)%225,54+(i*53)%169,1+i%2,i%2 ? SUN : SNOW);
        }
        for (int i = 0; i < 8; ++i) {
            int q = (ms/14 + i*15)%128;
            int x = 75 + i*59%188 - 112*q/128, y = 70 + q*(80+i%4*20)/128;
            gb_line(x+1,y+1,x+22,y-19,GB_RGB(0xbeaaff));
            gb_line(x,y,x+17,y-16,WARM);
            gb_line(x+1,y,x+12,y-10,CREAM);
            twinkle(x,y,3,SNOW);
        }
        gb_sprite(106,66+wave(ms/16,3),28,28,gb_art_icon(4));
        break;
    case GB_PUNISH:
    case GB_THUNDER:
        gb_tint(0,50,240,180,GB_RGB(0x302352),fade+fade/2);
        storm(ms,top);
        if (s->effect == GB_PUNISH) {
            for (int i = 0; i < 14; ++i) {
                int x = 10+i*17, y = 58+(ms/14+i*17)%163;
                gb_line(x-3,y-3,x+3,y+3,RED);
                gb_line(x-3,y+3,x+3,y-3,RED);
            }
        }
        break;
    case GB_FROST:
        gb_tint(0,50,240,180,GB_RGB(0x79ceff),fade);
        for (int i = 0; i < 70; ++i) {
            int x = (i*79+223+ms/75+wave(i*19+ms/16,6))%244-2;
            int y = 53+(i*17+ms*(22+i%5*7)/1000)%172;
            if (i%5 == 0) twinkle(x,y,2,SNOW);
            else gb_rect(x,y,1+i%2,1+i%2,SNOW);
        }
        for (int j = 0; j < 11; ++j) {
            gb_rect(86+j*5,155,4,3,GB_RGB(0xabe4ff));
            gb_rect(87+j*5,156,1,4+(j*13)%7,SNOW);
        }
        gb_sprite(108,67,28,28,gb_art_icon(6));
        break;
    case GB_DROUGHT:
        gb_tint(0,50,240,180,GB_RGB(0xe66b2a),fade);
        for (int i = 0; i < 48; ++i) {
            int x = (i*97+ms*(51+i%4*11)/1000)%264;
            int y = 78+i*19%145+wave(i*19+ms/16,3);
            gb_rect(x-20,y,3+i%10,1,WARM);
            gb_rect(x-8,y-2,2,2,TAN);
        }
        glow(121,69,SUN);
        gb_sprite(107,55+wave(ms/24,2),28,28,gb_art_icon(13));
        break;
    case GB_HARVEST:
    case GB_HEAL:
    case GB_WISDOM: {
        bool heal = s->effect == GB_HEAL;
        bool field = s->effect == GB_HARVEST;
        uint16_t color = heal ? GB_RGB(0x71ffd3) : SUN;
        gb_tint(0,50,240,180,color,fade/2);
        for (int i = 0; i < 36; i++) {
            int x = field ? (fields[i%3].x + i*31%33 - 16) : 12 + i*77%216;
            int y = field ? fields[i%3].y : 220;
            int d = (i * 37 + ms/(10+i%4)) % (field ? 68 : 145);
            int u = x+wave(d*2+i,4), v = y-d;
            if (i%3 || !heal) twinkle(u,v,1+i%2,i%2 ? color : CREAM);
            else {
                gb_rect(u-3,v-1,7,3,SNOW);
                gb_rect(u-1,v-3,3,7,SNOW);
                twinkle(u,v,2,RED);
            }
        }
        gb_sprite(107,67+wave(ms/15,2),28,28,gb_art_icon(heal ? 11 : field ? 3 : 9));
        break;
    }
    case GB_TIME:
        gb_sprite(108,65+wave(ms/16,3),28,28,gb_art_icon(8));
        break;
    default:
        break;
    }
}

void gb_motion(const gb_session_t *s, int top)
{
    if (top + GB_ROWS <= 50 || top >= 230) return;
    const gb_world_t *w = &s->state.world;
    int era = gb_era(w);
    uint32_t now = s->now;
    if (era < 0) {
        for (int i = 0; i < 33; ++i) {
            int x = (i*113 + wave(i*19+now/49,4) + 240)%240;
            int y = 224-(i*27+now/(78+i%8*11))%174;
            gb_rect(x,y,i%3 ? 1 : 2,1,i%2 ? TAN : WARM);
        }
        return;
    }
    if (top <= 135) waterfall(now);
    if (top <= 118 || era == 4) landmark(era,now,top);
    if (top + GB_ROWS >= 90) trees(w);
    if (w->night) night(now,era,top);
    static const point_t flock[] = {{85,118},{102,132},{84,222}};
    for (int i = 0; i < 3; ++i) {
        unsigned a = now / 65 + 37*i;
        int x = flock[i].x + wave(a,4), y = flock[i].y + wave(a+32,2);
        int dir = wave(a+32,4) < 0 ? -1 : 1;
        int frame = (now/420+i)%3;
        gb_tint(x-5,y,11,1,INK,5);
        gb_sprite(x-8,y-10,GB_ART_SHEEP_W,GB_ART_SHEEP_H,gb_art_sheep(dir,frame));
    }
    point_t speaker = {0};
    if (top+GB_ROWS >= 88 && w->pop) {
        for (int i = 0; i < w->pop; i++)
            if (i != w->speaker) walker(s,i,false);
        speaker = walker(s,w->speaker,!w->verdict);
    }
    if (w->night) gb_tint(0,50,240,180,GB_RGB(0x111940),2);
    unsigned elapsed = now - s->effect_at;
    if (s->has_effect && elapsed < 3000) effects(s,top,elapsed);
    if (speaker.x) prayer(s,speaker);
}
