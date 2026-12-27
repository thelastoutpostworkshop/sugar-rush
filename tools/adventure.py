"""Illustrate Sugar Rush's second hundred levels, sidekick and new obstacles."""
from math import pi, cos, sin
from random import Random
from PIL import Image, ImageDraw

import art as a
from art import S, box, oval, roundbox, line
from world import polygon, star, route, foreground, stripe, cake, mountain, ribbon, sprites
from expansion import sky, sparkles, cloud, water, bubble, cookie, atlas

INK = "#3b164f"
WHITE = "#fff9e8"
ROSE = "#ff3975"
MINT = "#68f7de"


def arc(x,y,w,h,lo,hi,color,width):
    a.draw.arc(box(x-w,y-h,x+w,y+h),lo,hi,fill=color,width=round(S*width))


def sun(x,y,r,c):
    for i in range(10):
        t=2*pi*i/10
        line([(x+cos(t)*r*1.22,y+sin(t)*r*1.22),
              (x+cos(t)*r*1.42,y+sin(t)*r*1.42)],c,r*.075)
    oval(x,y,r,r,c)


def gumdrop(x,y,r,c,shade):
    roundbox(x-r,y-r*2,2*r,4*r,r,shade)
    roundbox(x-r,y-r*2,1.8*r,3.3*r,.9*r,c)
    oval(x-r*.45,y-r*1.5,r*.24,r*.13,(255,255,255,140))


def hills(rand, y, base, tint):
    for x in range(-55,565,100):
        r=rand.randrange(55,100)
        oval(x,y+10,r,r*.85,base)
        oval(x-5,y+14,r-7,r*.85,tint)


def confetti(rand, rect, n, colors):
    x0,y0,x1,y1=rect
    for _ in range(n):
        x,y=rand.randrange(x0,x1),rand.randrange(y0,y1)
        line([(x,y),(x+rand.randrange(3,7),y+rand.randrange(-5,6))],rand.choice(colors),2.5)



def honeycell(x,y,r,base,light,inside):
    for d,c,sh in [(r,base,1),(r*.97,light,0),(r*.78,inside,.5)]:
        polygon([(x+sin(i*pi/3)*d,y+sh+cos(i*pi/3)*d) for i in range(6)],c)


def drips(rand,y,color,shade):
    roundbox(-4,-10,490,y+10,0,shade)
    roundbox(-4,-10,490,y+7,0,color)
    for i in range(-1,18):
        x=i*30
        h=rand.randint(15,55)
        roundbox(x,y-11,31,h,14,shade)
        roundbox(x,y-12,31,h-2,14,color)
        oval(x+7,y+h-24,2,4,"#fff5a5")


def honey(rand):
    sky("#fe5d66","#ffcc55","#fff8bc")
    for i in range(-1,11):
        for j in range(5):
            x,y=i*52+26*(j%2),j*45+15
            honeycell(x,y,30,"#c46036","#ffe17d",rand.choice(["#e07633","#f48730","#f6a533"]))
            if (i+j)%4==0: star(x-10,y-11,5,"#fff6bd")
    drips(rand,27,"#ffe861","#ed9b21")
    hills(rand,220,"#ae5040","#ffd551")
    for x,y,r in [(100,245,31),(10,220,49),(435,255,64),(482,217,40),(207,325,60)]:
        for k in range(5):
            w=r*(.86-.04*k-.018*(k-2)**2)
            roundbox(x-w,y-k*r*.3,2*w,r*.43,r*.21,"#a65131")
            roundbox(x-w,y-k*r*.3,2*w,r*.35,r*.17,"#ffa930")
            roundbox(x-w*.72,y-k*r*.3+2,w,r*.08,r*.04,"#ffe779")
        oval(x,y-r*.21,r*.21,r*.33,"#622540")
    for x,y in [(40,71),(280,54),(427,144),(120,223),(201,145),(454,66)]:
        oval(x-4,y-7,5,7,"#efffff")
        oval(x+4,y-7,5,7,"#d2ffef")
        oval(x,y,12,8,"#512548")
        for k in (-5,2):roundbox(x+k,y-7,4,15,2,"#ffdd31")
        oval(x+8,y-2,1.7,1.7,WHITE)
    return "#f78936"


