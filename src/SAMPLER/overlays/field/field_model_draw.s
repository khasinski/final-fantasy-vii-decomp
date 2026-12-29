# Drawing of the field models: the output of the compiler, changed by hand, like the later version in PREVIEWS.
# No gcc makes the stack frame of 60 bytes of KawaiDrawModel. KawaiDrawPart has a second "nop" behind the delay slot of
# eight jumps, which nothing reaches; no compiled function of the game has one.
# hasm: written by hand. What no compiled function has (docs/hasm.md):
#   KawaiDrawModel  stack frame that is no multiple of 8 bytes
#   KawaiDrawPart   nop behind a jump that nothing reaches (8)
.include "macro.inc"

.set noat
.set noreorder

.section .text, "ax"

glabel KawaiDrawModel
    addiu      $sp, $sp, -0x3C
    sw         $s0, 0x18($sp)
    addu       $s0, $a0, $zero
    sw         $ra, 0x34($sp)
    sw         $s6, 0x30($sp)
    sw         $s5, 0x2C($sp)
    sw         $s4, 0x28($sp)
    sw         $s3, 0x24($sp)
    sw         $s2, 0x20($sp)
    sw         $s1, 0x1C($sp)
    lhu        $v0, 0x0($s0)
    nop
    beqz       $v0, .LKawaiDrawModel_5
     lui       $s3, 0x1F80
    lhu        $s6, 0x4($s0)
    nop
    beqz       $s6, .LKawaiDrawModel_5
     addu      $s2, $zero, $zero
    addu       $s1, $zero, $zero
.LKawaiDrawModel_1:
    lw         $v0, 0x20($s0)
    nop
    addu       $a0, $s1, $v0
    lhu        $s4, 0x14($a0)
    nop
    beqz       $s4, .LKawaiDrawModel_4
     addiu     $s4, $zero, -0x1
    lh         $v1, 0x2($s0)
    nop
    beq        $v1, $s4, .LKawaiDrawModel_2
     nop
    lw         $a1, 0x24($s0)
    nop
    addu       $t4, $a1, $zero
    lw         $t5, 0x0($t4)
    lw         $t6, 0x4($t4)
    ctc2       $t5, $0
    ctc2       $t6, $1
    lw         $t5, 0x8($t4)
    lw         $t6, 0xC($t4)
    lw         $t7, 0x10($t4)
    ctc2       $t5, $2
    ctc2       $t6, $3
    ctc2       $t7, $4
    lw         $t5, 0x14($t4)
    lw         $t6, 0x18($t4)
    lw         $t7, 0x1C($t4)
    ctc2       $t5, $5
    ctc2       $t6, $6
    ctc2       $t7, $7
    addu       $v0, $s1, $v0
    lh         $v0, 0x12($v0)
    nop
    sll        $v0, $v0, 5
    addu       $s4, $v0, $a1
    lhu        $t5, 0x0($s4)
    lhu        $t6, 0x6($s4)
    lhu        $t7, 0xC($s4)
    mtc2       $t5, $9
    mtc2       $t6, $10
    mtc2       $t7, $11
    nop
    nop
    mvmva      1, 0, 3, 3, 0
    addiu      $s4, $s4, 0x2
    mfc2       $t5, $9
    mfc2       $t6, $10
    mfc2       $t7, $11
    sh         $t5, 0x0($s3)
    sh         $t6, 0x6($s3)
    sh         $t7, 0xC($s3)
    lhu        $t5, 0x0($s4)
    lhu        $t6, 0x6($s4)
    lhu        $t7, 0xC($s4)
    mtc2       $t5, $9
    mtc2       $t6, $10
    mtc2       $t7, $11
    nop
    nop
    mvmva      1, 0, 3, 3, 0
    addiu      $s5, $s3, 0x2
    addiu      $s4, $s4, 0x2
    mfc2       $t5, $9
    mfc2       $t6, $10
    mfc2       $t7, $11
    sh         $t5, 0x0($s5)
    sh         $t6, 0x6($s5)
    sh         $t7, 0xC($s5)
    lhu        $t5, 0x0($s4)
    lhu        $t6, 0x6($s4)
    lhu        $t7, 0xC($s4)
    mtc2       $t5, $9
    mtc2       $t6, $10
    mtc2       $t7, $11
    nop
    nop
    mvmva      1, 0, 3, 3, 0
    addiu      $s5, $s3, 0x4
    addiu      $s4, $s4, 0x10
    mfc2       $t5, $9
    mfc2       $t6, $10
    mfc2       $t7, $11
    sh         $t5, 0x0($s5)
    sh         $t6, 0x6($s5)
    sh         $t7, 0xC($s5)
    lhu        $t6, 0x4($s4)
    lhu        $t5, 0x0($s4)
    sll        $t6, $t6, 16
    or         $t5, $t6, $t5
    mtc2       $t5, $0
    lwc2       $1, 0x8($s4)
    nop
    nop
    mvmva      1, 0, 0, 0, 0
    addiu      $s5, $s3, 0x14
    addu       $t4, $s3, $zero
    swc2       $9, 0x0($s5)
    swc2       $10, 0x4($s5)
    swc2       $11, 0x8($s5)
    lw         $t5, 0x0($t4)
    lw         $t6, 0x4($t4)
    ctc2       $t5, $0
    ctc2       $t6, $1
    lw         $t5, 0x8($t4)
    lw         $t6, 0xC($t4)
    lw         $t7, 0x10($t4)
    ctc2       $t5, $2
    ctc2       $t6, $3
    ctc2       $t7, $4
    lw         $t5, 0x14($t4)
    lw         $t6, 0x18($t4)
    lw         $t7, 0x1C($t4)
    ctc2       $t5, $5
    ctc2       $t6, $6
    ctc2       $t7, $7
    j          .LKawaiDrawModel_3
     nop
