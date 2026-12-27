"""Paint the seven later campaign maps and generate their flash-ready assets."""
from math import pi, cos, sin
from random import Random
from PIL import Image, ImageDraw, ImageFont

import art as a
from art import S, box, oval, roundbox, line, gradient
from world import polygon, star, route, foreground, stripe, cake, ribbon, sprites, hammer, arrows


def sky(top, horizon, bottom):
    a.art = gradient([(0,top),(114,horizon),(272,bottom)],272*S,480*S)
    a.draw = ImageDraw.Draw(a.art,"RGBA")


def sparkles(rand, y0, y1, count, color):
    for _ in range(count):
        star(rand.randrange(480),rand.randrange(y0,y1),rand.choice([1,2,2,3.5,5]),color)


def cloud(x,y,r,c):
    for dx,dy,scale in [(-2,.5,.45),(-1,0,.8),(0,-.4,.96),(1,0,.85),(2,.45,.5)]:
        oval(x+dx*r,y+dy*r,r*scale,r*scale,c)
    roundbox(x-2*r,y,r*4,.9*r,r*.45,c)


def water(y,top,bottom,rand):
    a.art.paste(gradient([(0,top),(272-y,bottom)],(272-y)*S,480*S),box(0,y))
    for _ in range(86):
        x,v = rand.randrange(480),rand.randrange(y,272)
        line([(x,v),(x+rand.randrange(4,31),v)],(255,245,238,rand.randrange(50,125)),1.2)


def mesa(x,y,w,h,base,side,cap):
    polygon([(x-w/2,y),(x+w/2,y),(x+w,y+h),(x-w,y+h)],base)
    polygon([(x+w*.24,y),(x+w/2,y),(x+w,y+h),(x+w*.13,y+h)],side)
    for yy in range(y+20,y+h-10,12):
        width=w*(.5+.5*(yy-y)/h)
        line([(x-width,yy),(x+width,yy)],side,4)
    roundbox(x-w*.57,y-1,w*1.14,10,5,cap)
    for i in range(4):
        roundbox(x-w*.47+i*w*.25,y+5,w*.16,[16,5,12,20][i],w*.08,cap)
    line([(x-w*.45,y+1.4),(x+w*.45,y+1.4)],"#fff0af",1.6)


def cactus(x,y):
    for width,dx,c in [(13,0,"#266966"),(10,-.7,"#37ada0"),(3,-3,"#adf88e")]:
        line([(x+dx,y),(x+dx,y-53)],c,width)
        line([(x-16+dx,y-37),(x-16+dx,y-24),(x+dx,y-24)],c,width-1)
        line([(x+16+dx,y-48),(x+16+dx,y-33),(x+dx,y-33)],c,width-1)
    oval(x+1,y-59,6,4,"#ed3470")
    star(x+1,y-61,4,"#fff180")


def caramel(rand):
    sky("#ff7955","#fff0a7","#f88934")
    oval(112,49,29,29,"#fffac8")
    for x,y in [(21,42),(138,66),(366,34),(421,73)]:
        cloud(x,y,14,"#ffe89c")
    for x,y,w in [(28,51,44),(139,79,63),(204,61,42),(265,71,64),(383,58,61),(468,42,43)]:
        mesa(x,y,w,96,"#ed8846","#d55745","#fcc365")
    water(123,"#ffd589","#f69954",rand)
    for x,y,w in [(0,99,41),(219,119,53),(489,86,52),(-18,189,80),(470,226,85),(202,250,45)]:
        mesa(x,y,w,109,"#bd5141","#8e3848","#ffad41")
    for x,y in [(31,111),(464,116),(17,221),(447,260),(125,293)]:
        cactus(x,y)
    sparkles(rand,90,242,43,"#fff6ce")
    return "#fe7a49"


def bubble(x,y,r):
    for rad,c in [(r,"#ebfbff"),(r-1.4,"#87c5fc"),(r-3,"#e5a5ef")]:
        oval(x,y,rad,rad,c)
    oval(x-r*.06,y+r*.12,r*.67,r*.64,"#f9afd8")
    oval(x-r*.31,y-r*.51,r*.25,r*.12,"#ffffff")
    oval(x-r*.58,y-r*.23,r*.09,r*.09,"#ffffff")


