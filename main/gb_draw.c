#include "gb_draw.h"
#include "gb_font.inc"
#include "bsp_display_rounding.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The display worker owns this short-lived view of one RGB565 transfer.
static uint16_t *surface;
static int top;
static int lo(int a, int b) { return a < b ? a : b; }
static int hi(int a, int b) { return a > b ? a : b; }
static uint16_t *point(int x, int y) { return surface + (y - top)*GB_WIDTH + x; }
static bool intersects(int y, int h) { return y < top + GB_ROWS && y + h > top; }

void gb_pixel(int x, int y, uint16_t c)
{
    if ((unsigned)x < GB_WIDTH && (unsigned)(y - top) < GB_ROWS) *point(x, y) = c;
}

void gb_rect(int x, int y, int w, int h, uint16_t c)
{
    const int right = lo(GB_WIDTH, x+w), bottom = lo(top+GB_ROWS, y+h);
    x = hi(x, 0);
    if (x >= right) return;
    for (int j = hi(y, top); j < bottom; ++j) {
        uint16_t *dst = point(x, j);
        for (int i = x; i < right; ++i) *dst++ = c;
    }
}

void gb_line(int x, int y, int x2, int y2, uint16_t c)
{
    if (hi(y,y2) < top || lo(y,y2) >= top + GB_ROWS) return;
    int a = abs(x2-x), b = -abs(y2-y), err = a+b;
    for (;;) {
        gb_pixel(x,y,c);
        if (x==x2 && y==y2) break;
        int e = 2*err;
        if (e>=b) { err+=b; x+=x<x2 ? 1 : -1; }
        if (e<=a) { err+=a; y+=y<y2 ? 1 : -1; }
    }
}

void gb_sprite(int x, int y, int w, int h, const uint16_t *data)
{
    if (!intersects(y,h)) return;
    const int right = lo(x+w,GB_WIDTH);
    for (int j=hi(y,top); j<lo(y+h,top+GB_ROWS); ++j) {
        const uint16_t *row = data+(j-y)*w;
        for (int i=hi(x,0); i<right; ++i)
            if (row[i-x] != GB_ART_KEY) *point(i,j)=row[i-x];
    }
}

static inline uint16_t blend(uint16_t dest, uint16_t src, unsigned a)
{
    const unsigned b = 16-a;
    return (uint16_t)(((((src&0xf81fu)*a + (dest&0xf81fu)*b)>>4)&0xf81fu)
                  | ((((src&0x07e0u)*a + (dest&0x07e0u)*b)>>4)&0x07e0u));
}

void gb_tint(int x, int y, int w, int h, uint16_t c, unsigned a)
{
    if (a>=16) {gb_rect(x,y,w,h,c);return;}
    for (int j=hi(y,top); j<lo(y+h,top+GB_ROWS); ++j) {
        for (int i=hi(x,0); i<lo(x+w,GB_WIDTH); ++i) {
            uint16_t *dst=point(i,j);
            *dst=blend(*dst,c,a);
        }
    }
}

#define INK GB_RGB(0x162e3c)
#define GOLD GB_RGB(0xffce6b)
#define CREAM GB_RGB(0xfff4cf)
#define PARCHMENT GB_RGB(0xffeabc)
#define UMBER GB_RGB(0x583523)
#define COPPER GB_RGB(0x9c6038)
#define MINT GB_RGB(0x89f1c3)
#define RUST GB_RGB(0xa03129)
#define CORAL GB_RGB(0xff9d78)
#define TEAL GB_RGB(0x175842)
#define BORDER GB_RGB(0xbd9057)
#define DIM GB_RGB(0xb6d1ce)
#define MUTED GB_RGB(0x395766)
#define INSET GB_RGB(0x0f202d)