.LKawaiDrawModel_2:
    lh         $v0, 0x12($a0)
    lw         $v1, 0x24($s0)
    sll        $v0, $v0, 5
    addu       $t4, $v0, $v1
    lw         $t5, 0x0($t4)
    lw         $t6, 0x4($t4)
    ctc2       $t5, $0
    ctc2       $t6, $1
    lw         $t5, 0x8($t4)
    lw         $t6, 0xC($t4)
    lw         $t7, 0x10($t4)
    ctc2       $t5, $2
    ctc2       $t6, $3
    ctc2       $t7, $4
    lw         $t5, 0x14($t4)
    lw         $t6, 0x18($t4)
    lw         $t7, 0x1C($t4)
    ctc2       $t5, $5
    ctc2       $t6, $6
    ctc2       $t7, $7
.LKawaiDrawModel_3:
    lw         $a0, 0x20($s0)
    jal        KawaiDrawPart
     addu      $a0, $s1, $a0
.LKawaiDrawModel_4:
    addiu      $s2, $s2, 0x1
    sltu       $v0, $s2, $s6
    bnez       $v0, .LKawaiDrawModel_1
     addiu     $s1, $s1, 0x44
.LKawaiDrawModel_5:
    lw         $ra, 0x34($sp)
    lw         $s6, 0x30($sp)
    lw         $s5, 0x2C($sp)
    lw         $s4, 0x28($sp)
    lw         $s3, 0x24($sp)
    lw         $s2, 0x20($sp)
    lw         $s1, 0x1C($sp)
    lw         $s0, 0x18($sp)
    addiu      $sp, $sp, 0x3C
    jr         $ra
     nop
endlabel KawaiDrawModel

glabel KawaiDrawPart
    addiu      $sp, $sp, -0x68
    sw         $s5, 0x5C($sp)
    addu       $s5, $a0, $zero
    lui        $t8, 0x1F80
    ori        $t8, $t8, 0x8
    sw         $s0, 0x48($sp)
    lui        $s0, 0x1F80
    ori        $s0, $s0, 0x4
    lui        $v0, %hi(g_KawaiState)
    lbu        $v0, %lo(g_KawaiState)($v0)
    lui        $t9, %hi(g_KawaiState + 0x50)
    lw         $t9, %lo(g_KawaiState + 0x50)($t9)
    addu       $a2, $zero, $zero
    sw         $s6, 0x60($sp)
    sw         $s7, 0x64($sp)
    sw         $s4, 0x58($sp)
    sw         $s3, 0x54($sp)
    sw         $s2, 0x50($sp)
    sw         $s1, 0x4C($sp)
    lhu        $a3, 0x0($s5)
    sll        $v0, $v0, 2
    addu       $v0, $v0, $s5
    lw         $v1, 0x3C($v0)
    lw         $a0, 0x18($s5)
    beqz       $a3, .LKawaiDrawPart_2
     lui       $s6, 0x1F80
    ori        $a1, $s6, 0x8
