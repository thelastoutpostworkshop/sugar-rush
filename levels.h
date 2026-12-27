/* Campaign records for engine.S, 80 bytes each. Rows read left to right.
 * moves, colors, score target (0 uses objectives), two and three star scores
 * then up to two orders (color ID, count). Colors 1..6 follow candies.h.
 * . candy   # gap   j/J jelly layers   f/F frosting layers   c chocolate   v fruit
 * a cage   k key   t chest   p portal entrance   q exit   b belt (3x2, top left)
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

    .if (. - sr_campaign) != (100 * 80)
    .error "Invalid campaign layout"
    .endif
    .text
