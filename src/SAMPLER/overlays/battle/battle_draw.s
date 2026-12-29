# Drawing of the battle models
# hasm: written by hand. What no compiled function has (docs/hasm.md):
#   BattleSceneModelAddPrims      trapping add/addi/sub (13), register saved below $sp (8), constant built in $at (8),
#                                 address of a symbol from lui/ori (8)
#   BattleSceneIsTriangleVisible  return through $at (4)
#   BattleSceneIsQuadVisible      return through $at (4)
#   BattleModelFlipR11R21R31      no sign of its own, but stands among the others
#   BattleModelFlipR12R22R32      trapping add/addi/sub (3)
#   BattleModelFlipR13R23R33      trapping add/addi/sub (3)
#   BattleModelAddTexturePage     no sign of its own, but stands among the others
.include "macro.inc"

.set noat
.set noreorder

.section .text, "ax"

glabel BattleSceneModelAddPrims
    sw         $s0, -0x4($sp)
    sw         $s1, -0x8($sp)
    sw         $s2, -0xC($sp)
    sw         $s3, -0x10($sp)
    sw         $s4, -0x14($sp)
    sw         $ra, -0x18($sp)
    lw         $s1, 0x10($sp)
    lw         $s4, 0x18($sp)
    lw         $s2, 0x14($sp)
    sll        $s4, $s4, 16
    sw         $s5, -0x1C($sp)
    sw         $s6, -0x20($sp)
    addu       $s5, $zero, $zero
    addu       $s6, $zero, $zero
    addiu      $t9, $zero, 0xE
    sub        $t9, $t9, $a2
    addu       $a2, $a1, $zero
    lw         $v0, 0x0($a0)
    addiu      $a1, $a0, 0x4
    addu       $a0, $a1, $v0
    andi       $v0, $s1, 0x8
    beqz       $v0, .LBattleSceneModelAddPrims_1
     addu      $s3, $zero, $zero
    lui        $s3, 0x200
.LBattleSceneModelAddPrims_1:
    addu       $t0, $zero, $zero
    addiu      $t1, $zero, -0x1
    andi       $v0, $s1, 0x1
    beqz       $v0, .LBattleSceneModelAddPrims_2
     nop
    jal        BattleModelFlipR11R21R31
     xor       $t0, $t0, $t1
.LBattleSceneModelAddPrims_2:
    andi       $v0, $s1, 0x2
    beqz       $v0, .LBattleSceneModelAddPrims_3
     nop
    jal        BattleModelFlipR12R22R32
     xor       $t0, $t0, $t1
.LBattleSceneModelAddPrims_3:
    andi       $v0, $s1, 0x4
    beqz       $v0, .LBattleSceneModelAddPrims_4
     nop
    jal        BattleModelFlipR13R23R33
     xor       $t0, $t0, $t1
.LBattleSceneModelAddPrims_4:
    andi       $v0, $s1, 0x10
    beqz       $s2, .LBattleSceneModelAddPrims_5
     addu      $s1, $t0, $zero
    beqz       $v0, .LBattleSceneModelAddPrims_17
     nop
    j          .LBattleSceneModelAddPrims_17
     ori       $s2, $s2, 0x8000
.LBattleSceneModelAddPrims_5:
    lui        $at, %hi(.LBattleSceneModelAddPrims_7)
    ori        $at, $at, %lo(.LBattleSceneModelAddPrims_7)
    lh         $t8, 0x0($a0)
    lh         $s0, 0x2($a0)
    addiu      $a0, $a0, 0x4
    ori        $s0, $s0, 0x20
    beqz       $t8, .LBattleSceneModelAddPrims_8
     addu      $s5, $s5, $t8
    addiu      $t8, $t8, -0x1
    lh         $t4, 0x0($a0)
    lh         $t5, 0x2($a0)
    lh         $t6, 0x4($a0)
    addu       $t4, $a1, $t4
    addu       $t5, $a1, $t5
    addu       $t6, $a1, $t6
