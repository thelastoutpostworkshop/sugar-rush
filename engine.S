/* Sugar Rush | ESP32-S3, Xtensa LX7 windowed ABI.
 * State is caller-owned. No heap, peripherals or wall clock in this file.
 * a2 = Game*, indices increase left to right, then top to bottom.
 */
#include "levels.h"
    .text
    .literal_position
    /* Indexed bytes relative to Game + 512. */
    .equ KIND,     60
    .equ JELLY,   116
    .equ HIT,     172
    .equ GAP,       1
    .equ FROST,     2
    .equ THICK,     3
    .equ CHOC,      4
    .equ FRUIT,     5
    .equ LEFT,    740
    .equ ICE_N,   768
    .equ FRUIT_N, 772
    .equ CHOC_N,  776
    .equ TOTAL,   780
    .equ STARS,   820
    .equ STAR2,   824
    .equ STAR3,   828
    .equ TOOLS,   832
    .equ ACTION,  836
    .equ BONUS_N, 840
    .equ GREW,    844
    .equ TURN,    848
    .equ BONUS,     8
    .equ GROW,      9
    .equ MARK,     56
    .equ DROP,    112
    .equ RNG,     168
    .equ SCORE,   172
    .equ MOVES,   176
    .equ GOAL,    180
    .equ CHAIN,   184
    .equ LEVEL,   188
    .equ HINT_A,  192
    .equ HINT_B,  196
    .equ AWARD,   200
    .equ CLEARED, 204
    .equ SPECIAL, 208
    .equ PHASE,   212
    .equ FROM,    216
    .equ TO,      220
    .equ DURATION,224
    .equ COLORS,  228

    .equ POWER,   232
    /* Byte offsets after advancing the base by 256. */
    .equ BORN,     32
    .equ FIRED,    88
    .equ TARGET,  144
    .equ SHAPE,   204
    /* Word and pointer offsets from Game. */
    .equ COMBO,   456
    .equ QUEUE,   516

    .equ ROW,       1
    .equ COL,       2
    .equ NOVA,      3
    .equ FIN,       4
    .equ PRISM,     5

    .equ READY,   0
    .equ SWAP,    1
    .equ REJECT,  2
    .equ CLEAR,   3
    .equ FALL,    4
    .equ MIX,     5
    .equ WON,     6
    .equ LOST,    7

    .macro routine name
    .align 4
    .type \name, @function
\name:
    entry a1, 32
    .endm

    .macro phase id, ms
    movi a8, \id
    s32i a8, a2, PHASE
    movi a8, \ms
    s32i a8, a2, DURATION
    .endm

    /* xorshift32. Keep the stream in a register until the board is full. */
    .macro draw seed, count, result
    slli \result, \seed, 13
    xor \seed, \seed, \result
    srli \result, \seed, 17
    xor \seed, \seed, \result
    slli \result, \seed, 5
    xor \seed, \seed, \result
    remu \result, \seed, \count
    addi \result, \result, 1
    .endm

    .global sr_start
    routine sr_start
    /* Clamp to levels 1..30. Clear the entire caller-owned state. */
    movi a5, 30
    movi a6, 1
    max a3, a3, a6
    min a3, a3, a5
    movi a5, 0
    mov a7, a2
    movi a8, 213
.Lzero:
    s32i a5, a7, 0
    addi a7, a7, 4
    addi a8, a8, -1
    bnez a8, .Lzero
    bnez a4, .Lseed
    movi a4, 1
.Lseed:
    s32i a4, a2, RNG
    s32i a3, a2, LEVEL
    movi a5, 7
    s32i a5, a2, TOOLS
    addi a3, a3, -1
    movi a4, 80
    mull a3, a3, a4
    movi a4, sr_campaign
    add a3, a3, a4
    l32i a4, a3, 0
    s32i a4, a2, MOVES
    l32i a4, a3, 4
    s32i a4, a2, COLORS
    l32i a4, a3, 8
    s32i a4, a2, GOAL
    l32i a4, a3, 12
    s32i a4, a2, STAR2
    l32i a4, a3, 16
    s32i a4, a2, STAR3
    addi a3, a3, 20
    addi a4, a3, 4
.Lorders:
    l8ui a5, a3, 0
    l8ui a6, a3, 1
    slli a5, a5, 2
    add a5, a2, a5
    s32i a6, a5, LEFT
    addi a3, a3, 2
    bltu a3, a4, .Lorders
    addmi a4, a2, 512
    addi a5, a4, 56
.Lterrain:
    l8ui a6, a3, 0
    movi a7, '.'
    beq a6, a7, .Lnext_terrain
    movi a7, '#'
    movi a8, GAP
    beq a6, a7, .Lplace_kind
    movi a8, FROST
    movi a7, 'f'
    beq a6, a7, .Lice
    movi a8, THICK
    movi a7, 'F'
    beq a6, a7, .Lice
    movi a8, CHOC
    movi a7, 'c'
    beq a6, a7, .Lchocolate
    movi a8, FRUIT
    movi a7, 'v'
    beq a6, a7, .Lfruit
    movi a7, 'J'
    movi a8, 1
    bne a6, a7, .Llayer
    movi a8, 2
.Llayer:
    s8i a8, a4, JELLY
    l32i a7, a2, LEFT
    add a7, a7, a8
    s32i a7, a2, LEFT
    j .Lnext_terrain
.Lice:
    l32i a7, a2, ICE_N
    addi a7, a7, -1
    add a7, a7, a8
    s32i a7, a2, ICE_N
    j .Lplace_kind
.Lchocolate:
    l32i a7, a2, CHOC_N
    addi a7, a7, 1
    s32i a7, a2, CHOC_N
    j .Lplace_kind
.Lfruit:
    l32i a7, a2, FRUIT_N
    addi a7, a7, 1
    s32i a7, a2, FRUIT_N
.Lplace_kind:
    s8i a8, a4, KIND
