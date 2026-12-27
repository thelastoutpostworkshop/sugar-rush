/* A wave can advance a recipe, paint every candy it reaches, or
       uncover a creature. A starting gift never counts as a creation. */
    routine sr_adventure_wave
    addmi a3, a2, 1024
    l32i a4, a3, QUEST
    l32i a5, a3, REMAIN
    l32i a6, a3, HP
    beqz a6, .Lquest_wave
    l32i a7, a2, CLEARED
    beqz a7, .Lquest_wave
    addi a6, a6, -1
    s32i a6, a3, HP
.Lquest_wave:
    beqz a5, .Lwave_finished
    bnei a4, 4, .Lquest_kind
    l32i a6, a2, COMBO
    l32i a7, a3, PAIRGOAL
    bne a6, a7, .Lwave_finished
    addi a5, a5, -1
    j .Lwave_store
.Lquest_kind:
    mov a6, a2
    addi a7, a6, 56
    bnei a4, 5, .Lquest_cell
    /* A clear touching the glaze or its edge carries it to the rest
       of that wave. This includes distant endpoints of beam blasts. */
.Lfind_glaze:
    l8ui a8, a6, MARK
    beqz a8, .Lfind_next
    addmi a8, a6, 1280
    l8ui a9, a8, GLAZE
    beqi a9, 1, .Lpainting
    sub a10, a6, a2
    extui a11, a10, 0, 3
    beqz a11, .Ledge_right
    l8ui a9, a8, GLAZE-1
    beqi a9, 1, .Lpainting
.Ledge_right:
    beqi a11, 7, .Ledge_up
    l8ui a9, a8, GLAZE+1
    beqi a9, 1, .Lpainting
.Ledge_up:
    blti a10, 8, .Ledge_down
    l8ui a9, a8, GLAZE-8
    beqi a9, 1, .Lpainting
.Ledge_down:
    movi a11, 48
    bge a10, a11, .Lfind_next
    l8ui a9, a8, GLAZE+8
    beqi a9, 1, .Lpainting
.Lfind_next:
    addi a6, a6, 1
    bltu a6, a7, .Lfind_glaze
    retw
.Lpainting:
    mov a6, a2
.Lquest_cell:
    addmi a8, a6, 1280
    beqi a4, 5, .Lpaint_cell
    beqi a4, 6, .Lfree_cell
    addmi a8, a6, 256
    l8ui a9, a8, BORN
    beqz a9, .Lquest_next
    bnei a4, 1, .Lrecipe_nova
    blti a9, 3, .Lcredit
    j .Lquest_next
.Lrecipe_nova:
    bnei a4, 2, .Lrecipe_prism
    beqi a9, NOVA, .Lcredit
    j .Lquest_next
.Lrecipe_prism:
    beqi a9, PRISM, .Lcredit
    j .Lquest_next
.Lpaint_cell:
    l8ui a9, a6, MARK
    beqz a9, .Lquest_next
    l8ui a9, a8, GLAZE
    bnei a9, 2, .Lquest_next
    movi a9, 1
    s8i a9, a8, GLAZE
    j .Lcredit
.Lfree_cell:
    l8ui a9, a8, RESCUE
    beqz a9, .Lquest_next
    addmi a9, a6, 512
    l8ui a9, a9, KIND
    bnez a9, .Lquest_next
    s8i a9, a8, RESCUE
    sub a9, a6, a2
    addi a9, a9, 1
    s32i a9, a3, FREED
.Lcredit:
    addi a5, a5, -1
    beqz a5, .Lwave_store
.Lquest_next:
    addi a6, a6, 1
    bltu a6, a7, .Lquest_cell
.Lwave_store:
    s32i a5, a3, REMAIN
.Lwave_finished:
    retw

    /* A mystery candy unveils a power or a removable shell. */
    routine sr_mystery
    addmi a5, a2, 1024
    addi a6, a3, 1
    s32i a6, a5, REVEAL
    add a4, a2, a3
    l32i a5, a2, RNG
    movi a6, 5
    draw a5, a6, a7
    s32i a5, a2, RNG
    bnei a7, 5, .Lprize
    movi a8, 0
    s8i a8, a4, POWER
    s8i a8, a4, 0
    addmi a6, a4, 512
    movi a8, FROST
    s8i a8, a6, KIND
    addmi a6, a4, 1280
    movi a8, 1
    s8i a8, a6, ARMOR
    retw
