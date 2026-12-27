"""Rebuild candies.h with Python and Pillow. All coordinates are in sprite pixels."""
from math import cos, sin, pi, hypot
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw

# Overscan lets us rotate sweets before adding their shadows.
S = 12
SIZE = (40 * S,) * 2
CX, CY = 16, 15.2
NAMES = ("Heart", "Star", "Ring", "Lime", "Jewel", "Twist")


def coord(x):
    return round((x + 4) * S)


def path(*steps):
    """A filled contour. Give an endpoint for a line or two controls and an endpoint for a cubic."""
    points = []
    for step in steps:
        if len(step) == 2:
            points.append(step)
            continue
        x, y = points[-1]
        a, b, c, d, e, f = step
        for k in range(1, 33):
            t = k / 32
            u = 1 - t
            points.append((u**3*x + 3*u*u*t*a + 3*u*t*t*c + t**3*e,
                           u**3*y + 3*u*u*t*b + 3*u*t*t*d + t**3*f))
    m = Image.new("L", SIZE)
    ImageDraw.Draw(m).polygon([(coord(x), coord(y)) for x, y in points], 255)
    return m


def oval(x, y, rx, ry=None, radius=None):
    ry = ry or rx
    m = Image.new("L", SIZE)
    box = tuple(map(coord, (x-rx, y-ry, x+rx, y+ry)))
    if radius is None:
        ImageDraw.Draw(m).ellipse(box, 255)
    else:
        ImageDraw.Draw(m).rounded_rectangle(box, round(radius*S), 255)
    return m


def turn(m, angle):
    return m.rotate(angle, center=(coord(CX), coord(CY)))


def gradient(stops):
    ramp = Image.new("RGB", (1, SIZE[1]))
    for (top, start), (bottom, end) in zip(stops, stops[1:]):
        a, b = bytes.fromhex(start), bytes.fromhex(end)
        for y in range(coord(top), coord(bottom)):
            t = (y - coord(top)) / (coord(bottom) - coord(top))
            ramp.putpixel((0, y), tuple(round(x+(z-x)*t) for x, z in zip(a, b)))
    ramp.paste(tuple(bytes.fromhex(stops[0][1])), (0, 0, 1, coord(stops[0][0])))
    ramp.paste(tuple(bytes.fromhex(stops[-1][1])), (0, coord(stops[-1][0]), 1, SIZE[1]))
    return ramp.resize(SIZE, Image.Resampling.NEAREST)


class Sweet:
    def __init__(self, outline, color):
        self.outline = outline
        self.image = Image.new("RGBA", SIZE)
        self.paint(outline, color)

    def paint(self, mask, color, alpha=255):
        mask = ImageChops.multiply(mask, self.outline)
        if alpha < 255:
            mask = mask.point(lambda v: v * alpha / 255)
        fill = Image.new("RGB", SIZE, "#" + color) if isinstance(color, str) else gradient(color)
        fill.putalpha(mask)
        self.image.alpha_composite(fill)

    def finish(self, angle=0):
        face = turn(self.image, angle)
        result = Image.new("RGBA", SIZE)
        shade = Image.new("RGBA", SIZE, "#120833")
        shade.putalpha(face.getchannel("A").point(lambda x: x * 0.86))
        result.alpha_composite(shade, (0, round(1.7*S)))
        result.alpha_composite(face)
        sprite = result.crop((4*S, 4*S, 36*S, 36*S)).resize((32, 32), Image.Resampling.BOX)
        # At alpha 1 Pillow can round all premultiplied channels to black.
        # Drop these samples to keep the RGB565 zero key strictly transparent.
        sprite.putalpha(sprite.getchannel("A").point(lambda x: x if x > 1 else 0))
        return sprite


def heart():
    def shape(scale, dy=0):
        contour = [(16, 6.3), (10.2, -1.9, 1.5, 3.4, 1.5, 10.9),
                   (1.5, 17.3, 8.9, 24.7, 14.5, 28.5), (15.5, 29.2, 16.5, 29.2, 17.5, 28.5),
                   (23.1, 24.7, 30.5, 17.3, 30.5, 10.9), (30.5, 3.4, 21.8, -1.9, 16, 6.3)]
        return path(*(tuple(16+(v-16)*scale if i%2 == 0 else 15+(v-15)*scale+dy
                            for i, v in enumerate(step)) for step in contour))
    s = Sweet(shape(1), "820c42")
    s.paint(shape(.94, -.35), [(3, "ffc0af"), (11, "ff3764"), (20, "c61347"), (28, "ff4077")])
    s.paint(shape(.85, -.85), [(4, "ff818f"), (13, "ff264c"), (19, "eb0635"), (26, "ff525a")])
    s.paint(path((4, 11), (4, 4, 11, 2, 15.8, 9), (12, 13, 7, 10, 4.5, 13)), "ffb9b0", 148)
    s.paint(path((5.4, 10.5), (4.8, 7, 9, 4.2, 11.4, 6.1),
                 (13, 7.7, 10.2, 7.8, 8.2, 10.4), (7, 12, 5.6, 12, 5.4, 10.5)), "fff9e8")
    s.paint(oval(6.5, 14, 1.1), "ffe9e0")
    s.paint(path((18, 8.9), (20, 4, 26.5, 4, 27, 10), (25, 7.5, 22.5, 8.4, 18, 8.9)), "ffccbf", 212)
    s.paint(path((17, 24), (19, 21.6, 22, 21, 26.6, 14), (25, 19, 20, 24.2, 17, 24)), "ff9387")
    return s.finish()