static void box(int x,int y,int w,int h,int r,uint16_t c)
{
    if (!intersects(y,h)) return;
    gb_rect(x,y+r,w,h-2*r,c);
    for (int i=0;i<r;i++) {
        int k=r-i;
        gb_rect(x+k,y+i,w-2*k,1,c);
        gb_rect(x+k,y+h-1-i,w-2*k,1,c);
    }
}

static void panel(int x,int y,int w,int h,uint16_t fill)
{
    box(x,y,w,h,6,INSET);
    box(x+1,y+1,w-2,h-2,5,BORDER);
    box(x+2,y+2,w-4,h-4,4,fill);
}

static unsigned decode(const char **text)
{
    const unsigned char *ptr=(const unsigned char *)*text;
    unsigned v=*ptr++;
    int n=0;
    if (v>=224 && v<240) {v &= 15; n=2;}
    else if (v>=192 && v<224) {v &= 31; n=1;}
    else if (v>=128) v='?';
    while (n--) {
        if ((*ptr&192)!=128) {v='?';break;}
        v=(v<<6)|(*ptr++&63);
    }
    *text=(const char *)ptr;
    return v;
}

static unsigned lookup(unsigned code)
{
    unsigned a=0,b=sizeof gb_codepoints / sizeof gb_codepoints[0];
    while (a<b) {
        unsigned k=(a+b)/2;
        if (gb_codepoints[k]==code) return k;
        if (gb_codepoints[k]<code) a=k+1;
        else b=k;
    }
    return '?'-32;
}

static int width(const char *s,int size)
{
    int w=0;
    while (*s) w+=decode(&s)<128 ? size/2 : size;
    return w;
}

// All labels, including dynamic names, use these checked-in source subsets.
// Each nibble is an alpha sample, never an independent full-screen layer.
static void label(int x,int y,int limit,int size,uint16_t c,const char *s)
{
    if (!intersects(y,size)) return;
    const uint8_t *atlas=size==12 ? gb_f12 : (size==14 ? gb_f14 : gb_f18);
    int end=lo(GB_WIDTH,x+limit);
    while (*s) {
        unsigned code=decode(&s);
        int n=code<128 ? size/2 : size;
        if (x+n>end) break;
        const uint8_t *glyph=atlas+lookup(code)*size*size/2;
        for (int j=hi(top-y,0);j<lo(size,top+GB_ROWS-y);j++) {
            for (int i=hi(-x,0);i<n;i++) {
                unsigned a=(glyph[(j*size+i)/2] >> (i%2?0:4)) & 15;
                if (a) {
                    uint16_t *dst=point(x+i,y+j);
                    *dst=a==15 ? c : blend(*dst,c,a);
                }
            }
        }
        x+=n;
    }
}

static void center(int x,int y,int limit,int size,uint16_t c,const char *s)
{
    label(x-lo(limit,width(s,size))/2,y,limit,size,c,s);
}

static void right(int x,int y,int limit,int size,uint16_t c,const char *s)
{
    label(x-lo(limit,width(s,size)),y,limit,size,c,s);
}

static void status_band(const gb_session_t *s)
{
    if (top>=50) return;
    const gb_world_t *w=&s->state.world;
    char line[48];
    panel(10,7,220,43,INK);
    snprintf(line,sizeof line,"%u年",(unsigned)w->year);
    label(19,12,51,12,CREAM,line);
    snprintf(line,sizeof line,"人%u",(unsigned)w->pop);
    label(71,12,28,12,CREAM,line);
    snprintf(line,sizeof line,"粮%u",(unsigned)w->grain);
    label(104,12,32,12,GOLD,line);
    snprintf(line,sizeof line,"心%u",(unsigned)w->heart);
    label(141,12,32,12,CORAL,line);
    if (s->battery>=0) snprintf(line,sizeof line,"%d%%",s->battery);
    else snprintf(line,sizeof line,"--");
    right(219,12,30,12,s->battery>=0 && s->battery<=15?CORAL:MINT,line);
    gb_rect(17,27,206,1,MUTED);
    label(18,31,56,14,GOLD,gb_era_name(gb_era(w)));
    gb_rect(80,36,44,5,MUTED);
    gb_rect(80,36,(int)(44*(w->tech%100)/100),5,w->freeze?CORAL:MINT);
    snprintf(line,sizeof line,"%u%%",(unsigned)(w->tech%100));
    label(129,32,26,12,CREAM,line);
    if (s->save_failed) snprintf(line,sizeof line,"存档异常");
    else if (w->freeze) snprintf(line,sizeof line,"停滞%u年",w->freeze);
    else if (w->boost) snprintf(line,sizeof line,"三倍%u年",w->boost);
    else snprintf(line,sizeof line,"%s+%d",s->state.automatic?"自动":"每年",gb_rate(w));
    right(221,32,63,12,s->save_failed || w->freeze ? CORAL:MINT,line);
}