.LKawaiDrawPart_1:
    lwc2       $0, 0x0($a0)
    lwc2       $1, 0x4($a0)
    nop
    nop
    rtps
    addiu      $v0, $a1, 0x4
    addiu      $a2, $a2, 0x1
    addiu      $a0, $a0, 0x8
    lui        $s3, 0xFF00
    lui        $s2, 0xFF
    ori        $s2, $s2, 0xFFFF
    swc2       $14, 0x0($a1)
    swc2       $19, 0x0($v0)
    sltu       $v0, $a2, $a3
    bnez       $v0, .LKawaiDrawPart_1
     addiu     $a1, $a1, 0x8
    addu       $a2, $zero, $zero
.LKawaiDrawPart_2:
    lhu        $s4, 0x10($s5)
    lw         $s1, 0x38($s5)
    beqz       $s4, .LKawaiDrawPart_9
     addu      $s7, $v1, $zero
    addu       $a1, $v1, $zero
.LKawaiDrawPart_3:
    lw         $v1, 0x0($s1)
    nop
    andi       $v0, $v1, 0xFF
    sll        $v0, $v0, 3
    addu       $t2, $t8, $v0
    andi       $v0, $v1, 0xFF00
    srl        $v0, $v0, 5
    addu       $t1, $t8, $v0
    srl        $v0, $v1, 13
    andi       $v0, $v0, 0x7F8
    addu       $t0, $t8, $v0
    and        $v1, $v1, $s3
    srl        $v1, $v1, 21
    addu       $a3, $t8, $v1
    lw         $v0, 0x0($t2)
    lw         $v1, 0x0($t1)
    lw         $a0, 0x0($t0)
    lw         $t3, 0x0($a3)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    nop
    nop
    nclip
    sw         $v0, 0x8($a1)
    sw         $v1, 0x14($a1)
    sw         $a0, 0x20($a1)
    sw         $t3, 0x2C($a1)
    mfc2       $v0, $24
    nop
    blez       $v0, .LKawaiDrawPart_4
     nop
    j          .LKawaiDrawPart_5
     nop
    nop
.LKawaiDrawPart_4:
    lw         $v0, 0x0($a1)
    nop
    and        $v0, $v0, $s3
    j          .LKawaiDrawPart_8
     sw        $v0, 0x0($a1)
.LKawaiDrawPart_5:
    lw         $v1, 0x4($t2)
    lw         $v0, 0x4($t1)
    nop
    addu       $v1, $v1, $v0
    lw         $v0, 0x4($t0)
    lw         $a0, 0x4($a3)
    addu       $v1, $v1, $v0
    addu       $v0, $v1, $a0
    bgez       $v0, .LKawaiDrawPart_6
     nop
    addiu      $v0, $v0, 0xF
.LKawaiDrawPart_6:
    sra        $v0, $v0, 4
    sll        $v0, $v0, 2
    addu       $v0, $v0, $t9
    lw         $v1, 0x0($a1)
    lw         $v0, 0x0($v0)
    and        $v1, $v1, $s3
    and        $v0, $v0, $s2
    or         $v1, $v1, $v0
    sw         $v1, 0x0($a1)
    lw         $v1, 0x4($t2)
    lw         $v0, 0x4($t1)
    nop
    addu       $v1, $v1, $v0
    lw         $v0, 0x4($t0)
    lw         $a0, 0x4($a3)
    addu       $v1, $v1, $v0
    addu       $v0, $v1, $a0
    bgez       $v0, .LKawaiDrawPart_7
     and       $a0, $a1, $s2
    addiu      $v0, $v0, 0xF
.LKawaiDrawPart_7:
    sra        $v0, $v0, 4
    sll        $v0, $v0, 2
    addu       $v0, $v0, $t9
    lw         $v1, 0x0($v0)
    nop
    and        $v1, $v1, $s3
    or         $v1, $v1, $a0
    sw         $v1, 0x0($v0)
.LKawaiDrawPart_8:
    addiu      $a1, $a1, 0x34
    addiu      $a2, $a2, 0x1
    sltu       $v0, $a2, $s4
    bnez       $v0, .LKawaiDrawPart_3
     addiu     $s1, $s1, 0x20
.LKawaiDrawPart_9:
    sll        $v0, $s4, 1
    addu       $v0, $v0, $s4
    sll        $v0, $v0, 2
    addu       $v0, $v0, $s4
    sll        $v0, $v0, 2
    addu       $v1, $s7, $v0
    addu       $a2, $zero, $zero
    lhu        $s4, 0xE($s5)
    nop
    beqz       $s4, .LKawaiDrawPart_15
     addu      $s7, $v1, $zero
    addu       $a1, $v1, $zero
    lw         $s1, 0x34($s5)
