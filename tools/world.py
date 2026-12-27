"""Generate the three route paintings, level markers and board pieces with Pillow."""
from math import pi, sin, cos
from random import Random
from PIL import Image, ImageDraw

import art as a
from art import S, box, line, oval, roundbox, gradient, array


def polygon(points, fill):
    a.draw.polygon([box(x, y) for x, y in points], fill)


def star(x, y, r, fill, points=4):
    polygon([(x+sin(pi*i/points)*r*(.36 if i%2 else 1),
              y-cos(pi*i/points)*r*(.36 if i%2 else 1)) for i in range(2*points)], fill)


def ribbon(points, width, col):
    # Smooth curve through each knot, with rounded joins.
    ps = [points[0]]+points+[points[-1]]
    curve = []
    for i in range(len(ps)-3):
        for j in range(24):
            t = j/24
            curve.append(tuple(q + .5*t*(r-p+t*(2*p-5*q+4*r-s+t*(3*(q-r)+s-p)))
                               for p,q,r,s in zip(*ps[i:i+4])))
    a.draw.line([box(*p) for p in curve+[points[-1]]], col, round(width*S), joint="curve")


def stripe(x, y, w, h, color):
    roundbox(x,y,w,h,w/2,"#733076")
    roundbox(x+1,y+1,w-2,h,w/2-1,"#fff6d4")
    for yy in range(y+4,y+h-9,11):
        polygon([(x+1,yy+5), (x+w-1,yy), (x+w-1,yy+5), (x+1,yy+10)], color)


def cake(x, y, w, theme):
    # Decorative tapered towers with a rolled wafer flag and dripping icing.
    shade, crust, glaze = [("#ae3874","#ff86a8","#fff4d4"),
                           ("#642950","#c47047","#ffe1ac"),
                           ("#603998","#9c87ff","#acffef")][theme]
    line([(x,y-54),(x,y-24)],"#63336b",2)
    polygon([(x,y-55), (x+19,y-49), (x,y-43)],"#ff386e")
    roundbox(x-w/2,y,w,74,4,shade)
    roundbox(x-w/2+1,y+2,w*.77,74,4,crust)
    for side in (-1,1):
        roundbox(x+side*w*.22-3,y+11,6,14,3,shade)
        roundbox(x+side*w*.22-2,y+12,4,10,2,"#ffdf79")
    polygon([(x-w*.68,y),(x,y-36),(x+w*.68,y)],shade)
    polygon([(x-w*.58,y),(x,y-34),(x+w*.22,y)],"#ff5791")
    line([(x-3,y-21),(x-9,y-8)],"#ffbacc",2)
    for j in range(6):
        oval(x+w*(j-2.5)/4.5,y,w*.13,4+j%3,glaze)
    oval(x,y-35,4,4,"#ffdf7e")


def mountain(x, y, w, main, light, snow):
    polygon([(x-w,y+115),(x,y),(x+w,y+115)],main)
    polygon([(x-w,y+115),(x,y),(x-w*.15,y+90)],light)
    polygon([(x-w*.38,y+44),(x,y),(x+w*.4,y+46),(x+w*.09,y+32),
             (x-w*.06,y+44),(x-w*.14,y+30)],snow)


def foreground(x, y, r, crust, glaze, rand):
    oval(x,y,r,r,"#643265")
    oval(x,y+3,r-1,r-1,crust)
    for step in range(-68,69,9):
        theta=step*pi/180
        px, py = x+sin(theta)*(r-9),y-cos(theta)*(r-9)
        oval(px,py,12,12,glaze)
        line([(px-1.5,py),(px+1.5,py+rand.randrange(-3,4))],
             rand.choice(["#ff4584","#50cbdb","#ff9c3d","#ae6be8"]), 2)