.LBattleSceneModelAddPrims_6:
    lwc2       $0, 0x0($t4)
    lwc2       $1, 0x4($t4)
    lwc2       $2, 0x0($t5)
    lwc2       $3, 0x4($t5)
    lwc2       $4, 0x0($t6)
    lwc2       $5, 0x4($t6)
    addiu      $a0, $a0, 0x10
    rtpt
    lh         $t4, 0x0($a0)
    lh         $t5, 0x2($a0)
    lh         $t6, 0x4($a0)
    addu       $t4, $a1, $t4
    addu       $t5, $a1, $t5
    addu       $t6, $a1, $t6
    cfc2       $v0, $31
    nclip
    lui        $v1, 0x6
    and        $v0, $v0, $v1
    bnez       $v0, .LBattleSceneModelAddPrims_7
     nop
    mfc2       $v0, $24
    nop
    beqz       $v0, .LBattleSceneModelAddPrims_7
     xor       $v0, $v0, $s1
    bltz       $v0, .LBattleSceneModelAddPrims_7
     nop
    mfc2       $t0, $12
    mfc2       $t1, $13
    mfc2       $t2, $14
    jal        BattleSceneIsTriangleVisible
     nop
    sw         $t0, 0x8($a3)
    sw         $t1, 0x10($a3)
    sw         $t2, 0x18($a3)
    avsz3
    mfc2       $t0, $7
    nop
    srav       $t0, $t0, $t9
    sll        $t0, $t0, 2
    addu       $t0, $t0, $a2
    lw         $t1, 0x0($t0)
    lui        $v0, 0xFF
    ori        $v0, $v0, 0xFFFF
    lui        $v1, 0x700
    and        $t1, $t1, $v0
    or         $t1, $t1, $v1
    sw         $t1, 0x0($a3)
    and        $v0, $a3, $v0
    sw         $v0, 0x0($t0)
    lw         $t0, -0x8($a0)
    lh         $t1, -0x4($a0)
    lh         $t2, -0x2($a0)
    add        $t0, $t0, $s4
    sw         $t0, 0xC($a3)
    sh         $t1, 0x14($a3)
    sh         $t2, 0x1C($a3)
    sh         $s0, 0x16($a3)
    lh         $v0, -0xA($a0)
    lui        $t0, 0x2400
    andi       $v1, $v0, 0xFF
    or         $t0, $t0, $v1
    sll        $v1, $v1, 8
    or         $t0, $t0, $v1
    sll        $v1, $v1, 8
    or         $t0, $t0, $v1
    or         $t0, $t0, $s3
    andi       $v0, $v0, 0xFF00
    sll        $v0, $v0, 16
    or         $t0, $t0, $v0
    sw         $t0, 0x4($a3)
    addiu      $a3, $a3, 0x20
    addiu      $s6, $s6, 0x1
.LBattleSceneModelAddPrims_7:
    bnez       $t8, .LBattleSceneModelAddPrims_6
     addi      $t8, $t8, -0x1
.LBattleSceneModelAddPrims_8:
    lui        $at, %hi(.LBattleSceneModelAddPrims_10)
    ori        $at, $at, %lo(.LBattleSceneModelAddPrims_10)
    lw         $t8, 0x0($a0)
    addiu      $a0, $a0, 0x4
    beqz       $t8, .LBattleSceneModelAddPrims_11
     sll       $v0, $t8, 1
    addu       $s5, $s5, $v0
    addiu      $t8, $t8, -0x1
    lh         $t4, 0x0($a0)
    lh         $t5, 0x2($a0)
    lh         $t6, 0x4($a0)
    addu       $t4, $a1, $t4
    addu       $t5, $a1, $t5
    addu       $t6, $a1, $t6
.LBattleSceneModelAddPrims_9:
    lwc2       $0, 0x0($t4)
    lwc2       $1, 0x4($t4)
    lwc2       $2, 0x0($t5)
    lwc2       $3, 0x4($t5)
    lwc2       $4, 0x0($t6)
    lwc2       $5, 0x4($t6)
    addiu      $a0, $a0, 0x14
    rtpt
    lh         $t4, 0x0($a0)
    lh         $t5, 0x2($a0)
    lh         $t6, 0x4($a0)
    addu       $t4, $a1, $t4
    addu       $t5, $a1, $t5
    addu       $t6, $a1, $t6
    cfc2       $v0, $31
    nclip
    lui        $v1, 0x6
    and        $v0, $v0, $v1
    bnez       $v0, .LBattleSceneModelAddPrims_10
     nop
    mfc2       $v0, $24
    nop
    xor        $v0, $v0, $s1
    bltz       $v0, .LBattleSceneModelAddPrims_10
     nop
    lh         $t7, -0xE($a0)
    mfc2       $t0, $12
    addu       $t7, $a1, $t7
    mfc2       $t1, $13
    lwc2       $0, 0x0($t7)
    lwc2       $1, 0x4($t7)
    mfc2       $t2, $14
    rtps
    mfc2       $t3, $14
    jal        BattleSceneIsQuadVisible
     nop
    sw         $t0, 0x8($a3)
    sw         $t1, 0x10($a3)
    sw         $t2, 0x18($a3)
    sw         $t3, 0x20($a3)
    avsz4
    mfc2       $t0, $7
    nop
    srav       $t0, $t0, $t9
    sll        $t0, $t0, 2
    addu       $t0, $t0, $a2
    lw         $t1, 0x0($t0)
    lui        $v0, 0xFF
    ori        $v0, $v0, 0xFFFF
    lui        $v1, 0x900
    and        $t1, $t1, $v0
    or         $t1, $t1, $v1
    sw         $t1, 0x0($a3)
    and        $v0, $a3, $v0
    sw         $v0, 0x0($t0)
    lw         $t0, -0xC($a0)
    lh         $t1, -0x8($a0)
    lh         $t2, -0x6($a0)
    lh         $t3, -0x4($a0)
    add        $t0, $t0, $s4
    sw         $t0, 0xC($a3)
    sh         $t1, 0x14($a3)
    sh         $t2, 0x1C($a3)
    sh         $t3, 0x24($a3)
    sh         $s0, 0x16($a3)
    lh         $v0, -0x2($a0)
    lui        $t0, 0x2C00
    andi       $v1, $v0, 0xFF
    or         $t0, $t0, $v1
    sll        $v1, $v1, 8
    or         $t0, $t0, $v1
    sll        $v1, $v1, 8
    or         $t0, $t0, $v1
    or         $t0, $t0, $s3
    andi       $v0, $v0, 0xFF00
    sll        $v0, $v0, 16
    or         $t0, $t0, $v0
    sw         $t0, 0x4($a3)
    addiu      $a3, $a3, 0x28
    addiu      $s6, $s6, 0x2