def palm(x,y,h):
    lean=1 if x<240 else -1
    points=[(x,y),(x+lean*4,y-h*.52),(x+lean*15,y-h)]
    ribbon(points,9,"#cf5062")
    ribbon(points,5,"#fff2c8")
    u,v=points[-1]
    for flip in (-1,1):
        for i in range(3):
            d=flip*(23+i*5)
            offset=24-18*i
            pts=[(u,v),(u+d*.5,v+offset*.5-11),(u+d,v+offset)]
            ribbon(pts,9,"#1d8588")
            ribbon([(a,b-2) for a,b in pts],7,"#36e7ac")
            ribbon([(a,b-4) for a,b in pts],2,"#bdff8d")
    for a,b in [(-6,2),(7,0),(1,8)]:bubble(u+a,v+b,6)


def gum(rand):
    sky("#28b5e6","#dcffed","#96dafa")
    for x,y in [(41,43),(132,67),(223,54),(371,63),(445,40)]:
        cloud(x,y,17,"#fffbf4")
    for x,y,r in [(36,97,26),(135,110,46),(305,118,56),(449,120,66)]:
        oval(x,y,r,r,"#d676c1")
        oval(x-4,y+2,r-3,r-3,"#ffa5c9")
        oval(x-r*.38,y-r*.62,r*.25,r*.12,"#ffe7ee")
    water(114,"#5adedf","#1c96cf",rand)
    for x,y,r in [(-2,130,72),(212,136,66),(471,119,62),(-9,255,123),(459,255,94)]:
        oval(x,y+3,r,r*.28,"#d6659a")
        oval(x,y,r,r*.25,"#ffcf88")
        oval(x,y-4,r*.82,r*.17,"#ff96ae")
    for x,y,h in [(0,124,55),(438,118,46),(-2,252,66),(477,246,58)]:palm(x,y,h)
    for x,y,r in [(37,177,13),(25,200,8),(113,39,13),(115,152,8),
                  (296,155,15),(307,134,5),(399,254,21),(230,241,10),(468,80,18)]:
        bubble(x,y,r)
    return "#ff79b9"


def cookie(x,y,r):
    oval(x,y+2,r,r,"#592539")
    oval(x,y,r,r,"#c26139")
    oval(x,y-r*.06,r*.89,r*.86,"#ffbc64")
    for i,(dx,dy) in enumerate([(-.4,-.41),(.1,-.53),(.37,-.18),(-.25,.05),(.03,.44),(.52,.31),(-.48,.44)]):
        n=r*(.23 if i%3 else .31)
        roundbox(x+r*dx-n/2,y+r*dy-n/2,n,n,n*.33,"#803440")
        oval(x+r*dx-n/5,y+r*dy-n/4,n*.26,n*.14,"#d37b55")


def factory(rand):
    sky("#4a4389","#ff996d","#9d5861")
    for x,y in [(44,54),(115,43),(301,61),(408,78),(466,48)]:
        for i in range(4):
            oval(x+6*i,y-9*i,5+3*i,6+3*i,"#ffd5ae")
        roundbox(x-10,y,20,112,4,"#82304c")
        roundbox(x-8,y,12,112,4,"#d6624b")
        for j in range(y+6,150,19):roundbox(x-11,j,22,6,2,"#fff2c7")
    for i in range(10):
        x=i*52-16
        y=92+rand.randrange(-10,15)
        polygon([(x,y),(x+50,y-28),(x+50,166),(x,166)],"#9b4e58")
        line([(x,y),(x+50,y-28)],"#ffcf80",4)
        for j in range(3):roundbox(x+5+j*16,y+5,10,18,4,"#ffe59a")
    roundbox(0,121,480,155,0,"#934844")
    for y in range(122,272,17):
        for x in range(-24+(y%2)*20,480,41):
            roundbox(x,y,40,16,2,"#b65f45")
    for y in (57,145,241):
        line([(0,y),(480,y)],"#622d54",19)
        line([(0,y-1),(480,y-1)],"#dc823d",14)
        line([(0,y-5),(480,y-5)],"#ffde8b",3)
        for x in range(10,480,61):
            roundbox(x,y-10,11,19,3,"#7b4256")
            oval(x+5,y,3,3,"#ffe984")
    for x,y,r in [(15,87,28),(228,65,20),(450,84,29),(-1,187,25),(486,203,36),
                  (111,275,38),(55,261,27),(381,262,32),(426,256,29)]:
        cookie(x,y,r)
    return "#f2a349"


