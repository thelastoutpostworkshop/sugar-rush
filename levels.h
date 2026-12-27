/* Campaign records for engine.S, 80 bytes each. Rows read left to right.
 * moves, colors, score target (0 uses objectives), two and three star scores
 * then up to two orders (color ID, count). Colors 1..6 follow candies.h.
 * . candy   # gap   j/J jelly layers   f/F frosting layers   c chocolate   v fruit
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

    .if (. - sr_campaign) != (30 * 80)
    .error "Invalid campaign layout"
    .endif
    .text