def coral(x,y,h,shade,light):
    for d in (-1,1):
        points=[(x,y),(x+d*5,y-h*.42),(x+d*h*.32,y-h*.65),(x+d*h*.28,y-h*.89)]
        ribbon(points,11,shade)
        ribbon([(u-1,v-2) for u,v in points],6,light)
    line([(x,y),(x,y-h)],shade,11)
    line([(x-1,y-4),(x-1,y-h)],light,6)


def reef(rand):
    sky("#5af6dc","#179bdd","#5431a6")
    for i in range(8):
        x=i*76-46
        polygon([(x,0),(x+30,0),(x+186,231),(x+56,106)],(196,255,253,34))
    for x in range(0,512,43):
        oval(x,9,29,14,"#83ffdd")
    hues=["#ef3674","#ff862c","#ffe646","#7efa9e","#2a97df","#9155f2"]
    for j,c in enumerate(hues):arc(239,159,159-7*j,127-7*j,178,360,c,8)
    hills(rand,183,"#3d619d","#287fbe")
    hills(rand,247,"#333087","#5242a5")
    for x,y,h in [(6,117,66),(32,117,42),(460,211,88),(75,272,42),(351,280,46),(12,270,90)]:
        coral(x,y,h,"#932d86","#ff7a9a")
    for x,y,h in [(452,113,68),(485,140,50),(35,265,46),(431,275,75)]:
        coral(x,y,h,"#145e9b","#39e6c5")
    for _ in range(47):
        x,y,r=rand.randrange(480),rand.randrange(15,269),rand.randrange(2,9)
        arc(x,y,r,r,0,360,"#9cf0ff",1)
        oval(x-r*.38,y-r*.45,r*.2,r*.15,WHITE)
    for x,y in [(40,250),(273,148),(438,239),(121,54),(310,260)]:
        star(x,y+2,14,"#bf4477",5)
        star(x,y,14,"#ffe571",5)
        oval(x-2,y-2,2,1.5,WHITE)
    return "#ee638c"


def mallow(x,y,w,c,shade):
    roundbox(x-w/2,y-w,w,w*1.4,w*.25,shade)
    roundbox(x-w/2,y-w,w*.9,w*1.33,w*.22,c)
    oval(x,y-w*.84,w*.49,w*.24,WHITE)
    oval(x-w*.32,y-w*.35,w*.06,w*.15,WHITE)


def mountains(rand):
    sky("#3d58af","#8adcf0","#ffb0de")
    sun(405,48,29,"#fff4b6")
    for x in range(-10,511,100):cloud(x,rand.randrange(40,91),16,"#dcecff")
    for i in range(8):
        x=i*76-19
        mountain(x,rand.randrange(22,84),98,"#8668c7","#ffaaef","#fffbeb")
    for i in range(4):
        x=i*150+17
        mountain(x,rand.randrange(67,150),100,"#5352aa","#ae7adb","#eaf7ff")
    for x in range(0,510,45):
        mallow(x,rand.randrange(138,186),53,"#efa5df","#b86fbc")
    hills(rand,234,"#b7b6ec","#fff6f2")
    for x,y,w in [(0,161,58),(29,246,51),(97,288,42),(460,189,43),(434,255,66),(492,278,76)]:
        mallow(x,y,w,"#ffa8d0" if x%2 else "#b3edff","#ab80bc")
    sparkles(rand,60,268,58,"#ffffee")
    return "#d457c5"


def bottle(x,y,w,c,shade):
    roundbox(x-w*.21,y,w*.42,w,4,shade)
    roundbox(x-w*.17,y,w*.29,w,3,c)
    roundbox(x-w*.3,y-1,w*.6,w*.21,4,"#ff5c76")
    roundbox(x-w*.5,y+w*.51,w,2*w,w*.37,shade)
    roundbox(x-w*.48,y+w*.51,w*.83,w*1.91,w*.32,c)
    roundbox(x-w*.51,y+w,w*1.02,w*.8,2,"#fff2ae")
    star(x,y+w*1.4,w*.35,ROSE,5)
    line([(x-w*.32,y+w*.87),(x-w*.24,y+w*.7)],"#ffffff",w*.08)