.Lprize:
    addmi a6, a4, 256
    s8i a7, a6, BORN
    retw

    /* Only paid moves advance machines and color cycles. Return nonzero
       to rescan after changes, without charging for a second turn. */
    routine sr_calendar_turn
    addmi a3, a2, 1024
    l32i a4, a3, TURNS
    addi a4, a4, 1
    s32i a4, a3, TURNS
    movi a5, 0
    s32i a5, a3, ATTACK
    s32i a5, a3, CYCLE
    l32i a6, a3, HP
    bnez a6, .Lboss_turn
    l32i a6, a2, LEVEL
    movi a7, 101
    blt a6, a7, .Lclock_done
    j .Lclock_start
.Lboss_turn:
    extui a6, a4, 0, 2
    bnez a6, .Lclock_start
    l32i a6, a2, RNG
    movi a7, 56
    remu a6, a6, a7
    movi a9, 56
.Lboss_find:
    mov a10, a2
    mov a11, a6
    /* Preserve the search budget across the window rotation. */
    mov a5, a9
    call8 sr_can_cover
    bnez a10, .Lboss_hit
    addi a6, a6, 1
    blt a6, a7, .Lboss_more
    movi a6, 0
.Lboss_more:
    addi a9, a5, -1
    bnez a9, .Lboss_find
    j .Lclock_start
.Lboss_hit:
    mov a10, a2
    mov a11, a6
    call8 sr_shell
.Lclock_start:
    movi a5, 0
    movi a6, 56
    movi a7, 3
    remu a7, a4, a7
.Lclock_cell:
    add a8, a2, a5
    addmi a9, a8, 768
    l8ui a10, a9, ITEM
    bnei a10, 12, .Lfeed_check
    l8ui a10, a8, 0
    beqz a10, .Lfeed_next
    l32i a11, a2, COLORS
    remu a10, a10, a11
    addi a10, a10, 1
    s8i a10, a8, 0
    movi a10, 1
    s32i a10, a3, CYCLE
    j .Lfeed_next
.Lfeed_check:
    bnez a7, .Lfeed_next
    addmi a9, a8, 1536
    l8ui a9, a9, FEEDER
    beqz a9, .Lfeed_next
    mov a10, a2
    mov a11, a5
    call8 sr_can_cover
    beqz a10, .Lfeed_next
    add a8, a2, a5
    addmi a9, a8, 1536
    l8ui a9, a9, FEEDER
    beqi a9, 2, .Ldeliver_bomb
    bnei a9, 3, .Ldeliver_power
    mov a10, a2
    mov a11, a5
    call8 sr_shell
    j .Lfeed_next
.Ldeliver_bomb:
    l32i a9, a2, BOMB_N
    beqz a9, .Lfeed_next
    bgei a9, 3, .Lfeed_next
    addi a9, a9, 1
    s32i a9, a2, BOMB_N
    addmi a8, a8, 768
    movi a9, 11
    s8i a9, a8, ITEM
    j .Lfeed_mark
.Ldeliver_power:
    srli a9, a4, 1
    add a9, a9, a5
    extui a9, a9, 0, 2
    addi a9, a9, 1
    s8i a9, a8, POWER
.Lfeed_mark:
    movi a9, 1
    s32i a9, a3, CYCLE
.Lfeed_next:
    addi a5, a5, 1
    blt a5, a6, .Lclock_cell
    bnez a7, .Lclock_done
    l32i a5, a2, CAGE_N
    beqz a5, .Lclock_done
    bgei a5, 10, .Lclock_done
    movi a5, 0
.Lhoney:
    add a8, a2, a5
    addmi a8, a8, 1280
    extui a9, a5, 0, 3
    beqz a9, .Lhoney_right
    l8ui a10, a8, HONEY-1
    bnez a10, .Lstuck
.Lhoney_right:
    beqi a9, 7, .Lhoney_up
    l8ui a10, a8, HONEY+1
    bnez a10, .Lstuck
.Lhoney_up:
    blti a5, 8, .Lhoney_down
    l8ui a10, a8, HONEY-8
    bnez a10, .Lstuck