.Lnext_terrain:
    addi a3, a3, 1
    addi a4, a4, 1
    bltu a4, a5, .Lterrain
    mov a3, a2
    addi a4, a2, 40
.Ltotals:
    l32i a5, a3, LEFT
    s32i a5, a3, TOTAL
    addi a3, a3, 4
    bltu a3, a4, .Ltotals
    mov a10, a2
    call8 sr_deal
    phase MIX, 440
    retw

    /* Reject triples as we deal. A dead board costs no moves. */
    routine sr_deal
    l32i a3, a2, RNG
    l32i a4, a2, COLORS
.Lredeal:
    movi a5, 0
    movi a6, 56
.Lnext_cell:
    add a7, a2, a5
    /* Fixed cells and colorless Prisms never take part in matches. */
    movi a10, 0
    addmi a9, a7, 512
    l8ui a11, a9, KIND
    bnez a11, .Lplace
    l8ui a11, a7, POWER
    beqi a11, PRISM, .Lplace
    extui a8, a5, 0, 3
    addi a9, a7, -16
.Lpick:
    draw a3, a4, a10
    blti a8, 2, .Lcheck_up
    l8ui a11, a9, 15
    bne a11, a10, .Lcheck_up
    l8ui a11, a9, 14
    beq a11, a10, .Lpick
.Lcheck_up:
    blti a5, 16, .Lsquare_deal
    l8ui a11, a9, 8
    bne a11, a10, .Lplace
    l8ui a11, a9, 0
    beq a11, a10, .Lpick
.Lsquare_deal:
    blti a5, 8, .Lplace
    beqz a8, .Lplace
    l8ui a11, a9, 8
    bne a11, a10, .Lplace
    l8ui a11, a9, 7
    bne a11, a10, .Lplace
    l8ui a11, a9, 15
    beq a11, a10, .Lpick
.Lplace:
    s8i a10, a7, 0
    movi a11, 7
    s8i a11, a7, DROP
    movi a11, 0
    s8i a11, a7, MARK
    /* Preserve earned beams and novas on a free remix. */
    addi a5, a5, 1
    blt a5, a6, .Lnext_cell
    s32i a3, a2, RNG
    mov a10, a2
    call8 sr_hint
    beqz a10, .Lredeal
    retw

    /* Look for a run through one tile in either axis. Count at most two
       neighbours per side and stop at row/column boundaries. */
    routine sr_at
    add a4, a2, a3
    l8ui a5, a4, 0
    beqz a5, .Lno
    extui a6, a3, 0, 3
    movi a7, 7
    movi a8, 1
.Laxis:
    movi a9, 1
    sub a10, a7, a6
    mov a11, a4
.Lback:
    beqz a6, .Lforward_start
    sub a11, a11, a8
    l8ui a12, a11, 0
    bne a12, a5, .Lforward_start
    addi a9, a9, 1
    beqi a9, 3, .Lyes
    addi a6, a6, -1
    j .Lback
.Lforward_start:
    mov a11, a4
.Lforward:
    beqz a10, .Lother
    add a11, a11, a8
    l8ui a12, a11, 0
    bne a12, a5, .Lother
    addi a9, a9, 1
    beqi a9, 3, .Lyes
    addi a10, a10, -1
    j .Lforward
.Lother:
    beqi a8, 8, .Lcheck_boxes
    movi a8, 8
    srli a6, a3, 3
    movi a7, 6
    j .Laxis
    /* Test the four possible squares containing this endpoint. */
    .macro square_at dx, dy
    addi a10, a4, \dx
    l8ui a11, a10, 0
    bne a11, a5, 1f
    addi a10, a10, \dy
    l8ui a11, a10, 0
    bne a11, a5, 1f
    addi a10, a4, \dy
    l8ui a11, a10, 0
    beq a11, a5, .Lyes
1:
    .endm
.Lcheck_boxes:
    extui a6, a3, 0, 3
    blti a3, 8, .Lbelow
    beqz a6, .Lur
    square_at -1,-8
.Lur:
    beqi a6, 7, .Lbelow
    square_at 1,-8
.Lbelow:
    movi a7, 48
    bge a3, a7, .Lno
    beqz a6, .Llr
    square_at -1,8
.Llr:
    beqi a6, 7, .Lno
    square_at 1,8
    j .Lno
.Lyes:
    movi a2, 1
    retw
.Lno:
    movi a2, 0
    retw

    /* A legal move on a settled board must form a run at one endpoint.
       Undo every trial, including successful ones. */
    routine sr_try
    add a5, a2, a3
    add a6, a2, a4
    addmi a7, a5, 512
    addmi a8, a6, 512
    l8ui a7, a7, KIND
    l8ui a8, a8, KIND
    or a7, a7, a8
    bnez a7, .Lsame
    l8ui a7, a5, POWER
    l8ui a8, a6, POWER
    max a9, a7, a8
    bgei a9, FIN, .Ldirect
    min a9, a7, a8
    bnez a9, .Ldirect
    l8ui a7, a5, 0
    l8ui a8, a6, 0
    beq a7, a8, .Lsame
    s8i a7, a6, 0
    s8i a8, a5, 0
    mov a10, a2
    mov a11, a3
    call8 sr_at
    bnez a10, .Lundo
    mov a10, a2
    mov a11, a4
    call8 sr_at
.Lundo:
    l8ui a8, a5, 0
    s8i a7, a5, 0
    s8i a8, a6, 0
    mov a2, a10
    retw
.Ldirect:
    movi a2, 1
    retw
.Lsame:
    movi a2, 0
    retw

    routine sr_hint
    movi a3, 0
    movi a5, 48
    movi a6, 56
.Lseek:
    extui a7, a3, 0, 3
    beqi a7, 7, .Ldown
    addi a4, a3, 1
    mov a10, a2
    mov a11, a3
    mov a12, a4
    call8 sr_try
    bnez a10, .Lfound
.Ldown:
    bge a3, a5, .Lseek_next
    addi a4, a3, 8
    mov a10, a2
    mov a11, a3
    mov a12, a4
    call8 sr_try
    bnez a10, .Lfound