def landscape(page):
    rand=Random(102+page)
    stops, hills, field, path_fill = [
        (["#42c4fd","#ffedcd","#ff9fbe"],["#d577cb","#fdafc5","#fffce0"],
         ["#dd437d","#fb7796","#fff5d7"],"#ffbd57"),
        (["#9a61dc","#ff9e81","#ffcf78"],["#a04c5c","#dc8456","#fff1bc"],
         ["#803445","#bb6544","#fff0bc"],"#f5a437"),
        (["#331673","#7f54dd","#eb90fe"],["#643cb7","#947af8","#bbffff"],
         ["#3477c8","#45c4df","#cefff4"],"#fc9fee"),
    ][page]
    a.art = gradient([(0,stops[0]),(90,stops[1]),(272,stops[2])],272*S,480*S)
    a.draw = ImageDraw.Draw(a.art,"RGBA")
    for _ in range(65):
        star(rand.randrange(480),rand.randrange(110),rand.choice([1,2,3,5]),"#fff5ea")
    if page==2:
        oval(118,32,20,20,"#fffacd")
        oval(126,26,18,18,"#5436b0")
    else:
        for x, y in [(18,68),(109,39),(321,60),(381,48),(480,64)]:
            for dx,dy,r in [(-22,6,10),(-9,0,15),(7,3,13),(19,7,9)]:
                oval(x+dx,y+dy,r,r,(255,248,222,176))
    for x,y,w in [(-4,44,47),(90,70,54),(188,48,60),(272,55,57),(391,46,41),(470,60,52)]:
        if page==2: mountain(x,y,w,*hills)
        else:
            roundbox(x-w/2,y,w,155,w/2,hills[0])
            roundbox(x-w/2+2,y+1,w*.8,155,w*.38,hills[1])
            oval(x-w*.21,y+9,w*.1,3,hills[2])
    for x,y,w in [(201,87,36),(282,93,30),(244,80,44)]:
        cake(x,y,w,page)
    for x,y,r in [(-20,176,75),(98,207,120),(268,219,114),(395,193,104),(510,179,86)]:
        oval(x,y,r,r,field[0])
        oval(x,y+3,r-1,r-1,field[1])
        for angle in range(-64,66,8):
            theta = angle*pi/180
            oval(x+(r-7)*sin(theta), y-(r-7)*cos(theta),10,11,field[2])
    roundbox(-2,158,484,180,0,field[1])
    for _ in range(68):
        x,y = rand.randrange(480),rand.randrange(116,246)
        oval(x,y,rand.choice([2,3,5]),1,(255,246,216,85))
    # Side scenery stays outside the ten level numbers.
    for x,y,r in [(19,81,24),(453,80,18),(-2,198,26),(478,200,24)]:
        stripe(x-5,y,10,113,"#ff7195")
        if page==1:
            roundbox(x-r,y-r,2*r,2*r,9,"#702c4d")
            for ix in (0,1):
                for iy in (0,1):
                    u,v = x-r+ix*r+1,y-r+iy*r+1
                    roundbox(u,v,r-2,r-2,4,"#aa563c")
                    line([(u+3,v+r-6),(u+3,v+4),(u+r-5,v+4)],"#e6945b",2)
        elif page==2:
            for theta in range(0,360,45):
                dx,dy = sin(theta*pi/180),cos(theta*pi/180)
                line([(x,y),(x+r*dx,y+r*dy)],"#62eaf4",6)
                line([(x,y),(x+r*dx,y+r*dy)],"#ffffff",2)
                oval(x+r*dx,y+r*dy,3,3,"#bffbff")
            oval(x,y,6,6,"#fff2a9")
        else:
            a.sucker(x,y,r,10,"#fb437e","#a82472")
    for x,y,r in [(-23,304,94),(92,367,114),(226,331,104),(364,372,120),(505,315,103)]:
        foreground(x,y,r,field[0],field[2],rand)
    route(path_fill)