def star():
    def shape(r, y):
        points = []
        for i in range(10):
            a = i*pi/5
            d = r if i%2 == 0 else .565*r
            points.append((16+d*sin(a), y-d*cos(a)))
        steps = []
        for i, (x, y) in enumerate(points):
            def trim(other):
                dx, dy = other[0]-x, other[1]-y
                f = (3.55 if i%2 == 0 else 1.1) / hypot(dx, dy)
                return (x+dx*f, y+dy*f)
            steps.extend((trim(points[i-1]), (x, y, x, y, *trim(points[(i+1)%10]))))
        return path(*steps)
    s = Sweet(shape(16.4, 16.3), "9d4310")
    s.paint(shape(15.45, 15.95), [(1, "ffffb7"), (12, "ffed47"), (18, "ff9c0c"), (28, "ffe650")])
    s.paint(shape(13.65, 15.4), [(2, "fff080"), (12, "ffdd1f"), (21, "ffc000"), (26, "ffec2d")])
    s.paint(path((4, 11.3), (11, 10.2), (16, 3), (16, 12.3), (9, 16)), "fff585", 134)
    s.paint(path((14, 9), (14, 8.1, 15.7, 3.9, 16.1, 5.3),
                 (17.3, 8.3, 14.6, 12.5, 14, 9)), "fffff6")
    s.paint(path((6, 12.3), (6.6, 10.9, 12.9, 10.2, 12.4, 11.4),
                 (12, 13, 5.2, 15.1, 6, 12.3)), "ffffff")
    s.paint(oval(9.6, 15.5, 1), "fffddc")
    s.paint(path((17.2, 21), (20.8, 18.5), (22.2, 23.6)), "fff88c", 199)
    return s.finish()


def ring():
    shape = ImageChops.subtract(oval(16, 15, 14.4), oval(16, 15, 4.6))
    s = Sweet(shape, "09288a")
    s.paint(oval(16, 14.6, 13.6), [(1, "bffcff"), (11, "009bff"), (21, "154aca"), (28, "39dafa")])
    s.paint(oval(16, 14.1, 12.45), [(2, "78faff"), (13, "03dfff"), (21, "0076ed"), (26, "40dcff")])
    s.paint(oval(16, 14.2, 6.55), [(7, "0083e1"), (14, "2471d9"), (19, "98ffff")])
    s.paint(oval(16, 14.6, 5.75), [(9, "102a91"), (17, "055cd8"), (20, "149aca")])
    s.paint(path((5.2, 12), (5, 6.8, 11.5, 2.2, 16.6, 3.7),
                 (19, 5.1, 15.6, 7.4, 12.1, 8.4), (7.9, 10, 7.1, 14, 5.2, 12)), "85f8ff")
    s.paint(path((6.9, 9), (7, 6.6, 12, 3.3, 14.8, 4.5),
                 (17.4, 6.7, 8.1, 12.1, 6.9, 9)), "ffffff")
    s.paint(oval(5.9, 12.8, 1.3), "ffffff")
    s.paint(path((17.1, 24), (21.8, 22.7, 23.5, 19.1, 26.7, 14.8),
                 (26.1, 21.8, 21, 25, 17.1, 24)), "8af9ff", 218)
    return s.finish()


def lime():
    s = Sweet(oval(16, 15.3, 13, 13, 6.4), "07513b")
    s.paint(oval(16, 15, 12.2, 12, 5.8), [(3, "e8ff93"), (13, "7ce821"), (22, "009544"), (27, "99ff6a")])
    s.paint(oval(16, 14.2, 10.9, 10.6, 5.5), [(4, "c6ff5a"), (11, "6be930"), (21, "00b952"), (25, "57ef61")])
    s.paint(oval(15, 10, 9.4, 5.4, 4.1), [(4, "e2ff95"), (15, "78f659")], 185)
    s.paint(path((6, 10), (5.9, 5.9, 9.4, 4.6, 14, 5.5),
                 (17.3, 6.6, 11.4, 7.7, 9.9, 10.1), (8.8, 12, 6.4, 12.1, 6, 10)), "fcffdf")
    s.paint(oval(7.4, 14.5, 1.25), "efffba")
    s.paint(path((15, 23), (22.4, 22.5, 23, 20, 25, 15),
                 (25.3, 23.4, 23, 24.7, 15, 23)), "bcff67", 205)
    return s.finish(8)


