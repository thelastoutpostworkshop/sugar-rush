"""Generate the 480x272 title, playfield and bitmap lettering with Pillow 12.
The checked-in header is ready for Arduino. To change the title typeface,
pass a path in SUGAR_TITLE_FONT. No font file is embedded.
"""
from math import sin, cos, pi
from pathlib import Path
from random import Random
import os
from PIL import Image, ImageDraw, ImageFont, ImageColor

S = 3
W, H = 480, 272
ROOT = Path(__file__).resolve().parents[1]
title_font = os.getenv("SUGAR_TITLE_FONT", "COOPBL.TTF")


def box(*xy):
    return tuple(round(v*S) for v in xy)


def roundbox(x, y, w, h, r, color):
    draw.rounded_rectangle(box(x, y, x+w-0.3, y+h-0.3), radius=r*S, fill=color)


def oval(x, y, rx, ry, color):
    draw.ellipse(box(x-rx, y-ry, x+rx, y+ry), fill=color)


def line(points, color, width):
    pts = [box(*p) for p in points]
    draw.line(pts, fill=color, width=round(S*width), joint='curve')
    for x, y in (points[0], points[-1]):
        oval(x, y, width/2, width/2, color)


def gradient(stops, height, width):
    im = Image.new('RGB', (1, height))
    for (a, c), (b, d) in zip(stops, stops[1:]):
        c, d = ImageColor.getrgb(c), ImageColor.getrgb(d)
        for y in range(a*S, min(b*S, height)):
            t = (y-a*S)/((b-a)*S)
            im.putpixel((0, y), tuple(round(m + (n-m)*t) for m, n in zip(c, d)))
    return im.resize((width, height))


def sky():
    global art, draw
    rand = Random(483)
    art = gradient([(0,'#312783'), (84,'#8849dd'), (173,'#fe89c0'),
                    (272,'#ffdeab')], H*S, W*S)
    draw = ImageDraw.Draw(art, 'RGBA')
    for i in range(21):
        a = i*2*pi/21
        draw.polygon([box(240, 127)] + [box(240+360*cos(r), 127+360*sin(r))
                                         for r in (a, a+.115)], (255,212,241,16))
    for _ in range(85):
        x, y = rand.randrange(W), rand.randrange(180)
        k = rand.choice((.5, 1, 1, 1.5))
        oval(x,y,k,k,(255,240,255,rand.randrange(60,170)))
    for x,y in ((66,45),(163,18),(352,35),(417,72),(134,101),(367,147),(92,125)):
        draw.polygon([box(x+u,y+v) for u,v in
                      [(-5,0),(-1,-1),(0,-7),(1,-1),(5,0),(1,1),(0,7),(-1,1)]], '#fffac6')
    for y0,c in ((194,'#ffcae6'), (211,'#fff3dd'), (239,'#ffa0b9')):
        for x in range(-20, 540, 34):
            y = y0 + 30*sin(x/150) + rand.randrange(-10,10)
            r = rand.randrange(29,55)
            oval(x,y,r,r,c)
            draw.rectangle(box(x-r,y,x+r,300), fill=c)


def sucker(x,y,r,lean,c,d):
    line([(x+2,y),(x+lean+2,280)], '#a34a80', 9)
    line([(x,y),(x+lean,280)], '#fff6d2', 7)
    oval(x,y+2,r+2,r+2,'#9f3275')
    oval(x,y,r+1,r+1,'#fff3dc')
    oval(x,y,r,r,d)
    oval(x-1,y-2,r-1,r-1,c)
    pts = []
    for i in range(240):
        a = i*.063
        dist = i*r/255
        pts.append((x+dist*cos(a),y+dist*sin(a)-1))
    line(pts, '#fff4d8', r*.175)
    oval(x-.42*r,y-.58*r,.17*r,.09*r,(255,255,255,220))
    oval(x-.65*r,y-.34*r,.065*r,.065*r,'white')