.LKawaiDrawPart_10:
    nop
    lw         $v1, 0x0($s1)
    nop
    andi       $v0, $v1, 0xFF
    sll        $v0, $v0, 3
    addu       $t2, $t8, $v0
    andi       $v0, $v1, 0xFF00
    srl        $v0, $v0, 5
    addu       $t1, $t8, $v0
    srl        $v0, $v1, 13
    andi       $v0, $v0, 0x7F8
    addu       $t0, $t8, $v0
    and        $v1, $v1, $s3
    srl        $v1, $v1, 21
    addu       $a3, $t8, $v1
    lw         $v0, 0x0($t2)
    lw         $v1, 0x0($t1)
    lw         $a0, 0x0($t0)
    lw         $t3, 0x0($a3)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    nop
    nop
    nclip
    addiu      $s1, $s1, 0x14
    addiu      $a2, $a2, 0x1
    sw         $v0, 0x8($a1)
    sw         $v1, 0x10($a1)
    sw         $a0, 0x18($a1)
    sw         $t3, 0x20($a1)
    mfc2       $v0, $24
    nop
    blez       $v0, .LKawaiDrawPart_11
     nop
    j          .LKawaiDrawPart_12
     nop
    nop
.LKawaiDrawPart_11:
    lw         $v0, 0x0($a1)
    nop
    and        $v0, $v0, $s3
    j          .LKawaiDrawPart_14
     sw        $v0, 0x0($a1)
.LKawaiDrawPart_12:
    lw         $v1, 0x4($t2)
    lw         $v0, 0x4($t1)
    nop
    addu       $v1, $v1, $v0
    lw         $v0, 0x4($t0)
    lw         $a0, 0x4($a3)
    addu       $v1, $v1, $v0
    addu       $v0, $v1, $a0
    bgez       $v0, .LKawaiDrawPart_13
     nop
    addiu      $v0, $v0, 0xF
.LKawaiDrawPart_13:
    sra        $v0, $v0, 4
    sll        $v0, $v0, 2
    addu       $t4, $v0, $t9
    lw         $v1, 0x0($a1)
    lw         $t5, 0x0($t4)
    and        $v1, $v1, $s3
    and        $v0, $t5, $s2
    or         $v1, $v1, $v0
    sw         $v1, 0x0($a1)
    and        $a0, $a1, $s2
    and        $v1, $t5, $s3
    or         $v1, $v1, $a0
    sw         $v1, 0x0($t4)
.LKawaiDrawPart_14:
    sltu       $v0, $a2, $s4
    bnez       $v0, .LKawaiDrawPart_10
     addiu     $a1, $a1, 0x28
.LKawaiDrawPart_15:
    sll        $v0, $s4, 2
    addu       $v0, $v0, $s4
    sll        $v0, $v0, 3
    addu       $v1, $s7, $v0
    addu       $a2, $zero, $zero
    lhu        $s1, 0x8($s5)
    lw         $t2, 0x28($s5)
    beqz       $s1, .LKawaiDrawPart_20
     addu      $t3, $v1, $zero
    addu       $a1, $v1, $zero
.LKawaiDrawPart_16:
    lw         $v1, 0x0($t2)
    nop
    andi       $v0, $v1, 0xFF
    sll        $v0, $v0, 3
    addu       $t1, $t8, $v0
    andi       $v0, $v1, 0xFF00
    srl        $v0, $v0, 5
    addu       $t0, $t8, $v0
    srl        $v1, $v1, 13
    andi       $v1, $v1, 0x7F8
    addu       $a3, $t8, $v1
    lw         $v0, 0x0($t1)
    lw         $v1, 0x0($t0)
    lw         $a0, 0x0($a3)
    addu       $t4, $v0, $zero
    addu       $t5, $v1, $zero
    addu       $t6, $a0, $zero
    mtc2       $t4, $12
    mtc2       $t6, $14
    mtc2       $t5, $13
    nop
    nop
    nclip
    sw         $v0, 0x8($a1)
    sw         $v1, 0x14($a1)
    sw         $a0, 0x20($a1)
    addu       $t4, $s6, $zero
    swc2       $24, 0x0($t4)
    lw         $v0, 0x0($s6)
    nop
    blez       $v0, .LKawaiDrawPart_17
     nop
    j          .LKawaiDrawPart_18
     nop
    nop