def springs(rand):
    sky("#ff418d","#ffb476","#fde79a")
    sun(64,55,31,"#ffeea1")
    for x in range(10,520,81):gumdrop(x,rand.randrange(114,145),rand.randint(29,53),"#ff96a7","#cb4487")
    for x in (15,129,230,317,442):
        for d in (-1,1):
            ribbon([(x,119),(x+d*7,58),(x+d*23,38),(x+d*44,66)],9,"#ffe7cc")
            ribbon([(x,119),(x+d*7,58),(x+d*23,38),(x+d*44,66)],5,"#8dfee8")
            oval(x+d*45,74,3,5,WHITE)
        bottle(x,78,38,"#15afaa","#4b5295")
    water(135,"#88ffe1","#149fd0",rand)
    for x in range(0,510,34):
        oval(x,137,21,10,"#ffefc5")
        oval(x+3,142,17,9,"#7efede")
    for x,y,w in [(0,82,32),(460,82,27),(4,175,42),(39,216,34),(437,213,35),(478,163,50)]:
        bottle(x,y,w,"#ff7555","#c64268")
    for _ in range(24):
        x,y,r=rand.randrange(480),rand.randrange(137,267),rand.randint(4,13)
        bubble(x,y,r)
    return "#fa744b"


def window(x,y,w,c):
    roundbox(x-w/2,y,w,w*2,w/2,INK)
    roundbox(x-w/2+1,y+1,w-2,w*1.81,w/2-1,c)
    line([(x,y),(x,y+w*2)],INK,1.5)
    line([(x-w*.5,y+w*.8),(x+w*.5,y+w*.8)],INK,1.5)


def manor(rand):
    sky("#201243","#7c388e","#19133b")
    sparkles(rand,0,151,54,"#ffefa5")
    oval(133,62,38,38,"#fff1ad")
    for x,y,w,h in [(252,66,178,122),(184,74,87,91),(316,82,72,91),
                    (39,80,50,122),(450,91,61,115),(236,39,45,92)]:
        roundbox(x-w/2,y,w,h,4,"#432378")
        polygon([(x-w*.66,y),(x,y-min(50,w)),(x+w*.66,y)],"#21154c")
        polygon([(x-w*.66,y),(x,y-min(50,w)),(x+w*.09,y)],"#5f3691")
        line([(x-w*.59,y),(x+w*.59,y)],"#b26ab2",2)
        for j in range(3):
            for k in range(3):window(x+(k-1)*w*.3,y+5+j*30,10,rand.choice(["#ffbf54","#ffef88","#442056"]))
    hills(rand,228,"#412567","#2e194f")
    hills(rand,271,"#492661","#1f123e")
    for x,y in [(6,127),(461,150),(58,253),(410,270),(321,249)]:
        line([(x,y),(x,y-52)],"#cf749a",5)
        roundbox(x-10,y-78,20,32,8,"#ff978e")
        roundbox(x-7,y-75,14,26,7,"#ffe984")
        polygon([(x-16,y-74),(x,y-89),(x+16,y-74)],INK)
    for x,y in [(64,55),(124,65),(418,65),(312,45),(299,139),(131,225)]:
        polygon([(x-16,y-6),(x-6,y-4),(x,y),(x+6,y-4),(x+16,y-6),(x+6,y+3),(x,y+8),(x-6,y+3)],INK)
        oval(x-2,y,1,1,"#fecc38")
        oval(x+2,y,1,1,"#fecc38")
    return "#be76d5"


def leaf(x,y,d,c):
    for j in range(9):
        r=sin((j+1)*pi/10)*10
        oval(x+d*j*3,y-j*1.2,r*.7,r,c)
    line([(x,y+2),(x+d*21,y-8)],"#54ad73",1.6)