static void spell_card(const gb_session_t *s)
{
    if (top+GB_ROWS<229) return;
    const gb_world_t *w=&s->state.world;
    const gb_person_t *u=&w->folk[w->speaker];
    static const unsigned icons[GB_SPELL_COUNT]={0,9,10,11,1,2,3,4,5,6,7,8,12};
    unsigned icon=icons[s->spell];
    if (s->spell==GB_TIME && w->night) icon=13;
    if (s->spell==GB_JUDGE && !w->verdict) icon=w->prayers>=w->quota?3:5;
    panel(9,227,222,84,INK);
    box(12,230,216,37,4,PARCHMENT);
    gb_sprite(13,230,36,36,gb_art_portrait(u->id,u->age,u->sick,false));
    char text[80];
    snprintf(text,sizeof text,"%s %u岁",u->name,u->age);
    label(53,233,101,12,COPPER,text);
    label(53,250,102,12,UMBER,gb_prayer(w));
    gb_rect(154,235,1,27,BORDER);
    snprintf(text,sizeof text,"祷告%u/%u",w->prayers,w->pop);
    center(191,233,68,12,w->prayers>=w->quota?TEAL:RUST,text);
    if (w->verdict) snprintf(text,sizeof text,"%s",w->verdict>0?"已赐福":"已降罚");
    else snprintf(text,sizeof text,"满%u人赐福",w->quota);
    center(191,250,68,12,UMBER,text);
    gb_sprite(19,274,28,28,gb_art_icon(icon));
    gb_rect(51,273,1,28,MUTED);
    label(58,271,118,14,(icon==5 || icon==10 || (icon>=6&&icon<=7) || icon==12)?CORAL:GOLD,
          gb_spell_name(w,s->spell));
    snprintf(text,sizeof text,"%u/%u",(unsigned)s->spell+1,GB_SPELL_COUNT);
    right(217,272,39,12,DIM,text);
    label(58,290,159,12,gb_visible_note(s)?MINT:CREAM,gb_visible_note(s)?s->note:gb_spell_hint(w,s->spell));
}

static void person_page(const gb_session_t *s)
{
    const gb_world_t *w=&s->state.world;
    bool gone=s->page==GB_ANCESTORS;
    int count=gone?w->gone_count:w->pop;
    const gb_person_t *list=gone?w->gone:w->folk;
    if (!count) {center(120,146,194,14,UMBER,"本纪还没有人离世");return;}
    char str[96];
    for (int i=0;i<count;i++) {
        const gb_person_t *p=&list[i];
        int x=15+(i%4)*53,y=41+(i/4)*57;
        box(x,y,50,55,4,(unsigned)i==s->row?TEAL:GB_RGB(0xf1d699));
        gb_sprite(x+7,y+1,36,36,gb_art_portrait(p->id,p->age,p->sick,gone));
        snprintf(str,sizeof str,"%s%u",p->name,p->age);
        center(x+25,y+39,48,12,(unsigned)i==s->row?CREAM:p->sick?RUST:UMBER,str);
    }
    const gb_person_t *p=&list[s->row];
    gb_rect(18,215,204,1,BORDER);
    snprintf(str,sizeof str,"%s  第%u代  %s  %s",p->name,p->gen,gb_role(w,p),gone?"":p->sick?"患病":"健康");
    label(19,220,202,14,UMBER,str);
    if (gone) snprintf(str,sizeof str,"于第%u年离世 享年%u岁",(unsigned)p->end,p->age);
    else snprintf(str,sizeof str,"亲代 %s %s",p->parents[0].id?p->parents[0].name:"未记载",p->parents[1].name);
    label(19,242,202,12,COPPER,str);
    snprintf(str,sizeof str,"子女 %s %s %s",p->child_count?p->children[0].name:"暂无",p->children[1].name,p->children[2].name);
    label(19,261,202,12,COPPER,str);
}