def tower(x,y,w):
    for i in range(4):
        width=w+i*3
        yy=y+i*19
        roundbox(x-width/2,yy,width,26,4,"#852f71")
        roundbox(x-width/2+1,yy,width*.8,19,4,"#fb974d")
        roundbox(x-width/2-3,yy,width+6,6,2,"#ffea9f")
        for j in (-1,0,1):
            roundbox(x+j*w*.28-2,yy+9,5,9,2,"#bb4552")
    polygon([(x-w*.7,y),(x,y-w*.84),(x+w*.7,y)],"#d9537f")
    polygon([(x-w*.61,y),(x,y-w*.84),(x-w*.22,y)],"#ff9aa3")
    star(x,y-w*.84,7,"#ffe073")


def toffee(rand):
    sky("#48378f","#ee8eb7","#fffaf0")
    sparkles(rand,10,160,90,"#ffe9a4")
    for x,y in [(10,136),(95,106),(194,112),(320,90),(452,119)]:
        cloud(x,y,42,"#c768a5")
    for x,y,w in [(27,69,34),(84,87,29),(195,92,42),(246,66,42),(307,91,25),(446,93,52)]:
        tower(x,y,w)
    for j in range(4):
        col=["#e08fcc","#ffd5eb","#f3afcb","#fff4e4"][j]
        for x in range(-30,560,112):cloud(x,131+38*j+rand.randrange(-6,8),39,col)
    for x,y,w in [(2,202,49),(478,196,36),(-15,259,39),(445,273,46)]:tower(x,y,w)
    sparkles(rand,120,270,30,"#fffccc")
    return "#f39837"


def licorice(x,y,h):
    for i in range(0,h,4):
        u = x+7*sin(i*.045)
        oval(u,y+i,10,10,"#2d163f")
    for i in range(5,h,12):
        u = x+7*sin(i*.045)
        line([(u-8,y+i-2),(u+7,y+i+3)],"#e25391",4)
    oval(x-4,y-3,3,1.6,"#ffadde")


def lagoon(rand):
    sky("#221243","#8551b5","#2d163b")
    sparkles(rand,0,110,86,"#d0fff8")
    oval(111,57,22,22,"#ffe9aa")
    oval(120,50,19,19,"#53347e")
    for i in range(28):
        x,y=rand.randrange(480),rand.randrange(49,110)
        roundbox(x-11,y,32,90,16,"#341d58")
        roundbox(x-9,y+3,9,71,5,"#4d306b")
    water(110,"#4ba7a9","#283063",rand)
    for x,y in [(10,44),(42,93),(287,65),(441,83),(469,32),(-6,167),(455,175)]:
        licorice(x,y,114)
    for x,y,r in [(213,153,27),(448,225,30),(306,261,32),(69,258,36),(16,172,17)]:
        oval(x,y,r,r*.31,"#09a698")
        oval(x,y-2,r*.94,r*.2,"#69ecbb")
        for d in (-9,7,0):
            oval(x+d,y-6-(8 if not d else 0),8,8,"#be225e")
            oval(x+d-2,y-9-(8 if not d else 0),3,2,"#ffb2ba")
    sparkles(rand,115,270,43,"#fff59a")
    return "#b87bff"


def volcano(rand):
    sky("#471a54","#fa513f","#792134")
    for x,y,r in [(10,90,69),(110,99,47),(364,75,56),(476,92,72)]:
        oval(x,y,r,r,"#7b2542")
    for x,y,w in [(60,81,78),(433,65,89),(235,54,122)]:
        polygon([(x-w,y+93),(x-w*.23,y),(x+w*.23,y),(x+w,y+93)],"#632340")
        polygon([(x-w,y+93),(x-w*.2,y),(x+w*.23,y),(x-w*.16,y+93)],"#903449")
        for d in (-.42,.17,.54):
            points=[(x+w*d*.3,y),(x+d*w*.57,y+22),(x+d*w*.48,y+39),(x+d*w,y+72)]
            ribbon(points,12,"#fc5534")
            ribbon(points,6,"#ffc452")
        oval(x,y,w*.26,6,"#ff8e35")
        oval(x,y-1,w*.24,4,"#ffe48b")
    water(141,"#b42d36","#431c39",rand)
    for j in range(5):
        x=rand.randrange(420)
        ribbon([(x,137),(x+52,170),(x-10,226),(x+95,275)],10,"#ee5132")
    for x,y,w in [(15,102,29),(445,91,31),(46,237,42),(375,267,68),(477,205,38)]:
        mesa(x,y,w,94,"#76363c","#4d203e","#ff8e3a")
    sparkles(rand,12,268,107,"#ffec9a")
    return "#ffa02a"