.Lseek_next:
    addi a3, a3, 1
    blt a3, a6, .Lseek
    movi a2, 0
    retw
.Lfound:
    s32i a3, a2, HINT_A
    s32i a4, a2, HINT_B
    movi a2, 1
    retw

    .global sr_swap
    routine sr_swap
    l32i a5, a2, PHASE
    bnez a5, .Linvalid
    movi a5, 56
    bgeu a3, a5, .Linvalid
    bgeu a4, a5, .Linvalid
    sub a5, a3, a4
    abs a5, a5
    beqi a5, 8, .Ladjacent
    bnei a5, 1, .Linvalid
    xor a5, a3, a4
    bgei a5, 8, .Linvalid
.Ladjacent:
    addmi a5, a2, 512
    add a6, a5, a3
    add a7, a5, a4
    l8ui a6, a6, KIND
    l8ui a7, a7, KIND
    or a6, a6, a7
    bnez a6, .Linvalid
    movi a5, 0
    s32i a5, a2, ACTION
    s32i a5, a2, BONUS_N
    s32i a3, a2, FROM
    s32i a4, a2, TO
    phase SWAP, 145
    movi a2, 1
    retw
.Linvalid:
    movi a2, 0
    retw

    routine sr_exchange
    l32i a3, a2, FROM
    l32i a4, a2, TO
    add a3, a3, a2
    add a4, a4, a2
    l8ui a5, a3, 0
    l8ui a6, a4, 0
    s8i a5, a4, 0
    s8i a6, a3, 0
    l8ui a5, a3, POWER
    l8ui a6, a4, POWER
    s8i a5, a4, POWER
    s8i a6, a3, POWER
    retw

    /* Accumulate shape flags for each candy. Bits 0,1,2 are horizontal,
       vertical and square. Bits 3,4 distinguish lines of four and five+.
       A Prism has color zero and cannot join an ordinary match. */
    routine sr_line
    mov a6, a3
    mov a7, a5
.Lrun:
    mov a8, a6
    l8ui a9, a6, 0
    movi a10, 0
.Lextend:
    addi a10, a10, 1
    add a6, a6, a4
    addi a7, a7, -1
    beqz a7, .Lmeasure
    l8ui a11, a6, 0
    beq a9, a11, .Lextend
.Lmeasure:
    beqz a9, .Lmore
    blti a10, 3, .Lmore
    movi a11, 1
    beqi a4, 1, .Laxis_bit
    movi a11, 2
.Laxis_bit:
    beqi a10, 3, .Lrecord
    addi a11, a11, 8
    beqi a10, 4, .Lrecord
    addi a11, a11, 16
.Lrecord:
    addmi a8, a8, 256
.Lshape:
    l8ui a12, a8, SHAPE
    or a12, a12, a11
    s8i a12, a8, SHAPE
    add a8, a8, a4
    addi a10, a10, -1
    bnez a10, .Lshape
.Lmore:
    bnez a7, .Lrun
    retw

    .macro corner n
    l8ui a9, a8, SHAPE+\n
    or a9, a9, a7
    s8i a9, a8, SHAPE+\n
    .endm

    routine sr_squares
    mov a3, a2
    addi a4, a2, 47
    movi a7, 4
.Ltop_left:
    sub a6, a3, a2
    extui a6, a6, 0, 3
    beqi a6, 7, .Lnext_box
    l8ui a5, a3, 0
    beqz a5, .Lnext_box
    l8ui a6, a3, 1
    bne a5, a6, .Lnext_box
    l8ui a6, a3, 8
    bne a5, a6, .Lnext_box
    l8ui a6, a3, 9
    bne a5, a6, .Lnext_box
    addmi a8, a3, 256
    corner 0
    corner 1
    corner 8
    corner 9
.Lnext_box:
    addi a3, a3, 1
    bltu a3, a4, .Ltop_left
    retw

    /* Flood only along shared match axes. Mark on insertion so even
       an entirely uniform board cannot exceed the 56-byte queue. */
    .macro enqueue delta, mask
    addi a12, a8, \delta
    add a13, a2, a12
    l8ui a14, a13, MARK
    bnez a14, 1f
    l8ui a14, a13, 0
    bne a14, a10, 1f
    addmi a14, a13, 256
    l8ui a14, a14, SHAPE
    and a14, a14, a11
    movi a15, \mask
    and a14, a14, a15
    beqz a14, 1f
    movi a14, 1
    s8i a14, a13, MARK
    s8i a12, a5, 0
    addi a5, a5, 1
1:
    .endm

    routine sr_groups
    movi a3, 0
.Lgroup:
    add a9, a2, a3
    addmi a11, a9, 256
    l8ui a11, a11, SHAPE
    beqz a11, .Lgroup_next
    /* Clear SHAPE after consuming the group, including its survivor. */
    movi a12, 1
    s8i a12, a9, MARK
    movi a4, QUEUE
    add a4, a4, a2
    s8i a3, a4, 0
    addi a5, a4, 1
    movi a6, 0
    movi a7, -1
.Lvisit:
    l8ui a8, a4, 0
    addi a4, a4, 1
    add a9, a2, a8
    l8ui a10, a9, 0
    addmi a12, a9, 256
    l8ui a11, a12, SHAPE
    movi a13, 0
    s8i a13, a12, SHAPE

    /* Rank within a connected group: Prism, Nova, Beam, Fin, plain. */
    extui a12, a11, 4, 1
    movi a13, 5
    bnez a12, .Lrank
    extui a12, a11, 0, 2
    movi a13, 4
    beqi a12, 3, .Lrank
    extui a14, a11, 3, 1
    beqz a14, .Lmaybe_fin
    movi a13, 4
    sub a13, a13, a12
    j .Lrank
.Lmaybe_fin:
    extui a13, a11, 2, 1