def jungle(rand):
    sky("#21c884","#f0ff9d","#28bb8a")
    sun(310,73,33,"#fffadd")
    for i in range(10):
        gumdrop(i*58-11,rand.randrange(105,154),rand.randrange(26,47),"#67d49b","#389a9b")
    for x,y in [(0,32),(425,62),(337,99),(122,115),(223,63)]:
        cloud(x,y+17,33,"#25b073")
        cloud(x,y+6,27,"#a7e34e")
    water(137,"#65ebdc","#05628b",rand)
    for x in range(5,530,87):
        for c,w in [("#106274",8),("#4eca88",4)]:
            ribbon([(x,-4),(x+5,69),(x+38,79),(x+71,54),(x+87,0)],w,c)
    for x,y in [(22,52),(455,48),(68,60),(370,27),(329,49),(173,47),(18,166)]:
        for d in (-1,1):leaf(x,y,d,"#16625c")
        for j in (-8,7,0):
            oval(x+j,y+3 if j else y+11,8,10,"#de285e")
            oval(x+j-2,y if j else y+8,3,2,"#ffc772")
    for x,y in [(475,193),(5,202),(52,251),(425,232),(275,278),(152,278)]:
        for offset in range(-2,3):
            leaf(x+offset*14,y+abs(offset)*9,1 if offset>=0 else -1,"#13a472")
        for i in range(5):
            oval(x+cos(i*pi*.4)*10,y+sin(i*pi*.4)*10,8,8,"#ff5d81")
        oval(x,y,7,7,"#ffef68")
    return "#fb8d5b"


def mint(x,y,r):
    oval(x,y+1,r+1,r+1,"#7f2d56")
    oval(x,y,r,r,"#fff5ce")
    for i in range(8):
        t=i*pi/4
        polygon([(x,y)]+[(x+cos(t+.035*k)*r*.166*k,y+sin(t+.035*k)*r*.166*k)
                          for k in range(1,7)]+
                [(x+cos(t+.36+.035*k)*r*.166*k,y+sin(t+.36+.035*k)*r*.166*k)
                           for k in range(6,0,-1)],"#e02e5e")
    arc(x,y,r*.84,r*.85,182,256,"#ffffff",r*.11)


def palace(rand):
    sky("#23b795","#94ffef","#fffff3")
    for x in range(0,541,65):cloud(x,114+rand.randint(-22,16),28,"#eefff2")
    roundbox(152,79,176,101,12,"#c44263")
    for i in range(6):window(164+i*30,89,15,"#ffdf71")
    for x,y,w in [(193,89,48),(286,88,42),(417,97,42),(98,92,38),
                  (227,61,52),(259,91,32),(336,70,45),(136,70,41)]:
        cake(x,y,w,2)
        mint(x,y-10,12)
    hills(rand,203,"#7aecda","#e8fff1")
    hills(rand,250,"#75ecbe","#16c29e")
    for x,y in [(20,61),(48,89),(439,81),(469,46),(-8,180),(463,205)]:
        stripe(x-9,y,18,103,"#fa375f")
        mint(x,y,18 if x in (48,439) else 27)
    for x,y,r in [(0,259,31),(37,262,23),(78,271,19),(392,267,21),(422,268,32),(468,260,38)]:
        mint(x,y,r)
    sparkles(rand,53,263,55,"#fff9cf")
    return "#ed4369"


def gear(x,y,r,c,body):
    for i in range(12):
        t=i*pi/6
        polygon([(x+cos(t+dt)*n*r,y+sin(t+dt)*n*r)
                 for dt,n in [(-.16,.74),(-.09,1),(.09,1),(.16,.74)]],c)
    for fraction,shade in [(.83,c),(.73,"#974347"),(.68,body),(.38,c),(.19,"#753451")]:
        oval(x,y,r*fraction,r*fraction,shade)
    for i in range(6):
        t=i*pi/3
        oval(x+cos(t)*r*.53,y+sin(t)*r*.53,r*.105,r*.105,"#773051")


def watch(x,y,r):
    oval(x,y,r+4,r+4,INK)
    oval(x,y,r+2,r+2,"#e99344")
    oval(x,y,r,r,"#ffe6aa")
    for i in range(12):
        t=i*pi/6
        line([(x+cos(t)*r*.76,y+sin(t)*r*.76),(x+cos(t)*r*.9,y+sin(t)*r*.9)],INK,r*.06)
    line([(x+r*.36,y-r*.46),(x,y),(x-r*.49,y-r*.45)],"#5d2555",r*.1)
    oval(x,y,r*.12,r*.12,ROSE)