def kingdom(rand):
    sky("#8269ed","#ffbded","#ff90b5")
    for j,c in enumerate(["#ff5d99","#ff946b","#ffe751","#69eece","#57beff","#945cd3"]):
        a.draw.arc(box(24+j*7,12+j*7,456-j*7,421-j*7),180,360,fill=c,width=8*S)
    for x,y in [(0,134),(117,149),(325,137),(447,130)]:
        cloud(x,y,41,"#fff0db")
    for x,y,w in [(179,87,46),(301,86,47),(207,99,36),(269,105,40),(240,74,54)]:
        cake(x,y,w,0)
    for x,y in [(10,151),(127,156),(260,164),(390,144),(469,135)]:
        oval(x,y+60,121,95,"#df65b7")
        oval(x,y+67,120,95,"#f589c3")
    for j in range(20):
        x=rand.randrange(480)
        if x<50 or x>440: cloud(x,rand.randrange(111,245),16,"#ffcde3")
    for x,y,r in [(-15,276,88),(87,317,83),(235,309,79),(381,333,84),(493,282,99)]:
        foreground(x,y,r,"#9660d5","#fff7de",rand)
    for x,y in [(14,82),(456,80),(0,178),(473,193)]:
        stripe(x-5,y,10,95,"#fc7dbb")
        star(x,y,28,"#b96626",5)
        star(x,y-2,26,"#ffba28",5)
        star(x,y-4,20,"#fff484",5)
    sparkles(rand,31,241,88,"#fff9dd")
    return "#e447a7"


def stages():
    output = ""
    for i, painter in enumerate([caramel, gum, factory, toffee, lagoon, volcano, kingdom],3):
        route(painter(Random(i*333)))
        output += a.picture("route"+str(i))
    palettes = ",".join("route"+str(i)+"Colors" for i in range(10))
    images = ",".join("route"+str(i)+"Data" for i in range(10))
    return (output + "static const uint16_t* const mapColors[] = {" + palettes + "};\n"
            "static const uint8_t* const mapData[] = {" + images + "};\n")


def coin():
    for y,r,c in [(17,15,"#61224e"),(16.8,14.5,"#b44811"),(15,14.1,"#fff6a6"),
                  (15.3,13.1,"#ffc935"),(15.5,10.7,"#e06b10"),(16.3,10,"#ffac13")]:
        oval(16,y,r,r,c)
    star(16,16.7,9,"#d65318",5)
    star(16,15.3,9,"#fff994",5)
    star(8,6,4,"#ffffff")


def chest():
    roundbox(1,5,30,25,6,"#582349")
    roundbox(1.5,3,29,25,6,"#ff8d19")
    roundbox(2.5,3,27,22,6,"#ffdf5e")
    for x,w in [(3,3),(9,14),(26,3)]:
        roundbox(x,5,w,9,2,"#bb2453")
        roundbox(x,5,w,6,2,"#fa4561")
        roundbox(x,17,w,8,1,"#c32744")
        roundbox(x,17,w,4,1,"#fa5a49")
    roundbox(2,14,28,3,1,"#80333f")
    roundbox(2,13,28,2,1,"#fff083")
    roundbox(11,11,10,11,3,"#b14818")
    roundbox(11,10,10,11,3,"#ffdf59")
    oval(16,14,2.4,2.4,"#50234a")
    roundbox(15,15,2,4,1,"#50234a")
    line([(6,6),(24,6)],"#ffbc9b",1.1)
    star(6,5,4,"#ffffff")


def key():
    line([(5,27),(20,12)],"#7e2a46",9)
    line([(5,27),(20,12)],"#ffaf17",6)
    line([(5,25),(20,10)],"#fff780",2)
    for x,y in [(7,26),(12,21)]:
        line([(x,y),(x+3,y+3)],"#ffc720",4)
    for y,r,c in [(10.9,10,"#8f3050"),(10,9.5,"#ffc122"),(9.5,8,"#fff189"),
                  (10.4,5.8,"#da6d1c"),(10.7,4.3,"#54215d")]:
        oval(21.8,y,r,r,c)
    star(16.6,5,4.7,"#ffffff")