.LBattleSceneModelAddPrims_10:
    bnez       $t8, .LBattleSceneModelAddPrims_9
     addi      $t8, $t8, -0x1
.LBattleSceneModelAddPrims_11:
    lui        $at, %hi(.LBattleSceneModelAddPrims_13)
    ori        $at, $at, %lo(.LBattleSceneModelAddPrims_13)
    lw         $t8, 0x0($a0)
    addiu      $a0, $a0, 0x4
    beqz       $t8, .LBattleSceneModelAddPrims_14
     addu      $s5, $s5, $t8
    addiu      $t8, $t8, -0x1
    lh         $t4, 0x0($a0)
    lh         $t5, 0x2($a0)
    lh         $t6, 0x4($a0)
    addu       $t4, $a1, $t4
    addu       $t5, $a1, $t5
    addu       $t6, $a1, $t6
.LBattleSceneModelAddPrims_12:
    lwc2       $0, 0x0($t4)
    lwc2       $1, 0x4($t4)
    lwc2       $2, 0x0($t5)
    lwc2       $3, 0x4($t5)
    lwc2       $4, 0x0($t6)
    lwc2       $5, 0x4($t6)
    addiu      $a0, $a0, 0x14
    rtpt
    lh         $t4, 0x0($a0)
    lh         $t5, 0x2($a0)
    lh         $t6, 0x4($a0)
    addu       $t4, $a1, $t4
    addu       $t5, $a1, $t5
    addu       $t6, $a1, $t6
    cfc2       $v0, $31
    nclip
    lui        $v1, 0x6
    and        $v0, $v0, $v1
    bnez       $v0, .LBattleSceneModelAddPrims_13
     nop
    mfc2       $v0, $24
    nop
    beqz       $v0, .LBattleSceneModelAddPrims_13
     xor       $v0, $v0, $s1
    bltz       $v0, .LBattleSceneModelAddPrims_13
     nop
    mfc2       $t0, $12
    mfc2       $t1, $13
    mfc2       $t2, $14
    jal        BattleSceneIsTriangleVisible
     nop
    sw         $t0, 0x8($a3)
    sw         $t1, 0x10($a3)
    sw         $t2, 0x18($a3)
    avsz3
    mfc2       $t0, $7
    nop
    srav       $t0, $t0, $t9
    sll        $t0, $t0, 2
    addu       $t0, $t0, $a2
    lw         $t1, 0x0($t0)
    lui        $v0, 0xFF
    ori        $v0, $v0, 0xFFFF
    lui        $v1, 0x600
    and        $t1, $t1, $v0
    or         $t1, $t1, $v1
    sw         $t1, 0x0($a3)
    and        $v0, $a3, $v0
    sw         $v0, 0x0($t0)
    lw         $t0, -0xC($a0)
    lw         $t1, -0x8($a0)
    lw         $t2, -0x4($a0)
    or         $t0, $t0, $s3
    sw         $t0, 0x4($a3)
    sw         $t1, 0xC($a3)
    sw         $t2, 0x14($a3)
    addiu      $a3, $a3, 0x1C
    addiu      $s6, $s6, 0x1
.LBattleSceneModelAddPrims_13:
    bnez       $t8, .LBattleSceneModelAddPrims_12
     addi      $t8, $t8, -0x1
.LBattleSceneModelAddPrims_14:
    lui        $at, %hi(.LBattleSceneModelAddPrims_16)
    ori        $at, $at, %lo(.LBattleSceneModelAddPrims_16)
    lw         $t8, 0x0($a0)
    addiu      $a0, $a0, 0x4
    beqz       $t8, .LBattleSceneModelAddPrims_31
     sll       $v0, $t8, 1
    addu       $s5, $s5, $v0
    addiu      $t8, $t8, -0x1
    lh         $t4, 0x0($a0)
    lh         $t5, 0x2($a0)
    lh         $t6, 0x4($a0)
    addu       $t4, $a1, $t4
    addu       $t5, $a1, $t5
    addu       $t6, $a1, $t6
