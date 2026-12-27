#include "screen.h"
#include "art.h"
#include "candies.h"
#include "powers_art.h"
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

void sprite(const uint16_t* src, const uint8_t* alpha, int x, int y,
            int side, int flash, bool clip, bool flip=false) {
    if (side < 1) return;
    const int delta = (32<<10)/side;
    for (int j=0, sy=delta/2; j<side; ++j, sy+=delta) {
        const int py = y+j-side/2;
        if (clip ? unsigned(py-10)>=252 : unsigned(py)>=H) continue;
        const int row = (sy>>10)*32;
        for (int i=0, sx=delta/2; i<side; ++i, sx+=delta) {
            const int px = x+i-side/2;
            const int p = row+(flip ? 31-(sx>>10) : (sx>>10));
            if (unsigned(px)>=W || alpha[p]<5) continue;
            const uint16_t c = flash ? mix(src[p],white,flash) : src[p];
            auto& dst = fb[py*W+px];
            dst = alpha[p]>250 ? c : mix(dst,c,alpha[p]);
        }
    }
}

void candy(int id, int x, int y, int side=32, int flash=0, bool clip=false, int power=0,
           bool flip=false) {
    if (power<=3 && unsigned(id-1)<6)
        sprite(candies[id-1],opacity[id-1],x,y,side,flash,clip);
    if (power) {
        const int badge = power==5 ? 9 : power==4 ? 2+(id?id:1) : power-1;
        sprite(powerPixels[badge],powerAlpha[badge],x,y,side,flash,clip,flip);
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

// Animation time runs from 0 to 256. The assembly resolver supplies every
// source and destination, including chain reactions and Prism conversions.
int limit(int v, int low, int high) { return v<low ? low : v>high ? high : v; }
constexpr uint16_t glow[] = {white, rgb(0xff5888), gold, rgb(0x34efff),
                              rgb(0xadff55), rgb(0xf688ff), rgb(0xffa739)};

void beam(int x, int y, int t, bool vertical, uint16_t color) {
    if (t<=0 || t>=224) return;
    int length = t*3, width = t<120 ? 5 : 1+(224-t)/25;
    int p = vertical ? y : x;
    int lo = limit(p-length,10,298);
    int hi = limit(p+length,10,vertical ? 261 : 297);
    for (int d=-width; d<=width; ++d) {
        uint16_t c = (d==0 || d==1) ? white : d==width || d==-width ? pink : color;
        if (vertical) box(x+d,lo,1,hi-lo+1,0,c);
        else span(lo,y+d,hi-lo+1,c);
    }
    for (int dir=-1; dir<=1; dir+=2) {
        int q = p+length*dir;
        if (q>12 && q<(vertical ? 259 : 295))
            shine(vertical ? x : q, vertical ? q : y, 9, white);
        // Moving chevrons keep showing direction once the front has passed.
        for (int d=10+(t%36); d<length && d<288 && t<165; d+=36) {
            int head = p+d*dir;
            if (head<18 || head>(vertical ? 253 : 289)) continue;
            for (int j=-6; j<=6; ++j) {
                int a = head-dir*(j<0?-j:j);
                if (vertical) box(x+j,a-1,1,3,0,white);
                else span(a-1,y+j,3,white);
            }
        }
    }
}

// A sugar ring drawn in octants, without trigonometry or a scratch buffer.
void ring(int x, int y, int r, int w, uint16_t color) {
    auto dot = [&](int u, int v) {
        if (unsigned(u-10)<288 && unsigned(v-10)<252)
            box(u-w/2,v-w/2,w,w,1,color);
    };
    int d = 1-r;
    for (int i=0; i<=r; ++i) {
        for (int dir=-1; dir<=1; dir+=2) {
            dot(x+i,y+dir*r); dot(x-i,y+dir*r);
            dot(x+r,y+dir*i); dot(x-r,y+dir*i);
        }
        if (d>=0) d -= 2*--r;
        d += 2*i+3;
    }
}

void burst(int x, int y, int t, int size, uint16_t color) {
    if (t<=0 || t>=220) return;
    const int radius = size*t*(440-t)/(220*220);
    if (t<176 && size>=54) {
        ring(x,y,radius,t<116 ? 5 : 3,pink);
        ring(x,y,radius-1,t<116 ? 3 : 1,gold);
        ring(x,y,radius*3/4,1,cream);
    }
    static constexpr int arc[] = {16,15,11,6,0,-6,-11,-15,-16,-15,-11,-6,0,6,11,15};
    for (int i=0; i<16; ++i) {
        int r = size*t/(i%2 ? 205 : 165);
        int u = x+r*arc[i]/16, v = y+r*arc[(i+4)%16]/16;
        if (unsigned(u-10)>=288 || unsigned(v-10)>=252) continue;
        shine(u,v,(220-t)/26+1,i%2 ? color : cream);
    }
    if (t<116) shine(x,y,18-t/7,white);
}

void swim(const Game& g, int src, int dst, int t) {
    int phase = limit((t-22)*256/151,0,256);
    if (!phase || t>213) return;
    const int x = tileX(src), y = tileY(src);
    const int dx = tileX(dst)-x, dy = tileY(dst)-y;
    const int bend = (y+tileY(dst)>272 ? -1 : 1)*(26+dst%3*12);
    const int id = g.tiles[src] ? g.tiles[src] : 3;
    for (int j=8; j>=0; --j) {
        int p = phase-j*8;
        if (p<0) continue;
        int u = x+dx*p/256;
        int v = limit(y+dy*p/256+bend*p*(256-p)/16384,23,249);
        if (j) shine(u,v,5-j/2,j%2 ? glow[id] : white);
        else {
            candy(id,u,v,t>173 ? (214-t)*32/41 : 32,0,true,4,dx<0);
            if ((g.combo==14 || g.combo==34) && t<174) {
                int badge = g.combo==34 ? 2 : (g.power[g.from]==2 || g.power[g.to]==2);
                sprite(powerPixels[badge],powerAlpha[badge],u+(dx<0?7:-7),v-7,19,0,true);
            }
        }
    }
}

void fireworks(const Game& g, int t) {
    int cx = tileX(g.to), cy = tileY(g.to);
    if (g.combo==11 || g.combo==13) {
        int spread = g.combo==13 ? 36 : 0;
        for (int d=-spread; d<=spread; d+=36) {
            if (unsigned(cx+d-10)<288) beam(cx+d,cy,t-12,true,mint);
            if (unsigned(cy+d-10)<252) beam(cx,cy+d,t-12,false,gold);
        }
    }
    if (g.combo==33) burst(cx,cy,t,104,gold);
    if (g.combo==55) {
        for (int i=0; i<7; ++i) beam(cx,28+i*36,t-i*9,false,glow[1+i%6]);
    }
    for (unsigned i=0; i<56; ++i) {
        if (!g.fired[i]) continue;
        const int x = tileX(i), y = tileY(i);
        const int id = g.tiles[i];
        const bool pair = g.combo && (i==g.to || i==g.from);
        // A Prism fires its original partner along with the converted candies.
        if (pair && g.fired[i]!=5 && g.combo!=15 && g.combo!=35) continue;
        int p = t;
        if (g.combo==15 || g.combo==35 || g.combo==45)
            p -= 52+(i%5)*9;
        if (g.target[i]) p = (t-160)*3;
        switch (g.fired[i]) {
            case 1: case 2: beam(x,y,p,g.fired[i]==2,glow[id]); break;
            case 3: burst(x,y,p,59,glow[id]); break;
            case 5:
                if (g.combo==55) break;
                // Send a trail of moving rainbow sparks to each affected candy.
                for (int j=0; j<56; ++j) if (g.marked[j]) {
                    for (int k=0; k<4; ++k) {
                        const int d = t*2-20*k;
                        if (d<0 || d>256) continue;
                        shine(x+(tileX(j)-x)*d/256,y+(tileY(j)-y)*d/256,
                              5-k,k ? glow[1+(j+k)%6] : white);
                    }
                }
                break;
        }
    }
    for (int i=0; i<56; ++i) if (g.target[i]) {
        swim(g,g.target[i]-1,i,t);
        if (t>164) {
            const int x = tileX(i), y = tileY(i), p = (t-164)*3;
            if (g.combo==14 && g.fired[i]!=1 && g.fired[i]!=2)
                beam(x,y,p,g.power[g.from]==2 || g.power[g.to]==2,mint);
            else if (g.combo==34 && g.fired[i]!=3) burst(x,y,p,59,gold);
            else shine(x,y,1+(256-t)/7,white);
        }
    }
}

void tiles(const Game& g, const Screen& ui, uint32_t now) {
    int t = g.duration ? int((now-ui.phaseStart)*256/g.duration) : 0;
    if (t>256) t=256;
    int ease = (t*t*(768-2*t))>>16;
    bool hint = g.phase==Phase::Ready && ui.selected<0 && (now-ui.lastInput)>=6500;
    const int beat = (now/45)%20;
    const int pulse = beat < 10 ? beat : 19-beat;
    for (unsigned i=0; i<56; ++i) {
        int x = tileX(i), y = tileY(i), side = 32, flash = 0;
        int power = g.power[i];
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
        } else if (g.phase==Phase::Clear && g.born[i]) {
            if (t>95) power = g.born[i];
            side = 32+limit(8-(t>135?t-135:135-t)/10,0,8);
            flash = limit(210-(t>95?t-95:95-t)*3,0,210);
            burst(x,y,t-48,34,gold);
        } else if (g.phase==Phase::Clear && g.marked[i]) {
            if (g.fired[i] && t>20) power = g.fired[i];
            int p = g.target[i] ? limit((t-151)*256/105,0,256) : t;
            side = p<70 ? 32+p/13 : 37*(256-p)/186;
            flash = p<70 ? p*2 : 130;
        } else if ((g.phase==Phase::Fall || g.phase==Phase::Mix) && g.drop[i]) {
            // Accelerate to the landing, followed by a small rebound.
            if (t<200) y -= (36*g.drop[i])*(40000-t*t)/40000;
            else y -= ((t-200)*(256-t))/210;
        }
        candy(g.tiles[i],x,y,side,flash,true,power);
    }
    if (g.phase==Phase::Clear && g.special) fireworks(g,t);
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
        if (g.phase==Phase::Clear && t>(g.target[i] ? 172 : 50)) {
            int d=t/13;
            shine(x-d,y-d,4,cream);
            shine(x+d,y-d/2,3,gold);
            shine(x-d/2,y+d,2,mint);
        }
    }
    if (!g.cleared || (g.special && g.phase==Phase::Clear && t<176)) return;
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

void guide() {
    box(10,7,460,264,22,plum);
    box(10,3,460,264,22,cream);
    box(13,6,454,258,20,grape);
    box(16,9,448,252,18,rgb(0x43246e));
    text(240,25,"HOW TO PLAY",normal,gold);
    text(240,46,"SWIPE OR TAP NEIGHBORS. MATCH 3 TO SCORE.",small,white);
    struct Card { int color,power; const char *name,*action; };
    static constexpr Card cards[] = {
        {1,2,"LINE OF 4 / BEAM","FIRES ACROSS IT"},
        {4,3,"T OR L / NOVA","BLASTS 3 X 3"},
        {3,4,"SQUARE / FIN","HUNTS A CANDY"},
        {0,5,"LINE OF 5+ / PRISM","CLEARS ONE COLOR"},
    };
    for (int i=0; i<4; ++i) {
        const Card& card = cards[i];
        const int x = i%2 ? 243 : 24, y = 60+47*(i/2);
        box(x,y,213,43,9,rgb(0x2b1551));
        candy(card.color,x+21,y+22,32,0,false,card.power);
        text(x+123,y+12,card.name,small,mint);
        text(x+123,y+31,card.action,small,white);
    }
    text(240,163,"MATCH A POWER OR SWAP TWO FOR A COMBO.",small,cream);
    text(240,181,"SWAP A FIN OR PRISM WITH ANY CANDY.",small,cream);
    button(240,216,178,"GOT IT");
    text(240,251,"REACH YOUR GOAL IN 18 MOVES",small,gold);
}

void dialog(const Game& g, const Screen& ui, uint32_t now) {
    for (int p=0; p<W*H; ++p) fb[p]=mix(fb[p],rgb(0x1b0f3e),155);
    if (ui.page==Page::Guide) return guide();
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
    const char* title = pause ? "PAUSED" :
                        win ? (g.level==Levels ? "ALL CLEAR!" : "LEVEL CLEAR!") : "OUT OF MOVES";
    text(240,45,title,big,gold);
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
