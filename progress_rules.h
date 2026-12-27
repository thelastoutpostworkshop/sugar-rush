/* Persistent Progress layout, shared with engine.h. The caller supplies
   a calendar day and a seed. No system time or NVS access in the rules. */
    .equ UNLOCK,200
    .equ BEST,204
    .equ COINS,208
    .equ STOCK,212
    .equ STREAK,224
    .equ PEAK,228
    .equ PLAYED,232
    .equ WINS,236
    .equ COMBOS,240
    .equ POPPED,244
    .equ BEST_CHAIN,248
    .equ HARD_WINS,252
    .equ DAILY_WINS,256
    .equ BADGES,260
    .equ CHESTS,264
    .equ DAY,268
    .equ SPUN,272
    .equ CLAIMED,276
    .equ PRIZE,280
    .equ EARNED,284

    .macro increment base, offset, n
    l32i a8, \base, \offset
    addi a8, a8, \n
    s32i a8, \base, \offset
    .endm

    /* Daily selects a repeatable level and seed for this calendar day.
       It ignores streak bonuses and difficulty to keep the deal identical. */
    .global sr_open
    routine sr_open
    beqz a7, .Lordinary_open
    l32i a5, a3, DAY
    movi a8, 37
    mull a4, a5, a8
    movi a8, 200
    remu a4, a4, a8
    addi a4, a4, 1
    movi a8, 1613
    mull a5, a5, a8
    movi a6, 0
.Lordinary_open:
    mov a10, a2
    mov a11, a4
    mov a12, a5
    call8 sr_start
    beqz a7, .Lcampaign_start
    addmi a8, a2, 1024
    movi a9, 4
    s32i a9, a8, LOADOUT
    retw
.Lcampaign_start:
    movi a8, 2
    min a6, a6, a8
    s32i a6, a2, MODE
    /* Hard removes a quarter. Extreme removes three eighths. */
    beqz a6, .Lopening_gift
    l32i a8, a2, MOVES
    srli a9, a8, 2
    beqi a6, 1, .Lreduce
    srli a10, a8, 3
    add a9, a9, a10
.Lreduce:
    sub a8, a8, a9
    s32i a8, a2, MOVES
.Lopening_gift:
    l32i a4, a3, STREAK
    blti a4, 2, .Lopen_end
    movi a5, ROW
    blti a4, 3, .Lpick_gift
    movi a5, NOVA
    blti a4, 5, .Lpick_gift
    movi a5, PRISM
.Lpick_gift:
    movi a6, 56
    l32i a7, a2, RNG
    remu a7, a7, a6
.Lgift_cell:
    add a8, a2, a7
    addmi a9, a8, 512
    l8ui a9, a9, KIND
    bnez a9, .Lskip_gift
    l8ui a9, a8, POWER
    bnez a9, .Lskip_gift
    addmi a9, a8, 768
    l8ui a9, a9, ITEM
    beqz a9, .Lgift_found
.Lskip_gift:
    addi a7, a7, 1
    blt a7, a6, .Lgift_cell
    movi a7, 0
    j .Lgift_cell
.Lgift_found:
    s8i a5, a8, POWER
    bnei a5, PRISM, .Lopen_end
    movi a9, 0
    s8i a9, a8, 0
    mov a10, a2
    call8 sr_hint
.Lopen_end:
    retw

    /* Inventory is spent only after a successful tool request. Free
       charges are used first. A failed placement leaves both unchanged. */
    .global sr_tool
    routine sr_tool
    blti a4, 1, .Lno_tool
    bgei a4, 4, .Lno_tool
    movi a7, 1
    beqi a4, 1, .Lstock
    movi a7, 2
    beqi a4, 2, .Lstock
    movi a7, 4
.Lstock:
    mov a10, a2
    mov a11, a4
    mov a12, a5
    mov a13, a6
    l32i a5, a2, TOOLS
    and a6, a5, a7
    bnez a6, .Lfree_tool
    slli a4, a4, 2
    add a3, a3, a4
    l32i a6, a3, STOCK-4
    beqz a6, .Lno_tool
    or a7, a5, a7
    s32i a7, a2, TOOLS
    call8 sr_boost
    s32i a5, a2, TOOLS
    beqz a10, .Lno_tool
    addi a6, a6, -1
    s32i a6, a3, STOCK-4
    movi a2, 1
    retw
.Lfree_tool:
    call8 sr_boost
    mov a2, a10
    retw
.Lno_tool:
    movi a2, 0
    retw

    .global sr_buy
    routine sr_buy
    blti a3, 1, .Ldenied
    bgei a3, 4, .Ldenied
    movi a4, 15
    beqi a3, 1, .Lcost
    movi a4, 20
    beqi a3, 2, .Lcost
    movi a4, 10