.Lrank:
    max a6, a6, a13
    /* Do not replace an existing special. Prefer the moved candy, then
       an intersection, then the first ordinary member of the match. */
    l8ui a14, a9, POWER
    bnez a14, .Lneighbors
    l32i a14, a2, PHASE
    bnei a14, SWAP, .Lpivot
    l32i a14, a2, TO
    beq a7, a14, .Lneighbors
    beq a8, a14, .Lanchor
    l32i a14, a2, FROM
    beq a7, a14, .Lneighbors
    beq a8, a14, .Lanchor
.Lpivot:
    bltz a7, .Lanchor
    bnei a13, 4, .Lneighbors
.Lanchor:
    mov a7, a8
.Lneighbors:
    extui a9, a8, 0, 3
    beqz a9, .Lright
    enqueue -1,5
.Lright:
    beqi a9, 7, .Lup
    enqueue 1,5
.Lup:
    blti a8, 8, .Llower
    enqueue -8,6
.Llower:
    movi a12, 48
    bge a8, a12, .Lvisited
    enqueue 8,6
.Lvisited:
    bltu a4, a5, .Lvisit
    beqz a6, .Lgroup_next
    bltz a7, .Lgroup_next
    /* Rank 1 -> Fin, 2 -> row, 3 -> column, 4 -> Nova, 5 -> Prism. */
    beqi a6, 5, .Lsave_birth
    bnei a6, 1, .Lbeam_or_nova
    movi a6, 5
.Lbeam_or_nova:
    addi a6, a6, -1
.Lsave_birth:
    add a7, a7, a2
    movi a8, 0
    s8i a8, a7, MARK
    addmi a7, a7, 256
    s8i a6, a7, BORN
.Lgroup_next:
    addi a3, a3, 1
    movi a8, 56
    blt a3, a8, .Lgroup
    retw

    /* Area effects use grid distances so beams never wrap at an edge.
       a3 center, a4 1/2 line, 3 Nova, 11 cross, 13 wide cross, 33 big Nova. */
    routine sr_area
    extui a5, a3, 0, 3
    srli a6, a3, 3
    movi a7, 0
    movi a8, 1
    movi a9, 56
    movi a12, 11
    movi a13, 13
.Larea:
    extui a10, a7, 0, 3
    srli a11, a7, 3
    sub a10, a10, a5
    sub a11, a11, a6
    abs a10, a10
    abs a11, a11
    beqi a4, ROW, .Lonly_row
    beqi a4, COL, .Lonly_col
    min a14, a10, a11
    beq a4, a12, .Lcross
    beq a4, a13, .Lwide
    max a14, a10, a11
    beqi a4, NOVA, .Lwide
    blti a14, 3, .Lhit
    j .Larea_next
.Lcross:
    beqz a14, .Lhit
    j .Larea_next
.Lwide:
    blti a14, 2, .Lhit
    j .Larea_next
.Lonly_row:
    beqz a11, .Lhit
    j .Larea_next
.Lonly_col:
    bnez a10, .Larea_next
.Lhit:
    add a15, a2, a7
    s8i a8, a15, MARK
.Larea_next:
    addi a7, a7, 1
    blt a7, a9, .Larea
    retw

    /* Fins prioritize terrain, jelly, the space below a fruit and active
       orders, then seek powers. Grid distance breaks ties.
       a3 source, a4 payload (0, Beam or Nova). */
    routine sr_fin
    extui a5, a3, 0, 3
    srli a6, a3, 3
    movi a7, -1
    movi a8, -1
    movi a9, 0
    movi a10, 56
.Lseek_target:
    add a11, a2, a9
    l8ui a12, a11, MARK
    bnez a12, .Lskip_target
    addmi a12, a11, 256
    l8ui a12, a12, BORN
    bnez a12, .Lskip_target
    extui a12, a9, 0, 3
    srli a13, a9, 3
    sub a12, a12, a5
    sub a13, a13, a6
    abs a12, a12
    abs a13, a13
    add a12, a12, a13
    addmi a14, a11, 512
    l8ui a13, a14, KIND
    beqi a13, GAP, .Lskip_target
    beqi a13, FRUIT, .Lskip_target
    bnez a13, .Lurgent
    l8ui a13, a14, JELLY
    bnez a13, .Lurgent
    blti a9, 8, .Lorder_target
    l8ui a13, a14, KIND-8
    beqi a13, FRUIT, .Lurgent
.Lorder_target:
    l8ui a13, a11, 0
    beqz a13, .Lpower_priority
    slli a13, a13, 2
    add a13, a2, a13
    l32i a13, a13, LEFT
    beqz a13, .Lpower_priority
    addi a12, a12, 32
    j .Lpower_priority
.Lurgent:
    addi a12, a12, 64
.Lpower_priority:
    l8ui a13, a11, POWER
    beqz a4, .Lhunt
    bnez a13, .Lcompare
    j .Lprefer
.Lhunt:
    beqz a13, .Lcompare
.Lprefer:
    addi a12, a12, 16
.Lcompare:
    bge a8, a12, .Lskip_target
    mov a7, a9
    mov a8, a12
.Lskip_target:
    addi a9, a9, 1
    blt a9, a10, .Lseek_target
    bltz a7, .Lfin_done
    add a5, a2, a7
    movi a6, 1
    s8i a6, a5, MARK
    addmi a6, a5, 256
    addi a3, a3, 1
    s8i a3, a6, TARGET
    beqz a4, .Lfin_done
    /* Decorate the impact. Leave any live power for the chain resolver. */
    l8ui a8, a5, POWER
    bnez a8, .Ldeliver
    s8i a4, a6, FIRED
.Ldeliver:
    mov a10, a2
    mov a11, a7
    mov a12, a4
    call8 sr_area
.Lfin_done:
    retw

    /* Prism sweep. Color 0 means all. The optional payload replaces plain
       pieces with active copies. Alternate directions on Beam conversions. */
    routine sr_color
    mov a5, a2
    addi a6, a2, 56
    movi a7, 1