def jewel():
    s = Sweet(path((14, 1.2), (18, 1.2), (29.8, 11.2), (30.2, 14.3),
                   (18, 29), (14, 29), (1.8, 14.3), (2.2, 11.2)), "4c087e")
    s.paint(path((14, 2), (18, 2), (29, 11.6), (29.2, 14), (17.3, 28), (14.7, 28),
                 (2.8, 14), (3, 11.6)), [(2, "ffd2ff"), (12, "d751ff"), (20, "8214db"), (28, "f8a1ff")])
    s.paint(path((3.4, 12.5), (16, 2.8), (28.6, 12.5), (16, 27.2)), "8c29ef")
    s.paint(path((3.4, 12.5), (16, 2.8), (10.2, 12.5)), "ec96ff")
    s.paint(path((16, 2.8), (22.3, 12.5), (10.2, 12.5)), "da58ff")
    s.paint(path((22.3, 12.5), (28.6, 12.5), (16, 2.8)), "b43dff")
    s.paint(path((3.4, 12.5), (10.2, 12.5), (16, 27.2)), "aa3eff")
    s.paint(path((28.6, 12.5), (22.3, 12.5), (16, 27.2)), "690ac7")
    s.paint(path((10.2, 12.5), (16, 27.2), (22.3, 12.5)), [(12, "bf33ff"), (20, "9b12fb"), (27, "fa62ff")])
    s.paint(path((8, 13), (14.5, 6.8), (17.5, 6.8), (24, 13), (16, 22)),
            [(7, "f88dff"), (13, "d13aff"), (21, "9c11ee")])
    s.paint(path((21, 10.2), (25.6, 12.5), (19.5, 18.2), (22.2, 12.6)), "ffb8ff", 193)
    s.paint(path((7.2, 10.9), (13.5, 5.7), (16.3, 5.7), (11.2, 10.9)), "fff6ff")
    s.paint(oval(8.2, 13.5, 1.2), "ffecff")
    return s.finish()


def twist():
    s = Sweet(oval(16, CY, 15.6, 10.2, 10.2), "962639")
    s.paint(oval(16, 15, 14.8, 9.4, 9.4), [(5, "ffeaa6"), (13, "ffa100"), (21, "e43903"), (25, "ffa825")])
    s.paint(oval(16, 14.5, 13.8, 8.4, 8.4), [(6, "ffdc72"), (11, "ff9218"), (18, "ff5900"), (23, "ffaf08")])
    s.paint(path((11.6, 5.8), (16.6, 5.6), (22, 9, 24.5, 19, 21.5, 23.7), (16.4, 24.1),
                 (18.2, 17.2, 16.9, 10.9, 11.6, 5.8)),
            [(6, "fff4bf"), (12, "fffefd"), (19, "fff6ce"), (24, "ff9362")])
    s.paint(oval(12, 9.7, 6, 2.8), "fffad4", 75)
    s.paint(path((6, 11), (6.2, 8, 10.7, 7.6, 11.5, 8.6), (12.3, 10.4, 5.7, 14.1, 6, 11)), "fffef4")
    s.paint(oval(4.9, 14.8, 1.1), "ffeec4")
    s.paint(path((22.8, 20.3), (25, 19, 27, 17.8, 28.2, 13),
                 (28.7, 16.9, 25.6, 20.2, 22.8, 20.3)), "ffdb62")
    return s.finish(34)


def candy(index):
    """Return a 32 x 32 RGBA image, indexed from 0 to 5."""
    return (heart, star, ring, lime, jewel, twist)[index]()


def write_header():
    pieces = []
    for i in range(6):
        pixels = candy(i).load()
        pieces.append([pixels[x, y] for y in range(32) for x in range(32)])
    def block(name, fmt, transform):
        rows = ["static const " + name + "[6][32*32] = {"]
        for title, data in zip(NAMES, pieces):
            rows.append("    {  // " + title)
            for j in range(0, len(data), 16):
                row = (format(transform(*p), fmt) for p in data[j:j+16])
                rows.append("        " + ", ".join(row) + ",")
            rows.append("    },")
        return "\n".join(rows + ["};\n"])

    def rgb(r, g, b, a):
        return ((r >> 3) << 11 | (g >> 2) << 5 | b >> 3) if a else 0

    output = Path(__file__).resolve().parent.parent / "candies.h"
    output.write_bytes(("// Generated by tools/candies.py\n#pragma once\n#include <stdint.h>\n\n"
                        + block("uint16_t candies", "#06x", rgb) + "\n"
                        + block("uint8_t opacity", "3", lambda r, g, b, a: a)).encode("ascii"))


if __name__ == "__main__":
    write_header()