.LKawaiDrawPart_17:
    lw         $v0, 0x0($a1)
    nop
    and        $v0, $v0, $s3
    j          .LKawaiDrawPart_19
     sw        $v0, 0x0($a1)
.LKawaiDrawPart_18:
    lw         $t1, 0x4($t1)
    nop
    addu       $t4, $t1, $zero
    lw         $t0, 0x4($t0)
    nop
    addu       $t5, $t0, $zero
    lw         $a3, 0x4($a3)
    nop
    addu       $t6, $a3, $zero
    mtc2       $t4, $17
    mtc2       $t5, $18
    mtc2       $t6, $19
    nop
    nop
    avsz3
    addu       $t4, $s0, $zero
    swc2       $7, 0x0($t4)
    lw         $v0, 0x0($s0)
    lw         $v1, 0x0($a1)
    sll        $v0, $v0, 2
    addu       $v0, $v0, $t9
    lw         $v0, 0x0($v0)
    and        $v1, $v1, $s3
    and        $v0, $v0, $s2
    or         $v1, $v1, $v0
    sw         $v1, 0x0($a1)
    lw         $a0, 0x0($s0)
    nop
    sll        $a0, $a0, 2
    addu       $a0, $a0, $t9
    lw         $v0, 0x0($a0)
    and        $v1, $a1, $s2
    and        $v0, $v0, $s3
    or         $v0, $v0, $v1
    sw         $v0, 0x0($a0)
.LKawaiDrawPart_19:
    addiu      $a1, $a1, 0x28
    addiu      $a2, $a2, 0x1
    sltu       $v0, $a2, $s1
    bnez       $v0, .LKawaiDrawPart_16
     addiu     $t2, $t2, 0x18
.LKawaiDrawPart_20:
    sll        $v0, $s1, 2
    addu       $v0, $v0, $s1
    sll        $v0, $v0, 3
    addu       $v1, $t3, $v0
    addu       $a2, $zero, $zero
    lhu        $s1, 0x6($s5)
    lw         $t2, 0x24($s5)
    beqz       $s1, .LKawaiDrawPart_25
     addu      $t3, $v1, $zero
    addu       $a1, $v1, $zero
.LKawaiDrawPart_21:
    lw         $v1, 0x0($t2)
    nop
    andi       $v0, $v1, 0xFF
    sll        $v0, $v0, 3
    addu       $t1, $t8, $v0
    andi       $v0, $v1, 0xFF00
    srl        $v0, $v0, 5
    addu       $t0, $t8, $v0
    srl        $v1, $v1, 13
    andi       $v1, $v1, 0x7F8
    addu       $a3, $t8, $v1
    lw         $v0, 0x0($t1)
    lw         $v1, 0x0($t0)
    lw         $a0, 0x0($a3)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    nop
    nop
    nclip
    sw         $v0, 0x8($a1)
    sw         $v1, 0x10($a1)
    sw         $a0, 0x18($a1)
    lwc2       $17, 0x4($t1)
    lwc2       $18, 0x4($t0)
    lwc2       $19, 0x4($a3)
    addiu      $t2, $t2, 0x10
    addiu      $a2, $a2, 0x1
    mfc2       $v0, $24
    nop
    blez       $v0, .LKawaiDrawPart_22
     nop
    j          .LKawaiDrawPart_23
     nop
    nop
.LKawaiDrawPart_22:
    lw         $v0, 0x0($a1)
    nop
    and        $v0, $v0, $s3
    j          .LKawaiDrawPart_24
     sw        $v0, 0x0($a1)
.LKawaiDrawPart_23:
    nop
    nop
    avsz3
    lw         $v1, 0x0($a1)
    mfc2       $v0, $7
    nop
    sll        $v0, $v0, 2
    addu       $t5, $v0, $t9
    lw         $t4, 0x0($t5)
    and        $v1, $v1, $s3
    and        $v0, $t4, $s2
    or         $v1, $v1, $v0
    sw         $v1, 0x0($a1)
    and        $v1, $a1, $s2
    and        $v0, $t4, $s3
    or         $v0, $v0, $v1
    sw         $v0, 0x0($t5)
.LKawaiDrawPart_24:
    sltu       $v0, $a2, $s1
    bnez       $v0, .LKawaiDrawPart_21
     addiu     $a1, $a1, 0x20
