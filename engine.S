/* Sugar Rush | ESP32-S3, Xtensa LX7 windowed ABI.
 * State is caller-owned. No heap, peripherals or wall clock in this file.
 * a2 = Game*, indices increase left to right, then top to bottom.
 */
    .text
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
    /* Clamp to levels 1..12. Level five introduces a sixth candy. */
    movi a5, 12
    movi a6, 1
    max a3, a3, a6
    min a3, a3, a5
    movi a5, 0
    mov a7, a2
    movi a8, 58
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
    movi a5, 5
    blti a3, 5, .Lfive
    movi a5, 6
.Lfive:
    s32i a5, a2, COLORS
    movi a5, 18
    s32i a5, a2, MOVES
    movi a5, 60
    mull a5, a5, a3
    movi a6, 540
    add a5, a5, a6
    s32i a5, a2, GOAL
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
    blti a5, 16, .Lplace
    l8ui a11, a9, 8
    bne a11, a10, .Lplace
    l8ui a11, a9, 0
    beq a11, a10, .Lpick
.Lplace:
    s8i a10, a7, 0
    movi a11, 7
    s8i a11, a7, DROP
    movi a11, 0
    s8i a11, a7, MARK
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
    beqi a8, 8, .Lno
    movi a8, 8
    srli a6, a3, 3
    movi a7, 6
    j .Laxis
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
    retw

    /* Scan a whole line without editing it. a3 = start address, a4 =
       stride, a5 = length. A four sweeps that line, five or more
       bursts every tile of the same color. Overlapping clears count once. */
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
    blti a10, 3, .Lmore
    movi a11, 1
    beqi a10, 3, .Lmark
    l32i a12, a2, SPECIAL
    bgei a10, 5, .Lcolor
    or a12, a12, a11
    s32i a12, a2, SPECIAL
    mov a8, a3
    mov a10, a5
.Lmark:
    s8i a11, a8, MARK
    add a8, a8, a4
    addi a10, a10, -1
    bnez a10, .Lmark
    j .Lmore
.Lcolor:
    movi a13, 2
    or a12, a12, a13
    s32i a12, a2, SPECIAL
    mov a8, a2
    addi a13, a2, 56
.Lburst:
    l8ui a10, a8, 0
    bne a10, a9, .Lskip
    s8i a11, a8, MARK
.Lskip:
    addi a8, a8, 1
    bltu a8, a13, .Lburst
.Lmore:
    bnez a7, .Lrun
    retw

    routine sr_scan
    movi a3, 0
    s32i a3, a2, SPECIAL
    mov a4, a2
    addi a5, a2, 56
.Lunmark:
    s32i a3, a4, MARK
    addi a4, a4, 4
    bltu a4, a5, .Lunmark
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
    mov a3, a2
    movi a4, 0
.Lcount:
    l8ui a6, a3, MARK
    add a4, a4, a6
    addi a3, a3, 1
    bltu a3, a5, .Lcount
    s32i a4, a2, CLEARED
    mov a2, a4
    retw

    /* Compact each column bottom-up, then fill its prefix. DROP is the
       travel distance in cells, including for tiles above the screen. */
    routine sr_gravity
    l32i a3, a2, RNG
    l32i a4, a2, COLORS
    addi a5, a2, 48
    addi a6, a2, 56
    movi a7, 0
.Lcompact:
    mov a8, a5
    mov a9, a5
    movi a10, 0
    movi a11, 7
.Lsink:
    l8ui a12, a8, MARK
    beqz a12, .Lkeep
    addi a10, a10, 1
    j .Labove
.Lkeep:
    l8ui a12, a8, 0
    s8i a12, a9, 0
    s8i a10, a9, DROP
    addi a9, a9, -8
.Labove:
    addi a8, a8, -8
    addi a11, a11, -1
    bnez a11, .Lsink
    beqz a10, .Lnext_col
    max a7, a7, a10
    mov a11, a10
.Lfill:
    draw a3, a4, a12
    s8i a12, a9, 0
    s8i a10, a9, DROP
    addi a9, a9, -8
    addi a11, a11, -1
    bnez a11, .Lfill
.Lnext_col:
    addi a5, a5, 1
    bltu a5, a6, .Lcompact
    s32i a3, a2, RNG
    phase FALL, 175
    movi a9, 32
    mull a7, a7, a9
    add a8, a8, a7
    s32i a8, a2, DURATION
    retw

    .global sr_step
    routine sr_step
    l32i a3, a2, PHASE
    beqi a3, SWAP, .Lswapped
    beqi a3, REJECT, .Lreverse
    beqi a3, CLEAR, .Lcleared
    beqi a3, FALL, .Llanded
    beqi a3, MIX, .Lready
    retw
.Lreverse:
    mov a10, a2
    call8 sr_exchange
.Lready:
    phase READY, 0
    retw
.Lcleared:
    mov a10, a2
    call8 sr_gravity
    retw
.Lswapped:
    mov a10, a2
    call8 sr_exchange
    mov a10, a2
    call8 sr_scan
    bnez a10, .Lspend
    phase REJECT, 170
    retw
.Lspend:
    l32i a4, a2, MOVES
    addi a4, a4, -1
    s32i a4, a2, MOVES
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
    retw
.Lsettled:
    /* Resolve every cascade before deciding the outcome. A goal reached
       on the very last move is still a win. */
    l32i a3, a2, SCORE
    l32i a4, a2, GOAL
    bgeu a3, a4, .Lwon
    l32i a3, a2, MOVES
    beqz a3, .Llost
    mov a10, a2
    call8 sr_hint
    bnez a10, .Lready
    mov a10, a2
    call8 sr_deal
    phase MIX, 460
    retw
.Lwon:
    phase WON, 0
    retw
.Llost:
    phase LOST, 0
    retw