def route(path_fill):
    # Catmull-Rom centerline, cream edges and licorice shadow.
    route = [(80,108),(160,78),(240,108),(320,78),(400,108),
             (416,148),(400,188),(320,218),(240,188),(160,218),(80,188)]
    ribbon([(x,y+3) for x,y in route],21,"#772b62")
    ribbon(route,20,"#99386f")
    ribbon(route,17,"#fff9db")
    ribbon(route,12,path_fill)
    for x,y in [(120,86),(201,92),(278,93),(360,86),(416,148),
                (360,211),(280,203),(200,202),(120,210)]:
        oval(x,y,3.1,3.1,"#fff6c8")


def cherry():
    line([(9,19),(13,5),(19,3),(23,20)],"#522766",3)
    line([(9,19),(13,5),(19,3),(23,20)],"#8fea39",1.5)
    polygon([(16,5),(10,1),(2,3),(9,8),(13,7)],"#116e42")
    polygon([(16,5),(10,1),(2,3),(11,6)],"#9ffd4d")
    polygon([(18,4),(27,1),(31,2),(24,8)],"#22ab39")
    for x,y in ((10,19),(21,22)):
        oval(x,y+1,9,9,"#5f0b40")
        oval(x,y,8.4,8.3,"#bc1141")
        oval(x,y-1,8,7.1,"#ff2650")
        oval(x-2,y-3,5,3,"#ff7a90")
        oval(x-3,y-3.4,2.8,1.7,"#fffaef")
        oval(x+3,y+5,2,1,"#ff6e81")


def frosting(double):
    roundbox(.4,2,31,29,5,"#633065")
    roundbox(1,1,30,28,5,"#b56454")
    roundbox(2,3,28,23,5,"#f5b264")
    for y in ([23,16,9] if double else [23,12]):
        roundbox(2,y-4,28,6,3,"#d67d3c")
        roundbox(1,y-6,30,6,3,"#96dcea" if double else "#ffe7c4")
        roundbox(2,y-6,28,3,2,"#e0fdff" if double else "#fffbec")
    for x,y,r in ((6,9,5),(12,7,6),(20,6,6),(25,8,5),(16,10,4)):
        oval(x,y,r,r,"#cbfaff" if double else "#fff5e5")
        oval(x,y-1,r*.88,r*.72,"#ffffff")
    for x,y,c in ((5,8,"#fa5285"),(12,4,"#e78620"),(19,8,"#9448dd"),(23,4,"#17c2d0")):
        line([(x,y),(x+2,y+1)],c,1.6)


def chocolate():
    roundbox(0,0,32,32,5,"#411337")
    roundbox(1,1,30,28,4,"#a24f31")
    roundbox(2,1,28,26,4,"#ef9859")
    for x in (2,16):
        for y in (2,15):
            roundbox(x,y,13.4,13.3,2,"#6b2324")
            roundbox(x+.3,y+.4,12.5,11.4,2,"#a8492d")
            roundbox(x+1.3,y+1,10,9,2,"#c96839")
            line([(x+1.8,y+5),(x+2,y+2),(x+8,y+2)],"#ffbd74",1.2)


def jelly(double):
    # Two layers have a double stripe around the candy.
    roundbox(.3,.3,31.4,31.4,6,"#abfcff")
    roundbox(1,1,30,30,5,"#01abe3")
    roundbox(2,3,28,26,4,"#0060af" if double else "#3858ad")
    if double:
        roundbox(3,4,26,24,4,"#86f7fc")
        roundbox(4,5,24,22,3,"#177cca")
    for x,y,r in ((4,4,2),(9,3,1.2),(28,25,1.5),(23,29,1)):
        oval(x,y,r,r,"#ecffff")


def hammer():
    line([(4,28),(21,11)],"#49144d",7)
    line([(4,28),(21,11)],"#e2722e",5)
    line([(4,27),(20,11)],"#ffdb68",3)
    polygon([(7,9),(16,0),(32,16),(22,25)],"#68185b")
    polygon([(8,9),(16,1),(30,16),(22,23)],"#ea2963")
    polygon([(11,8),(16,2),(29,15),(24,19)],"#ff6297")
    for x,y in ((10,7),(20,17)):
        line([(x-1,y+1),(x+6,y-6)],"#ffec83",2)
    line([(16,5),(19,8)],"#ffffff",2)