.Lpaint:
    beqz a3, .Lpaint_hit
    l8ui a8, a5, 0
    bne a8, a3, .Lpaint_next
.Lpaint_hit:
    s8i a7, a5, MARK
    beqz a4, .Lpaint_next
    l8ui a8, a5, POWER
    bnez a8, .Lpaint_next
    s8i a4, a5, POWER
    bgei a4, NOVA, .Lpaint_next
    movi a8, 3
    sub a4, a8, a4
.Lpaint_next:
    addi a5, a5, 1
    bltu a5, a6, .Lpaint
    retw

    /* Resolve direct swaps after exchanging both layers. Return 0 for
       swaps that still require a color match. The lower type is in a5
       at index a3. The larger one is in a6 at a4. */
    routine sr_pair
    l32i a3, a2, FROM
    l32i a4, a2, TO
    add a7, a2, a3
    add a8, a2, a4
    l8ui a5, a7, POWER
    l8ui a6, a8, POWER
    bge a6, a5, .Lsorted
    mov a9, a3
    mov a3, a4
    mov a4, a9
    mov a9, a5
    mov a5, a6
    mov a6, a9
.Lsorted:
    bnez a5, .Lpair
    bgei a6, FIN, .Lpair
    movi a2, 0
    retw
.Lpair:
    movi a9, 1
    s8i a9, a7, MARK
    s8i a9, a8, MARK
    addmi a7, a2, 256
    add a8, a7, a4
    s8i a6, a8, FIRED
    /* Prism + power lets the partner take part in the color wave. */
    beqi a6, PRISM, .Lprism_pair
    add a8, a7, a3
    s8i a5, a8, FIRED
.Lprism_pair:
    beqz a5, .Ldispatch_pair
    mov a7, a5
    mov a8, a6
    bnei a7, COL, .Lnorm_second
    movi a7, ROW
.Lnorm_second:
    bnei a8, COL, .Lencode
    movi a8, ROW
.Lencode:
    movi a9, 10
    mull a7, a7, a9
    add a7, a7, a8
    s32i a7, a2, COMBO
.Ldispatch_pair:
    beqi a6, PRISM, .Lprism_use
    beqi a6, FIN, .Lfin_use
    mov a10, a2
    l32i a11, a2, TO
    mov a12, a7
    call8 sr_area
    j .Lpaired
.Lprism_use:
    add a8, a2, a3
    l8ui a11, a8, 0
    mov a12, a5
    bnei a5, PRISM, .Lprism_fire
    addmi a8, a8, 256
    s8i a5, a8, FIRED
    movi a12, 0
.Lprism_fire:
    mov a10, a2
    call8 sr_color
    j .Lpaired
.Lfin_use:
    bnei a5, FIN, .Lfin_once
    movi a5, 0
    mov a10, a2
    mov a11, a3
    movi a12, 0
    call8 sr_fin
    mov a10, a2
    mov a11, a4
    movi a12, 0
    call8 sr_fin
.Lfin_once:
    mov a10, a2
    mov a11, a4
    mov a12, a5
    call8 sr_fin
.Lpaired:
    movi a2, 1
    retw

    /* Keep processing hits until no new powers fire. FIRED is written
       before expansion, so reciprocal hits and cyclic beams terminate. */
    routine sr_chain
.Lsweep:
    movi a3, 0
    movi a4, 0
    movi a5, 56
.Ltest_power:
    add a6, a2, a3
    l8ui a8, a6, MARK
    beqz a8, .Lskip_power
    l8ui a7, a6, POWER
    beqz a7, .Lskip_power
    addmi a8, a6, 256
    l8ui a9, a8, FIRED
    bnez a9, .Lskip_power
    s8i a7, a8, FIRED
    movi a4, 1
    mov a10, a2
    mov a11, a3
    mov a12, a7
    beqi a7, FIN, .Lchain_fin
    beqi a7, PRISM, .Lchain_prism
    call8 sr_area
    j .Lskip_power
.Lchain_fin:
    movi a12, 0
    call8 sr_fin
    j .Lskip_power
.Lchain_prism:
    /* An indirectly hit Prism uses the first surviving color. */
    mov a8, a2
    addi a9, a2, 56
.Lchoose:
    l8ui a12, a8, MARK
    bnez a12, .Lchoose_next
    l8ui a11, a8, 0
    bnez a11, .Lchosen
.Lchoose_next:
    addi a8, a8, 1
    bltu a8, a9, .Lchoose
    j .Lskip_power
.Lchosen:
    movi a12, 0
    call8 sr_color
.Lskip_power:
    addi a3, a3, 1
    blt a3, a5, .Ltest_power
    bnez a4, .Lsweep
    retw

    routine sr_reset_wave
    movi a3, 0
    s32i a3, a2, SPECIAL
    s32i a3, a2, COMBO
    mov a4, a2
    addi a5, a2, 56
.Lunmark:
    s32i a3, a4, MARK
    addmi a6, a4, 256
    s32i a3, a6, BORN
    s32i a3, a6, FIRED
    s32i a3, a6, TARGET
    s32i a3, a6, SHAPE
    addmi a6, a4, 512
    s32i a3, a6, HIT
    addi a4, a4, 4
    bltu a4, a5, .Lunmark
    retw

    routine sr_scan
    mov a10, a2
    call8 sr_reset_wave
    l32i a3, a2, PHASE
    beqi a3, BONUS, .Ldetonate
    bnez a3, .Lscan_normal
    /* The only scan initiated from Ready is a hammer strike. */
    l32i a3, a2, TO
    add a3, a2, a3
    movi a4, 1
    s8i a4, a3, MARK
    j .Lresolve
.Ldetonate:
    mov a3, a2
    movi a4, 1
    addi a5, a2, 56
.Ldet_loop:
    l8ui a6, a3, POWER
    beqz a6, .Lno_fire
    s8i a4, a3, MARK
.Lno_fire:
    addi a3, a3, 1
    bltu a3, a5, .Ldet_loop
    j .Lresolve