def cage():
    for x in (2,24):
        roundbox(x,1,6,30,2,"#290d49")
        roundbox(x+.8,2,4.7,28,1.5,"#be507a")
        for y in range(3,27,5):
            line([(x+1,y),(x+4.8,y+3)],"#ffe7bd",2)
    for y in (1,25):
        roundbox(0,y,32,6,2,"#251444")
        roundbox(.5,y+.5,31,4.5,2,"#8092b5")
        line([(2,y+1),(30,y+1)],"#eefaff",1.2)
        for x in (5,27):oval(x,y+2.5,1.7,1.7,"#fbd453")


def bomb():
    ribbon([(16,11),(13,4),(20,3),(23,5)],3,"#d88035")
    roundbox(12,5,8,7,1,"#4c295b")
    roundbox(12,6,8,2,1,"#c098d9")
    for x,y,r,c in [(15,20,12,"#3f1159"),(15,19,11.5,"#e4335e"),
                    (15,19,10,"#210e3e"),(13,16,7,"#4b3677")]:
        oval(x,y,r,r,c)
    oval(10,13,3,1.4,"#c1b4ef")
    star(25,5.7,6,"#ff7520",6)
    star(25,5.7,4.5,"#fff895",6)


def gate():
    roundbox(1,1,30,30,5,"#341251")
    roundbox(2,2,28,28,4,"#f18b21")
    roundbox(4,3,24,25,4,"#ffd764")
    for x in range(7,27,5):roundbox(x,4,2,24,1,"#ad4e43")
    for y in (5,23):
        roundbox(2,y,28,4,2,"#7e365a")
        for x in (5,27):oval(x,y+2,1.1,1.1,"#fff2c2")
    oval(16,16,10,10,"#3b144c")


def generator():
    roundbox(0,1,32,30,6,"#552041")
    roundbox(1,1,30,28,5,"#aa572e")
    for y in (4,21):
        roundbox(2,y,28,6,2,"#db9543")
        line([(4,y+1),(27,y+1)],"#ffe699",1.7)
    roundbox(5,8,22,16,4,"#2b0c3c")
    for x in range(7,26,5):
        roundbox(x,9,4,13 if x%2 else 8,2,"#c0652f")
        line([(x+1,10),(x+1,14)],"#f4a465",1.1)
    for x in (6,25):oval(x,25,1.2,1.2,"#fff5ba")


def shop():
    roundbox(3,8,26,22,2,"#8d2f54")
    roundbox(4,9,24,19,2,"#ffe09f")
    roundbox(5,15,12,10,1,"#0d8fc8")
    polygon([(6,16),(16,16),(6,24)],"#8df6fb")
    roundbox(19,15,7,13,1,"#bd6b52")
    oval(21,22,1,1,"#ffe173")
    for i in range(5):
        x=1+i*6
        c="#ff416c" if i%2==0 else "#fff5dd"
        polygon([(x,10),(5+i*4.4,3),(9.4+i*4.4,3),(x+6,10)],c)
        oval(x+3,10,3,3,c)
    roundbox(5,2,22,2,1,"#ffb175")


def trophy():
    for x in (8,24):
        oval(x,12,7,8,"#f58c21")
        oval(x,12,5,6,"#ffeb68")
        oval(x,12,3.3,4.2,"#702866")
    roundbox(13,17,6,10,2,"#fe9f15")
    roundbox(8,25,16,5,2,"#ea891f")
    roundbox(9,25,14,2,1,"#ffea8b")
    for x,y,w,h,c in [(7,3,18,18,"#db691e"),(8,4,16,15,"#ffcc26"),(6,2,20,4,"#fff471")]:
        roundbox(x,y,w,h,2 if h<5 else 6,c)
    star(16,11,5,"#e56212",5)
    star(10,4,4.4,"#ffffff")


def calendar():
    roundbox(2,5,28,25,5,"#752252")
    roundbox(2,4,28,23,4,"#fff6d1")
    roundbox(2,3,28,8,3,"#ff4469")
    for x in (9,23):roundbox(x-1.5,1,3,7,1.5,"#91e9ff")
    line([(9,18),(14,22),(23,14)],"#0db798",3)


def bolt():
    p=[(15,2),(27,2),(20,12),(29,12),(8,30),(12,18),(4,18)]
    polygon([(x,y+1.8) for x,y in p],"#aa2744")
    polygon(p,"#ffa922")
    polygon([(16,3),(24,3),(16,13),(25,13),(11,26),(16,16),(7,16)],"#fff370")
    star(13,8,4,"#ffffff")