.LBattleSceneModelAddPrims_15:
    lwc2       $0, 0x0($t4)
    lwc2       $1, 0x4($t4)
    lwc2       $2, 0x0($t5)
    lwc2       $3, 0x4($t5)
    lwc2       $4, 0x0($t6)
    lwc2       $5, 0x4($t6)
    addiu      $a0, $a0, 0x18
    rtpt
    lh         $t4, 0x0($a0)
    lh         $t5, 0x2($a0)
    lh         $t6, 0x4($a0)
    addu       $t4, $a1, $t4
    addu       $t5, $a1, $t5
    addu       $t6, $a1, $t6
    cfc2       $v0, $31
    nclip
    lui        $v1, 0x6
    and        $v0, $v0, $v1
    bnez       $v0, .LBattleSceneModelAddPrims_16
     nop
    mfc2       $v0, $24
    nop
    xor        $v0, $v0, $s1
    bltz       $v0, .LBattleSceneModelAddPrims_16
     nop
    lh         $t7, -0x12($a0)
    mfc2       $t0, $12
    addu       $t7, $a1, $t7
    mfc2       $t1, $13
    lwc2       $0, 0x0($t7)
    lwc2       $1, 0x4($t7)
    mfc2       $t2, $14
    rtps
    mfc2       $t3, $14
    jal        BattleSceneIsQuadVisible
     nop
    sw         $t0, 0x8($a3)
    sw         $t1, 0x10($a3)
    sw         $t2, 0x18($a3)
    sw         $t3, 0x20($a3)
    avsz4
    mfc2       $t0, $7
    nop
    srav       $t0, $t0, $t9
    sll        $t0, $t0, 2
    addu       $t0, $t0, $a2
    lw         $t1, 0x0($t0)
    lui        $v0, 0xFF
    ori        $v0, $v0, 0xFFFF
    lui        $v1, 0x800
    and        $t1, $t1, $v0
    or         $t1, $t1, $v1
    sw         $t1, 0x0($a3)
    and        $v0, $a3, $v0
    sw         $v0, 0x0($t0)
    lw         $t0, -0x10($a0)
    lw         $t1, -0xC($a0)
    lw         $t2, -0x8($a0)
    lw         $t3, -0x4($a0)
    or         $t0, $t0, $s3
    sw         $t0, 0x4($a3)
    sw         $t1, 0xC($a3)
    sw         $t2, 0x14($a3)
    sw         $t3, 0x1C($a3)
    addiu      $a3, $a3, 0x24
    addiu      $s6, $s6, 0x2
.LBattleSceneModelAddPrims_16:
    bnez       $t8, .LBattleSceneModelAddPrims_15
     addi      $t8, $t8, -0x1
    j          .LBattleSceneModelAddPrims_31
     nop
.LBattleSceneModelAddPrims_17:
    lui        $at, %hi(.LBattleSceneModelAddPrims_20)
    ori        $at, $at, %lo(.LBattleSceneModelAddPrims_20)
    lh         $t8, 0x0($a0)
    lh         $s0, 0x2($a0)
    addiu      $a0, $a0, 0x4
    ori        $s0, $s0, 0x20
    beqz       $t8, .LBattleSceneModelAddPrims_21
     addu      $s5, $s5, $t8
    addiu      $t8, $t8, -0x1
    lh         $t4, 0x0($a0)
    lh         $t5, 0x2($a0)
    lh         $t6, 0x4($a0)
    addu       $t4, $a1, $t4
    addu       $t5, $a1, $t5
    addu       $t6, $a1, $t6
.LBattleSceneModelAddPrims_18:
    lwc2       $0, 0x0($t4)
    lwc2       $1, 0x4($t4)
    lwc2       $2, 0x0($t5)
    lwc2       $3, 0x4($t5)
    lwc2       $4, 0x0($t6)
    lwc2       $5, 0x4($t6)
    addiu      $a0, $a0, 0x10
    rtpt
    lh         $t4, 0x0($a0)
    lh         $t5, 0x2($a0)
    lh         $t6, 0x4($a0)
    addu       $t4, $a1, $t4
    addu       $t5, $a1, $t5
    addu       $t6, $a1, $t6
    cfc2       $v0, $31
    nclip
    lui        $v1, 0x6
    and        $v0, $v0, $v1
    bnez       $v0, .LBattleSceneModelAddPrims_20
     nop
    mfc2       $v0, $24
    nop
    beqz       $v0, .LBattleSceneModelAddPrims_20
     xor       $v0, $v0, $s1
    bltz       $v0, .LBattleSceneModelAddPrims_20
     nop
    mfc2       $t0, $12
    mfc2       $t1, $13
    mfc2       $t2, $14
    jal        BattleSceneIsTriangleVisible
     nop
    sw         $t0, 0x8($a3)
    sw         $t1, 0x10($a3)
    sw         $t2, 0x18($a3)
    avsz3
    mfc2       $t0, $7
    nop
    srav       $t0, $t0, $t9
    sll        $t0, $t0, 2
    addu       $t0, $t0, $a2
    lw         $t1, 0x0($t0)
    lui        $v0, 0xFF
    ori        $v0, $v0, 0xFFFF
    lui        $v1, 0x700
    and        $t1, $t1, $v0
    or         $t1, $t1, $v1
    sw         $t1, 0x0($a3)
    and        $v0, $a3, $v0
    sw         $v0, 0x0($t0)
    lw         $t0, -0x8($a0)
    lh         $t1, -0x4($a0)
    lh         $t2, -0x2($a0)
    add        $t0, $t0, $s4
    sw         $t0, 0xC($a3)
    sh         $t1, 0x14($a3)
    sh         $t2, 0x1C($a3)
    sh         $s0, 0x16($a3)
    lh         $v0, -0xA($a0)
    lui        $t0, 0x2400
    andi       $v1, $v0, 0xFF
    or         $t0, $t0, $v1
    sll        $v1, $v1, 8
    or         $t0, $t0, $v1
    sll        $v1, $v1, 8
    or         $t0, $t0, $v1
    or         $t0, $t0, $s3
    andi       $v0, $v0, 0xFF00
    sll        $v0, $v0, 16
    or         $t0, $t0, $v0
    andi       $v0, $s2, 0x8000
    beqz       $v0, .LBattleSceneModelAddPrims_19
     andi      $v0, $s2, 0x7FFF
    mtc2       $t0, $6
    mtc2       $v0, $8
    nop
    nop
    dpcs
    nop
    nop
    mfc2       $t0, $22
    nop