.Lscan_normal:
    addi a5, a2, 56
    bnei a3, SWAP, .Lmatch
    mov a10, a2
    call8 sr_pair
    bnez a10, .Lresolve
.Lmatch:
    mov a3, a2
.Lrow:
    mov a10, a2
    mov a11, a3
    movi a12, 1
    movi a13, 8
    call8 sr_line
    addi a3, a3, 8
    bltu a3, a5, .Lrow
    mov a3, a2
    addi a4, a2, 8
.Lcolumn:
    mov a10, a2
    mov a11, a3
    movi a12, 8
    movi a13, 7
    call8 sr_line
    addi a3, a3, 1
    bltu a3, a4, .Lcolumn
    mov a10, a2
    call8 sr_squares
    mov a10, a2
    call8 sr_groups
.Lresolve:
    mov a10, a2
    call8 sr_chain
    mov a10, a2
    call8 sr_objectives
    addi a5, a2, 56
    mov a3, a2
    movi a4, 0
    movi a6, 0
    movi a7, 0
.Lcount:
    addmi a9, a3, 256
    l8ui a8, a9, FIRED
    max a6, a6, a8
    l8ui a8, a9, BORN
    beqz a8, .Lcount_clear
    /* A piece made this wave cannot be destroyed in the same wave. */
    movi a7, 6
    movi a8, 0
    s8i a8, a3, MARK
.Lcount_clear:
    l8ui a8, a3, MARK
    add a4, a4, a8
    addi a3, a3, 1
    bltu a3, a5, .Lcount
    bnez a6, .Lcue
    mov a6, a7
.Lcue:
    s32i a6, a2, SPECIAL
    s32i a4, a2, CLEARED
    mov a2, a4
    retw

    /* Test an adjacent candy only. A blocker destroyed earlier in this
       pass must never let damage jump to the next layer of obstacles. */
    .macro damage_from d
    addi a10, a4, \d
    l8ui a11, a10, MARK
    beqz a11, 1f
    addmi a11, a10, 256
    l8ui a11, a11, BORN
    bnez a11, 1f
    addmi a10, a10, 512
    l8ui a11, a10, KIND
    bnez a11, 1f
    l8ui a11, a10, HIT
    blti a11, 2, .Lchip
1:
    .endm

    /* Apply one wave to the fixed board. Each cell can be hit only once,
       regardless of combo overlap or how many nearby candies popped. */
    routine sr_objectives
    movi a3, 0
    movi a7, 0
    movi a8, 1
    movi a9, 56
.Lobjective:
    add a4, a2, a3
    addmi a5, a4, 512
    l8ui a6, a5, KIND
    beqz a6, .Lordinary
    beqi a6, GAP, .Lignore_cell
    beqi a6, FRUIT, .Lcheck_exit
    l8ui a10, a4, MARK
    bnez a10, .Lchip
    extui a12, a3, 0, 3
    beqz a12, .Ldamage_right
    damage_from -1
.Ldamage_right:
    beqi a12, 7, .Ldamage_up
    damage_from 1
.Ldamage_up:
    blti a3, 8, .Ldamage_down
    damage_from -8
.Ldamage_down:
    movi a12, 48
    bge a3, a12, .Lobjective_next
    damage_from 8
    j .Lobjective_next
.Lchip:
    s8i a8, a4, MARK
    s8i a6, a5, HIT
    s8i a7, a5, KIND
    beqi a6, CHOC, .Lbreak_choc
    bnei a6, THICK, .Lthin
    movi a10, FROST
    s8i a10, a5, KIND
.Lthin:
    l32i a10, a2, ICE_N
    beqz a10, .Lobjective_next
    addi a10, a10, -1
    s32i a10, a2, ICE_N
    j .Lobjective_next
.Lbreak_choc:
    s32i a7, a2, TURN
    l32i a10, a2, CHOC_N
    beqz a10, .Lobjective_next
    addi a10, a10, -1
    s32i a10, a2, CHOC_N
    j .Lobjective_next
.Lcheck_exit:
    /* Fruit is blast-proof. Only a landing on the bottom row delivers it. */
    movi a10, 48
    blt a3, a10, .Lignore_cell
    s8i a8, a4, MARK
    s8i a6, a5, HIT
    s8i a7, a5, KIND
    l32i a10, a2, FRUIT_N
    beqz a10, .Lobjective_next
    addi a10, a10, -1
    s32i a10, a2, FRUIT_N
    j .Lobjective_next
.Lignore_cell:
    s8i a7, a4, MARK
    j .Lobjective_next
.Lordinary:
    l8ui a10, a4, MARK
    beqz a10, .Lobjective_next
    addmi a10, a4, 256
    l8ui a10, a10, BORN
    bnez a10, .Lobjective_next
    l8ui a10, a4, 0
    beqz a10, .Lpeel
    slli a10, a10, 2
    add a10, a2, a10
    l32i a11, a10, LEFT
    beqz a11, .Lpeel
    addi a11, a11, -1
    s32i a11, a10, LEFT
.Lpeel:
    l8ui a10, a5, JELLY
    beqz a10, .Lobjective_next
    addi a10, a10, -1
    s8i a10, a5, JELLY
    s8i a8, a5, HIT
    l32i a10, a2, LEFT
    beqz a10, .Lobjective_next
    addi a10, a10, -1
    s32i a10, a2, LEFT
.Lobjective_next:
    addi a3, a3, 1
    bge a3, a9, .Lobjective_done
    j .Lobjective
.Lobjective_done:
    retw

    /* Sink each column in segments separated by solid blockers. A gap is
       skipped by both cursors, while a fruit travels like a normal candy.
       a5 write index, a6 read index, a7 largest fall, a8 column. */
    routine sr_gravity
    l32i a3, a2, RNG
    l32i a4, a2, COLORS
    movi a7, 0
    movi a8, 0
    mov a9, a2
    addi a10, a2, 56
.Lzero_drop:
    s32i a7, a9, DROP
    addi a9, a9, 4
    bltu a9, a10, .Lzero_drop