def clockworks(rand):
    sky("#2e245c","#a24f83","#462355")
    for x in range(20,480,52):
        line([(x,0),(x,272)],"#412059",5)
        line([(x,0),(x,272)],"#cf6c58",2)
    for y in range(21,272,72):
        for h,c in [(17,INK),(14,"#da6d47"),(4,"#ffe682")]:
            line([(0,y),(480,y)],c,h)
        for x in range(11,480,52):
            roundbox(x,y-10,14,20,4,"#893b4c")
            oval(x+7,y,4,4,"#ffdd6b")
    for x,y,r in [(9,95,43),(65,30,63),(372,67,67),(313,134,33),(158,124,53),
                  (15,229,59),(452,172,59),(430,264,55),(127,269,46)]:
        gear(x,y,r,"#e6802d","#e49d41")
    for x,y,r in [(0,22,40),(459,42,51),(294,265,34),(70,258,27),
                  (202,72,36),(383,206,49)]:
        gear(x,y,r,"#ffcf5e","#ff8842")
    for x,y,r in [(243,75,42),(24,213,28),(463,239,31),(450,49,25)]:watch(x,y,r)
    sparkles(rand,11,260,56,"#fff7d2")
    return "#f89b24"


def fir(x,y,w):
    for j in (2,1,0):
        u=y-j*w*.72
        for dy,c in [(5,"#423a92"),(2,"#5088cb"),(0,"#e6ffff")]:
            polygon([(x-w,u+dy),(x,u-w*1.3+dy),(x+w,u+dy)],c)


def fortress(rand):
    sky("#332682","#488dde","#9adffa")
    oval(385,61,36,36,"#d8fffd")
    for x in range(0,520,112):
        mountain(x,rand.randrange(24,79),130,"#4864b3","#3b4690","#90e8eb")
    for x,y,w in [(122,68,49),(182,86,41),(243,39,63),(315,75,41),(384,82,56)]:
        roundbox(x-w/2,y,w,110,2,"#40388f")
        roundbox(x-w/2,y,w*.75,110,2,"#639ddd")
        for j in range(3):roundbox(x-w/2+j*w*.41,y-11,w*.21,20,2,"#bbfcff")
        roundbox(x-w/2-4,y,w+8,9,3,"#f6ffff")
        window(x,y+17,14,"#bbfff9")
        line([(x,y-9),(x,y-33)],WHITE,1.5)
        polygon([(x,y-33),(x+15,y-28),(x,y-21)],ROSE)
    hills(rand,234,"#5d8acc","#b5ecf9")
    hills(rand,270,"#4484d6","#edfbff")
    for x,y,w in [(13,112,41),(56,119,22),(458,115,39),(23,253,38),(133,266,19),
                  (417,268,19),(471,251,45)]:fir(x,y,w)
    sparkles(rand,5,272,124,"#ffffff")
    return "#6271f1"


def crystal(x,y,w,h,c1,c2,c3):
    polygon([(x,y-h),(x-w,y-h*.72),(x-w,y),(x+w,y),(x+w,y-h*.72)],INK)
    polygon([(x,y-h+2),(x-w+1,y-h*.72),(x-w+1,y),(x+w-1,y),(x+w-1,y-h*.72)],c1)
    polygon([(x,y-h+2),(x-w+1,y-h*.72),(x-w+1,y),(x-1,y),(x+w*.26,y-h*.65)],c2)
    polygon([(x-w+1,y-h*.72),(x+1,y-h*.65),(x+w-1,y-h*.72),(x,y-h+2)],c3)
    line([(x-w+2,y-h*.71),(x-w+2,y-h*.4)],WHITE,1.4)
    star(x,y-h+3,6,WHITE)


def crystals(rand):
    sky("#201049","#9f409f","#3d197e")
    for i in range(8):
        x=i*70-15
        polygon([(x,0),(x+32,0),(240,214)],(221,177,255,32))
    sparkles(rand,0,139,113,"#fff3f6")
    water(132,"#21c3dd","#35248a",rand)
    palettes=[("#605adc","#5bc5ec","#a8fffe"),("#9a3ac3","#ef65e9","#ffccfd"),
              ("#4d38c0","#8982f4","#ccdfff")]
    for x in range(0,491,47):
        crystal(x,156,rand.randrange(15,33),rand.randrange(65,130),*palettes[rand.randrange(3)])
    for x,y in [(188,93),(298,78),(243,53)]:
        cake(x,y,40 if y>60 else 50,2)
    for x,y in [(41,136),(442,140),(30,268),(406,286),(480,253)]:
        for i in range(-2,3):
            crystal(x+i*21,y+8*abs(i),rand.randrange(12,18),rand.randrange(47,103),
                    *palettes[(i+x)%3])
    sparkles(rand,52,264,89,"#fffbdc")
    return "#e95ace"