.LBattleSceneModelAddPrims_19:
    sw         $t0, 0x4($a3)
    addiu      $a3, $a3, 0x20
    addiu      $s6, $s6, 0x1
.LBattleSceneModelAddPrims_20:
    bnez       $t8, .LBattleSceneModelAddPrims_18
     addi      $t8, $t8, -0x1
.LBattleSceneModelAddPrims_21:
    lui        $at, %hi(.LBattleSceneModelAddPrims_24)
    ori        $at, $at, %lo(.LBattleSceneModelAddPrims_24)
    lw         $t8, 0x0($a0)
    addiu      $a0, $a0, 0x4
    beqz       $t8, .LBattleSceneModelAddPrims_25
     sll       $v0, $t8, 1
    addu       $s5, $s5, $v0
    addiu      $t8, $t8, -0x1
    lh         $t4, 0x0($a0)
    lh         $t5, 0x2($a0)
    lh         $t6, 0x4($a0)
    addu       $t4, $a1, $t4
    addu       $t5, $a1, $t5
    addu       $t6, $a1, $t6
.LBattleSceneModelAddPrims_22:
    lwc2       $0, 0x0($t4)
    lwc2       $1, 0x4($t4)
    lwc2       $2, 0x0($t5)
    lwc2       $3, 0x4($t5)
    lwc2       $4, 0x0($t6)
    lwc2       $5, 0x4($t6)
    addiu      $a0, $a0, 0x14
    rtpt
    lh         $t4, 0x0($a0)
    lh         $t5, 0x2($a0)
    lh         $t6, 0x4($a0)
    addu       $t4, $a1, $t4
    addu       $t5, $a1, $t5
    addu       $t6, $a1, $t6
    cfc2       $v0, $31
    nclip
    lui        $v1, 0x6
    and        $v0, $v0, $v1
    bnez       $v0, .LBattleSceneModelAddPrims_24
     nop
    mfc2       $v0, $24
    nop
    xor        $v0, $v0, $s1
    bltz       $v0, .LBattleSceneModelAddPrims_24
     nop
    lh         $t7, -0xE($a0)
    mfc2       $t0, $12
    addu       $t7, $a1, $t7
    mfc2       $t1, $13
    lwc2       $0, 0x0($t7)
    lwc2       $1, 0x4($t7)
    mfc2       $t2, $14
    rtps
    mfc2       $t3, $14
    jal        BattleSceneIsQuadVisible
     nop
    sw         $t0, 0x8($a3)
    sw         $t1, 0x10($a3)
    sw         $t2, 0x18($a3)
    sw         $t3, 0x20($a3)
    avsz4
    mfc2       $t0, $7
    nop
    srav       $t0, $t0, $t9
    sll        $t0, $t0, 2
    addu       $t0, $t0, $a2
    lw         $t1, 0x0($t0)
    lui        $v0, 0xFF
    ori        $v0, $v0, 0xFFFF
    lui        $v1, 0x900
    and        $t1, $t1, $v0
    or         $t1, $t1, $v1
    sw         $t1, 0x0($a3)
    and        $v0, $a3, $v0
    sw         $v0, 0x0($t0)
    lw         $t0, -0xC($a0)
    lh         $t1, -0x8($a0)
    lh         $t2, -0x6($a0)
    lh         $t3, -0x4($a0)
    add        $t0, $t0, $s4
    sw         $t0, 0xC($a3)
    sh         $t1, 0x14($a3)
    sh         $t2, 0x1C($a3)
    sh         $t3, 0x24($a3)
    sh         $s0, 0x16($a3)
    lh         $v0, -0x2($a0)
    lui        $t0, 0x2C00
    andi       $v1, $v0, 0xFF
    or         $t0, $t0, $v1
    sll        $v1, $v1, 8
    or         $t0, $t0, $v1
    sll        $v1, $v1, 8
    or         $t0, $t0, $v1
    or         $t0, $t0, $s3
    andi       $v0, $v0, 0xFF00
    sll        $v0, $v0, 16
    or         $t0, $t0, $v0
    andi       $v0, $s2, 0x8000
    beqz       $v0, .LBattleSceneModelAddPrims_23
     andi      $v0, $s2, 0x7FFF
    mtc2       $t0, $6
    mtc2       $v0, $8
    nop
    nop
    dpcs
    mfc2       $t0, $22
    nop
.LBattleSceneModelAddPrims_23:
    sw         $t0, 0x4($a3)
    addiu      $a3, $a3, 0x28
    addiu      $s6, $s6, 0x2
.LBattleSceneModelAddPrims_24:
    bnez       $t8, .LBattleSceneModelAddPrims_22
     addi      $t8, $t8, -0x1