.Lcompact:
    addi a6, a8, 48
    mov a5, a6
.Lsink:
    bltz a6, .Lflush
    add a9, a2, a6
    addmi a10, a9, 512
    l8ui a10, a10, KIND
    beqi a10, GAP, .Labove
    beqi a10, FRUIT, .Lkeep
    bnez a10, .Lflush
    l8ui a11, a9, MARK
    bnez a11, .Labove
.Lkeep:
    add a11, a2, a5
    addmi a12, a11, 512
    l8ui a13, a12, KIND
    bnei a13, GAP, .Lland_here
    addi a5, a5, -8
    j .Lkeep
.Lland_here:
    s8i a10, a12, KIND
    l8ui a12, a9, 0
    addmi a13, a9, 256
    l8ui a13, a13, BORN
    bnez a13, .Lnew_power
    l8ui a13, a9, POWER
    j .Lmove_tile
.Lnew_power:
    bnei a13, PRISM, .Lmove_tile
    movi a12, 0
.Lmove_tile:
    s8i a13, a11, POWER
    s8i a12, a11, 0
    sub a12, a5, a6
    srli a12, a12, 3
    s8i a12, a11, DROP
    max a7, a7, a12
    addi a5, a5, -8
.Labove:
    addi a6, a6, -8
    j .Lsink
.Lflush:
    sub a10, a5, a6
    srli a10, a10, 3
.Lfill:
    bge a6, a5, .Lend_segment
    add a9, a2, a5
    addmi a11, a9, 512
    l8ui a12, a11, KIND
    beqi a12, GAP, .Lnext_slot
    draw a3, a4, a12
    movi a13, 0
    s8i a13, a11, KIND
    s8i a13, a9, POWER
    s8i a12, a9, 0
    s8i a10, a9, DROP
    max a7, a7, a10
.Lnext_slot:
    addi a5, a5, -8
    j .Lfill
.Lend_segment:
    bltz a6, .Lnext_col
    addi a5, a6, -8
    j .Labove
.Lnext_col:
    addi a8, a8, 1
    bgei a8, 8, .Lfilled
    j .Lcompact
.Lfilled:
    s32i a3, a2, RNG
    phase FALL, 175
    movi a9, 32
    mull a7, a7, a9
    add a8, a8, a7
    s32i a8, a2, DURATION
    retw

    /* Booster state belongs to the attempt. Check availability and target
       before debiting a charge. A rejected request changes nothing. */
    .global sr_boost
    routine sr_boost
    l32i a6, a2, PHASE
    bnez a6, .Lbad_tool
    l32i a6, a2, TOOLS
    beqi a3, 1, .Lhammer
    beqi a3, 2, .Lswitch
    bnei a3, 3, .Lbad_tool
    extui a7, a6, 2, 1
    beqz a7, .Lbad_tool
    addi a6, a6, -4
    s32i a6, a2, TOOLS
    s32i a3, a2, ACTION
    mov a10, a2
    call8 sr_reset_wave
    mov a10, a2
    call8 sr_deal
    phase MIX, 460
    j .Ltool_ok
.Lswitch:
    extui a7, a6, 1, 1
    beqz a7, .Lbad_tool
    mov a10, a2
    mov a11, a4
    mov a12, a5
    call8 sr_swap
    beqz a10, .Lbad_tool
    addi a6, a6, -2
    s32i a6, a2, TOOLS
    s32i a3, a2, ACTION
    j .Ltool_ok
.Lbad_tool:
    movi a2, 0
    retw
.Lhammer:
    extui a7, a6, 0, 1
    beqz a7, .Lbad_tool
    movi a7, 56
    bgeu a4, a7, .Lbad_tool
    add a7, a2, a4
    addmi a7, a7, 512
    l8ui a7, a7, KIND
    beqi a7, GAP, .Lbad_tool
    beqi a7, FRUIT, .Lbad_tool
    addi a6, a6, -1
    s32i a6, a2, TOOLS
    s32i a3, a2, ACTION
    s32i a4, a2, FROM
    s32i a4, a2, TO
    mov a10, a2
    call8 sr_scan
    movi a3, 1
    s32i a3, a2, CHAIN
    movi a3, 10
    mull a3, a3, a10
    s32i a3, a2, AWARD
    l32i a4, a2, SCORE
    add a4, a4, a3
    s32i a4, a2, SCORE
    phase CLEAR, 510
.Ltool_ok:
    movi a2, 1
    retw

    /* Each uncovered turn spreads at most one square. Preserve the last
       legal move and never bury a power, fruit or jelly under chocolate. */
    .macro near_choc offset
    l8ui a11, a8, KIND+\offset
    beqi a11, CHOC, .Lgrow_here
    .endm

    routine sr_grow
    l32i a3, a2, CHOC_N
    beqz a3, .Lno_growth
    bgei a3, 10, .Lno_growth
    l32i a4, a2, RNG
    movi a5, 56
    draw a4, a5, a6
    s32i a4, a2, RNG
    mov a4, a5
.Lgrow_seek:
    blt a6, a5, .Lgrow_cell
    movi a6, 0
.Lgrow_cell:
    add a7, a2, a6
    addmi a8, a7, 512
    l8ui a9, a8, KIND
    bnez a9, .Lgrow_skip
    l8ui a9, a8, JELLY
    bnez a9, .Lgrow_skip
    l8ui a9, a7, POWER
    bnez a9, .Lgrow_skip
    extui a9, a6, 0, 3
    beqz a9, .Lgrow_right
    near_choc -1
.Lgrow_right:
    beqi a9, 7, .Lgrow_above
    near_choc 1
.Lgrow_above:
    blti a6, 8, .Lgrow_below
    near_choc -8
.Lgrow_below:
    movi a10, 48
    bge a6, a10, .Lgrow_skip
    near_choc 8
.Lgrow_skip:
    addi a6, a6, 1
    addi a4, a4, -1
    bnez a4, .Lgrow_seek