def wheel_icon():
    oval(16,16,15,15,"#ffc152")
    for i,c in enumerate(wheel_colors):
        a.draw.pieslice(box(3,3,29,29),i*60-120,i*60-60,c)
    oval(16,16,5,5,"#ffe884")
    polygon([(12,1),(20,1),(16,9)],"#fff9dc")


def atlas(name, images):
    colors,alpha=[],[]
    for im in images:
        p=im.load()
        for y in range(im.height):
            for x in range(im.width):
                r,g,b,v=p[x,y]
                colors.append((r>>3)<<11 | (g>>2)<<5 | (b>>3))
                alpha.append(v)
    return a.array("uint16_t",name+"Pixels",colors)+a.array("uint8_t",name+"Alpha",alpha)


def praise():
    images=[]
    for label,pt,top,bottom in [("Sweet!",42,"#fffbe9","#ff91da"),
                                ("Amazing!",40,"#fffbea","#8cfff3"),
                                ("Sugar Storm!",32,"#fffade","#ffc326")]:
        im=Image.new("RGBA",(256*S,58*S))
        d=ImageDraw.Draw(im)
        font=ImageFont.truetype(a.title_font,pt*S)
        for delta,r,c in [(2,5,"#381452"),(0,4,"#fff3de"),(0,3,"#c51e73")]:
            d.text(box(128,27+delta),label,c,font=font,anchor="mm",stroke_width=r*S)
        mask=Image.new("L",im.size)
        ImageDraw.Draw(mask).text(box(128,27),label,255,font=font,anchor="mm")
        im.paste(gradient([(0,top),(21,top),(42,bottom),(58,bottom)],im.height,im.width),mask=mask)
        images.append(im.resize((256,58),Image.Resampling.LANCZOS))
    return atlas("praise",images)


wheel_colors = ["#ec3573","#5c3bab","#128fbb","#ec447f","#703cca","#0a9caa"]


def wheel():
    img=Image.new("RGBA",(192*S,192*S))
    d=ImageDraw.Draw(img)
    for r,c in [(95,"#331553"),(93,"#fff5ca"),(90,"#efa637"),(83,"#732761")]:
        d.ellipse(box(96-r,96-r,96+r,96+r),fill=c)
    for i,c in enumerate(wheel_colors):
        d.pieslice(box(15,15,177,177),i*60-120,i*60-60,c,outline="#ffedaa",width=S)
    for i in range(24):
        u,v=96+87*cos(i*pi/12),96+87*sin(i*pi/12)
        d.ellipse(box(u-2,v-2,u+2,v+2),fill="#fffdda")
    font=ImageFont.load_default(size=17*S)
    for i,paint in enumerate([coin, hammer, coin, lambda: arrows(False), coin, lambda: arrows(True)]):
        a.art=Image.new("RGBA",(32*S,32*S))
        a.draw=ImageDraw.Draw(a.art,"RGBA")
        paint()
        layer=Image.new("RGBA",img.size)
        layer.alpha_composite(a.art,box(80,26 if i%2 else 18))
        if i%2==0:
            ImageDraw.Draw(layer).text(box(96,59),str([10,15,25][i//2]),
                                      "#ffffff",font=font,anchor="mm",stroke_width=1)
        img.alpha_composite(layer.rotate(-60*i,resample=Image.Resampling.BILINEAR))
    d.ellipse(box(78,78,114,114),fill="#46184d")
    d.ellipse(box(80,80,112,112),fill="#ffda45")
    star_points=[(96+sin(i*pi/5)*(6 if i%2 else 14),
                  96-cos(i*pi/5)*(6 if i%2 else 14)) for i in range(10)]
    d.polygon([box(x,y) for x,y in star_points],"#fffdd1")
    return atlas("wheel",[img.resize((192,192),Image.Resampling.LANCZOS)])


if __name__ == "__main__":
    source = '// Generated by tools/expansion.py\n#pragma once\n#include "world_art.h"\n'
    source += stages()
    source += sprites("extra",32,[coin,chest,key,cage,bomb,gate,generator,shop,trophy,
                                 calendar,bolt,wheel_icon])
    source += praise()+wheel()
    source += a.array("int16_t","sin1024",[round(1024*sin(i*pi/180)) for i in range(360)])
    (a.ROOT/"expansion.h").write_bytes(source.encode("ascii"))