.Lcost:
    l32i a5, a2, COINS
    bltu a5, a4, .Ldenied
    sub a5, a5, a4
    s32i a5, a2, COINS
    slli a3, a3, 2
    add a3, a2, a3
    increment a3, STOCK-4, 1
    movi a2, 1
    retw
.Ldenied:
    movi a2, 0
    retw

    .global sr_spin
    routine sr_spin
    l32i a4, a2, DAY
    l32i a5, a2, SPUN
    bgeu a5, a4, .Ldenied
    s32i a4, a2, SPUN
    movi a5, 6
    remu a3, a3, a5
    addi a3, a3, 1
    s32i a3, a2, PRIZE
    movi a4, 10
    beqi a3, 1, .Lcash
    movi a4, 15
    beqi a3, 3, .Lcash
    movi a4, 25
    beqi a3, 5, .Lcash
    slli a3, a3, 1
    add a3, a2, a3
    increment a3, STOCK-4, 1
    movi a2, 1
    retw
.Lcash:
    l32i a5, a2, COINS
    add a5, a5, a4
    s32i a5, a2, COINS
    movi a2, 1
    retw

    .global sr_chest
    routine sr_chest
    l32i a3, a2, CHESTS
    addi a3, a3, 1
    movi a4, 5
    mull a3, a3, a4
    mov a4, a2
    movi a5, 200
    add a5, a2, a5
.Ltally:
    l8ui a6, a4, 0
    beqz a6, .Ltally_next
    addi a3, a3, -1
    beqz a3, .Lclaim
.Ltally_next:
    addi a4, a4, 1
    bltu a4, a5, .Ltally
    j .Ldenied
.Lclaim:
    increment a2, CHESTS, 1
    increment a2, COINS, 20
    increment a2, STOCK, 1
    increment a2, STOCK+4, 1
    increment a2, STOCK+8, 1
    movi a2, 1
    retw

    .macro accumulate from, to
    l32i a8, a2, \from
    l32i a9, a3, \to
    add a8, a8, a9
    s32i a8, a3, \to
    .endm

    .macro badge stat, threshold, value
    l32i a8, a3, \stat
    blti a8, \threshold, 1f
    movi a8, \value
    or a5, a5, a8
1:
    .endm

    /* One settlement per finished board. Replaying a daily puzzle cannot
       mint coins, promote the campaign or farm the starting power streak. */
    .global sr_record
    routine sr_record
    l32i a5, a2, RECORDED
    bnez a5, .Lsettlement_no
    l32i a5, a2, PHASE
    beqi a5, WON, .Lsettlement
    bnei a5, LOST, .Lsettlement_no
.Lsettlement:
    movi a6, 1
    s32i a6, a2, RECORDED
    movi a6, 0
    s32i a6, a3, EARNED
    increment a3, PLAYED, 1
    accumulate R_PAIRS, COMBOS
    accumulate R_POP, POPPED
    l32i a8, a2, R_CHAIN
    l32i a9, a3, BEST_CHAIN
    max a8, a8, a9
    s32i a8, a3, BEST_CHAIN
    l32i a8, a2, SCORE
    l32i a9, a3, BEST
    max a8, a8, a9
    s32i a8, a3, BEST
    beqi a5, WON, .Lsettlement_win
    bnez a4, .Lawards
    s32i a6, a3, STREAK
    j .Lawards
.Lsettlement_no:
    movi a2, 0
    retw
.Lsettlement_win:
    increment a3, WINS, 1
    beqz a4, .Lcampaign
    l32i a8, a3, CLAIMED
    l32i a9, a3, DAY
    bgeu a8, a9, .Lawards
    s32i a9, a3, CLAIMED
    increment a3, DAILY_WINS, 1
    movi a6, 25
    j .Ldeposit
.Lcampaign:
    increment a3, STREAK, 1
    l32i a9, a3, PEAK
    max a8, a8, a9
    s32i a8, a3, PEAK
    movi a6, 5
    l32i a7, a2, MODE
    beqz a7, .Llevel_reward
    increment a3, HARD_WINS, 1
    movi a8, 5
    mull a7, a7, a8
    add a6, a6, a7
.Llevel_reward:
    l32i a5, a2, LEVEL
    l32i a7, a3, UNLOCK
    bne a7, a5, .Lmedal
    movi a8, 200
    bge a5, a8, .Lmedal
    increment a3, UNLOCK, 1
.Lmedal:
    addi a5, a5, -1
    add a5, a3, a5
    l8ui a7, a5, 0
    l32i a8, a2, STARS
    bge a7, a8, .Ldeposit
    s8i a8, a5, 0
    sub a8, a8, a7
    slli a8, a8, 1
    add a6, a6, a8
.Ldeposit:
    s32i a6, a3, EARNED
    l32i a7, a3, COINS
    add a7, a7, a6
    s32i a7, a3, COINS
