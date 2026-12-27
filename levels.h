/* Campaign records for engine.S, 80 bytes each. Rows read left to right.
 * moves, colors, score target (0 uses objectives), two and three star scores
 * then up to two orders (color ID, count). Colors 1..6 follow candies.h.
 * . candy   # gap   j/J jelly layers   f/F frosting layers   c chocolate   v fruit
 * a cage   k key   t chest   p portal entrance   q exit   b belt (3x2, top left)
 * h honey cage   r color cycle   m mystery   3/4/5 layers   s hidden creature
 * P/Q second portal pair   z glaze   d/e/w power, bomb and blocker dispensers
 * x bomb   | fence on right   - fence below   g generator   u first order gate
 */
    .section .rodata.sr_campaign,"a"
    .balign 4
sr_campaign:
    /* Level 1 */
    .long 18, 5, 750, 1050, 1500
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"

    /* Level 2 */
    .long 18, 5, 850, 1200, 1750
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"

    /* Level 3 */
    .long 19, 6, 900, 1300, 1750
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"

    /* Level 4 */
    .long 16, 5, 0, 850, 1450
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "..jjjj.."
    .ascii "..jjjj.."
    .ascii "..jjjj.."
    .ascii "........"
    .ascii "........"

    /* Level 5 */
    .long 17, 5, 0, 1050, 1600
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".jj..jj."
    .ascii ".jj..jj."
    .ascii "........"
    .ascii ".jj..jj."
    .ascii ".jj..jj."
    .ascii "........"

    /* Level 6 */
    .long 19, 5, 0, 1200, 1850
    .byte 0, 0, 0, 0
    .ascii "...jj..."
    .ascii "..jjjj.."
    .ascii ".jj..jj."
    .ascii "jj....jj"
    .ascii ".jj..jj."
    .ascii "..jjjj.."
    .ascii "...jj..."

    /* Level 7 */
    .long 15, 5, 0, 900, 1400
    .byte 1, 14, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"

    /* Level 8 */
    .long 17, 5, 0, 1050, 1700
    .byte 2, 12, 3, 12
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"

    /* Level 9 */
    .long 19, 6, 0, 1250, 1800
    .byte 4, 14, 6, 14
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"

    /* Level 10 */
    .long 18, 5, 0, 1150, 1800
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "..jJJj.."
    .ascii "..jJJj.."
    .ascii "..jJJj.."
    .ascii "........"
    .ascii "........"

    /* Level 11 */
    .long 20, 5, 0, 1250, 1950
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".J....J."
    .ascii ".jJ..Jj."
    .ascii "..jJJj.."
    .ascii ".jJ..Jj."
    .ascii ".J....J."
    .ascii "........"

    /* Level 12 */
    .long 22, 6, 0, 1400, 1950
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..jjjj.."
    .ascii ".jJJJJj."
    .ascii ".jJ..Jj."
    .ascii ".jJJJJj."
    .ascii "..jjjj.."
    .ascii "........"

    /* Level 13 */
    .long 15, 5, 0, 950, 1500
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "..ffff.."
    .ascii "..ffff.."
    .ascii "........"
    .ascii "........"

    /* Level 14 */
    .long 18, 5, 0, 1100, 1650
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii ".ff..ff."
    .ascii ".F....F."
    .ascii ".ff..ff."
    .ascii "........"
    .ascii "........"

    /* Level 15 */
    .long 20, 6, 0, 1300, 1800
    .byte 2, 10, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "...ff..."
    .ascii "..fFFf.."
    .ascii ".fFFFFf."
    .ascii "........"
    .ascii "........"

    /* Level 16 */
    .long 18, 5, 0, 1150, 1750
    .byte 0, 0, 0, 0
    .ascii "##....##"
    .ascii "#.jjjj.#"
    .ascii ".jj..jj."
    .ascii ".j....j."
    .ascii ".jj..jj."
    .ascii "#.jjjj.#"
    .ascii "##....##"

    /* Level 17 */
    .long 20, 5, 0, 1250, 1800
    .byte 5, 14, 1, 12
    .ascii "...##..."
    .ascii "...##..."
    .ascii "........"
    .ascii ".##..##."
    .ascii "........"
    .ascii "...##..."
    .ascii "...##..."

    /* Level 18 */
    .long 22, 5, 0, 1400, 2000
    .byte 0, 0, 0, 0
    .ascii "#......#"
    .ascii ".J....J."
    .ascii "..f..f.."
    .ascii "..####.."
    .ascii "..f..f.."
    .ascii ".J....J."
    .ascii "#......#"

    /* Level 19 */
    .long 18, 5, 0, 1100, 1700
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "...v...."
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"

    /* Level 20 */
    .long 21, 5, 0, 1300, 2000
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..v..v.."
    .ascii "........"
    .ascii "........"
    .ascii "..f..f.."
    .ascii "........"
    .ascii "........"

    /* Level 21 */
    .long 24, 6, 0, 1550, 2150
    .byte 0, 0, 0, 0
    .ascii "..v..v.."
    .ascii "........"
    .ascii ".f....f."
    .ascii "...##..."
    .ascii "..ff.f.."
    .ascii "........"
    .ascii "........"

    /* Level 22 */
    .long 17, 5, 0, 1050, 1550
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "...cc..."
    .ascii "........"
    .ascii "........"
    .ascii "........"

    /* Level 23 */
    .long 19, 5, 0, 1200, 1800
    .byte 3, 12, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "..c..c.."
    .ascii "........"
    .ascii "..c..c.."
    .ascii "........"
    .ascii "........"

    /* Level 24 */
    .long 21, 6, 0, 1300, 1900
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii ".jj..jj."
    .ascii ".jc..cj."
    .ascii ".jj..jj."
    .ascii "........"
    .ascii "........"

    /* Level 25 */
    .long 22, 5, 0, 1450, 2150
    .byte 1, 14, 0, 0
    .ascii "........"
    .ascii ".jj..jj."
    .ascii ".jF..Fj."
    .ascii "...ff..."
    .ascii ".jF..Fj."
    .ascii ".jj..jj."
    .ascii "........"

    /* Level 26 */
    .long 23, 6, 0, 1450, 2100
    .byte 6, 12, 2, 12
    .ascii "#......#"
    .ascii ".v....v."
    .ascii "...##..."
    .ascii "........"
    .ascii "...##..."
    .ascii "........"
    .ascii "........"

    /* Level 27 */
    .long 24, 5, 0, 1600, 2300
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..JJJJ.."
    .ascii ".f....f."
    .ascii ".c.##.c."
    .ascii ".f....f."
    .ascii "..JJJJ.."
    .ascii "........"

    /* Level 28 */
    .long 25, 6, 0, 1600, 2200
    .byte 5, 12, 0, 0
    .ascii "..v..v.."
    .ascii ".j....j."
    .ascii ".j.##.j."
    .ascii ".J....J."
    .ascii ".j.##.j."
    .ascii ".j....j."
    .ascii "........"

    /* Level 29 */
    .long 26, 5, 0, 1850, 2500
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".v....v."
    .ascii "...cc..."
    .ascii ".f....f."
    .ascii ".F....F."
    .ascii "...ff..."
    .ascii "........"

    /* Level 30 */
    .long 28, 6, 0, 1900, 2650
    .byte 0, 0, 0, 0
    .ascii "#......#"
    .ascii ".J....J."
    .ascii ".jF..Fj."
    .ascii "..c..c.."
    .ascii ".jF..Fj."
    .ascii ".J....J."
    .ascii "#..jj..#"

    /* Level 31 */
    .long 20, 5, 0, 1250, 1850
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "...aa..."
    .ascii "........"
    .ascii "...aa..."
    .ascii "........"
    .ascii "........"

    /* Level 32 */
    .long 21, 5, 0, 1300, 1900
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..a..a.."
    .ascii "...jj..."
    .ascii "........"
    .ascii "...jj..."
    .ascii "..a..a.."
    .ascii "........"

    /* Level 33 */
    .long 22, 6, 0, 1350, 1950
    .byte 3, 10, 0, 0
    .ascii "........"
    .ascii "...aa..."
    .ascii "..a....."
    .ascii ".a....a."
    .ascii ".....a.."
    .ascii "...aa..."
    .ascii "........"

    /* Level 34 */
    .long 22, 5, 0, 1350, 1950
    .byte 0, 0, 0, 0
    .ascii "..k..k.."
    .ascii "........"
    .ascii "........"
    .ascii "...tt..."
    .ascii "........"
    .ascii "........"
    .ascii "........"

    /* Level 35 */
    .long 22, 6, 0, 1400, 2050
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..k..k.."
    .ascii "........"
    .ascii ".tj..jt."
    .ascii "..jjjj.."
    .ascii "........"
    .ascii "........"

    /* Level 36 */
    .long 23, 5, 0, 1450, 2100
    .byte 0, 0, 0, 0
    .ascii "#......#"
    .ascii "....k..."
    .ascii "..a..a.."
    .ascii "...tt..."
    .ascii "..a..a.."
    .ascii "...k...."
    .ascii "#......#"

    /* Level 37 */
    .long 24, 6, 0, 1500, 2150
    .byte 2, 12, 0, 0
    .ascii "..k....."
    .ascii ".....k.."
    .ascii "...ff..."
    .ascii "..fttf.."
    .ascii "...ff..."
    .ascii "........"
    .ascii "........"

    /* Level 38 */
    .long 25, 6, 0, 1650, 2300
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..a..a.."
    .ascii ".a.JJ.a."
    .ascii "...aa..."
    .ascii ".a.JJ.a."
    .ascii "..a..a.."
    .ascii "........"

    /* Level 39 */
    .long 25, 5, 0, 1700, 2350
    .byte 0, 0, 0, 0
    .ascii "...kk..."
    .ascii "........"
    .ascii ".k....k."
    .ascii "..t..t.."
    .ascii "..j..j.."
    .ascii "..jaaj.."
    .ascii "........"

    /* Level 40 */
    .long 26, 6, 0, 1750, 2450
    .byte 0, 0, 0, 0
    .ascii ".k....k."
    .ascii "...aa..."
    .ascii "..j..j.."
    .ascii ".ajttja."
    .ascii "..j..j.."
    .ascii "...aa..."
    .ascii "...jj..."

    /* Level 41 */
    .long 20, 5, 0, 1250, 1850
    .byte 5, 14, 0, 0
    .ascii "........"
    .ascii "..p....."
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii ".....q.."
    .ascii "........"

    /* Level 42 */
    .long 21, 5, 0, 1350, 1900
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".....p.."
    .ascii "...jj..."
    .ascii "...jj..."
    .ascii "..q....."
    .ascii ".jjjj..."
    .ascii "........"

    /* Level 43 */
    .long 22, 6, 0, 1400, 2050
    .byte 3, 12, 0, 0
    .ascii "........"
    .ascii ".p......"
    .ascii "....ff.."
    .ascii "....ff.."
    .ascii "......q."
    .ascii "....ff.."
    .ascii "........"

    /* Level 44 */
    .long 23, 5, 0, 1500, 2150
    .byte 0, 0, 0, 0
    .ascii ".v......"
    .ascii "....p..."
    .ascii "..#..#.."
    .ascii "........"
    .ascii "..#..#.."
    .ascii "......q."
    .ascii "...jjj.."

    /* Level 45 */
    .long 24, 6, 0, 1550, 2200
    .byte 1, 12, 4, 12
    .ascii "...##..."
    .ascii "......p."
    .ascii "........"
    .ascii "...##..."
    .ascii ".q......"
    .ascii "........"
    .ascii "...##..."

    /* Level 46 */
    .long 24, 5, 0, 1550, 2200
    .byte 0, 0, 0, 0
    .ascii "..k..k.."
    .ascii "...p...."
    .ascii ".a....a."
    .ascii "..t..t.."
    .ascii ".a....a."
    .ascii ".....q.."
    .ascii "........"

    /* Level 47 */
    .long 25, 6, 0, 1600, 2250
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "....p..."
    .ascii ".J....J."
    .ascii "..ffFF.."
    .ascii ".J....J."
    .ascii "..q....."
    .ascii "........"

    /* Level 48 */
    .long 25, 5, 0, 1650, 2350
    .byte 4, 15, 0, 0
    .ascii ".v....v."
    .ascii "..p....."
    .ascii "...aa..."
    .ascii "........"
    .ascii "...aa..."
    .ascii ".....q.."
    .ascii "........"

    /* Level 49 */
    .long 26, 6, 0, 1750, 2450
    .byte 0, 0, 0, 0
    .ascii "..k..k.."
    .ascii ".J....J."
    .ascii "..p....."
    .ascii ".ft..tf."
    .ascii ".f....f."
    .ascii ".j...qj."
    .ascii "...jj..."

    /* Level 50 */
    .long 27, 6, 0, 1800, 2550
    .byte 2, 16, 0, 0
    .ascii "#..jj..#"
    .ascii "..p....."
    .ascii ".ja..aj."
    .ascii "........"
    .ascii ".ja..aj."
    .ascii ".....q.."
    .ascii "#..jj..#"

    /* Level 51 */
    .long 20, 5, 0, 1300, 1900
    .byte 2, 14, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "..b....."
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"

    /* Level 52 */
    .long 21, 5, 0, 1350, 1950
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "...jjj.."
    .ascii "..jb..j."
    .ascii "..j...j."
    .ascii "...jjj.."
    .ascii "........"
    .ascii "........"

    /* Level 53 */
    .long 22, 6, 0, 1450, 2050
    .byte 1, 10, 5, 10
    .ascii "#......#"
    .ascii "........"
    .ascii ".....b.."
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "#......#"

    /* Level 54 */
    .long 23, 5, 0, 1500, 2150
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".a....a."
    .ascii "..ff...."
    .ascii ".b...ff."
    .ascii ".......a"
    .ascii "........"
    .ascii "...aa..."

    /* Level 55 */
    .long 24, 6, 0, 1550, 2250
    .byte 0, 0, 0, 0
    .ascii ".k....k."
    .ascii "........"
    .ascii ".t.b..t."
    .ascii "........"
    .ascii "..JJJJ.."
    .ascii "........"
    .ascii "........"

    /* Level 56 */
    .long 24, 5, 0, 1600, 2300
    .byte 4, 14, 0, 0
    .ascii "..v...v."
    .ascii "..p....."
    .ascii "........"
    .ascii "...b...."
    .ascii "........"
    .ascii ".....q.."
    .ascii "........"

    /* Level 57 */
    .long 25, 6, 0, 1650, 2350
    .byte 0, 0, 0, 0
    .ascii "#..jj..#"
    .ascii "..a..a.."
    .ascii "....b..."
    .ascii "........"
    .ascii "..ff...."
    .ascii ".a....a."
    .ascii "#..jj..#"

    /* Level 58 */
    .long 26, 5, 0, 1700, 2400
    .byte 3, 14, 0, 0
    .ascii "...kk..."
    .ascii "........"
    .ascii ".t...p.."
    .ascii "..b....."
    .ascii "......t."
    .ascii ".q......"
    .ascii "..jJJj.."

    /* Level 59 */
    .long 26, 6, 0, 1750, 2450
    .byte 0, 0, 0, 0
    .ascii ".v....v."
    .ascii "...##..."
    .ascii "...ff..."
    .ascii "..b....."
    .ascii "........"
    .ascii ".J....J."
    .ascii "..j..j.."

    /* Level 60 */
    .long 27, 6, 0, 1850, 2600
    .byte 5, 16, 0, 0
    .ascii "........"
    .ascii ".Jp...J."
    .ascii "..a..a.."
    .ascii "...b...."
    .ascii "........"
    .ascii ".a...qa."
    .ascii "...jj..."

    /* Level 61 */
    .long 18, 5, 0, 1150, 1750
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "...x...."
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"

    /* Level 62 */
    .long 19, 5, 0, 1250, 1850
    .byte 3, 10, 0, 0
    .ascii "........"
    .ascii "..x....."
    .ascii "........"
    .ascii "........"
    .ascii ".....x.."
    .ascii "........"
    .ascii "........"

    /* Level 63 */
    .long 20, 6, 0, 1300, 1900
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..jjjj.."
    .ascii "...xx..."
    .ascii "........"
    .ascii "...jj..."
    .ascii "........"
    .ascii "........"

    /* Level 64 */
    .long 21, 5, 0, 1350, 1950
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".a....a."
    .ascii "..x....."
    .ascii "...aa..."
    .ascii ".....x.."
    .ascii ".a....a."
    .ascii "........"

    /* Level 65 */
    .long 22, 6, 0, 1450, 2050
    .byte 2, 12, 0, 0
    .ascii "...x...."
    .ascii "..ff...."
    .ascii "..ff...."
    .ascii "........"
    .ascii "....ff.."
    .ascii "....ff.."
    .ascii "........"

    /* Level 66 */
    .long 23, 5, 0, 1500, 2150
    .byte 0, 0, 0, 0
    .ascii ".k....k."
    .ascii "...xx..."
    .ascii "........"
    .ascii ".t....t."
    .ascii "........"
    .ascii "..jjjj.."
    .ascii "........"

    /* Level 67 */
    .long 24, 6, 0, 1550, 2200
    .byte 1, 13, 0, 0
    .ascii ".....p.."
    .ascii "...x...."
    .ascii ".j....j."
    .ascii "....jj.."
    .ascii "..q....."
    .ascii ".j....j."
    .ascii "........"

    /* Level 68 */
    .long 24, 5, 0, 1650, 2300
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..x..x.."
    .ascii "....b..."
    .ascii "........"
    .ascii ".x......"
    .ascii "..a..a.."
    .ascii "...aa..."

    /* Level 69 */
    .long 25, 6, 0, 1750, 2400
    .byte 4, 14, 0, 0
    .ascii ".v....v."
    .ascii "........"
    .ascii "..x..x.."
    .ascii "...##..."
    .ascii "........"
    .ascii "........"
    .ascii "........"

    /* Level 70 */
    .long 26, 6, 0, 1800, 2500
    .byte 0, 0, 0, 0
    .ascii "#......#"
    .ascii "..x..x.."
    .ascii ".j....j."
    .ascii "...ff..."
    .ascii ".J....J."
    .ascii "..f..f.."
    .ascii "#..jj..#"

    /* Level 71 */
    .long 20, 5, 0, 1300, 1950
    .byte 5, 15, 0, 0
    .ascii "........"
    .ascii "...|...."
    .ascii "...|...."
    .ascii "...|...."
    .ascii "...|...."
    .ascii "...|...."
    .ascii "........"

    /* Level 72 */
    .long 21, 5, 0, 1350, 2000
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..jjjj.."
    .ascii "........"
    .ascii "..----.."
    .ascii "........"
    .ascii "..jjjj.."
    .ascii "........"

    /* Level 73 */
    .long 22, 6, 0, 1450, 2100
    .byte 3, 12, 0, 0
    .ascii "........"
    .ascii ".|....|."
    .ascii "...aa..."
    .ascii "..-..-.."
    .ascii "...aa..."
    .ascii ".|....|."
    .ascii "........"

    /* Level 74 */
    .long 23, 5, 0, 1500, 2150
    .byte 0, 0, 0, 0
    .ascii "..k..k.."
    .ascii "..|.|..."
    .ascii "........"
    .ascii ".t....t."
    .ascii "...--..."
    .ascii ".ff..ff."
    .ascii "........"

    /* Level 75 */
    .long 24, 6, 0, 1600, 2250
    .byte 1, 12, 6, 12
    .ascii "#......#"
    .ascii "..-..-.."
    .ascii ".|....|."
    .ascii "...##..."
    .ascii ".|....|."
    .ascii "..-..-.."
    .ascii "#......#"

    /* Level 76 */
    .long 24, 5, 0, 1650, 2300
    .byte 0, 0, 0, 0
    .ascii ".v....v."
    .ascii "...|...."
    .ascii "...|...."
    .ascii "..j..j.."
    .ascii "..j..j.."
    .ascii "..-..-.."
    .ascii "...JJ..."

    /* Level 77 */
    .long 25, 6, 0, 1700, 2350
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".p..|..."
    .ascii "....|..."
    .ascii ".f.aa.f."
    .ascii "....|.q."
    .ascii ".J..|.J."
    .ascii "........"

    /* Level 78 */
    .long 25, 5, 0, 1750, 2400
    .byte 4, 15, 0, 0
    .ascii "........"
    .ascii "..x..x.."
    .ascii ".-....-."
    .ascii "..b....."
    .ascii "........"
    .ascii ".-....-."
    .ascii "..jjjj.."

    /* Level 79 */
    .long 26, 6, 0, 1800, 2550
    .byte 0, 0, 0, 0
    .ascii "..k..k.."
    .ascii ".j....j."
    .ascii "..-..-.."
    .ascii ".|.tt.|."
    .ascii "..-..-.."
    .ascii ".J....J."
    .ascii "..aaaa.."

    /* Level 80 */
    .long 27, 6, 0, 1900, 2650
    .byte 2, 16, 0, 0
    .ascii "#......#"
    .ascii ".f.||.f."
    .ascii "..p....."
    .ascii "...--..."
    .ascii ".....q.."
    .ascii ".f.||.f."
    .ascii "#..JJ..#"

    /* Level 81 */
    .long 20, 5, 0, 1350, 1950
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "...gc..."
    .ascii "........"
    .ascii "........"
    .ascii "........"

    /* Level 82 */
    .long 21, 5, 0, 1400, 2000
    .byte 1, 11, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "...cc..."
    .ascii "...g...."
    .ascii "........"
    .ascii "........"
    .ascii "........"

    /* Level 83 */
    .long 22, 6, 0, 1500, 2150
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..jjjj.."
    .ascii "........"
    .ascii "..cgc..."
    .ascii "........"
    .ascii "...jj..."
    .ascii "........"

    /* Level 84 */
    .long 23, 5, 0, 1550, 2200
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..a..a.."
    .ascii "...cg..."
    .ascii "...gc..."
    .ascii "........"
    .ascii "..a..a.."
    .ascii "........"

    /* Level 85 */
    .long 24, 6, 0, 1600, 2300
    .byte 3, 13, 0, 0
    .ascii "........"
    .ascii "..ff...."
    .ascii "........"
    .ascii "....gc.."
    .ascii "........"
    .ascii "....ff.."
    .ascii "........"

    /* Level 86 */
    .long 25, 5, 0, 1650, 2350
    .byte 0, 0, 0, 0
    .ascii "...kk..."
    .ascii "........"
    .ascii ".t....t."
    .ascii "..cg...."
    .ascii "........"
    .ascii ".jJJj..."
    .ascii "........"

    /* Level 87 */
    .long 25, 6, 0, 1700, 2450
    .byte 5, 14, 0, 0
    .ascii "........"
    .ascii ".....p.."
    .ascii "..c....."
    .ascii "..g..aa."
    .ascii ".....aa."
    .ascii "..q....."
    .ascii "........"

    /* Level 88 */
    .long 26, 5, 0, 1800, 2550
    .byte 0, 0, 0, 0
    .ascii ".v....v."
    .ascii "........"
    .ascii "..b....."
    .ascii "........"
    .ascii "...cc..."
    .ascii "...gg..."
    .ascii "..j..j.."

    /* Level 89 */
    .long 26, 6, 0, 1850, 2600
    .byte 0, 0, 0, 0
    .ascii "#......#"
    .ascii "..x..x.."
    .ascii "..-..-.."
    .ascii "...gc..."
    .ascii "........"
    .ascii "..ffFF.."
    .ascii "#......#"

    /* Level 90 */
    .long 28, 6, 0, 1950, 2700
    .byte 4, 16, 0, 0
    .ascii ".j....j."
    .ascii "..g..g.."
    .ascii "..c..c.."
    .ascii "...||..."
    .ascii "..-..-.."
    .ascii ".J....J."
    .ascii "...jj..."

    /* Level 91 */
    .long 22, 5, 0, 1450, 2100
    .byte 3, 13, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "...uu..."
    .ascii "..juuj.."
    .ascii "..jjjj.."
    .ascii "........"
    .ascii "........"

    /* Level 92 */
    .long 23, 6, 0, 1550, 2200
    .byte 5, 14, 2, 10
    .ascii "........"
    .ascii "..a..a.."
    .ascii "...uu..."
    .ascii ".au..ua."
    .ascii "...uu..."
    .ascii "..a..a.."
    .ascii "........"

    /* Level 93 */
    .long 24, 5, 0, 1600, 2250
    .byte 1, 14, 0, 0
    .ascii "...kk..."
    .ascii "........"
    .ascii ".tu..ut."
    .ascii "....p..."
    .ascii "........"
    .ascii "..q....."
    .ascii "..jJJj.."

    /* Level 94 */
    .long 25, 6, 0, 1650, 2300
    .byte 6, 14, 0, 0
    .ascii ".v....v."
    .ascii "........"
    .ascii ".u....u."
    .ascii "..b....."
    .ascii "........"
    .ascii "..f..f.."
    .ascii "........"

    /* Level 95 */
    .long 25, 5, 0, 1750, 2450
    .byte 4, 15, 0, 0
    .ascii "........"
    .ascii "..x..x.."
    .ascii ".|....|."
    .ascii "...uu..."
    .ascii ".-....-."
    .ascii "..JJJJ.."
    .ascii "........"

    /* Level 96 */
    .long 26, 6, 0, 1800, 2550
    .byte 3, 15, 0, 0
    .ascii ".k....k."
    .ascii "....p..."
    .ascii "..u..u.."
    .ascii "..t..t.."
    .ascii "..b....."
    .ascii "........"
    .ascii ".q..aa.."

    /* Level 97 */
    .long 27, 5, 0, 1900, 2600
    .byte 2, 16, 0, 0
    .ascii "...kk..."
    .ascii "..-..-.."
    .ascii ".t....t."
    .ascii "..ugcu.."
    .ascii ".|....|."
    .ascii "........"
    .ascii "........"

    /* Level 98 */
    .long 28, 6, 0, 1950, 2700
    .byte 6, 16, 0, 0
    .ascii ".v....v."
    .ascii ".u....u."
    .ascii "...x...."
    .ascii "..b....."
    .ascii "........"
    .ascii "...--..."
    .ascii "........"

    /* Level 99 */
    .long 29, 6, 0, 2050, 2800
    .byte 5, 17, 0, 0
    .ascii "#......#"
    .ascii ".Jp...J."
    .ascii "..u..u.."
    .ascii "...cg..."
    .ascii "...gc..."
    .ascii ".J...qJ."
    .ascii "#......#"

    /* Level 100 */
    .long 30, 6, 0, 2200, 3000
    .byte 1, 18, 0, 0
    .ascii "..k..k.."
    .ascii ".p.uu..."
    .ascii "..x..x.."
    .ascii "t.b....t"
    .ascii "........"
    .ascii "..-..-.."
    .ascii "...uu.q."

    /* Level 101 */
    .long 21, 5, 0, 1350, 2000
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "..h....."
    .ascii ".....h.."
    .ascii "...h...."
    .ascii "........"
    .ascii "........"

    /* Level 102 */
    .long 23, 5, 0, 1450, 2150
    .byte 1, 14, 0, 0
    .ascii "........"
    .ascii "..h..h.."
    .ascii "...jj..."
    .ascii "...jj..."
    .ascii "..h..h.."
    .ascii "........"
    .ascii "........"

    /* Level 103 */
    .long 24, 5, 0, 1500, 2200
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "...h...."
    .ascii "#...h..#"
    .ascii "...h...."
    .ascii "....h..."
    .ascii "#......#"
    .ascii "........"

    /* Level 104 */
    .long 23, 5, 0, 1450, 2150
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "....f..."
    .ascii ".h.f..h."
    .ascii "..h..h.."
    .ascii "...hh..."
    .ascii "........"
    .ascii "........"

    /* Level 105 */
    .long 26, 5, 0, 1600, 2400
    .byte 4, 18, 0, 0
    .ascii "..#..#.."
    .ascii ".h....h."
    .ascii "........"
    .ascii "...hh..."
    .ascii "........"
    .ascii ".h....h."
    .ascii "..#..#.."

    /* Level 106 */
    .long 24, 5, 0, 1500, 2200
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "...hh..."
    .ascii "...hh..."
    .ascii "........"
    .ascii ".j....j."
    .ascii "..j..j.."
    .ascii "........"

    /* Level 107 */
    .long 25, 5, 0, 1550, 2300
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..k..k.."
    .ascii "h.h..h.h"
    .ascii "........"
    .ascii "...hh..."
    .ascii "..t..t.."
    .ascii "........"

    /* Level 108 */
    .long 26, 6, 0, 1600, 2400
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".h....h."
    .ascii "..h..h.."
    .ascii "........"
    .ascii "..h..h.."
    .ascii "...hh..."
    .ascii "........"

    /* Level 109 */
    .long 25, 5, 0, 1550, 2300
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "...JJ..."
    .ascii "....h.h."
    .ascii ".h.h...."
    .ascii "..h..h.."
    .ascii "...JJ..."
    .ascii "........"

    /* Level 110 */
    .long 28, 5, 0, 1700, 2550
    .byte 2, 20, 0, 0
    .ascii "........"
    .ascii "..h..h.."
    .ascii ".f.hh.f."
    .ascii "........"
    .ascii ".f.hh.f."
    .ascii "..h..h.."
    .ascii "........"

    /* Level 111 */
    .long 20, 5, 0, 1300, 1900
    .byte 3, 22, 0, 0
    .ascii "........"
    .ascii "...r...."
    .ascii "....r..."
    .ascii "...r...."
    .ascii "....r..."
    .ascii "...r...."
    .ascii "........"

    /* Level 112 */
    .long 20, 5, 0, 1300, 1900
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..r..r.."
    .ascii "...jj..."
    .ascii ".r....r."
    .ascii "...jj..."
    .ascii "..r..r.."
    .ascii "........"

    /* Level 113 */
    .long 22, 5, 0, 1400, 2050
    .byte 5, 20, 0, 0
    .ascii ".......#"
    .ascii ".r....#."
    .ascii "..r....."
    .ascii "...r...."
    .ascii "....r..."
    .ascii ".#...r.."
    .ascii "#.....r."

    /* Level 114 */
    .long 21, 5, 0, 1350, 2000
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "...rr..."
    .ascii "..r..r.."
    .ascii "........"
    .ascii "..r..r.."
    .ascii "...rr..."
    .ascii "........"

    /* Level 115 */
    .long 24, 5, 0, 1500, 2200
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".r....r."
    .ascii "h..rr..h"
    .ascii "........"
    .ascii ".r....r."
    .ascii "..h..h.."
    .ascii "........"

    /* Level 116 */
    .long 23, 5, 0, 1450, 2150
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..r..r.."
    .ascii "........"
    .ascii ".j.rr.j."
    .ascii ".j....j."
    .ascii "..r..r.."
    .ascii "........"

    /* Level 117 */
    .long 22, 5, 0, 1400, 2050
    .byte 1, 16, 0, 0
    .ascii ".r.r.r.r"
    .ascii "........"
    .ascii "..a..a.."
    .ascii "........"
    .ascii "..a..a.."
    .ascii "........"
    .ascii "r.r.r.r."

    /* Level 118 */
    .long 24, 5, 0, 1500, 2200
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "r.....f."
    .ascii ".r....f."
    .ascii "..r...f."
    .ascii "...r...."
    .ascii "....r..."
    .ascii ".....r.."

    /* Level 119 */
    .long 24, 6, 0, 1500, 2200
    .byte 6, 20, 0, 0
    .ascii "..r..r.."
    .ascii ".kr..rk."
    .ascii "..r..r.."
    .ascii "........"
    .ascii "..r..r.."
    .ascii ".t....t."
    .ascii "........"

    /* Level 120 */
    .long 25, 5, 0, 1550, 2300
    .byte 4, 24, 0, 0
    .ascii "........"
    .ascii ".r....r."
    .ascii "..r..r.."
    .ascii "...rr..."
    .ascii "..r..r.."
    .ascii ".r....r."
    .ascii "........"

    /* Level 121 */
    .long 23, 5, 0, 1450, 2150
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "..3..3.."
    .ascii "........"
    .ascii "..3..3.."
    .ascii "........"
    .ascii "........"

    /* Level 122 */
    .long 24, 5, 0, 1500, 2200
    .byte 1, 14, 0, 0
    .ascii "........"
    .ascii "...33..."
    .ascii "........"
    .ascii "...33..."
    .ascii "...44..."
    .ascii "........"
    .ascii "........"

    /* Level 123 */
    .long 25, 5, 0, 1550, 2300
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "..3..3.."
    .ascii "4.4..4.4"
    .ascii "........"
    .ascii "........"
    .ascii "........"

    /* Level 124 */
    .long 26, 5, 0, 1600, 2400
    .byte 0, 0, 0, 0
    .ascii "...33..."
    .ascii "...44..."
    .ascii "...55..."
    .ascii "........"
    .ascii "........"
    .ascii ".jj..jj."
    .ascii "........"

    /* Level 125 */
    .long 24, 5, 0, 1500, 2200
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".3....3."
    .ascii "..4..4.."
    .ascii "...rr..."
    .ascii "........"
    .ascii ".3....3."
    .ascii "........"

    /* Level 126 */
    .long 25, 5, 0, 1550, 2300
    .byte 0, 0, 0, 0
    .ascii "#......#"
    .ascii "........"
    .ascii ".3....3."
    .ascii "..5..5.."
    .ascii ".3....3."
    .ascii "........"
    .ascii "#......#"

    /* Level 127 */
    .long 25, 5, 0, 1550, 2300
    .byte 2, 16, 0, 0
    .ascii "........"
    .ascii "..5..5.."
    .ascii "........"
    .ascii "...33..."
    .ascii "........"
    .ascii "..5..5.."
    .ascii "........"

    /* Level 128 */
    .long 29, 5, 0, 1750, 2650
    .byte 0, 0, 0, 0
    .ascii "..3..3.."
    .ascii "..4..4.."
    .ascii "........"
    .ascii "..5..5.."
    .ascii "........"
    .ascii "..4..4.."
    .ascii "..3..3.."

    /* Level 129 */
    .long 29, 5, 0, 1750, 2650
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..h..h.."
    .ascii "3......3"
    .ascii ".5....5."
    .ascii "..h..h.."
    .ascii "3......3"
    .ascii "........"

    /* Level 130 */
    .long 30, 5, 0, 1850, 2700
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".5....5."
    .ascii "..4..4.."
    .ascii "........"
    .ascii "..4..4.."
    .ascii ".5....5."
    .ascii "........"

    /* Level 131 */
    .long 20, 5, 0, 1300, 1900
    .byte 2, 18, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "jj....jj"
    .ascii "...jj..."

    /* Level 132 */
    .long 21, 5, 0, 1350, 2000
    .byte 0, 0, 0, 0
    .ascii "jj....jj"
    .ascii "...jj..."
    .ascii "........"
    .ascii "...jj..."
    .ascii "........"
    .ascii "........"
    .ascii "........"

    /* Level 133 */
    .long 20, 5, 0, 1300, 1900
    .byte 3, 20, 0, 0
    .ascii "...##..."
    .ascii "........"
    .ascii "...##..."
    .ascii "........"
    .ascii "...##..."
    .ascii "........"
    .ascii "...##..."

    /* Level 134 */
    .long 22, 5, 0, 1400, 2050
    .byte 0, 0, 0, 0
    .ascii "......J."
    .ascii ".r....J."
    .ascii ".r....J."
    .ascii ".r....J."
    .ascii ".r....J."
    .ascii "......J."
    .ascii "......J."

    /* Level 135 */
    .long 22, 5, 0, 1400, 2050
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "...j...."
    .ascii "..j....."
    .ascii ".....j.."
    .ascii "....j..."
    .ascii "...j...."
    .ascii "..j....."

    /* Level 136 */
    .long 24, 5, 0, 1500, 2200
    .byte 4, 20, 0, 0
    .ascii "........"
    .ascii ".3......"
    .ascii "......j."
    .ascii ".3......"
    .ascii "......j."
    .ascii ".3......"
    .ascii "......j."

    /* Level 137 */
    .long 21, 5, 0, 1350, 2000
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii ".aa..aa."
    .ascii "#......#"
    .ascii "........"
    .ascii "...aa..."
    .ascii "#......#"

    /* Level 138 */
    .long 23, 5, 0, 1450, 2150
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "..r..r.."
    .ascii "........"
    .ascii "..r..r.."
    .ascii "..r..r.."
    .ascii "........"

    /* Level 139 */
    .long 24, 5, 0, 1500, 2200
    .byte 1, 16, 0, 0
    .ascii "...J...."
    .ascii "....J..."
    .ascii "...J...."
    .ascii "....J..."
    .ascii "...J...."
    .ascii "....J..."
    .ascii "...J...."

    /* Level 140 */
    .long 26, 5, 0, 1600, 2400
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".3....3."
    .ascii "...jj..."
    .ascii "...jj..."
    .ascii "........"
    .ascii ".3....3."
    .ascii "........"

    /* Level 141 */
    .long 19, 5, 0, 1200, 1800
    .byte 1, 18, 0, 0
    .ascii "........"
    .ascii ".m....m."
    .ascii "..m..m.."
    .ascii "........"
    .ascii "..m..m.."
    .ascii ".m....m."
    .ascii "........"

    /* Level 142 */
    .long 20, 5, 0, 1300, 1900
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "...mm..."
    .ascii ".m.jj.m."
    .ascii "...jj..."
    .ascii ".m....m."
    .ascii "...mm..."
    .ascii "........"

    /* Level 143 */
    .long 22, 5, 0, 1400, 2050
    .byte 0, 0, 0, 0
    .ascii "m......m"
    .ascii "..3..3.."
    .ascii "..m..m.."
    .ascii "........"
    .ascii "..m..m.."
    .ascii "..3..3.."
    .ascii "m......m"

    /* Level 144 */
    .long 22, 5, 0, 1400, 2050
    .byte 2, 18, 0, 0
    .ascii "........"
    .ascii ".h....h."
    .ascii ".m....m."
    .ascii "..m..m.."
    .ascii "..m..m.."
    .ascii ".h....h."
    .ascii "........"

    /* Level 145 */
    .long 23, 5, 0, 1450, 2150
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".m.r..m."
    .ascii "....r..."
    .ascii ".m....m."
    .ascii "...r...."
    .ascii ".m..r.m."
    .ascii "........"

    /* Level 146 */
    .long 22, 5, 0, 1400, 2050
    .byte 0, 0, 0, 0
    .ascii ".m.m.m.m"
    .ascii ".k....k."
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii ".t....t."
    .ascii "m.m.m.m."

    /* Level 147 */
    .long 22, 5, 0, 1400, 2050
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..m..m.."
    .ascii "..#..#.."
    .ascii ".m....m."
    .ascii "..#..#.."
    .ascii "...mm..."
    .ascii "........"

    /* Level 148 */
    .long 24, 6, 0, 1500, 2200
    .byte 5, 20, 0, 0
    .ascii "........"
    .ascii "m......m"
    .ascii ".a....a."
    .ascii "m......m"
    .ascii ".a....a."
    .ascii "m......m"
    .ascii "........"

    /* Level 149 */
    .long 25, 5, 0, 1550, 2300
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".m....m."
    .ascii "..m..m.."
    .ascii "..m..m.."
    .ascii "..m..m.."
    .ascii ".m....m."
    .ascii "........"

    /* Level 150 */
    .long 26, 5, 0, 1600, 2400
    .byte 2, 18, 0, 0
    .ascii "........"
    .ascii "m......m"
    .ascii "m.4..4.m"
    .ascii "........"
    .ascii "m.4..4.m"
    .ascii "m......m"
    .ascii "........"

    /* Level 151 */
    .long 23, 5, 0, 1450, 2150
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "...zz..."
    .ascii "...zz..."
    .ascii "...zz..."
    .ascii "........"
    .ascii "........"

    /* Level 152 */
    .long 25, 5, 0, 1550, 2300
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..j..j.."
    .ascii "........"
    .ascii ".z....z."
    .ascii "........"
    .ascii "..j..j.."
    .ascii "........"

    /* Level 153 */
    .long 25, 5, 0, 1550, 2300
    .byte 1, 15, 0, 0
    .ascii "#......#"
    .ascii ".z......"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "......z."
    .ascii "#......#"

    /* Level 154 */
    .long 24, 5, 0, 1500, 2200
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..r..r.."
    .ascii "..r..r.."
    .ascii "..z..z.."
    .ascii "..r..r.."
    .ascii "........"
    .ascii "........"

    /* Level 155 */
    .long 25, 5, 0, 1550, 2300
    .byte 0, 0, 0, 0
    .ascii "...z...."
    .ascii "........"
    .ascii "..m..m.."
    .ascii "........"
    .ascii "..m..m.."
    .ascii ".m....m."
    .ascii "....z..."

    /* Level 156 */
    .long 27, 5, 0, 1650, 2450
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..3..3.."
    .ascii "........"
    .ascii "z......z"
    .ascii "........"
    .ascii "..3..3.."
    .ascii "........"

    /* Level 157 */
    .long 27, 5, 0, 1650, 2450
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "...z...."
    .ascii ".a....a."
    .ascii "#......#"
    .ascii ".a....a."
    .ascii "....z..."
    .ascii "........"

    /* Level 158 */
    .long 27, 5, 0, 1650, 2450
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".b......"
    .ascii "...z...."
    .ascii "..m..m.."
    .ascii "..m.zm.."
    .ascii "........"
    .ascii "........"

    /* Level 159 */
    .long 29, 5, 0, 1750, 2650
    .byte 4, 20, 0, 0
    .ascii "..z....."
    .ascii "r......r"
    .ascii "...##..."
    .ascii "........"
    .ascii "...##..."
    .ascii "r......r"
    .ascii ".....z.."

    /* Level 160 */
    .long 30, 5, 0, 1850, 2700
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".3.JJ.3."
    .ascii "........"
    .ascii "...zz..."
    .ascii "........"
    .ascii ".3.JJ.3."
    .ascii "........"

    /* Level 161 */
    .long 22, 5, 0, 1400, 2050
    .byte 2, 16, 0, 0
    .ascii ".p....P."
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii ".jj..jj."
    .ascii ".Q....q."
    .ascii "........"

    /* Level 162 */
    .long 21, 5, 0, 1350, 2000
    .byte 0, 0, 0, 0
    .ascii "...pP..."
    .ascii "........"
    .ascii "##....##"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "q......Q"

    /* Level 163 */
    .long 24, 5, 0, 1500, 2200
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "p......P"
    .ascii "..3..3.."
    .ascii "........"
    .ascii "..Q..q.."
    .ascii "..3..3.."
    .ascii "........"

    /* Level 164 */
    .long 23, 5, 0, 1450, 2150
    .byte 3, 21, 0, 0
    .ascii "........"
    .ascii ".pr..rP."
    .ascii "........"
    .ascii "..r..r.."
    .ascii "........"
    .ascii "...Qq..."
    .ascii "........"

    /* Level 165 */
    .long 23, 5, 0, 1450, 2150
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..p..P.."
    .ascii "a......a"
    .ascii ".a....a."
    .ascii "........"
    .ascii "q......Q"
    .ascii "........"

    /* Level 166 */
    .long 24, 5, 0, 1500, 2200
    .byte 0, 0, 0, 0
    .ascii "..p..P.."
    .ascii "...kk..."
    .ascii "........"
    .ascii ".JJ..JJ."
    .ascii "........"
    .ascii ".t....t."
    .ascii "..Q..q.."

    /* Level 167 */
    .long 25, 5, 0, 1550, 2300
    .byte 0, 0, 0, 0
    .ascii "p......P"
    .ascii "........"
    .ascii ".m....m."
    .ascii "........"
    .ascii ".m....m."
    .ascii "..Q..q.."
    .ascii "........"

    /* Level 168 */
    .long 24, 5, 0, 1500, 2200
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "...pP..."
    .ascii "...z...."
    .ascii "........"
    .ascii "q...z..Q"
    .ascii "........"
    .ascii "........"

    /* Level 169 */
    .long 26, 5, 0, 1600, 2400
    .byte 1, 20, 0, 0
    .ascii "........"
    .ascii "p.h..h.P"
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "..h..h.."
    .ascii "Q......q"

    /* Level 170 */
    .long 28, 5, 0, 1700, 2550
    .byte 0, 0, 0, 0
    .ascii "..p..P.."
    .ascii "........"
    .ascii ".4....4."
    .ascii "..J..J.."
    .ascii ".4....4."
    .ascii "..J..J.."
    .ascii ".Q....q."

    /* Level 171 */
    .long 20, 5, 0, 1300, 1900
    .byte 4, 24, 0, 0
    .ascii "...dd..."
    .ascii "........"
    .ascii "...jj..."
    .ascii "........"
    .ascii "...jj..."
    .ascii "........"
    .ascii "........"

    /* Level 172 */
    .long 22, 5, 0, 1400, 2050
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".d....d."
    .ascii "........"
    .ascii "..b....."
    .ascii "........"
    .ascii "........"
    .ascii "........"

    /* Level 173 */
    .long 23, 5, 0, 1450, 2150
    .byte 0, 0, 0, 0
    .ascii ".d....e."
    .ascii "........"
    .ascii "........"
    .ascii "...x...."
    .ascii "..3..3.."
    .ascii "........"
    .ascii "........"

    /* Level 174 */
    .long 23, 5, 0, 1450, 2150
    .byte 0, 0, 0, 0
    .ascii "..d..d.."
    .ascii "...ww..."
    .ascii ".m....m."
    .ascii "........"
    .ascii ".m....m."
    .ascii "........"
    .ascii "........"

    /* Level 175 */
    .long 24, 5, 0, 1500, 2200
    .byte 2, 20, 0, 0
    .ascii "d......d"
    .ascii "........"
    .ascii ".w....w."
    .ascii "..a..a.."
    .ascii "..a..a.."
    .ascii "........"
    .ascii "........"

    /* Level 176 */
    .long 23, 5, 0, 1450, 2150
    .byte 0, 0, 0, 0
    .ascii "...e...."
    .ascii ".d....d."
    .ascii "........"
    .ascii "....x..."
    .ascii "........"
    .ascii ".JJ..JJ."
    .ascii "........"

    /* Level 177 */
    .long 22, 5, 0, 1400, 2050
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "d......d"
    .ascii "...mm..."
    .ascii ".b......"
    .ascii ".....mm."
    .ascii "........"
    .ascii "........"

    /* Level 178 */
    .long 25, 5, 0, 1550, 2300
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..d..d.."
    .ascii "........"
    .ascii "...zz..."
    .ascii "........"
    .ascii ".w....w."
    .ascii "........"

    /* Level 179 */
    .long 25, 5, 0, 1550, 2300
    .byte 4, 20, 0, 0
    .ascii ".d..e.d."
    .ascii "...w...."
    .ascii ".r....r."
    .ascii "........"
    .ascii ".r.x..r."
    .ascii "........"
    .ascii "........"

    /* Level 180 */
    .long 27, 5, 0, 1650, 2450
    .byte 0, 0, 0, 0
    .ascii ".d.e..d."
    .ascii "....w..."
    .ascii ".4....4."
    .ascii "...x...."
    .ascii ".4....4."
    .ascii "..b....."
    .ascii "........"

    /* Level 181 */
    .long 20, 5, 0, 1300, 1900
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "........"
    .ascii "..s..s.."
    .ascii "........"
    .ascii "..s..s.."
    .ascii "........"
    .ascii "........"

    /* Level 182 */
    .long 22, 5, 0, 1400, 2050
    .byte 1, 16, 0, 0
    .ascii "........"
    .ascii ".s....s."
    .ascii "........"
    .ascii "..s..s.."
    .ascii "........"
    .ascii "...ss..."
    .ascii "........"

    /* Level 183 */
    .long 22, 5, 0, 1400, 2050
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "...ss..."
    .ascii ".3....3."
    .ascii "........"
    .ascii ".s....s."
    .ascii "..s..s.."
    .ascii "........"

    /* Level 184 */
    .long 23, 5, 0, 1450, 2150
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "...jj..."
    .ascii "s..jj..s"
    .ascii "........"
    .ascii "..s..s.."
    .ascii "...ss..."
    .ascii "........"

    /* Level 185 */
    .long 22, 5, 0, 1400, 2050
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".h....h."
    .ascii "..s..s.."
    .ascii "..s..s.."
    .ascii "..s..s.."
    .ascii ".h....h."
    .ascii "........"

    /* Level 186 */
    .long 24, 5, 0, 1500, 2200
    .byte 4, 18, 0, 0
    .ascii "........"
    .ascii "..s..s.."
    .ascii ".s.mm.s."
    .ascii "........"
    .ascii ".s.mm.s."
    .ascii "..s..s.."
    .ascii "........"

    /* Level 187 */
    .long 25, 5, 0, 1550, 2300
    .byte 0, 0, 0, 0
    .ascii ".p....P."
    .ascii "........"
    .ascii "........"
    .ascii "s......s"
    .ascii "..sQqs.."
    .ascii "..s..s.."
    .ascii "........"

    /* Level 188 */
    .long 26, 5, 0, 1600, 2400
    .byte 0, 0, 0, 0
    .ascii "...dd..."
    .ascii ".s....s."
    .ascii "..4..4.."
    .ascii ".s....s."
    .ascii "..4..4.."
    .ascii ".s....s."
    .ascii "........"

    /* Level 189 */
    .long 26, 5, 0, 1600, 2400
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".k.ss.k."
    .ascii "..s..s.."
    .ascii "...ss..."
    .ascii "..s..s.."
    .ascii ".t.ss.t."
    .ascii "........"

    /* Level 190 */
    .long 28, 5, 0, 1700, 2550
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".s....s."
    .ascii "..s55s.."
    .ascii "..s..s.."
    .ascii "..s55s.."
    .ascii ".s....s."
    .ascii "........"

    /* Level 191 */
    .long 28, 5, 0, 2150, 3150
    .byte 1, 12, 0, 0
    .ascii "........"
    .ascii "..m..m.."
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "..m..m.."
    .ascii "........"

    /* Level 192 */
    .long 30, 5, 0, 2300, 3400
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..r..r.."
    .ascii ".j....j."
    .ascii "........"
    .ascii ".j....j."
    .ascii "..r..r.."
    .ascii "........"

    /* Level 193 */
    .long 30, 5, 0, 2300, 3400
    .byte 0, 0, 0, 0
    .ascii "...dd..."
    .ascii "........"
    .ascii "..3..3.."
    .ascii "........"
    .ascii "..3..3.."
    .ascii "........"
    .ascii "........"

    /* Level 194 */
    .long 32, 5, 0, 2400, 3600
    .byte 2, 14, 0, 0
    .ascii "........"
    .ascii "...jj..."
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "...jj..."
    .ascii "........"

    /* Level 195 */
    .long 31, 5, 0, 2350, 3500
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii ".m....m."
    .ascii "..a..a.."
    .ascii ".m....m."
    .ascii "........"
    .ascii ".m....m."
    .ascii "........"

    /* Level 196 */
    .long 32, 5, 0, 2400, 3600
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..h..h.."
    .ascii "........"
    .ascii "........"
    .ascii "........"
    .ascii "..h..h.."
    .ascii "........"

    /* Level 197 */
    .long 34, 5, 0, 2550, 3800
    .byte 0, 0, 0, 0
    .ascii "..p..P.."
    .ascii "........"
    .ascii ".s....s."
    .ascii "........"
    .ascii ".s....s."
    .ascii "..Q..q.."
    .ascii "........"

    /* Level 198 */
    .long 33, 5, 0, 2500, 3700
    .byte 4, 16, 0, 0
    .ascii "........"
    .ascii "..d..d.."
    .ascii "........"
    .ascii ".b......"
    .ascii "........"
    .ascii ".j....j."
    .ascii "........"

    /* Level 199 */
    .long 35, 5, 0, 2650, 3900
    .byte 0, 0, 0, 0
    .ascii "........"
    .ascii "..k..k.."
    .ascii ".3....3."
    .ascii "........"
    .ascii ".3....3."
    .ascii "..t..t.."
    .ascii "........"

    /* Level 200 */
    .long 38, 5, 0, 2850, 4200
    .byte 0, 0, 0, 0
    .ascii ".d....d."
    .ascii "..m..m.."
    .ascii "..4..4.."
    .ascii "........"
    .ascii "..4..4.."
    .ascii "..m..m.."
    .ascii "........"

    .if (. - sr_campaign) != (200 * 80)
    .error "Invalid campaign layout"
    .endif
    .text