def scenes():
    out = ""
    for i,paint in enumerate((honey,reef,mountains,springs,manor,jungle,palace,clockworks,fortress,crystals),10):
        route(paint(Random(i*293)))
        a.art=a.art.resize((480,272),Image.Resampling.LANCZOS).quantize(160,dither=Image.Dither.NONE).convert("RGB")
        out += a.picture("adventure"+str(i))
    for kind,suffix in (("uint16_t","Colors"),("uint8_t","Data")):
        out+="static const "+kind+"* const adventure"+suffix+"[] = {"+",".join(
            "adventure"+str(i)+suffix for i in range(10,20))+"};\n"
    return out


def pip():
    # White bunny, open face for expression overlays, ear dipped in pink candy.
    for x,y,d in [(34,30,-1),(78,30,1)]:
        points=[(x-d*5,y+13),(x,y),(x+d*4,y-14)]
        for side,off,color in [(25,0,INK),(20,0,"#f1bcf2"),(17,-1,WHITE),(9,0,"#fa7d9f")]:
            line([(u+off,v) for u,v in points],color,side)
        oval(x+d*4-2,y-16,3,3,"#ffccd3")
    for x,d in [(25,-1),(87,1)]:
        for w,c in [(16,INK),(11,"#fac9ed"),(9,WHITE)]:
            line([(x,83),(x+12*d,71 if d==1 else 88)],c,w)
    for x in (44,68):
        oval(x,99,14,10,INK)
        oval(x,98,12,8,"#f7bce6")
        oval(x-2,96,10,5,WHITE)
    oval(56,82,29,24,INK)
    oval(56,81,26,22,"#f0aee8")
    oval(54,78,24,22,WHITE)
    oval(56,90,11,9,"#ffc9cb")
    for x in (44,68):
        oval(x,82,11,11,INK)
        oval(x,82,9,9,"#0ba0b9")
        oval(x,80,8,7,"#73fbdd")
    for x,y,w,h,color in [(56,54,39,33,INK),(56,54,36.5,30,"#e8a5da"),
                          (55,51.5,35,28.5,"#fed6cd"),(55,50,34,26.5,WHITE)]:
        oval(x,y,w,h,color)
    for x in (30,82):
        oval(x,62,7,4,"#ffadb2")
        oval(x-2,61,2,1,"#ffe0cc")
    for x,y,col in [(34,33,"#ff8798"),(38,36,"#b994fe"),(30,39,"#ffd14c")]:
        line([(x,y),(x+2,y-2)],col,2)
    # Tiny lemon star on the bow.
    star(56,84,12,INK,5)
    star(56,84,9,"#ffa72d",5)
    star(56,83,7,"#ffec5d",5)
    oval(54,81,1.5,1,WHITE)


def expression(mood):
    # Coordinates relative to top-left (28,25) on the 112px portrait.
    for x in (13,43):
        if mood in (0,2,3):
            oval(x,28,5.5,7.5,INK)
            oval(x+1,31,3.4,3,"#ae5293")
            oval(x-1.5,25.5,2.5,2.6,WHITE)
            oval(x+2.5,30,.9,.9,WHITE)
            if mood==2:
                ribbon([(x-6,21 if x==13 else 16),(x,18),(x+6,16 if x==13 else 21)],2,INK)
        elif mood==1:
            ribbon([(x-5,29),(x,25),(x+5,29)],3.4,INK)
    oval(28,32,3.3,2,"#bf4269")
    if mood==2:
        oval(28,40,4,5,INK)
        oval(28,42,2.5,1.7,"#f3648f")
    elif mood==1:
        oval(28,40,8,7,INK)
        oval(28,43,5.5,2.8,"#ff7592")
    elif mood==3:
        ribbon([(22,42),(28,39),(34,42)],2.4,INK)
        oval(12,37,3,4,"#54c7fb")
        oval(11,36,1,1.4,WHITE)
    else:
        ribbon([(21,35),(23,38),(26,38),(28,35),(30,38),(33,38),(35,35)],2.5,INK)