.LKawaiDrawPart_25:
    sll        $v0, $s1, 5
    addu       $v1, $t3, $v0
    addu       $a2, $zero, $zero
    lhu        $s1, 0x2($s5)
    lw         $t2, 0x1C($s5)
    beqz       $s1, .LKawaiDrawPart_30
     addu      $t3, $v1, $zero
    addu       $a1, $v1, $zero
.LKawaiDrawPart_26:
    lw         $v1, 0x0($t2)
    nop
    andi       $v0, $v1, 0xFF
    sll        $v0, $v0, 3
    addu       $t1, $t8, $v0
    andi       $v0, $v1, 0xFF00
    srl        $v0, $v0, 5
    addu       $t0, $t8, $v0
    srl        $v1, $v1, 13
    andi       $v1, $v1, 0x7F8
    addu       $a3, $t8, $v1
    lw         $v0, 0x0($t1)
    lw         $v1, 0x0($t0)
    lw         $a0, 0x0($a3)
    addu       $t4, $v0, $zero
    addu       $t5, $v1, $zero
    addu       $t6, $a0, $zero
    mtc2       $t4, $12
    mtc2       $t6, $14
    mtc2       $t5, $13
    nop
    nop
    nclip
    sw         $v0, 0x8($a1)
    sw         $v1, 0xC($a1)
    sw         $a0, 0x10($a1)
    addu       $t4, $s6, $zero
    swc2       $24, 0x0($t4)
    lw         $v0, 0x0($s6)
    nop
    blez       $v0, .LKawaiDrawPart_27
     nop
    j          .LKawaiDrawPart_28
     nop
    nop
.LKawaiDrawPart_27:
    lw         $v0, 0x0($a1)
    nop
    and        $v0, $v0, $s3
    j          .LKawaiDrawPart_29
     sw        $v0, 0x0($a1)
.LKawaiDrawPart_28:
    lw         $t1, 0x4($t1)
    nop
    addu       $t4, $t1, $zero
    lw         $t0, 0x4($t0)
    nop
    addu       $t5, $t0, $zero
    lw         $a3, 0x4($a3)
    nop
    addu       $t6, $a3, $zero
    mtc2       $t4, $17
    mtc2       $t5, $18
    mtc2       $t6, $19
    nop
    nop
    avsz3
    addu       $t4, $s0, $zero
    swc2       $7, 0x0($t4)
    lw         $v0, 0x0($s0)
    lw         $v1, 0x0($a1)
    sll        $v0, $v0, 2
    addu       $v0, $v0, $t9
    lw         $v0, 0x0($v0)
    and        $v1, $v1, $s3
    and        $v0, $v0, $s2
    or         $v1, $v1, $v0
    sw         $v1, 0x0($a1)
    lw         $a0, 0x0($s0)
    nop
    sll        $a0, $a0, 2
    addu       $a0, $a0, $t9
    lw         $v0, 0x0($a0)
    and        $v1, $a1, $s2
    and        $v0, $v0, $s3
    or         $v0, $v0, $v1
    sw         $v0, 0x0($a0)
.LKawaiDrawPart_29:
    addiu      $a1, $a1, 0x14
    addiu      $a2, $a2, 0x1
    sltu       $v0, $a2, $s1
    bnez       $v0, .LKawaiDrawPart_26
     addiu     $t2, $t2, 0x8
.LKawaiDrawPart_30:
    sll        $v0, $s1, 2
    addu       $v0, $v0, $s1
    sll        $v0, $v0, 2
    addu       $v1, $t3, $v0
    addu       $a2, $zero, $zero
    lhu        $s1, 0x4($s5)
    lw         $t2, 0x20($s5)
    beqz       $s1, .LKawaiDrawPart_35
     addu      $t3, $v1, $zero
    addu       $a1, $v1, $zero
.LKawaiDrawPart_31:
    lw         $v1, 0x0($t2)
    addiu      $a2, $a2, 0x1
    andi       $v0, $v1, 0xFF
    sll        $v0, $v0, 3
    addu       $t1, $t8, $v0
    andi       $v0, $v1, 0xFF00
    srl        $v0, $v0, 5
    addu       $t0, $t8, $v0
    srl        $v1, $v1, 13
    andi       $v1, $v1, 0x7F8
    addu       $a3, $t8, $v1
    lw         $v0, 0x0($t1)
    lw         $v1, 0x0($t0)
    lw         $a0, 0x0($a3)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    nop
    nop
    nclip
    sw         $v0, 0x8($a1)
    sw         $v1, 0x10($a1)
    sw         $a0, 0x18($a1)
    lwc2       $17, 0x4($t1)
    lwc2       $18, 0x4($t0)
    lwc2       $19, 0x4($a3)
    addiu      $t2, $t2, 0x10
    mfc2       $v0, $24
    nop
    blez       $v0, .LKawaiDrawPart_32
     nop
    j          .LKawaiDrawPart_33
     nop
    nop