.Lawards:
    l32i a5, a3, BADGES
    badge WINS, 1, 1
    badge COMBOS, 10, 2
    badge BEST_CHAIN, 5, 4
    badge PEAK, 3, 8
    badge HARD_WINS, 1, 16
    badge DAILY_WINS, 1, 64
    mov a6, a3
    movi a7, 200
    add a7, a3, a7
    movi a8, 0
    movi a9, 128
.Lsum_stars:
    l8ui a10, a6, 0
    add a8, a8, a10
    bnez a10, .Lnext_medal
    movi a9, 0
.Lnext_medal:
    addi a6, a6, 1
    bltu a6, a7, .Lsum_stars
    or a5, a5, a9
    movi a9, 100
    blt a8, a9, .Lstore_awards
    movi a9, 32
    or a5, a5, a9
.Lstore_awards:
    s32i a5, a3, BADGES
    movi a2, 1
    retw

    /* A starting power can be purchased exactly once, only while the
       opening deal is pending. Daily challenges reserve slot four. */
    .global sr_launch
    routine sr_launch
    l32i a5, a2, PHASE
    bnei a5, MIX, .Lno_launch
    blti a4, 1, .Lno_launch
    bgei a4, 4, .Lno_launch
    addmi a5, a2, 1024
    l32i a6, a5, LOADOUT
    bnez a6, .Lno_launch
    l32i a6, a5, TURNS
    bnez a6, .Lno_launch
    movi a6, 5
    mull a6, a6, a4
    l32i a7, a3, COINS
    bltu a7, a6, .Lno_launch
    l32i a8, a2, RNG
    movi a9, 56
    remu a8, a8, a9
    movi a13, 56
.Llook_for_space:
    add a10, a2, a8
    l8ui a11, a10, POWER
    addmi a12, a10, 512
    l8ui a12, a12, KIND
    or a11, a11, a12
    addmi a12, a10, 768
    l8ui a12, a12, ITEM
    or a11, a11, a12
    beqz a11, .Lload_power
    addi a8, a8, 1
    blt a8, a9, .Lload_next
    movi a8, 0
.Lload_next:
    addi a13, a13, -1
    bnez a13, .Llook_for_space
.Lno_launch:
    movi a2, 0
    retw
.Lload_power:
    sub a7, a7, a6
    s32i a7, a3, COINS
    s32i a4, a5, LOADOUT
    slli a6, a4, 1
    addi a6, a6, -1
    s8i a6, a10, POWER
    bnei a6, PRISM, .Lrecheck
    movi a6, 0
    s8i a6, a10, 0
.Lrecheck:
    mov a10, a2
    call8 sr_hint
    movi a2, 1
    retw

    .global sr_continue
    routine sr_continue
    l32i a4, a2, PHASE
    bnei a4, LOST, .Lno_launch
    l32i a4, a2, EXPIRED
    bnez a4, .Lno_launch
    l32i a4, a2, RECORDED
    bnez a4, .Lno_launch
    addmi a4, a2, 1024
    l32i a5, a4, REVIVED
    bnez a5, .Lno_launch
    l32i a5, a3, COINS
    movi a6, 25
    bltu a5, a6, .Lno_launch
    addi a5, a5, -25
    s32i a5, a3, COINS
    movi a5, 1
    s32i a5, a4, REVIVED
    movi a5, 5
    s32i a5, a2, MOVES
    movi a5, 0
    s32i a5, a2, TURN
    s32i a5, a2, PAID
    s32i a5, a2, ACTION
    mov a10, a2
    call8 sr_hint
    beqz a10, .Lrevive_mix
    phase READY, 0
    movi a2, 1
    retw
.Lrevive_mix:
    mov a10, a2
    call8 sr_deal
    phase MIX, 460
    movi a2, 1
    retw

    /* A tap bypasses presentation only. Bonus scoring uses the same
       steps and stop conditions as the fully animated ending. */
    .global sr_skip
    routine sr_skip
    l32i a3, a2, BONUS_N
    beqz a3, .Lskip_done
    movi a3, 128
.Lskip_phase:
    l32i a4, a2, DURATION
    beqz a4, .Lskip_done
    mov a10, a2
    call8 sr_step
    addi a3, a3, -1
    bnez a3, .Lskip_phase
.Lskip_done:
    retw

    /* Each pair of badges unlocks one more costume. */
    .global sr_outfit
    routine sr_outfit
    l32i a4, a2, BADGES
    movi a5, 0
.Lcount_badge:
    extui a6, a4, 0, 1
    add a5, a5, a6
    srli a4, a4, 1
    bnez a4, .Lcount_badge
    srli a5, a5, 1
    movi a6, 4
    min a5, a5, a6
    movi a2, 0
    bltu a5, a3, .Lcostume_done
    mov a2, a3
.Lcostume_done:
    retw