def crown(x,y,r):
    for scale,color,off in [(1,INK,1),(.88,"#f0922b",0),(.79,"#ffda4d",-1)]:
        pts=[(-1,-.91),(-.43,-.54),(0,-1.14),(.43,-.54),(1,-.91),(.73,0),(-.73,0)]
        polygon([(x+u*r*scale,y+v*r*scale+off) for u,v in pts],color)
    for dx,dy in [(-.96,-.89),(0,-1.1),(.96,-.89)]:
        oval(x+dx*r,y+dy*r,r*.14,r*.14,INK)
        oval(x+dx*r,y+dy*r,r*.1,r*.1,"#ffd245")
    roundbox(x-r*.8,y-r*.18,r*1.6,r*.34,r*.14,INK)
    roundbox(x-r*.75,y-r*.12,r*1.5,r*.2,r*.1,"#fff091")
    oval(x,y-r*.31,r*.2,r*.27,"#b14254")
    oval(x,y-r*.33,r*.15,r*.2,"#ff3e76")
    oval(x-r*.035,y-r*.41,r*.06,r*.065,WHITE)


def baker():
    for w,c in [(2,INK),(0,"#edc5db")]:
        roundbox(11-w,25,38+2*w,29+w,4,c)
        for x,y,r in [(17,28,14),(43,28,14),(30,20,16)]:
            oval(x,y,r+w,r+w,c)
    for x,y,r in [(16,26,12),(42,25,12),(30,18,14)]:
        oval(x,y,r,r,WHITE)
    roundbox(13,27,30,22,3,WHITE)
    for x in (20,30,40):line([(x,35),(x-1,45)],"#e39aba",2)
    roundbox(9,45,42,10,4,INK)
    roundbox(10,46,40,8,4,"#fb4472")
    roundbox(12,47,31,2,1,"#ff9cb2")


def pilot():
    for x in (22,38):
        oval(x,32,17,18,INK)
        oval(x,31,15,16,"#d7744e")
    roundbox(3,28,54,20,8,INK)
    roundbox(6,30,48,15,7,"#ae5747")
    for x in (17,43):
        oval(x,36,14,14,INK)
        oval(x,36,12,12,"#ffb641")
        oval(x,36,10,10,"#2c5478")
        oval(x-1,34,8,7,"#00bada")
        line([(x-6,35),(x,29)],WHITE,3)
        line([(x,39),(x+5,34)],"#89ffff",2)


def wizard():
    polygon([(9,45),(29,3),(49,9),(35,13),(46,46)],INK)
    polygon([(13,45),(30,6),(43,9),(32,12),(42,45)],"#8e51ed")
    polygon([(19,35),(30,9),(29,32)],"#b48ffa")
    oval(30,46,29,9,INK)
    oval(30,45,27,7,"#7231cb")
    roundbox(13,37,33,7,3,"#ee3779")
    star(32,39,10,"#ffdf66",5)
    star(30,21,4,"#fff598")
    star(49,11,6,"#ffca36")


def baron():
    # Baron Brulee is a flan with a glazed top, crown and chocolate moustache.
    oval(48,84,46,9,INK)
    oval(48,82,44,8,"#ffb56f")
    oval(48,80,41,7,"#fff8db")
    for width,c in [(0,INK),(3,"#d97239"),(6,"#ffae46")]:
        polygon([(19+width,32),(77-width,32),(89-width,74),(7+width,74)],c)
        oval(48,74,41-width,10-width*.33,c)
    polygon([(27,32),(58,32),(66,75),(15,75)],"#ffdf73")
    oval(48,34,30,10,INK)
    oval(48,33,28,9,"#a13d30")
    oval(46,31,26,7,"#e86122")
    for x,y in [(28,42),(35,39),(60,41),(67,45),(72,39)]:
        line([(x,34),(x,y)],"#ae3a28",6)
        oval(x-1,y-2,1,1.5,"#ec6f35")
    crown(48,30,21)
    for x,d in [(34,1),(62,-1)]:
        oval(x,54,6,7,INK)
        oval(x,55,2.5,2.5,"#ff7574")
        oval(x-1.5,52,1.9,1.9,WHITE)
        line([(x-8*d,46),(x+8*d,52)],INK,4)
        ribbon([(48,67),(48-d*8,66),(48-d*19,70),(48-d*29,64)],7,INK)
        oval(48-d*10,67,11,6,INK)
        oval(48-d*11,64,5,1,"#7e4072")
    oval(48,62,6,4,"#c85940")
    oval(47,61,4,2.7,"#f59159")
    polygon([(43,75),(55,75),(48,83)],INK)