.LBattleSceneModelAddPrims_25:
    lui        $at, %hi(.LBattleSceneModelAddPrims_27)
    ori        $at, $at, %lo(.LBattleSceneModelAddPrims_27)
    andi       $s2, $s2, 0x7FFF
    lw         $t8, 0x0($a0)
    addiu      $a0, $a0, 0x4
    beqz       $t8, .LBattleSceneModelAddPrims_28
     addu      $s5, $s5, $t8
    addiu      $t8, $t8, -0x1
    lh         $t4, 0x0($a0)
    lh         $t5, 0x2($a0)
    lh         $t6, 0x4($a0)
    addu       $t4, $a1, $t4
    addu       $t5, $a1, $t5
    addu       $t6, $a1, $t6
.LBattleSceneModelAddPrims_26:
    lwc2       $0, 0x0($t4)
    lwc2       $1, 0x4($t4)
    lwc2       $2, 0x0($t5)
    lwc2       $3, 0x4($t5)
    lwc2       $4, 0x0($t6)
    lwc2       $5, 0x4($t6)
    addiu      $a0, $a0, 0x14
    rtpt
    lh         $t4, 0x0($a0)
    lh         $t5, 0x2($a0)
    lh         $t6, 0x4($a0)
    addu       $t4, $a1, $t4
    addu       $t5, $a1, $t5
    addu       $t6, $a1, $t6
    cfc2       $v0, $31
    nclip
    lui        $v1, 0x6
    and        $v0, $v0, $v1
    bnez       $v0, .LBattleSceneModelAddPrims_27
     nop
    mfc2       $v0, $24
    nop
    beqz       $v0, .LBattleSceneModelAddPrims_27
     xor       $v0, $v0, $s1
    bltz       $v0, .LBattleSceneModelAddPrims_27
     nop
    mfc2       $t0, $12
    mfc2       $t1, $13
    mfc2       $t2, $14
    jal        BattleSceneIsTriangleVisible
     nop
    sw         $t0, 0x8($a3)
    sw         $t1, 0x10($a3)
    sw         $t2, 0x18($a3)
    avsz3
    mfc2       $t0, $7
    nop
    srav       $t0, $t0, $t9
    sll        $t0, $t0, 2
    addu       $t0, $t0, $a2
    lw         $t1, 0x0($t0)
    lui        $v0, 0xFF
    ori        $v0, $v0, 0xFFFF
    lui        $v1, 0x600
    and        $t1, $t1, $v0
    or         $t1, $t1, $v1
    sw         $t1, 0x0($a3)
    and        $v0, $a3, $v0
    sw         $v0, 0x0($t0)
    lw         $v0, -0xC($a0)
    lwc2       $21, -0x8($a0)
    lwc2       $20, -0x4($a0)
    mtc2       $v0, $22
    mtc2       $v0, $6
    mtc2       $s2, $8
    nop
    nop
    dpct
    nop
    nop
    mfc2       $v0, $22
    swc2       $20, 0x14($a3)
    swc2       $21, 0xC($a3)
    or         $v0, $v0, $s3
    sw         $v0, 0x4($a3)
    addiu      $a3, $a3, 0x1C
    addiu      $s6, $s6, 0x1
.LBattleSceneModelAddPrims_27:
    bnez       $t8, .LBattleSceneModelAddPrims_26
     addi      $t8, $t8, -0x1
.LBattleSceneModelAddPrims_28:
    lui        $at, %hi(.LBattleSceneModelAddPrims_30)
    ori        $at, $at, %lo(.LBattleSceneModelAddPrims_30)
    lw         $t8, 0x0($a0)
    addiu      $a0, $a0, 0x4
    beqz       $t8, .LBattleSceneModelAddPrims_31
     sll       $v0, $t8, 1
    addu       $s5, $s5, $v0
    addiu      $t8, $t8, -0x1
    lh         $t4, 0x0($a0)
    lh         $t5, 0x2($a0)
    lh         $t6, 0x4($a0)
    addu       $t4, $a1, $t4
    addu       $t5, $a1, $t5
    addu       $t6, $a1, $t6