.Lhoney_down:
    movi a9, 48
    bge a5, a9, .Lhoney_next
    l8ui a10, a8, HONEY+8
    beqz a10, .Lhoney_next
.Lstuck:
    mov a10, a2
    mov a11, a5
    call8 sr_can_cover
    beqz a10, .Lhoney_next
    add a8, a2, a5
    addmi a9, a8, 512
    movi a10, CAGE
    s8i a10, a9, KIND
    addmi a8, a8, 1280
    movi a10, 1
    s8i a10, a8, HONEY
    s32i a10, a3, CYCLE
    l32i a10, a2, CAGE_N
    addi a10, a10, 1
    s32i a10, a2, CAGE_N
    j .Lclock_done
.Lhoney_next:
    addi a5, a5, 1
    blt a5, a6, .Lhoney
.Lclock_done:
    l32i a2, a3, CYCLE
    retw

    routine sr_can_cover
    add a4, a2, a3
    l8ui a5, a4, POWER
    addmi a6, a4, 512
    l8ui a7, a6, KIND
    or a5, a5, a7
    l8ui a7, a6, JELLY
    or a5, a5, a7
    addmi a6, a4, 768
    l8ui a7, a6, ITEM
    or a5, a5, a7
    addmi a6, a4, 1024
    l8ui a7, a6, BELT
    or a5, a5, a7
    movi a2, 0
    bnez a5, .Lcover_no
    movi a2, 1
.Lcover_no:
    retw

    routine sr_shell
    add a4, a2, a3
    movi a5, 0
    s8i a5, a4, 0
    addmi a6, a4, 512
    movi a5, FROST
    s8i a5, a6, KIND
    addmi a6, a4, 1280
    movi a5, 1
    s8i a5, a6, ARMOR
    addi a3, a3, 1
    addmi a6, a2, 1024
    s32i a3, a6, ATTACK
    s32i a5, a6, CYCLE
    retw

    /* Traverse a lane starting at the gravity edge. The destination
       cursor skips gaps, and each wall starts a new refill segment. */
    routine sr_crossflow
    addmi a3, a2, 1024
    l32i a3, a3, FLOW
    movi a4, 0
    movi a5, 8
    beqi a3, 1, .Llane
    beqi a3, 4, .Llane
    movi a5, 7
.Llane:
    mov a6, a4
    movi a7, 8
    movi a8, 7
    beqi a3, 1, .Llane_start
    bnei a3, 4, .Lhorizontal
    extui a9, a4, 0, 1
    beqz a9, .Llane_start
    addi a6, a6, 48
    movi a7, -8
    j .Llane_start
.Lhorizontal:
    slli a6, a4, 3
    movi a7, 1
    movi a8, 8
    beqi a3, 2, .Llane_start
    addi a6, a6, 7
    movi a7, -1
.Llane_start:
    mov a10, a2
    mov a11, a6
    mov a12, a7
    mov a13, a8
    call8 sr_lane
    addi a4, a4, 1
    blt a4, a5, .Llane
    phase FALL, 420
    retw

    routine sr_lane
    mov a6, a3
    movi a7, 0
.Llane_read:
    beqz a5, .Llane_drain
    add a8, a2, a3
    movi a9, 0
    s8i a9, a8, DROP
    addmi a9, a8, 512
    l8ui a9, a9, KIND
    beqi a9, GAP, .Llane_next
    bnez a9, .Llane_drain
    l8ui a9, a8, MARK
    beqz a9, .Llane_write
    addi a7, a7, 1
    j .Llane_next
.Llane_gap:
    add a6, a6, a4
.Llane_write:
    add a9, a2, a6
    addmi a10, a9, 512
    l8ui a10, a10, KIND
    beqi a10, GAP, .Llane_gap
    addmi a10, a8, 256
    l8ui a10, a10, BORN
    bnez a10, .Llane_power
    l8ui a10, a8, POWER
.Llane_power:
    s8i a10, a9, POWER
    movi a11, 0
    beqi a10, PRISM, .Llane_copy
    l8ui a11, a8, 0