def hidden():
    for dy,r,c in [(1,15,INK),(0,14,"#764bc9"),(-1,12,"#af66db")]:
        oval(16,16+dy,r,r,c)
    oval(15,13,10,9,"#60309f")
    ribbon([(11,11),(13,8),(18,8),(21,11),(19,15),(16,17),(16,19)],3.2,"#ffdd55")
    oval(16,23,2,2,"#fff396")
    star(26,6,4,WHITE)


def honeycomb():
    honeycell(16,16,16,"#ab4e2c","#ffee6e","#fdad20")
    honeycell(16,16,12,"#dc7125","#f5991c",(0,0,0,0))
    for x in (10,21):
        roundbox(x,21,4,7,2,"#ffc521")
        oval(x+1,25,1,1.3,"#ffff90")


def cycling():
    for i,c in enumerate(["#fc4f8b","#ff9047","#ffe552","#58ec94","#42ceff","#c970ff"]):
        arc(16,16,15,15,i*60,i*60+58,c,3.5)
    polygon([(23,1),(29,6),(22,9)],WHITE)
    polygon([(9,31),(3,26),(10,23)],WHITE)


def glaze(filled):
    if filled:
        roundbox(0,0,32,32,6,"#96288b")
        roundbox(.6,.6,31,31,6,"#fff2ed")
        roundbox(1.6,1.6,29,29,5,"#ff73bd")
        roundbox(3,3,26,26,5,"#d13b9b")
        for x,y in [(5,4),(8,27),(25,26),(27,5)]:
            line([(x,y),(x+2,y-1)],"#ffcf49",1.4)
        star(26,5,4,WHITE)
    else:
        roundbox(0,0,32,32,5,"#9d538c")
        roundbox(1,1,30,30,4,"#46245f")
        for x in (4,28):
            for y in (4,28):oval(x,y,1,1,"#d583bc")


def pet():
    for x in (7,25):
        oval(x,9,6,6,INK)
        oval(x,9,4,4,"#ffad6e")
    oval(16,18,14,12,INK)
    oval(16,17,12,11,"#ffe495")
    oval(16,21,7,6,WHITE)
    for x in (10,22):
        oval(x,16,2,2.6,INK)
        oval(x-.6,15,.7,.7,WHITE)
    oval(16,20,2.5,1.8,INK)
    line([(14,23),(16,22),(18,23)],INK,1.1)


def stack(depth):
    for i in range(depth):
        y=24-i*(18/(depth-1))
        roundbox(1,y-2,30,9,4,"#68285d")
        roundbox(2,y-3,28,8,4,["#ec83bd","#b88aea","#7ed4fe"][i%3])
        roundbox(3,y-2,24,2,1,"#fff6eb")
    oval(16,5,14,4,WHITE)
    for x in (6,15,22):
        roundbox(x,4,5,7,2,WHITE)
    line([(7,5),(9,4)],"#ed528b",2)
    line([(20,3),(22,5)],"#46cacc",2)


def nozzle():
    roundbox(1,0,30,31,6,INK)
    roundbox(2,1,28,27,6,"#835ccd")
    roundbox(4,4,24,20,5,"#432055")
    roundbox(1,20,30,9,3,INK)
    roundbox(2,21,28,7,2,"#ffb54f")
    roundbox(4,22,24,2,1,"#fff7d7")
    for x in (5,24):oval(x,4,1.5,1.5,"#fff380")


def generate_art():
    out=sprites("pipBody",112,[pip])
    out+=sprites("pipFace",56,[lambda m=m:expression(m) for m in range(4)])
    out+=sprites("pipHat",60,[baker,pilot,wizard,lambda:crown(30,47,24)])
    out+=sprites("baron",96,[baron])
    out+=sprites("treat",32,[hidden,honeycomb,cycling,lambda:glaze(True),lambda:glaze(False),pet,
                             lambda:stack(3),lambda:stack(4),lambda:stack(5),nozzle])
    return out


if __name__ == "__main__":
    output="// Generated by tools/adventure.py\n#pragma once\n#include <stdint.h>\n"
    (a.ROOT/"story_art.h").write_bytes((output+scenes()+generate_art()).encode("ascii"))