.LBattleSceneModelAddPrims_29:
    lwc2       $0, 0x0($t4)
    lwc2       $1, 0x4($t4)
    lwc2       $2, 0x0($t5)
    lwc2       $3, 0x4($t5)
    lwc2       $4, 0x0($t6)
    lwc2       $5, 0x4($t6)
    addiu      $a0, $a0, 0x18
    rtpt
    lh         $t4, 0x0($a0)
    lh         $t5, 0x2($a0)
    lh         $t6, 0x4($a0)
    addu       $t4, $a1, $t4
    addu       $t5, $a1, $t5
    addu       $t6, $a1, $t6
    cfc2       $v0, $31
    nclip
    lui        $v1, 0x6
    and        $v0, $v0, $v1
    bnez       $v0, .LBattleSceneModelAddPrims_30
     nop
    mfc2       $v0, $24
    nop
    beqz       $v0, .LBattleSceneModelAddPrims_30
     xor       $v0, $v0, $s1
    bltz       $v0, .LBattleSceneModelAddPrims_30
     nop
    lh         $t7, -0x12($a0)
    mfc2       $t0, $12
    addu       $t7, $a1, $t7
    mfc2       $t1, $13
    lwc2       $0, 0x0($t7)
    lwc2       $1, 0x4($t7)
    mfc2       $t2, $14
    rtps
    mfc2       $t3, $14
    jal        BattleSceneIsQuadVisible
     nop
    sw         $t0, 0x8($a3)
    sw         $t1, 0x10($a3)
    sw         $t2, 0x18($a3)
    sw         $t3, 0x20($a3)
    avsz4
    mfc2       $t0, $7
    nop
    srav       $t0, $t0, $t9
    sll        $t0, $t0, 2
    addu       $t0, $t0, $a2
    lw         $t1, 0x0($t0)
    lui        $v0, 0xFF
    ori        $v0, $v0, 0xFFFF
    lui        $v1, 0x800
    and        $t1, $t1, $v0
    or         $t1, $t1, $v1
    sw         $t1, 0x0($a3)
    and        $v0, $a3, $v0
    sw         $v0, 0x0($t0)
    lw         $v0, -0x10($a0)
    lwc2       $21, -0xC($a0)
    lwc2       $20, -0x8($a0)
    mtc2       $v0, $22
    mtc2       $v0, $6
    mtc2       $s2, $8
    nop
    nop
    dpct
    nop
    nop
    mfc2       $v0, $22
    swc2       $20, 0x14($a3)
    swc2       $21, 0xC($a3)
    or         $v0, $v0, $s3
    sw         $v0, 0x4($a3)
    lwc2       $6, -0x4($a0)
    mtc2       $s2, $8
    nop
    nop
    dpcs
    swc2       $22, 0x1C($a3)
    addiu      $a3, $a3, 0x24
    addiu      $s6, $s6, 0x2
.LBattleSceneModelAddPrims_30:
    bnez       $t8, .LBattleSceneModelAddPrims_29
     addi      $t8, $t8, -0x1
    j          .LBattleSceneModelAddPrims_31
     nop
.LBattleSceneModelAddPrims_31:
    lw         $t0, 0x1C($sp)
    lw         $t1, 0x20($sp)
    beqz       $t0, .LBattleSceneModelAddPrims_32
     nop
    lw         $v0, 0x0($t0)
    lw         $v1, 0x0($t1)
    addu       $v0, $v0, $s5
    addu       $v1, $v1, $s6
    sw         $v0, 0x0($t0)
    sw         $v1, 0x0($t1)
.LBattleSceneModelAddPrims_32:
    lw         $s6, -0x20($sp)
    lw         $s5, -0x1C($sp)
    lw         $ra, -0x18($sp)
    lw         $s4, -0x14($sp)
    lw         $s3, -0x10($sp)
    lw         $s2, -0xC($sp)
    lw         $s1, -0x8($sp)
    lw         $s0, -0x4($sp)
    jr         $ra
     addu      $v0, $a3, $zero
endlabel BattleSceneModelAddPrims

glabel BattleSceneIsTriangleVisible
    sll        $v0, $t0, 16
    bltz       $v0, .LBattleSceneIsTriangleVisible_1
     lui       $v1, 0x140
    slt        $v0, $v0, $v1
    bnez       $v0, .LBattleSceneIsTriangleVisible_2
     sll       $v0, $t1, 16
    slt        $v0, $v0, $v1
    bnez       $v0, .LBattleSceneIsTriangleVisible_2
     sll       $v0, $t2, 16
    slt        $v0, $v0, $v1
    bnez       $v0, .LBattleSceneIsTriangleVisible_2
     nop
    jr         $at
     nop
.LBattleSceneIsTriangleVisible_1:
    sll        $v0, $t1, 16
    bgez       $v0, .LBattleSceneIsTriangleVisible_2
     sll       $v0, $t2, 16
    bgez       $v0, .LBattleSceneIsTriangleVisible_2
     nop
    jr         $at
     nop
.LBattleSceneIsTriangleVisible_2:
    bltz       $t0, .LBattleSceneIsTriangleVisible_3
     lui       $v1, 0xA6
    slt        $v0, $t0, $v1
    bnez       $v0, .LBattleSceneIsTriangleVisible_4
     slt       $v0, $t1, $v1
    bnez       $v0, .LBattleSceneIsTriangleVisible_4
     slt       $v0, $t2, $v1
    bnez       $v0, .LBattleSceneIsTriangleVisible_4
     nop
    jr         $at
     nop
.LBattleSceneIsTriangleVisible_3:
    bgez       $t1, .LBattleSceneIsTriangleVisible_4
     nop
    bgez       $t2, .LBattleSceneIsTriangleVisible_4
     nop
    jr         $at
     nop
.LBattleSceneIsTriangleVisible_4:
    jr         $ra
     nop
endlabel BattleSceneIsTriangleVisible

glabel BattleSceneIsQuadVisible
    sll        $v0, $t0, 16
    bltz       $v0, .LBattleSceneIsQuadVisible_1
     lui       $v1, 0x140
    slt        $v0, $v0, $v1
    bnez       $v0, .LBattleSceneIsQuadVisible_2
     sll       $v0, $t1, 16
    slt        $v0, $v0, $v1
    bnez       $v0, .LBattleSceneIsQuadVisible_2
     sll       $v0, $t2, 16
    slt        $v0, $v0, $v1
    bnez       $v0, .LBattleSceneIsQuadVisible_2
     sll       $v0, $t3, 16
    slt        $v0, $v0, $v1
    bnez       $v0, .LBattleSceneIsQuadVisible_2
     nop
    jr         $at
     nop