.LKawaiDrawPart_32:
    lw         $v0, 0x0($a1)
    nop
    and        $v0, $v0, $s3
    j          .LKawaiDrawPart_34
     sw        $v0, 0x0($a1)
.LKawaiDrawPart_33:
    nop
    nop
    avsz3
    lw         $v1, 0x0($a1)
    nop
    and        $v1, $v1, $s3
    and        $t6, $a1, $s2
    mfc2       $t4, $7
    nop
    sll        $v0, $t4, 2
    addu       $t5, $v0, $t9
    lw         $t4, 0x0($t5)
    nop
    and        $v0, $t4, $s2
    or         $v1, $v1, $v0
    sw         $v1, 0x0($a1)
    and        $v0, $t4, $s3
    or         $v0, $v0, $t6
    sw         $v0, 0x0($t5)
.LKawaiDrawPart_34:
    sltu       $v0, $a2, $s1
    bnez       $v0, .LKawaiDrawPart_31
     addiu     $a1, $a1, 0x1C
.LKawaiDrawPart_35:
    sll        $v0, $s1, 3
    subu       $v0, $v0, $s1
    sll        $v0, $v0, 2
    addu       $v1, $t3, $v0
    addu       $a2, $zero, $zero
    lhu        $t3, 0xA($s5)
    lw         $s0, 0x2C($s5)
    beqz       $t3, .LKawaiDrawPart_42
     addu      $s4, $v1, $zero
    addu       $a1, $v1, $zero
.LKawaiDrawPart_36:
    lw         $v1, 0x0($s0)
    nop
    andi       $v0, $v1, 0xFF
    sll        $v0, $v0, 3
    addu       $t2, $t8, $v0
    andi       $v0, $v1, 0xFF00
    srl        $v0, $v0, 5
    addu       $t1, $t8, $v0
    srl        $v0, $v1, 13
    andi       $v0, $v0, 0x7F8
    addu       $t0, $t8, $v0
    and        $v1, $v1, $s3
    srl        $v1, $v1, 21
    addu       $a3, $t8, $v1
    lw         $v0, 0x0($t2)
    lw         $v1, 0x0($t1)
    lw         $a0, 0x0($t0)
    lw         $t4, 0x0($a3)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    nop
    nop
    nclip
    sw         $v0, 0x8($a1)
    sw         $v1, 0xC($a1)
    sw         $a0, 0x10($a1)
    sw         $t4, 0x14($a1)
    addu       $t4, $s6, $zero
    swc2       $24, 0x0($t4)
    lw         $v0, 0x0($s6)
    nop
    blez       $v0, .LKawaiDrawPart_37
     nop
    j          .LKawaiDrawPart_38
     nop
    nop
.LKawaiDrawPart_37:
    lw         $v0, 0x0($a1)
    nop
    and        $v0, $v0, $s3
    j          .LKawaiDrawPart_41
     sw        $v0, 0x0($a1)
.LKawaiDrawPart_38:
    lw         $v1, 0x4($t2)
    lw         $v0, 0x4($t1)
    nop
    addu       $v1, $v1, $v0
    lw         $v0, 0x4($t0)
    lw         $a0, 0x4($a3)
    addu       $v1, $v1, $v0
    addu       $v0, $v1, $a0
    bgez       $v0, .LKawaiDrawPart_39
     nop
    addiu      $v0, $v0, 0xF
.LKawaiDrawPart_39:
    sra        $v0, $v0, 4
    sll        $v0, $v0, 2
    addu       $v0, $v0, $t9
    lw         $v1, 0x0($a1)
    lw         $v0, 0x0($v0)
    and        $v1, $v1, $s3
    and        $v0, $v0, $s2
    or         $v1, $v1, $v0
    sw         $v1, 0x0($a1)
    lw         $v1, 0x4($t2)
    lw         $v0, 0x4($t1)
    nop
    addu       $v1, $v1, $v0
    lw         $v0, 0x4($t0)
    lw         $a0, 0x4($a3)
    addu       $v1, $v1, $v0
    addu       $v0, $v1, $a0
    bgez       $v0, .LKawaiDrawPart_40
     and       $a0, $a1, $s2
    addiu      $v0, $v0, 0xF
