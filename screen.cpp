#include "screen.h"
#include "art.h"
#include "candies.h"
#include <stdio.h>
#include <string.h>

namespace {
constexpr int W = 480, H = 272, CX = 392;
uint16_t* fb;

constexpr uint16_t rgb(unsigned hex) {
    return ((hex >> 8) & 0xf800) | ((hex >> 5) & 0x7e0) | ((hex >> 3) & 31);
}
constexpr uint16_t cream = rgb(0xfff4dd), white = 0xffff, plum = rgb(0x381452);
constexpr uint16_t pink = rgb(0xe22572), gold = rgb(0xffdc66), lilac = rgb(0xe0c5ff);
constexpr uint16_t mint = rgb(0x63ffd8), grape = rgb(0x7040aa);

uint16_t mix(uint16_t a, uint16_t b, unsigned alpha) {
    const uint32_t x = (a | (uint32_t(a)<<16)) & 0x07e0f81f;
    const uint32_t y = (b | (uint32_t(b)<<16)) & 0x07e0f81f;
    const uint32_t v = (x + (((y-x)*((alpha+4)>>3))>>5)) & 0x07e0f81f;
    return uint16_t(v | (v>>16));
}

void backdrop(const uint8_t* p, const uint16_t* palette) {
    uint16_t* dst = fb;
    while (dst < fb+W*H) {
        const int packet = *p++;
        int n = (packet & 127)+1;
        if (packet & 128) {
            const uint16_t color = palette[*p++];
            while (n--) *dst++ = color;
        } else {
            while (n--) *dst++ = palette[*p++];
        }
    }
}

void span(int x, int y, int w, uint16_t color) {
    if (unsigned(y) >= H) return;
    if (x < 0) { w += x; x = 0; }
    if (x+w > W) w = W-x;
    if (w <= 0) return;
    auto dst = fb+y*W+x;
    while (w--) *dst++ = color;
}

void box(int x, int y, int w, int h, int r, uint16_t color) {
    if (w <= 0 || h <= 0) return;
    if (r*2 > w) r = w/2;
    if (r*2 > h) r = h/2;
    for (int i=0; i<h; ++i) {
        const int dy = i<r ? r-i-1 : (i>=h-r ? i-h+r : 0);
        int inset = 0;
        while (dy*dy + (r-inset)*(r-inset) > r*r) ++inset;
        span(x+inset,y+i,w-2*inset,color);
    }
}

struct Font {
    const uint16_t* offsets;
    const uint8_t* widths;
    const uint8_t* pixels;
    int size;
};
constexpr Font small{glyph14Offsets, glyph14Widths, glyph14Pixels, 14};
constexpr Font normal{glyph19Offsets, glyph19Widths, glyph19Pixels, 19};
constexpr Font big{glyph28Offsets, glyph28Widths, glyph28Pixels, 28};

int glyph(char c) {
    static constexpr char alphabet[] = " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ?!+./-";
    const char* found = strchr(alphabet, c);
    return found ? int(found-alphabet) : 0;
}

void text(int cx, int cy, const char* str, const Font& font, uint16_t color) {
    int width = 0;
    for (auto s=str; *s; ++s) width += font.widths[glyph(*s)];
    int x = cx-width/2;
    int y = cy-(font.size*2/3)-1;
    for (; *str; ++str) {
        const int id = glyph(*str);
        const uint8_t* mask = font.pixels+font.offsets[id];
        const int w = font.widths[id];
        for (int j=0; j<font.size+4; ++j) {
            for (int i=0; i<w; ++i) {
                uint8_t alpha = *mask++;
                if (alpha < 5 || unsigned(x+i)>=W || unsigned(y+j)>=H) continue;
                auto& dst = fb[(y+j)*W+x+i];
                dst = mix(dst,color,alpha);
            }
        }
        x += w;
    }
}

void number(int x, int y, const char* format, unsigned n, const Font& font, uint16_t c) {
    char s[28];
    snprintf(s, sizeof s, format, n);
    text(x,y,s,font,c);
}

void candy(int id, int x, int y, int side=32, int flash=0, bool clip=false) {
    if (side < 1 || unsigned(id-1)>=6) return;
    const auto src = candies[id-1];
    const auto alpha = opacity[id-1];
    const int delta = (32<<10)/side;
    for (int j=0, sy=delta/2; j<side; ++j, sy+=delta) {
        const int py = y+j-side/2;
        if (clip ? unsigned(py-10)>=252 : unsigned(py)>=H) continue;
        const int row = (sy>>10)*32;
        for (int i=0, sx=delta/2; i<side; ++i, sx+=delta) {
            const int px = x+i-side/2;
            const int p = row+(sx>>10);
            if (unsigned(px)>=W || alpha[p]<5) continue;
            const uint16_t c = flash ? mix(src[p],white,flash) : src[p];
            auto& dst = fb[py*W+px];
            dst = alpha[p]>250 ? c : mix(dst,c,alpha[p]);
        }
    }
}

void shine(int x, int y, int r, uint16_t c) {
    for (int i=-r; i<=r; ++i) {
        int half = i==0 ? r : (r-(i<0 ? -i : i))/3;
        span(x-half,y+i,1+2*half,c);
    }
}

void button(int cx, int cy, int w, const char* label, bool primary=true) {
    int x = cx-w/2;
    box(x-1,cy-22,w+2,50,21,plum);
    box(x,cy-23,w,47,20,cream);
    box(x+2,cy-21,w-4,43,18,primary ? rgb(0x05757e) : rgb(0x492475));
    box(x+2,cy-21,w-4,38,17,primary ? rgb(0x31e9bd) : grape);
    box(x+8,cy-19,w-16,12,6,primary ? rgb(0x6cf8d3) : rgb(0x9461ce));
    if (label) text(cx,cy-1,label,normal,primary ? plum : white);
}

void audioIcon(int x, int y, const Screen& ui) {
    button(x,y,46,nullptr,false);
    box(x-11,y-5,6,9,1,cream);
    for (int i=0; i<7; ++i) box(x-6+i,y-5-i,1,9+2*i,0,cream);
    if (ui.muted || !ui.audio) {
        for (int i=-3; i<=3; ++i) {
            span(x+7+i,y+i,3,cream);
            span(x+7-i,y+i,3,cream);
        }
    } else {
        for (int i=-7; i<=7; ++i) {
            if (i>=-4 && i<=4) span(x+4-i*i/12,y+i-1,2,cream);
            span(x+9-i*i/15,y+i-1,2,cream);
        }
    }
}

void titlePage(const Screen& ui, uint32_t now) {
    backdrop(titleData,titleColors);
    const int beat = (now/65)%24;
    const int lift = (beat<12 ? beat : 23-beat)/2;
    candy(1,83,74-lift,36);
    candy(2,398,82+lift,36);
    candy(3,108,117+lift,26);
    candy(4,389,158-lift,26);
    shine(96,31,3+lift,white);
    shine(359,20,7-lift,cream);
    button(30,30,46,"?",false);
    audioIcon(450,30,ui);
    button(240,196,178,"PLAY");
    box(176,227,128,34,16,plum);
    number(240,243,"LEVEL %02u",ui.level,normal,cream);
    if (ui.level>1 || ui.level<ui.unlocked) {
        for (int dir=-1; dir<=1; dir+=2) {
            if ((dir<0 && ui.level==1) || (dir>0 && ui.level==ui.unlocked)) continue;
            const int x = 240+dir*123;
            button(x,196,46,nullptr,false);
            for (int i=-8; i<=8; ++i)
                span(x-2+dir*(4-(i>0?i:-i)),195+i,5,white);
        }
    }
}

void stats(const Game& g, const Screen& ui) {
    number(CX,23,"LEVEL %02u",g.level,normal,white);
    text(CX,55,"SCORE",small,lilac);
    number(CX,79,"%u",g.score,big,white);
    const int filled = g.score>=g.goal ? 121 : 121*g.score/g.goal;
    box(332,102,filled,8,4,mint);
    if (filled>6) box(334,103,filled-4,2,1,white);
    number(CX,130,"GOAL  %u",g.goal,small,gold);
    text(369,167,"MOVES",small,plum);
    number(433,166,"%u",g.moves,normal,g.moves<=3 ? pink : plum);
    audioIcon(339,235,ui);
    button(392,235,46,"?",false);
    button(445,235,46,nullptr,false);
    box(437,225,6,18,2,cream);
    box(447,225,6,18,2,cream);
}

int tileX(int i) { return 28+(i%8)*36; }
int tileY(int i) { return 28+(i/8)*36; }

void tiles(const Game& g, const Screen& ui, uint32_t now) {
    int t = g.duration ? int((now-ui.phaseStart)*256/g.duration) : 0;
    if (t>256) t=256;
    int ease = (t*t*(768-2*t))>>16;
    bool hint = g.phase==Phase::Ready && ui.selected<0 && (now-ui.lastInput)>=6500;
    const int beat = (now/45)%20;
    const int pulse = beat < 10 ? beat : 19-beat;
    for (unsigned i=0; i<56; ++i) {
        int x = tileX(i), y = tileY(i), side = 32, flash = 0;
        if (g.phase==Phase::Ready && (int(i)==ui.selected || (hint && (i==g.hintA || i==g.hintB)))) {
            const bool chosen = ui.selected>=0;
            box(x-18,y-18,36,36,7,chosen ? gold : mix(grape,mint,90+18*pulse));
            box(x-15,y-15,30,30,5,chosen ? rgb(0x923c67) : plum);
            side = chosen ? 30 : 28+pulse/2;
        } else if (g.phase==Phase::Swap || g.phase==Phase::Reject) {
            if (i==g.from || i==g.to) {
                int other = i==g.from ? g.to : g.from;
                x += (tileX(other)-x)*ease/256;
                y += (tileY(other)-y)*ease/256;
            }
        } else if (g.phase==Phase::Clear && g.marked[i]) {
            side = t<70 ? 32+t/13 : 37*(256-t)/186;
            flash = t<70 ? t*2 : 130;
        } else if ((g.phase==Phase::Fall || g.phase==Phase::Mix) && g.drop[i]) {
            // Accelerate to the landing, followed by a small rebound.
            if (t<200) y -= (36*g.drop[i])*(40000-t*t)/40000;
            else y -= ((t-200)*(256-t))/210;
        }
        candy(g.tiles[i],x,y,side,flash,true);
    }
    if (g.phase==Phase::Mix && g.score) {
        box(71,115,166,42,16,plum);
        text(154,136,"REMIX!",normal,mint);
    }
    if (g.phase!=Phase::Clear && g.phase!=Phase::Fall) return;
    int sumX=0, sumY=0;
    for (unsigned i=0; i<56; ++i) if (g.marked[i]) {
        int x=tileX(i), y=tileY(i);
        sumX += x;
        sumY += y;
        if (g.phase==Phase::Clear && t>50) {
            int d=t/13;
            shine(x-d,y-d,4,cream);
            shine(x+d,y-d/2,3,gold);
            shine(x-d/2,y+d,2,mint);
        }
    }
    if (!g.cleared) return;
    int x=sumX/int(g.cleared), y=sumY/int(g.cleared);
    int rise = g.phase==Phase::Clear ? t/18 : 14+t/18;
    char award[24];
    if (g.chain>1) snprintf(award,sizeof award,"+%u  X%u",g.award,g.chain>5 ? 5 : g.chain);
    else snprintf(award,sizeof award,"+%u",g.award);
    int w = g.chain>1 ? 118 : 72;
    x = x<w/2+8 ? w/2+8 : x>300-w/2 ? 300-w/2 : x;
    y = y>rise+24 ? y-rise : 24;
    box(x-w/2,y-14,w,28,11,plum);
    text(x,y,award,normal,g.special ? mint : gold);
}

void dialog(const Game& g, const Screen& ui, uint32_t now) {
    for (int p=0; p<W*H; ++p) fb[p]=mix(fb[p],rgb(0x1b0f3e),155);
    const bool guide = ui.page==Page::Guide;
    const bool pause = ui.page==Page::Pause;
    const bool win = ui.page==Page::Result && g.phase==Phase::Won;
    if (win) {
        for (int j=0; j<44; ++j) {
            const int x=(j*173+12)%W, y=(now/(5+j%4)+j*51)%H;
            box(x,y,4+(j%2)*4,8-(j%2)*4,1,j%3==0?gold:(j%3==1?pink:mint));
        }
    }
    box(54,16,372,246,26,plum);
    box(54,12,372,245,26,cream);
    box(57,15,366,239,24,grape);
    box(60,18,360,232,22,rgb(0x43246e));
    const char* title = guide ? "HOW TO PLAY" : pause ? "PAUSED" :
                        win ? (g.level==Levels ? "ALL CLEAR!" : "LEVEL CLEAR!") : "OUT OF MOVES";
    text(240,45,title,big,gold);
    if (guide) {
        text(240,77,"SWIPE OR TAP TWO NEIGHBORS",small,white);
        text(240,102,"MATCH 3 TO SCORE",small,cream);
        text(240,125,"4 CLEARS A LINE",small,mint);
        text(240,148,"5+ CLEARS THAT COLOR",small,mint);
        text(240,173,"REACH THE GOAL IN 18 MOVES",small,cream);
        button(240,216,178,"GOT IT");
        return;
    }
    candy(win ? 2 : 1,112,101,43);
    candy(win ? 2 : 1,368,101,43);
    number(240,83,"LEVEL %02u",g.level,small,lilac);
    number(240,111,"SCORE  %u",g.score,normal,white);
    number(240,137,"BEST  %u",ui.best,small,mint);
    if (pause) {
        button(240,177,228,"RESUME");
        button(161,227,146,"RETRY",false);
        button(319,227,146,"HOME",false);
    } else {
        button(240,177,228,win && g.level<Levels ? "NEXT LEVEL" : "REPLAY");
        button(240,227,156,"HOME",false);
    }
}
}  // namespace

void render(uint16_t* pixels, const Game& game, const Screen& screen, uint32_t now) {
    fb = pixels;
    if (screen.page==Page::Title || screen.page==Page::Guide) {
        titlePage(screen,now);
    } else {
        backdrop(fieldData,fieldColors);
        tiles(game,screen,now);
        stats(game,screen);
    }
    if (screen.page!=Page::Title && screen.page!=Page::Play) dialog(game,screen,now);
}