.LBattleSceneIsQuadVisible_1:
    sll        $v0, $t1, 16
    bgez       $v0, .LBattleSceneIsQuadVisible_2
     sll       $v0, $t2, 16
    bgez       $v0, .LBattleSceneIsQuadVisible_2
     sll       $v0, $t3, 16
    bgez       $v0, .LBattleSceneIsQuadVisible_2
     nop
    jr         $at
     nop
.LBattleSceneIsQuadVisible_2:
    bltz       $t0, .LBattleSceneIsQuadVisible_3
     lui       $v1, 0xA6
    slt        $v0, $t0, $v1
    bnez       $v0, .LBattleSceneIsQuadVisible_4
     slt       $v0, $t1, $v1
    bnez       $v0, .LBattleSceneIsQuadVisible_4
     slt       $v0, $t2, $v1
    bnez       $v0, .LBattleSceneIsQuadVisible_4
     slt       $v0, $t3, $v1
    bnez       $v0, .LBattleSceneIsQuadVisible_4
     nop
    jr         $at
     nop
.LBattleSceneIsQuadVisible_3:
    bgez       $t1, .LBattleSceneIsQuadVisible_4
     nop
    bgez       $t2, .LBattleSceneIsQuadVisible_4
     nop
    bgez       $t3, .LBattleSceneIsQuadVisible_4
     nop
    jr         $at
     nop
.LBattleSceneIsQuadVisible_4:
    jr         $ra
     nop
endlabel BattleSceneIsQuadVisible

# Negates the first column of the GTE rotation matrix (R11, R21, R31).
glabel BattleModelFlipR11R21R31
    cfc2       $v0, $0
    nop
    andi       $v1, $v0, 0xFFFF
    beqz       $v1, .LBattleModelFlipR11R21R31_1
     xori      $v0, $v0, 0xFFFF
    addiu      $v0, $v0, 0x1
    ctc2       $v0, $0
.LBattleModelFlipR11R21R31_1:
    cfc2       $v0, $1
    nop
    lui        $v1, 0xFFFF
    xor        $v0, $v0, $v1
    lui        $v1, 0x1
    addu       $v0, $v0, $v1
    ctc2       $v0, $1
    cfc2       $v0, $3
    nop
    andi       $v1, $v0, 0xFFFF
    beqz       $v1, .LBattleModelFlipR11R21R31_2
     xori      $v0, $v0, 0xFFFF
    addiu      $v0, $v0, 0x1
    ctc2       $v0, $3
.LBattleModelFlipR11R21R31_2:
    jr         $ra
     nop
endlabel BattleModelFlipR11R21R31

# Negates the second column (R12, R22, R32).
glabel BattleModelFlipR12R22R32
    cfc2       $v0, $0
    lui        $v1, 0xFFFF
    xor        $v0, $v0, $v1
    lui        $v1, 0x1
    add        $v0, $v0, $v1
    ctc2       $v0, $0
    cfc2       $v0, $2
    nop
    andi       $v1, $v0, 0xFFFF
    beqz       $v1, .LBattleModelFlipR12R22R32_1
     xori      $v0, $v0, 0xFFFF
    addi       $v0, $v0, 0x1
    ctc2       $v0, $2
.LBattleModelFlipR12R22R32_1:
    cfc2       $v0, $3
    lui        $v1, 0xFFFF
    xor        $v0, $v0, $v1
    lui        $v1, 0x1
    add        $v0, $v0, $v1
    ctc2       $v0, $3
    jr         $ra
     nop
endlabel BattleModelFlipR12R22R32

# Negates the third column (R13, R23, R33).
glabel BattleModelFlipR13R23R33
    cfc2       $v0, $1
    nop
    andi       $v1, $v0, 0xFFFF
    beqz       $v1, .LBattleModelFlipR13R23R33_1
     xori      $v0, $v0, 0xFFFF
    addi       $v0, $v0, 0x1
    ctc2       $v0, $1
.LBattleModelFlipR13R23R33_1:
    cfc2       $v0, $2
    lui        $v1, 0xFFFF
    xor        $v0, $v0, $v1
    lui        $v1, 0x1
    add        $v0, $v0, $v1
    ctc2       $v0, $2
    cfc2       $v0, $4
    nop
    andi       $v1, $v0, 0xFFFF
    beqz       $v1, .LBattleModelFlipR13R23R33_2
     xori      $v0, $v0, 0xFFFF
    addi       $v0, $v0, 0x1
    ctc2       $v0, $4
.LBattleModelFlipR13R23R33_2:
    jr         $ra
     nop
endlabel BattleModelFlipR13R23R33

glabel BattleModelAddTexturePage
    lw         $v0, 0x0($a0)
    addiu      $a0, $a0, 0x4
    addu       $a0, $a0, $v0
    lh         $v0, 0x2($a0)
    nop
    addu       $v0, $a1, $v0
    sh         $v0, 0x2($a0)
    jr         $ra
     nop
endlabel BattleModelAddTexturePage