def arrows(shuffle):
    for s,color in [(1,"#ffe26a"),(-1,"#56ffda")]:
        x1,x2 = (4,23) if shuffle or s>0 else (28,9)
        y = 16+s*7
        x3 = 31 if x2>16 else 1
        p = [(x1,32-y if shuffle else y),(11 if x2>16 else 21,32-y if shuffle else y),
             (20 if x2>16 else 12,y),(x2,y)]
        line(p,"#30124c",8)
        line(p,color,5)
        line([(p[0][0],p[0][1]-1),(p[1][0],p[1][1]-1)],"#fff9de",1.4)
        polygon([(x3,y),(x2,y-7),(x2,y+7)],color)


def map_icon():
    for x,y,h,color in [(2,6,-4,"#ffdb72"),(11,2,4,"#fff5cb"),(20,6,-4,"#ffcf5d")]:
        polygon([(x,y),(x+9,y+h),(x+9,y+h+22),(x,y+22)],color)
    line([(5,21),(11,14),(20,19),(25,12)],"#18abb6",2)
    oval(22,9,6,6,"#fa316d")
    polygon([(17,11),(27,11),(22,19)],"#fa316d")
    oval(22,9,2,2,"#fff5e6")


def node(n):
    shadow, body, highlight = [
        ("#344568","#60779a","#90a4bf"), ("#037787","#00bea2","#48eccc"),
        ("#9c175b","#f22a77","#ff72a7"),
    ][n]
    for y,r,c in [(31,26,"#602365"),(29,26,"#602365"),(28,25,"#fff5db"),(28,22,shadow),
                  (26,20,body),(17,9,highlight)]:
        oval(28,y,16 if r==9 else r,r,c)
    oval(16,14,3.6,2,"#fff5ea")


def empty_star():
    for outside,inside,c in [(16,9,"#bfa4dc"),(12,6,"#562d77")]:
        polygon([(16+(inside if i%2 else outside)*sin(i*pi/5),
                  16-(inside if i%2 else outside)*cos(i*pi/5)) for i in range(10)],c)


def lock():
    oval(16,16,16,16,"#381653")
    roundbox(9,4,14,16,6,"#ffefda")
    roundbox(12,7,8,12,4,"#381653")
    roundbox(6,13,20,14,4,"#ffefda")
    oval(16,18,2.6,2.6,"#542669")
    roundbox(14.4,18,3.2,6,1,"#542669")


def sprites(name, size, painters):
    colors, alpha = [], []
    for painter in painters:
        a.art = Image.new("RGBA",(size*S,size*S))
        a.draw = ImageDraw.Draw(a.art,"RGBA")
        painter()
        pixels = a.art.resize((size,size),Image.Resampling.BOX).load()
        for y in range(size):
            for x in range(size):
                r,g,b,v = pixels[x,y]
                colors.append((r>>3)<<11 | (g>>2)<<5 | (b>>3))
                alpha.append(v)
    return array("uint16_t",name+"Pixels",colors)+array("uint8_t",name+"Alpha",alpha)


if __name__ == "__main__":
    output = "// Generated by tools/world.py\n#pragma once\n#include <stdint.h>\n"
    for i in range(3):
        landscape(i)
        output += a.picture("route"+str(i))
    output += sprites("world",32,[cherry,lambda: frosting(False),lambda: frosting(True),chocolate,
                                 lambda: jelly(False),lambda: jelly(True),hammer,
                                 lambda: arrows(False),lambda: arrows(True),map_icon,empty_star,lock])
    output += sprites("node",56,[lambda: node(0),lambda: node(1),lambda: node(2)])
    (a.ROOT/"world_art.h").write_bytes(output.encode("ascii"))