.LKawaiDrawPart_40:
    sra        $v0, $v0, 4
    sll        $v0, $v0, 2
    addu       $v0, $v0, $t9
    lw         $v1, 0x0($v0)
    nop
    and        $v1, $v1, $s3
    or         $v1, $v1, $a0
    sw         $v1, 0x0($v0)
.LKawaiDrawPart_41:
    addiu      $a1, $a1, 0x18
    addiu      $a2, $a2, 0x1
    sltu       $v0, $a2, $t3
    bnez       $v0, .LKawaiDrawPart_36
     addiu     $s0, $s0, 0x8
.LKawaiDrawPart_42:
    sll        $v0, $t3, 1
    addu       $v0, $v0, $t3
    sll        $v0, $v0, 3
    addu       $a1, $s4, $v0
    lhu        $t3, 0xC($s5)
    nop
    beqz       $t3, .LKawaiDrawPart_48
     addu      $a2, $zero, $zero
    lw         $s0, 0x30($s5)
.LKawaiDrawPart_43:
    nop
    lw         $v1, 0x0($s0)
    addiu      $a2, $a2, 0x1
    andi       $v0, $v1, 0xFF
    sll        $v0, $v0, 3
    addu       $t2, $t8, $v0
    andi       $v0, $v1, 0xFF00
    srl        $v0, $v0, 5
    addu       $t1, $t8, $v0
    srl        $v0, $v1, 13
    andi       $v0, $v0, 0x7F8
    addu       $t0, $t8, $v0
    and        $v1, $v1, $s3
    srl        $v1, $v1, 21
    addu       $a3, $t8, $v1
    lw         $v0, 0x0($t2)
    lw         $v1, 0x0($t1)
    lw         $a0, 0x0($t0)
    lw         $t4, 0x0($a3)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    nop
    nop
    nclip
    addiu      $s0, $s0, 0x14
    sw         $v0, 0x8($a1)
    sw         $v1, 0x10($a1)
    sw         $a0, 0x18($a1)
    sw         $t4, 0x20($a1)
    mfc2       $v0, $24
    nop
    bgez       $v0, .LKawaiDrawPart_44
     nop
    lw         $v0, 0x0($a1)
    nop
    and        $v0, $v0, $s3
    j          .LKawaiDrawPart_47
     sw        $v0, 0x0($a1)
.LKawaiDrawPart_44:
    lw         $v1, 0x4($t2)
    lw         $v0, 0x4($t1)
    lw         $a0, 0x4($a3)
    lw         $t4, 0x4($t0)
    addu       $v1, $v1, $v0
    addu       $v1, $v1, $a0
    addu       $v0, $v1, $t4
    blez       $v0, .LKawaiDrawPart_45
     nop
    j          .LKawaiDrawPart_46
     nop
    nop
.LKawaiDrawPart_45:
    addiu      $v0, $v0, 0xF
.LKawaiDrawPart_46:
    sra        $v0, $v0, 4
    sll        $v0, $v0, 2
    addu       $t4, $v0, $t9
    lw         $v1, 0x0($a1)
    lw         $t5, 0x0($t4)
    and        $v1, $v1, $s3
    and        $v0, $t5, $s2
    or         $v1, $v1, $v0
    sw         $v1, 0x0($a1)
    and        $a0, $a1, $s2
    and        $v1, $t5, $s3
    or         $v1, $v1, $a0
    sw         $v1, 0x0($t4)
.LKawaiDrawPart_47:
    sltu       $v0, $a2, $t3
    bnez       $v0, .LKawaiDrawPart_43
     addiu     $a1, $a1, 0x24
.LKawaiDrawPart_48:
    lw         $s7, 0x64($sp)
    lw         $s6, 0x60($sp)
    lw         $s5, 0x5C($sp)
    lw         $s4, 0x58($sp)
    lw         $s3, 0x54($sp)
    lw         $s2, 0x50($sp)
    lw         $s1, 0x4C($sp)
    lw         $s0, 0x48($sp)
    addiu      $sp, $sp, 0x68
    jr         $ra
     nop
endlabel KawaiDrawPart