def landscape():
    sky()
    for x, y, r in [(5,145,40),(59,213,29),(422,190,25),(486,124,40)]:
        roundbox(x-r,y,r*2,170,r,'#c15ac2')
        roundbox(x-r,y,r*1.78,170,r*.89,'#f386cf')
        oval(x-r*.45,y+r*.4,r*.22,r*.12,'#ffdaf2')
    sucker(40,112,31,35,'#f53c88','#ce236b')
    sucker(436,138,27,-34,'#21d4cf','#228fc0')
    sucker(100,172,18,-14,'#ff993b','#d75161')
    for x,y,r in [(-20,307,118),(493,322,134),(106,371,136),(361,373,130)]:
        oval(x,y,r,r,'#612b94')
        oval(x,y+4,r-2,r-2,'#ab478c')
        oval(x,y+11,r-2,r-2,'#ff7dab')
        for a in range(-79,80,12):
            u=a*pi/180
            oval(x+(r-11)*sin(u),y-(r-11)*cos(u),17,16,'#fff3e1')
        for a in range(-76,80,9):
            u=a*pi/180
            px, py = x+(r-14)*sin(u),y-(r-14)*cos(u)
            line([(px-2,py),(px+2,py+2*sin(a))],['#fc5685','#48cecb','#ffa224'][(a//9)%3],2.4)


def logo():
    # Layer the two words together so extrusion stays behind both faces.
    layer = Image.new('RGBA', (360*S,180*S))
    pen = ImageDraw.Draw(layer)
    fonts = [ImageFont.truetype(title_font, n*S) for n in (84,78)]
    words = [('Sugar', fonts[0], 77), ('Rush', fonts[1], 141)]
    for dy, radius, col in [(7,10,'#361261'),(3,10,'#421465'),(0,9,'#fff7e7'),
                            (0,6,'#d51c73'),(3,4,'#a01766')]:
        for word, font, y in words:
            pen.text(box(180,y+dy),word,font=font,anchor='ms',fill=col,
                     stroke_width=radius*S,stroke_fill=col)
    for i,(word,font,y) in enumerate(words):
        mask = Image.new('L', layer.size)
        pos = box(180,y)
        ImageDraw.Draw(mask).text(pos,word,font=font,anchor='ms',fill=255,stroke_width=S)
        pen.text(box(180,y+3),word,font=font,anchor='ms',fill='#fa4572',stroke_width=S)
        stops = ([(0,'#ffffff'),(48,'#fffdf0'),(68,'#ffd2ea'),(180,'#ff8ac6')],
                 [(0,'#fff1af'),(101,'#fff6c2'),(119,'#ffdc55'),(145,'#ffa113'),(180,'#ff8833')])
        layer.paste(gradient(stops[i], layer.height, layer.width), mask=mask)
    layer = layer.rotate(6, resample=Image.Resampling.BICUBIC)
    art.paste(layer,box(60,1),layer)


def playfield():
    # The outside frame is six pixels thick. The cells begin at (10,10).
    roundbox(3,4,302,266,15,'#291348')
    roundbox(3,2,302,266,15,'#ffe0ec')
    roundbox(5,4,298,264,13,'#a969d4')
    roundbox(6,6,296,260,12,'#1e1243')
    for y in range(7):
        for x in range(8):
            c = ('#302055','#3b2867')[(x+y)%2]
            roundbox(x*36+10.5,y*36+10.5,35,35,6,c)
    roundbox(313,23,159,181,18,'#31114b')
    roundbox(313,20,159,181,18,'#fff2d8')
    roundbox(316,23,153,175,15,'#b868c7')
    roundbox(317,24,151,171,14,'#42246b')
    roundbox(323,8,139,34,14,'#941750')
    roundbox(323,6,139,33,14,'#ffb1d0')
    roundbox(324,8,137,30,13,'#e12173')
    roundbox(327,9,131,12,7,(255,136,176,100))
    roundbox(327,151,131,36,11,'#28134e')
    roundbox(327,149,131,36,11,'#fff2cd')
    roundbox(329,100,127,14,7,'#271546')
    roundbox(329,99,127,14,7,'#9a73bf')
    roundbox(330,100,125,12,6,'#25123f')


def array(ctype, name, values):
    lines = [f'static const {ctype} {name}[] = {{']
    for i in range(0, len(values), 32):
        lines.append('    ' + ','.join(map(str,values[i:i+32])) + ',')
    return '\n'.join(lines + ['};\n'])


def picture(name):
    rgb = art.resize((W,H), Image.Resampling.LANCZOS)
    indexed = rgb.quantize(256, dither=Image.Dither.NONE)
    pal = indexed.getpalette()
    colors = [(r>>3)<<11 | (g>>2)<<5 | (b>>3) for r,g,b in zip(pal[::3],pal[1::3],pal[2::3])]
    # PackBits-like packets, with 1..128 literal bytes or 1..128 copies.
    data, packed = indexed.tobytes(), []
    i = 0
    while i < len(data):
        start = i
        i += 1
        while i < min(start+128,len(data)) and data[start] == data[i]:
            i += 1
        if i-start >= 3:
            packed.extend((127+i-start,data[start]))
        else:
            while i < min(start+128,len(data)):
                if i+2 < len(data) and data[i] == data[i+1] == data[i+2]:
                    break
                i += 1
            packed.extend((i-start-1, *data[start:i]))
    return array('uint16_t',name+'Colors',colors) + array('uint8_t',name+'Data',packed)


def letters(size):
    # Only the uppercase UI alphabet, numbers and punctuation are needed.
    font = ImageFont.load_default(size=size*S)
    chars = ' 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ?!+./-'
    data, offsets, widths = [], [], []
    height = size+4
    for char in chars:
        width = round(font.getlength(char)/S)+2
        a = Image.new('L',(width*S,height*S))
        ImageDraw.Draw(a).text((S, (size+1)*S),char,font=font,anchor='ls',
                               stroke_width=round(size/12),fill=255)
        a = a.resize((width,height),Image.Resampling.LANCZOS)
        offsets.append(len(data))
        widths.append(width)
        data.extend(a.tobytes())
    name = 'glyph'+str(size)
    return (array('uint16_t',name+'Offsets',offsets) +
            array('uint8_t',name+'Widths',widths) + array('uint8_t',name+'Pixels',data))


if __name__ == '__main__':
    output = '// Generated by tools/art.py\n#pragma once\n#include <stdint.h>\n'
    landscape()
    logo()
    output += picture('title')
    landscape()
    playfield()
    output += picture('field')
    for size in (14,19,28):
        output += letters(size)
    (ROOT/'art.h').write_bytes(output.encode('ascii'))