.Llane_copy:
    s8i a11, a9, 0
    s8i a7, a9, DROP
    addmi a10, a8, 768
    l8ui a11, a10, ITEM
    addmi a10, a9, 768
    s8i a11, a10, ITEM
    addmi a10, a9, 1024
    addi a11, a3, 1
    s8i a11, a10, SOURCE
    add a6, a6, a4
.Llane_next:
    add a3, a3, a4
    addi a5, a5, -1
    j .Llane_read
.Llane_drain:
    l32i a10, a2, RNG
    l32i a11, a2, COLORS
    movi a12, 0
.Llane_fill:
    beq a6, a3, .Llane_stop
    add a8, a2, a6
    add a6, a6, a4
    addmi a9, a8, 512
    l8ui a9, a9, KIND
    beqi a9, GAP, .Llane_fill
    draw a10, a11, a13
    s8i a13, a8, 0
    s8i a12, a8, POWER
    s8i a7, a8, DROP
    addmi a9, a8, 768
    s8i a12, a9, ITEM
    addmi a9, a8, 1024
    s8i a12, a9, SOURCE
    j .Llane_fill
.Llane_stop:
    s32i a10, a2, RNG
    beqz a5, .Llane_done
    movi a7, 0
    add a6, a3, a4
    j .Llane_next
.Llane_done:
    retw

    /* Preserve one move budget, score, inventory and history across stages. */
    .align 4
    .type sr_next_board, @function
sr_next_board:
    entry a1, 80
    addmi a3, a2, 1024
    .macro carry op, obj, offset, slot
    .ifc \op,save
    l32i a4, \obj, \offset
    s32i a4, a1, \slot
    .else
    l32i a4, a1, \slot
    s32i a4, \obj, \offset
    .endif
    .endm
    .macro carry_all op
    carry \op, a2, MOVES, 0
    carry \op, a2, SCORE, 4
    carry \op, a2, TOOLS, 8
    carry \op, a2, MODE, 12
    carry \op, a2, R_PAIRS, 16
    carry \op, a2, R_POP, 20
    carry \op, a2, R_CHAIN, 24
    carry \op, a3, REVIVED, 28
    carry \op, a3, LOADOUT, 32
    carry \op, a3, TURNS, 36
    .endm
    carry_all save
    mov a10, a2
    l32i a11, a2, LEVEL
    l32i a12, a2, RNG
    movi a13, 1
    call8 sr_build
    carry_all restore
    phase NEXT_STAGE, 920
    retw

    /* Forecast a column collapse at a matched endpoint. A candy falling
       from above between two equal neighbors will complete a second line.
       This is a local estimate, never a draw from the live RNG. */
    routine sr_forecast
    add a5, a2, a3
    add a6, a2, a4
    l8ui a7, a5, POWER
    l8ui a8, a6, POWER
    min a9, a7, a8
    beqz a9, .Lpredict
    movi a2, 110
    retw
.Lpredict:
    movi a9, 0
    addmi a10, a5, 1280
    l8ui a10, a10, GLAZE
    bnei a10, 2, .Lpredict_fruit
    addi a9, a9, 24
    extui a10, a3, 0, 3
    beqz a10, .Lglaze_edge
    beqi a10, 7, .Lglaze_edge
    blti a3, 8, .Lglaze_edge
    movi a10, 48
    blt a3, a10, .Lpredict_fruit
.Lglaze_edge:
    addi a9, a9, 11
.Lpredict_fruit:
    l32i a10, a2, FRUIT_N
    beqz a10, .Lpredict_drop
    mov a10, a3
    addmi a11, a5, 512
.Labove_fruit:
    blti a10, 8, .Lpredict_drop
    addi a11, a11, -8
    addi a10, a10, -8
    l8ui a12, a11, KIND
    bnei a12, FRUIT, .Labove_fruit
    addi a9, a9, 18
.Lpredict_drop:
    blti a3, 8, .Lforecast_done
    extui a10, a3, 0, 3
    beqz a10, .Lforecast_done
    beqi a10, 7, .Lforecast_done
    addi a10, a5, -8
    l8ui a11, a10, 0
    beqz a11, .Lforecast_done
    l8ui a12, a10, 7
    bne a12, a11, .Lforecast_done
    l8ui a12, a10, 9
    bne a12, a11, .Lforecast_done
    addi a9, a9, 17
.Lforecast_done:
    mov a2, a9
    retw