.Lno_growth:
    movi a2, 0
    retw
.Lgrow_here:
    movi a9, CHOC
    s8i a9, a8, KIND
    l8ui a4, a7, 0
    movi a9, 0
    s8i a9, a7, 0
    mov a10, a2
    call8 sr_hint
    bnez a10, .Lgrew
    s8i a4, a7, 0
    addmi a8, a7, 512
    movi a9, 0
    s8i a9, a8, KIND
    j .Lno_growth
.Lgrew:
    addi a3, a3, 1
    s32i a3, a2, CHOC_N
    addi a6, a6, 1
    s32i a6, a2, GREW
    movi a2, 1
    retw

    /* Visit the entire board in a permutation (17 is coprime to 56).
       Convert spare moves into alternating beams for the victory wave. */
    routine sr_finale
    s32i a3, a2, BONUS_N
    movi a4, 0
    s32i a4, a2, MOVES
    s32i a4, a2, CHAIN
    l32i a5, a2, RNG
    movi a6, 56
    remu a5, a5, a6
    mov a7, a6
.Lscatter:
    add a8, a2, a5
    l8ui a9, a8, 0
    beqz a9, .Lscatter_next
    l8ui a9, a8, POWER
    bnez a9, .Lscatter_next
    extui a9, a3, 0, 1
    addi a9, a9, 1
    s8i a9, a8, POWER
    addi a3, a3, -1
    beqz a3, .Lscatter_done
.Lscatter_next:
    addi a5, a5, 17
    blt a5, a6, .Lscatter_count
    sub a5, a5, a6
.Lscatter_count:
    addi a7, a7, -1
    bnez a7, .Lscatter
.Lscatter_done:
    phase BONUS, 940
    retw

    .global sr_step
    routine sr_step
    l32i a3, a2, PHASE
    beqi a3, SWAP, .Lswapped
    beqi a3, REJECT, .Lreverse
    beqi a3, CLEAR, .Lcleared
    beqi a3, FALL, .Llanded
    beqi a3, MIX, .Lready
    movi a4, GROW
    beq a3, a4, .Lready
    beqi a3, BONUS, .Llanded
    retw
.Lreverse:
    mov a10, a2
    call8 sr_exchange
.Lready:
    movi a3, 0
    s32i a3, a2, ACTION
    s32i a3, a2, GREW
    s32i a3, a2, TURN
    phase READY, 0
    retw
.Lcleared:
    mov a10, a2
    call8 sr_gravity
    retw
.Lswapped:
    l32i a3, a2, ACTION
    movi a4, 1
    beqz a3, .Lturn
    movi a4, 0
.Lturn:
    s32i a4, a2, TURN
    mov a10, a2
    call8 sr_exchange
    mov a10, a2
    call8 sr_scan
    bnez a10, .Lspend
    beqz a3, .Lreject
    /* Free switch is permanent even when it makes no match. */
    movi a4, 0
    s32i a4, a2, CHAIN
    mov a5, a2
    addi a6, a2, 56
.Lswitch_still:
    s32i a4, a5, DROP
    addi a5, a5, 4
    bltu a5, a6, .Lswitch_still
    phase FALL, 80
    retw
.Lreject:
    phase REJECT, 170
    retw
.Lspend:
    bnez a3, .Lnew_chain
    l32i a4, a2, MOVES
    addi a4, a4, -1
    s32i a4, a2, MOVES
.Lnew_chain:
    movi a4, 0
    s32i a4, a2, CHAIN
    j .Lscore
.Llanded:
    mov a10, a2
    call8 sr_scan
    beqz a10, .Lsettled
.Lscore:
    l32i a4, a2, CHAIN
    addi a4, a4, 1
    s32i a4, a2, CHAIN
    movi a5, 5
    min a4, a4, a5
    movi a5, 10
    mull a4, a4, a5
    mull a4, a4, a10
    s32i a4, a2, AWARD
    l32i a5, a2, SCORE
    add a5, a5, a4
    s32i a5, a2, SCORE
    phase CLEAR, 255
    l32i a9, a2, SPECIAL
    beqz a9, .Lscored
    movi a8, 410
    beqi a9, 6, .Ltimed
    movi a8, 550
    l32i a9, a2, COMBO
    beqz a9, .Ltimed
    movi a8, 760
.Ltimed:
    s32i a8, a2, DURATION
.Lscored:
    retw
.Lsettled:
    /* Check victory only after the entire cascade, including the final
       move. On objective levels GOAL is zero and every counter must clear. */
    l32i a3, a2, SCORE
    l32i a4, a2, GOAL
    bltu a3, a4, .Lcontinue
    mov a4, a2
    addi a5, a2, 40
.Lremaining:
    l32i a6, a4, LEFT
    bnez a6, .Lcontinue
    addi a4, a4, 4
    bltu a4, a5, .Lremaining
    l32i a4, a2, MOVES
    beqz a4, .Lwon
    mov a10, a2
    mov a11, a4
    call8 sr_finale
    retw
.Lwon:
    movi a4, 1
    l32i a5, a2, STAR2
    beqz a5, .Lstars
    bltu a3, a5, .Lstars
    movi a4, 2
    l32i a5, a2, STAR3
    bltu a3, a5, .Lstars
    movi a4, 3
.Lstars:
    s32i a4, a2, STARS
    phase WON, 0
    retw
.Lcontinue:
    l32i a3, a2, MOVES
    beqz a3, .Llost
    l32i a3, a2, TURN
    beqz a3, .Lfind_swap
    movi a3, 0
    s32i a3, a2, TURN
    mov a10, a2
    call8 sr_grow
    beqz a10, .Lfind_swap
    phase GROW, 410
    retw
.Lfind_swap:
    mov a10, a2
    call8 sr_hint
    beqz a10, .Lremix
    j .Lready
.Lremix:
    mov a10, a2
    call8 sr_deal
    phase MIX, 460
    retw
.Llost:
    phase LOST, 0
    retw