static void book_page(const gb_session_t *s)
{
    const gb_world_t *w=&s->state.world;
    char line[100],msg[80];
    if (!w->log_count) { center(120,150,200,14,UMBER,"尚无记录");return; }
    snprintf(line,sizeof line,"出生%u  离世%u  传承%u代",(unsigned)w->born,(unsigned)w->dead,w->max_gen);
    center(120,49,202,12,COPPER,line);
    for (unsigned i=0;i<6;i++) {
        unsigned j=6*s->row+i;
        if (j>=w->log_count) break;
        const gb_event_t *e=&w->log[j];
        int y=72+34*(int)i;
        gb_event_text(e,msg,sizeof msg);
        snprintf(line,sizeof line,"%u年",(unsigned)e->year);
        box(17,y,50,26,3,TEAL);
        center(42,y+7,48,12,CREAM,line);
        label(73,y+7,149,12,UMBER,msg);
        gb_rect(17,y+29,206,1,GB_RGB(0xe3c18e));
    }
}

static void end_dialog(const gb_session_t *s)
{
    const gb_world_t *w=&s->state.world;
    char str[64];
    if (s->page==GB_CONFIRM) {
        gb_tint(0,0,240,320,INSET,9);
        panel(14,75,212,168,INK);
        gb_sprite(106,83,28,28,gb_art_icon(12));
        snprintf(str,sizeof str,"终结第%u纪？",(unsigned)w->serial);
        center(120,116,190,18,CORAL,str);
        center(120,144,190,14,CREAM,"抹去居民和建筑");
        center(120,164,190,14,CREAM,"只留下旧纪元记录");
        box(28,198,85,28,4,s->row?MUTED:GOLD);
        box(127,198,85,28,4,s->row?CORAL:MUTED);
        center(70,205,80,14,s->row?CREAM:INK,"上 返回");
        center(169,205,80,14,s->row?INK:CREAM,"下 灭世");
    } else {
        gb_tint(0,0,240,320,INSET,7);
        panel(17,14,206,36,INK);
        snprintf(str,sizeof str,"第%u纪 文明落幕",(unsigned)w->serial);
        center(120,22,192,18,GOLD,str);
        panel(14,222,212,82,INK);
        if (w->archive_count) {
            const gb_archive_t *a=&w->archive[0];
            snprintf(str,sizeof str,"%s  第%u年",gb_era_name(a->era),(unsigned)a->year);
            center(120,232,194,14,GOLD,str);
        }
        center(120,256,192,14,CREAM,"确定创世  长按查看旧纪元");
        center(120,279,192,12,s->save_failed?CORAL:MINT,
               s->save_failed?"存档异常":gb_visible_note(s)?s->note:"从四位先民重新开始");
    }
}

static void folio(const gb_session_t *s)
{
    static const char *const head[]={"","风车湾文明志","居民名册","先人名册","编年史","旧纪元","玩法说明"};
    gb_tint(0,0,240,320,INK,9);
    panel(8,8,224,304,PARCHMENT);
    box(11,11,218,27,4,INK);
    center(118,15,174,18,GOLD,head[s->page]);
    unsigned pages=gb_page_count(s);
    char str[80];
    if (pages>1) {
        snprintf(str,sizeof str,"%u/%u",s->row+1,pages);
        right(220,19,40,12,CREAM,str);
    }
    if (s->page==GB_MENU) {
        if (s->state.world.extinct) {
            gb_sprite(106,58,28,28,gb_art_icon(12));
            snprintf(str,sizeof str,"第%u纪 文明落幕",(unsigned)s->state.world.serial);
            center(120,98,196,18,RUST,str);
            center(120,130,196,14,UMBER,"回到废墟按确定创世");
            gb_rect(25,164,190,1,BORDER);
        }
        for (unsigned i=0;i<ITEM_COUNT;i++) {
            if (s->state.world.extinct && i<ITEM_ARCHIVE) continue;
            int y=43+(int)i*24;
            if (s->menu==i) box(16,y,208,23,3,TEAL);
            center(120,y+4,200,14,s->menu==i?CREAM:UMBER,gb_menu_item(s,i));
        }
    } else if (s->page==GB_LIVING || s->page==GB_ANCESTORS) person_page(s);
    else if (s->page==GB_BOOK) book_page(s);
    else if (s->page==GB_ARCHIVE) {
        if (!pages) center(120,144,204,14,UMBER,"本纪是第一个文明");
        else {
            const gb_archive_t *a=&s->state.world.archive[s->row];
            snprintf(str,sizeof str,"第%u纪  %s",(unsigned)a->serial,gb_era_name(a->era));
            center(120,65,204,18,UMBER,str);
            snprintf(str,sizeof str,"先民 %s",a->founder);
            center(120,105,204,14,COPPER,str);
            snprintf(str,sizeof str,"历时%u年  共%u人",(unsigned)a->year,(unsigned)a->total);
            center(120,139,204,14,UMBER,str);
            snprintf(str,sizeof str,"传承%u代  出生%u人",a->max_gen,(unsigned)a->born);
            center(120,169,204,14,UMBER,str);
            center(120,219,204,18,RUST,a->natural?"自然消亡":"神明灭世");
        }
    } else {
        static const char *const help[][7]={
            {"上下切换神迹","短按确定施放","双击确定流逝一年","长按确定开关文明志","自动演化每八秒一年","查阅名册时时间暂停","关机前可选立即存档"},
            {"半数祷告可以赐福","智慧之光使进度加快三倍","天罚停滞五年，人仍衰老","治愈之泉护佑三年","流星雨解冻，降雨解旱","灭世后仅保留旧纪元","创世会从原始部落重来"}
        };
        for (int i=0;i<7;i++)center(120,56+i*32,206,14,UMBER,help[s->row][i]);
    }
    gb_rect(18,285,204,1,BORDER);
    center(120,290,210,12,COPPER,s->page==GB_MENU?"上下选择  确定进入  长按返回":"上下翻阅  确定返回  长按回家");
}

void gb_draw(const gb_session_t *s,int y,uint16_t *out)
{
    if (!s || !out || y<0 || y>GB_HEIGHT-GB_ROWS) return;
    top=y;surface=out;
    const gb_world_t *w=&s->state.world;
    memcpy(out,gb_art_scene(gb_era(w))+y*GB_WIDTH,GB_ROWS*GB_WIDTH*sizeof *out);
    if (s->page!=GB_LAND && s->page!=GB_CONFIRM) folio(s);
    else {
        gb_motion(s, top);
        if (w->extinct || s->page==GB_CONFIRM) end_dialog(s);
        else {status_band(s);spell_card(s);}
    }
    for (int j=y;j<y+GB_ROWS;j++) {
        int32_t x1,x2;
        if (bsp_display_rounded_row_span(j,GB_WIDTH,GB_HEIGHT,30,&x1,&x2)) {
            gb_rect(0,j,x1,1,0);gb_rect(x2+1,j,GB_WIDTH-x2-1,1,0);
        }
    }
    surface=NULL;
}
