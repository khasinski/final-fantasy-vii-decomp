# CHOCOBO and HIGHWAY use the same three routines. The original code mixes
# GTE transfers with CPU instructions and uses a 60-byte frame in the caller.
.include "macro.inc"

.set noat
.set noreorder
.text

# FieldModel* in a0. Load the bone matrices and dispatch each visible group.
glabel KawaiDrawModel
    addiu      $sp, $sp, -60
    sw         $s2, 32($sp)
    addu       $s2, $a0, $zero
    sw         $ra, 56($sp)
    sw         $s7, 52($sp)
    sw         $s6, 48($sp)
    sw         $s5, 44($sp)
    sw         $s4, 40($sp)
    sw         $s3, 36($sp)
    sw         $s1, 28($sp)
    sw         $s0, 24($sp)
    lw         $s5, 0($s2)
    nop
    andi       $v0, $s5, 0xff
    beq        $v0, $zero, .LKawaiDrawModel_1
     nop
    lhu        $v0, 24($s2)
    lw         $v1, 28($s2)
    nop
    addu       $a0, $v0, $v1
    srl        $v0, $s5, 24
    lw         $s1, 32($s2)
    beq        $v0, $zero, .LKawaiDrawModel_1
     addu      $s3, $zero, $zero
    lui        $s4, 0x1f80
    addu       $s0, $a0, $zero
.LKawaiDrawModel_5:
    lw         $s6, 0($s0)
    nop
    andi       $v0, $s6, 0xff
    beq        $v0, $zero, .LKawaiDrawModel_2
     addiu     $v0, $zero, -1
    sll        $v1, $s5, 16
    sra        $v1, $v1, 24
    beq        $v1, $v0, .LKawaiDrawModel_3
     nop
    lw         $t5, 0($s1)
    lw         $t6, 4($s1)
    ctc2       $t5, $0
    ctc2       $t6, $1
    lw         $t5, 8($s1)
    lw         $t6, 12($s1)
    lw         $t7, 16($s1)
    ctc2       $t5, $2
    ctc2       $t6, $3
    ctc2       $t7, $4
    lw         $t5, 20($s1)
    lw         $t6, 24($s1)
    ctc2       $t5, $5
    lw         $t7, 28($s1)
    ctc2       $t6, $6
    ctc2       $t7, $7
    sll        $v0, $s6, 16
    srl        $v0, $v0, 19
    addu       $t4, $s1, $v0
    lhu        $t5, 0($t4)
    lhu        $t6, 6($t4)
    lhu        $t7, 12($t4)
    mtc2       $t5, $9
    mtc2       $t6, $10
    mtc2       $t7, $11
    nop
    nop
    rtir12
    mfc2       $v0, $9
    mfc2       $a1, $10
    mfc2       $s7, $11
    lhu        $t5, 2($t4)
    lhu        $t6, 8($t4)
    lhu        $t7, 14($t4)
    mtc2       $t5, $9
    mtc2       $t6, $10
    mtc2       $t7, $11
    nop
    nop
    rtir12
    sh         $v0, 0($s4)
    sh         $a1, 6($s4)
    sh         $s7, 12($s4)
    mfc2       $v0, $9
    mfc2       $a1, $10
    mfc2       $s7, $11
    lhu        $t5, 4($t4)
    lhu        $t6, 10($t4)
    lhu        $t7, 16($t4)
    mtc2       $t5, $9
    mtc2       $t6, $10
    mtc2       $t7, $11
    nop
    nop
    rtir12
    sh         $v0, 2($s4)
    sh         $a1, 8($s4)
    sh         $s7, 14($s4)
    mfc2       $v0, $9
    mfc2       $a1, $10
    mfc2       $s7, $11
    lhu        $t6, 24($t4)
    lhu        $t5, 20($t4)
    sll        $t6, $t6, 16
    or         $t5, $t5, $t6
    mtc2       $t5, $0
    lwc2       $1, 28($t4)
    nop
    nop
    rtv0tr
    sh         $v0, 4($s4)
    sh         $a1, 10($s4)
    sh         $s7, 16($s4)
    swc2       $9, 20($s4)
    swc2       $10, 24($s4)
    swc2       $11, 28($s4)
    lw         $t5, 0($s4)
    lw         $t6, 4($s4)
    ctc2       $t5, $0
    ctc2       $t6, $1
    lw         $t5, 8($s4)
    lw         $t6, 12($s4)
    lw         $t7, 16($s4)
    ctc2       $t5, $2
    ctc2       $t6, $3
    ctc2       $t7, $4
    lw         $t5, 20($s4)
    lw         $t6, 24($s4)
    ctc2       $t5, $5
    lw         $t7, 28($s4)
    ctc2       $t6, $6
    ctc2       $t7, $7
    j          .LKawaiDrawModel_4
     nop
.LKawaiDrawModel_3:
    andi       $v0, $s6, 0xff00
    sll        $v0, $v0, 16
    srl        $v0, $v0, 19
    addu       $v0, $s1, $v0
    lw         $t5, 0($v0)
    lw         $t6, 4($v0)
    ctc2       $t5, $0
    ctc2       $t6, $1
    lw         $t5, 8($v0)
    lw         $t6, 12($v0)
    lw         $t7, 16($v0)
    ctc2       $t5, $2
    ctc2       $t6, $3
    ctc2       $t7, $4
    lw         $t5, 20($v0)
    lw         $t6, 24($v0)
    ctc2       $t5, $5
    lw         $t7, 28($v0)
    ctc2       $t6, $6
    ctc2       $t7, $7
.LKawaiDrawModel_4:
    jal        KawaiDrawGroup
     addu      $a0, $s0, $zero
.LKawaiDrawModel_2:
    srl        $v0, $s5, 24
    addiu      $s3, $s3, 1
    sltu       $v0, $s3, $v0
    bne        $v0, $zero, .LKawaiDrawModel_5
     addiu     $s0, $s0, 32
.LKawaiDrawModel_1:
    lw         $ra, 56($sp)
    lw         $s7, 52($sp)
    lw         $s6, 48($sp)
    lw         $s5, 44($sp)
    lw         $s4, 40($sp)
    lw         $s3, 36($sp)
    lw         $s2, 32($sp)
    lw         $s1, 28($sp)
    lw         $s0, 24($sp)
    addiu      $sp, $sp, 60
    jr         $ra
     nop
endlabel KawaiDrawModel

# Project the vertices into scratchpad XY/Z pairs, then link visible packets into the OT.
glabel KawaiDrawGroup
    addiu      $sp, $sp, -112
    sw         $s7, 100($sp)
    addu       $s7, $a0, $zero
    lui        $v1, 0xaaaa
    sw         $fp, 104($sp)
    sw         $s6, 96($sp)
    sw         $s5, 92($sp)
    sw         $s4, 88($sp)
    sw         $s3, 84($sp)
    sw         $s2, 80($sp)
    sw         $s1, 76($sp)
    sw         $s0, 72($sp)
    lbu        $a2, 2($s7)
    ori        $v1, $v1, 0xaaab
    multu      $a2, $v1
    lui        $s0, 0x1f80
    ori        $s0, $s0, 0x8
    addu       $a3, $zero, $zero
    lw         $v0, 24($s7)
    lui        $s2, %hi(g_KawaiOt)
    lw         $s2, %lo(g_KawaiOt)($s2)
    addiu      $t0, $v0, 4
    mfhi       $v0
    lui        $a1, 0x1f80
    ori        $a1, $a1, 0x8
    srl        $v0, $v0, 1
    andi       $s1, $v0, 0xff
    beq        $s1, $zero, .LKawaiDrawGroup_1
     nop
# Project triples.
.LKawaiDrawGroup_2:
    lwc2       $0, 0($t0)
    lwc2       $1, 4($t0)
    lwc2       $2, 8($t0)
    lwc2       $3, 12($t0)
    lwc2       $4, 16($t0)
    lwc2       $5, 20($t0)
    nop
    nop
    rtpt
    addiu      $t0, $t0, 24
    addiu      $a3, $a3, 1
    swc2       $12, 0($a1)
    swc2       $13, 8($a1)
    swc2       $14, 16($a1)
    swc2       $17, 4($a1)
    swc2       $18, 12($a1)
    swc2       $19, 20($a1)
    sltu       $v0, $a3, $s1
    bne        $v0, $zero, .LKawaiDrawGroup_2
     addiu     $a1, $a1, 24
.LKawaiDrawGroup_1:
    sll        $v1, $s1, 1
    addu       $a3, $v1, $s1
    sltu       $v0, $a3, $a2
    beq        $v0, $zero, .LKawaiDrawGroup_3
     sll       $v0, $a3, 3
# Process the remaining one or two vertices.
.LKawaiDrawGroup_4:
    lwc2       $0, 0($t0)
    lwc2       $1, 4($t0)
    nop
    nop
    rtps
    addiu      $t0, $t0, 8
    addiu      $a3, $a3, 1
    swc2       $14, 0($a1)
    swc2       $19, 4($a1)
    sltu       $v0, $a3, $a2
    bne        $v0, $zero, .LKawaiDrawGroup_4
     addiu     $a1, $a1, 8
.LKawaiDrawGroup_3:
    lui        $v0, %hi(g_KawaiBufferIndex)
    lbu        $v0, %lo(g_KawaiBufferIndex)($v0)
    lw         $a2, 28($s7)
    beq        $v0, $zero, .LKawaiDrawGroup_5
     addu      $a3, $zero, $zero
    lhu        $v0, 22($s7)
    nop
    addu       $a2, $a2, $v0
.LKawaiDrawGroup_5:
    lw         $fp, 4($s7)
    lui        $s6, 0xff00
    lui        $s3, 0xff
    ori        $s3, $s3, 0xffff
    andi       $s1, $fp, 0xff
    beq        $s1, $zero, .LKawaiDrawGroup_6
     andi      $v0, $fp, 0xff00
    addiu      $t8, $a2, 44
# POLY_GT4
.LKawaiDrawGroup_10:
    lw         $v1, 0($t0)
    nop
    andi       $v0, $v1, 0xff
    sll        $v0, $v0, 3
    addu       $t9, $s0, $v0
    andi       $v0, $v1, 0xff00
    srl        $v0, $v0, 5
    addu       $t3, $s0, $v0
    srl        $v0, $v1, 13
    andi       $v0, $v0, 0x7f8
    addu       $t2, $s0, $v0
    srl        $v1, $v1, 24
    sll        $v1, $v1, 3
    addu       $t1, $s0, $v1
    lw         $v0, 0($t9)
    lw         $v1, 0($t3)
    lw         $a0, 0($t2)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    addiu      $a3, $a3, 1
    addiu      $t0, $t0, 24
    nclip
    lw         $s4, 0($a2)
    sw         $v0, -36($t8)
    sw         $v1, -24($t8)
    sw         $a0, -12($t8)
    and        $t6, $s4, $s6
    addiu      $t8, $t8, 52
    mfc2       $v0, $24
    nop
    bgtz       $v0, .LKawaiDrawGroup_7
     lw        $a1, 0($t1)
    j          .LKawaiDrawGroup_8
     sw        $t6, 0($a2)
.LKawaiDrawGroup_7:
    lw         $v1, 4($t9)
    sw         $a1, -52($t8)
    lw         $s5, 4($t3)
    lw         $v0, 4($t2)
    lw         $a0, 4($t1)
    addu       $v1, $v1, $s5
    addu       $v1, $v1, $v0
    addu       $v0, $v1, $a0
    bgez       $v0, .LKawaiDrawGroup_9
     nop
    addiu      $v0, $v0, 15
.LKawaiDrawGroup_9:
    sra        $v0, $v0, 4
    sll        $v0, $v0, 2
    addu       $t4, $v0, $s2
    lw         $t5, 0($t4)
    nop
    and        $v0, $t5, $s3
    or         $v1, $t6, $v0
    sw         $v1, 0($a2)
    and        $a0, $a2, $s3
    and        $v1, $t5, $s6
    or         $v1, $v1, $a0
    sw         $v1, 0($t4)
.LKawaiDrawGroup_8:
    sltu       $v0, $a3, $s1
    bne        $v0, $zero, .LKawaiDrawGroup_10
     addiu     $a2, $a2, 52
    andi       $v0, $fp, 0xff00
.LKawaiDrawGroup_6:
    srl        $s1, $v0, 8
    beq        $s1, $zero, .LKawaiDrawGroup_11
     addu      $a3, $zero, $zero
    addiu      $t8, $a2, 32
    lw         $t6, 0($t0)
# POLY_GT3
.LKawaiDrawGroup_14:
    nop
    andi       $v0, $t6, 0xff
    sll        $v0, $v0, 3
    addu       $t3, $s0, $v0
    andi       $v0, $t6, 0xff00
    srl        $v0, $v0, 5
    addu       $t2, $s0, $v0
    srl        $v1, $t6, 13
    andi       $v1, $v1, 0x7f8
    addu       $a1, $s0, $v1
    lw         $v0, 0($t3)
    lw         $v1, 0($t2)
    lw         $a0, 0($a1)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    addiu      $a3, $a3, 1
    addiu      $t0, $t0, 20
    nclip
    lw         $s4, 0($a2)
    sw         $v0, -24($t8)
    sw         $v1, -12($t8)
    sw         $a0, 0($t8)
    addiu      $t8, $t8, 40
    mfc2       $v0, $24
    nop
    bgtz       $v0, .LKawaiDrawGroup_12
     nop
    and        $v0, $s4, $s6
    sw         $v0, 0($a2)
    j          .LKawaiDrawGroup_13
     lw        $t6, 0($t0)
.LKawaiDrawGroup_12:
    lwc2       $17, 4($t3)
    lwc2       $18, 4($t2)
    lwc2       $19, 4($a1)
    nop
    nop
    avsz3
    lw         $t6, 0($t0)
    and        $v1, $s4, $s6
    and        $s5, $a2, $s3
    mfc2       $v0, $7
    nop
    sll        $v0, $v0, 2
    addu       $t4, $v0, $s2
    lw         $t5, 0($t4)
    nop
    and        $v0, $t5, $s3
    or         $v1, $v1, $v0
    sw         $v1, 0($a2)
    and        $v0, $t5, $s6
    or         $v0, $v0, $s5
    sw         $v0, 0($t4)
.LKawaiDrawGroup_13:
    sltu       $v0, $a3, $s1
    bne        $v0, $zero, .LKawaiDrawGroup_14
     addiu     $a2, $a2, 40
.LKawaiDrawGroup_11:
    srl        $v0, $fp, 16
    andi       $s1, $v0, 0xff
    beq        $s1, $zero, .LKawaiDrawGroup_15
     addu      $a3, $zero, $zero
    addiu      $t8, $a2, 32
# POLY_FT4
.LKawaiDrawGroup_19:
    lw         $v1, 0($t0)
    nop
    andi       $v0, $v1, 0xff
    sll        $v0, $v0, 3
    addu       $t9, $s0, $v0
    andi       $v0, $v1, 0xff00
    srl        $v0, $v0, 5
    addu       $t3, $s0, $v0
    srl        $v0, $v1, 13
    andi       $v0, $v0, 0x7f8
    addu       $t2, $s0, $v0
    srl        $v1, $v1, 24
    sll        $v1, $v1, 3
    addu       $t1, $s0, $v1
    lw         $v0, 0($t9)
    lw         $v1, 0($t3)
    lw         $a0, 0($t2)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    addiu      $a3, $a3, 1
    addiu      $t0, $t0, 12
    nclip
    lw         $s4, 0($a2)
    sw         $v0, -24($t8)
    sw         $v1, -16($t8)
    sw         $a0, -8($t8)
    and        $t6, $s4, $s6
    addiu      $t8, $t8, 40
    mfc2       $v0, $24
    nop
    bgtz       $v0, .LKawaiDrawGroup_16
     lw        $a1, 0($t1)
    j          .LKawaiDrawGroup_17
     sw        $t6, 0($a2)
.LKawaiDrawGroup_16:
    lw         $v1, 4($t9)
    sw         $a1, -40($t8)
    lw         $s5, 4($t3)
    lw         $v0, 4($t2)
    lw         $a0, 4($t1)
    addu       $v1, $v1, $s5
    addu       $v1, $v1, $v0
    addu       $v0, $v1, $a0
    bgez       $v0, .LKawaiDrawGroup_18
     nop
    addiu      $v0, $v0, 15
.LKawaiDrawGroup_18:
    sra        $v0, $v0, 4
    sll        $v0, $v0, 2
    addu       $t4, $v0, $s2
    lw         $t5, 0($t4)
    nop
    and        $v0, $t5, $s3
    or         $v1, $t6, $v0
    sw         $v1, 0($a2)
    and        $a0, $a2, $s3
    and        $v1, $t5, $s6
    or         $v1, $v1, $a0
    sw         $v1, 0($t4)
.LKawaiDrawGroup_17:
    sltu       $v0, $a3, $s1
    bne        $v0, $zero, .LKawaiDrawGroup_19
     addiu     $a2, $a2, 40
.LKawaiDrawGroup_15:
    srl        $s1, $fp, 24
    beq        $s1, $zero, .LKawaiDrawGroup_20
     addu      $a3, $zero, $zero
    addiu      $t8, $a2, 24
    lw         $t6, 0($t0)
# POLY_FT3
.LKawaiDrawGroup_23:
    nop
    andi       $v0, $t6, 0xff
    sll        $v0, $v0, 3
    addu       $t3, $s0, $v0
    andi       $v0, $t6, 0xff00
    srl        $v0, $v0, 5
    addu       $t2, $s0, $v0
    srl        $v1, $t6, 13
    andi       $v1, $v1, 0x7f8
    addu       $a1, $s0, $v1
    lw         $v0, 0($t3)
    lw         $v1, 0($t2)
    lw         $a0, 0($a1)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    addiu      $a3, $a3, 1
    addiu      $t0, $t0, 12
    nclip
    lw         $s4, 0($a2)
    sw         $v0, -16($t8)
    sw         $v1, -8($t8)
    sw         $a0, 0($t8)
    addiu      $t8, $t8, 32
    mfc2       $v0, $24
    nop
    bgtz       $v0, .LKawaiDrawGroup_21
     nop
    and        $v0, $s4, $s6
    sw         $v0, 0($a2)
    j          .LKawaiDrawGroup_22
     lw        $t6, 0($t0)
.LKawaiDrawGroup_21:
    lwc2       $17, 4($t3)
    lwc2       $18, 4($t2)
    lwc2       $19, 4($a1)
    and        $v1, $s4, $s6
    and        $s5, $a2, $s3
    avsz3
    lw         $t6, 0($t0)
    mfc2       $v0, $7
    nop
    sll        $v0, $v0, 2
    addu       $t4, $v0, $s2
    lw         $t5, 0($t4)
    nop
    and        $v0, $t5, $s3
    or         $v1, $v1, $v0
    sw         $v1, 0($a2)
    and        $v0, $t5, $s6
    or         $v0, $v0, $s5
    sw         $v0, 0($t4)
.LKawaiDrawGroup_22:
    sltu       $v0, $a3, $s1
    bne        $v0, $zero, .LKawaiDrawGroup_23
     addiu     $a2, $a2, 32
.LKawaiDrawGroup_20:
    lw         $fp, 8($s7)
    nop
    andi       $s1, $fp, 0xff
    beq        $s1, $zero, .LKawaiDrawGroup_24
     addu      $a3, $zero, $zero
    addiu      $t8, $a2, 16
    lw         $t6, 0($t0)
# POLY_F3
.LKawaiDrawGroup_27:
    nop
    andi       $v0, $t6, 0xff
    sll        $v0, $v0, 3
    addu       $t3, $s0, $v0
    andi       $v0, $t6, 0xff00
    srl        $v0, $v0, 5
    addu       $t2, $s0, $v0
    srl        $v1, $t6, 13
    andi       $v1, $v1, 0x7f8
    addu       $a1, $s0, $v1
    lw         $v0, 0($t3)
    lw         $v1, 0($t2)
    lw         $a0, 0($a1)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    addiu      $a3, $a3, 1
    addiu      $t0, $t0, 8
    nclip
    lw         $s4, 0($a2)
    sw         $v0, -8($t8)
    sw         $v1, -4($t8)
    sw         $a0, 0($t8)
    addiu      $t8, $t8, 20
    mfc2       $v0, $24
    nop
    bgtz       $v0, .LKawaiDrawGroup_25
     nop
    and        $v0, $s4, $s6
    sw         $v0, 0($a2)
    j          .LKawaiDrawGroup_26
     lw        $t6, 0($t0)
.LKawaiDrawGroup_25:
    lwc2       $17, 4($t3)
    lwc2       $18, 4($t2)
    lwc2       $19, 4($a1)
    and        $v1, $s4, $s6
    and        $s5, $a2, $s3
    avsz3
    lw         $t6, 0($t0)
    mfc2       $v0, $7
    nop
    sll        $v0, $v0, 2
    addu       $t4, $v0, $s2
    lw         $t5, 0($t4)
    nop
    and        $v0, $t5, $s3
    or         $v1, $v1, $v0
    sw         $v1, 0($a2)
    and        $v0, $t5, $s6
    or         $v0, $v0, $s5
    sw         $v0, 0($t4)
.LKawaiDrawGroup_26:
    sltu       $v0, $a3, $s1
    bne        $v0, $zero, .LKawaiDrawGroup_27
     addiu     $a2, $a2, 20
.LKawaiDrawGroup_24:
    andi       $v0, $fp, 0xff00
    srl        $s1, $v0, 8
    beq        $s1, $zero, .LKawaiDrawGroup_28
     addu      $a3, $zero, $zero
    addiu      $t8, $a2, 20
# POLY_F4
.LKawaiDrawGroup_32:
    lw         $v1, 0($t0)
    nop
    andi       $v0, $v1, 0xff
    sll        $v0, $v0, 3
    addu       $t9, $s0, $v0
    andi       $v0, $v1, 0xff00
    srl        $v0, $v0, 5
    addu       $t3, $s0, $v0
    srl        $v0, $v1, 13
    andi       $v0, $v0, 0x7f8
    addu       $t2, $s0, $v0
    srl        $v1, $v1, 24
    sll        $v1, $v1, 3
    addu       $t1, $s0, $v1
    lw         $v0, 0($t9)
    lw         $v1, 0($t3)
    lw         $a0, 0($t2)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    addiu      $t0, $t0, 8
    addiu      $a3, $a3, 1
    nclip
    lw         $s4, 0($a2)
    sw         $v0, -12($t8)
    sw         $v1, -8($t8)
    sw         $a0, -4($t8)
    and        $t6, $s4, $s6
    addiu      $t8, $t8, 24
    mfc2       $v0, $24
    nop
    bgtz       $v0, .LKawaiDrawGroup_29
     lw        $a1, 0($t1)
    j          .LKawaiDrawGroup_30
     sw        $t6, 0($a2)
.LKawaiDrawGroup_29:
    lw         $v1, 4($t9)
    sw         $a1, -24($t8)
    lw         $s5, 4($t3)
    lw         $v0, 4($t2)
    lw         $a0, 4($t1)
    addu       $v1, $v1, $s5
    addu       $v1, $v1, $v0
    addu       $v0, $v1, $a0
    bgez       $v0, .LKawaiDrawGroup_31
     nop
    addiu      $v0, $v0, 15
.LKawaiDrawGroup_31:
    sra        $v0, $v0, 4
    sll        $v0, $v0, 2
    addu       $t4, $v0, $s2
    lw         $t5, 0($t4)
    nop
    and        $v0, $t5, $s3
    or         $v1, $t6, $v0
    sw         $v1, 0($a2)
    and        $a0, $a2, $s3
    and        $v1, $t5, $s6
    or         $v1, $v1, $a0
    sw         $v1, 0($t4)
.LKawaiDrawGroup_30:
    sltu       $v0, $a3, $s1
    bne        $v0, $zero, .LKawaiDrawGroup_32
     addiu     $a2, $a2, 24
.LKawaiDrawGroup_28:
    srl        $v0, $fp, 16
    andi       $s1, $v0, 0xff
    beq        $s1, $zero, .LKawaiDrawGroup_33
     addu      $a3, $zero, $zero
# POLY_G3
    addiu      $t8, $a2, 24
    lw         $t6, 0($t0)
.LKawaiDrawGroup_36:
    nop
    andi       $v0, $t6, 0xff
    sll        $v0, $v0, 3
    addu       $t3, $s0, $v0
    andi       $v0, $t6, 0xff00
    srl        $v0, $v0, 5
    addu       $t2, $s0, $v0
    srl        $v1, $t6, 13
    andi       $v1, $v1, 0x7f8
    addu       $a1, $s0, $v1
    lw         $v0, 0($t3)
    lw         $v1, 0($t2)
    lw         $a0, 0($a1)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    addiu      $a3, $a3, 1
    addiu      $t0, $t0, 16
    nclip
    lw         $s4, 0($a2)
    sw         $v0, -16($t8)
    sw         $v1, -8($t8)
    sw         $a0, 0($t8)
    addiu      $t8, $t8, 28
    mfc2       $v0, $24
    nop
    bgtz       $v0, .LKawaiDrawGroup_34
     nop
    and        $v0, $s4, $s6
    sw         $v0, 0($a2)
    j          .LKawaiDrawGroup_35
     lw        $t6, 0($t0)
.LKawaiDrawGroup_34:
    lwc2       $17, 4($t3)
    lwc2       $18, 4($t2)
    lwc2       $19, 4($a1)
    and        $v1, $s4, $s6
    and        $s5, $a2, $s3
    avsz3
    lw         $t6, 0($t0)
    mfc2       $v0, $7
    nop
    sll        $v0, $v0, 2
    addu       $t4, $v0, $s2
    lw         $a0, 0($t4)
    nop
    and        $v0, $a0, $s3
    or         $v1, $v1, $v0
    sw         $v1, 0($a2)
    and        $v0, $a0, $s6
    or         $v0, $v0, $s5
    sw         $v0, 0($t4)
.LKawaiDrawGroup_35:
    sltu       $v0, $a3, $s1
    bne        $v0, $zero, .LKawaiDrawGroup_36
     addiu     $a2, $a2, 28
.LKawaiDrawGroup_33:
    srl        $s1, $fp, 24
    beq        $s1, $zero, .LKawaiDrawGroup_37
     addu      $a3, $zero, $zero
# POLY_G4
    addiu      $t8, $a2, 32
.LKawaiDrawGroup_41:
    lw         $v1, 0($t0)
    nop
    andi       $v0, $v1, 0xff
    sll        $v0, $v0, 3
    addu       $t9, $s0, $v0
    andi       $v0, $v1, 0xff00
    srl        $v0, $v0, 5
    addu       $t3, $s0, $v0
    srl        $v0, $v1, 13
    andi       $v0, $v0, 0x7f8
    addu       $t2, $s0, $v0
    srl        $v1, $v1, 24
    sll        $v1, $v1, 3
    addu       $t1, $s0, $v1
    lw         $v0, 0($t9)
    lw         $v1, 0($t3)
    lw         $a0, 0($t2)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    addiu      $a3, $a3, 1
    addiu      $t0, $t0, 20
    nclip
    lw         $s4, 0($a2)
    sw         $v0, -24($t8)
    sw         $v1, -16($t8)
    sw         $a0, -8($t8)
    and        $t6, $s4, $s6
    addiu      $t8, $t8, 36
    mfc2       $v0, $24
    nop
    bgtz       $v0, .LKawaiDrawGroup_38
     lw        $a1, 0($t1)
    j          .LKawaiDrawGroup_39
     sw        $t6, 0($a2)
.LKawaiDrawGroup_38:
    lw         $v1, 4($t9)
    sw         $a1, -36($t8)
    lw         $s5, 4($t3)
    lw         $v0, 4($t2)
    lw         $a0, 4($t1)
    addu       $v1, $v1, $s5
    addu       $v1, $v1, $v0
    addu       $v0, $v1, $a0
    bgez       $v0, .LKawaiDrawGroup_40
     nop
    addiu      $v0, $v0, 15
.LKawaiDrawGroup_40:
    sra        $v0, $v0, 4
    sll        $v0, $v0, 2
    addu       $t4, $v0, $s2
    lw         $t5, 0($t4)
    nop
    and        $v0, $t5, $s3
    or         $v1, $t6, $v0
    sw         $v1, 0($a2)
    and        $a0, $a2, $s3
    and        $v1, $t5, $s6
    or         $v1, $v1, $a0
    sw         $v1, 0($t4)
.LKawaiDrawGroup_39:
    sltu       $v0, $a3, $s1
    bne        $v0, $zero, .LKawaiDrawGroup_41
     addiu     $a2, $a2, 36
.LKawaiDrawGroup_37:
    lw         $fp, 104($sp)
    lw         $s7, 100($sp)
    lw         $s6, 96($sp)
    lw         $s5, 92($sp)
    lw         $s4, 88($sp)
    lw         $s3, 84($sp)
    lw         $s2, 80($sp)
    lw         $s1, 76($sp)
    lw         $s0, 72($sp)
    addiu      $sp, $sp, 112
    jr         $ra
     nop
endlabel KawaiDrawGroup

# Build the bone matrices from the parent transform, animation and frame.
glabel KawaiBuildBoneMatrices
    addiu      $sp, $sp, -112
    sw         $s7, 100($sp)
    addu       $s7, $a0, $zero
    addu       $t3, $a2, $zero
    addu       $t0, $a3, $zero
    sw         $fp, 104($sp)
    sw         $s6, 96($sp)
    sw         $s5, 92($sp)
    sw         $s4, 88($sp)
    sw         $s3, 84($sp)
    sw         $s2, 80($sp)
    sw         $s1, 76($sp)
    sw         $s0, 72($sp)
    lbu        $v0, 0($s7)
    nop
    beq        $v0, $zero, .LKawaiBuildBoneMatrices_1
     nop
    addu       $t4, $a1, $zero
    lw         $t5, 0($t4)
    lw         $t6, 4($t4)
    ctc2       $t5, $0
    ctc2       $t6, $1
    lw         $t5, 8($t4)
    lw         $t6, 12($t4)
    lw         $t7, 16($t4)
    ctc2       $t5, $2
    ctc2       $t6, $3
    ctc2       $t7, $4
    addu       $t4, $a1, $zero
    lw         $t5, 20($t4)
    lw         $t6, 24($t4)
    ctc2       $t5, $5
    lw         $t7, 28($t4)
    ctc2       $t6, $6
    ctc2       $t7, $7
    lui        $fp, 0x1f80
    lw         $v0, 0($fp)
    lui        $t9, %hi(g_KawaiSinCos)
    addiu      $t9, $t9, %lo(g_KawaiSinCos)
    andi       $v0, $v0, 0x2
    beq        $v0, $zero, .LKawaiBuildBoneMatrices_2
     ori       $fp, $fp, 0x20
    lhu        $t6, 12($s7)
    lhu        $t5, 8($s7)
    sll        $t6, $t6, 16
    or         $t5, $t5, $t6
    mtc2       $t5, $0
    lwc2       $1, 16($s7)
    nop
    nop
    rtv0tr
    lw         $t4, 4($s7)
    nop
    sll        $v0, $t4, 16
    srl        $v0, $v0, 24
    swc2       $9, 20($fp)
    swc2       $10, 24($fp)
    swc2       $11, 28($fp)
    sll        $v0, $v0, 2
    sll        $v1, $t4, 8
    srl        $v1, $v1, 24
    addu       $v0, $v0, $t9
    sll        $v1, $v1, 2
    addu       $v1, $v1, $t9
    lw         $t1, 0($v0)
    srl        $v0, $t4, 24
    lw         $a2, 0($v1)
    sll        $v0, $v0, 2
    addu       $v0, $v0, $t9
    lw         $a1, 0($v0)
    srl        $v0, $t1, 16
    addu       $s0, $v0, $zero
    addu       $t2, $t1, $zero
    srl        $a3, $a2, 16
    addu       $v1, $a2, $zero
    sra        $v0, $t1, 16
    subu       $v0, $zero, $v0
    srl        $s2, $a1, 16
    addu       $s1, $a1, $zero
    mtc2       $v0, $8
    andi       $v1, $v1, 0xffff
    mtc2       $v1, $9
    andi       $a3, $a3, 0xffff
    mtc2       $a3, $10
    ori        $s4, $zero, 0x1f80
    sll        $s4, $s4, 16
    gpf12
    mfc2       $t5, $25
    nop
    andi       $t5, $t5, 0xffff
    mtc2       $t5, $9
    andi       $t6, $t2, 0xffff
    mtc2       $t6, $10
    mfc2       $t7, $26
    nop
    andi       $t7, $t7, 0xffff
    mtc2       $t7, $11
    ori        $s4, $s4, 0x22
    nop
    rtir12
    mfc2       $t5, $9
    mfc2       $t6, $10
    mfc2       $t7, $11
    mtc2       $t2, $8
    mtc2       $v1, $9
    mtc2       $a3, $10
    sh         $t5, 0($s4)
    sh         $t6, 6($s4)
    gpf12
    sh         $t7, 12($s4)
    mfc2       $t1, $25
    nop
    andi       $t1, $t1, 0xffff
    mfc2       $t2, $26
    nop
    andi       $t2, $t2, 0xffff
    mtc2       $s1, $8
    mtc2       $t1, $9
    mtc2       $s0, $10
    mtc2       $t2, $11
    subu       $a0, $zero, $a2
    andi       $t7, $a0, 0xffff
    gpf0
    mtc2       $s2, $8
    mtc2       $a3, $9
    mtc2       $zero, $10
    mtc2       $t7, $11
    nop
    nop
    gpl0
    mfc2       $t5, $25
    mfc2       $t6, $26
    mfc2       $t7, $27
    sra        $t5, $t5, 12
    andi       $t5, $t5, 0xffff
    mtc2       $t5, $9
    sra        $t6, $t6, 12
    andi       $t6, $t6, 0xffff
    mtc2       $t6, $10
    sra        $t7, $t7, 12
    andi       $t7, $t7, 0xffff
    mtc2       $t7, $11
    nop
    nop
    rtir12
    mfc2       $t5, $9
    mfc2       $t6, $10
    mfc2       $t7, $11
    mtc2       $s2, $8
    mtc2       $t1, $9
    mtc2       $s0, $10
    mtc2       $t2, $11
    sh         $t5, 0($fp)
    sh         $t6, 6($fp)
    gpf0
    sh         $t7, 12($fp)
    sll        $v0, $a1, 16
    sra        $v0, $v0, 16
    subu       $v0, $zero, $v0
    mtc2       $v0, $8
    mtc2       $a3, $9
    mtc2       $zero, $10
    andi       $t7, $a0, 0xffff
    mtc2       $t7, $11
    nop
    nop
    gpl0
    mfc2       $t5, $25
    mfc2       $t6, $26
    mfc2       $t7, $27
    sra        $t5, $t5, 12
    andi       $t5, $t5, 0xffff
    mtc2       $t5, $9
    sra        $t6, $t6, 12
    andi       $t6, $t6, 0xffff
    mtc2       $t6, $10
    sra        $t7, $t7, 12
    andi       $t7, $t7, 0xffff
    mtc2       $t7, $11
    nop
    nop
    rtir12
    mfc2       $t5, $9
    mfc2       $t6, $10
    mfc2       $t7, $11
    sh         $t5, 4($fp)
    sh         $t6, 10($fp)
    sh         $t7, 16($fp)
    j          .LKawaiBuildBoneMatrices_3
     nop
.LKawaiBuildBoneMatrices_2:
    lw         $v0, 0($a1)
    lw         $a0, 4($a1)
    sw         $v0, 0($fp)
    sw         $a0, 4($fp)
    lw         $v0, 8($a1)
    lw         $a0, 12($a1)
    sw         $v0, 8($fp)
    sw         $a0, 12($fp)
    lw         $v0, 16($a1)
    lw         $a0, 20($a1)
    sw         $v0, 16($fp)
    sw         $a0, 20($fp)
    lw         $v0, 24($a1)
    lw         $a0, 28($a1)
    sw         $v0, 24($fp)
    sw         $a0, 28($fp)
.LKawaiBuildBoneMatrices_3:
    lhu        $a0, 26($s7)
    lw         $v0, 28($s7)
    addu       $s3, $zero, $zero
    addu       $a0, $a0, $v0
    sll        $v0, $t3, 4
    addu       $a0, $a0, $v0
    lw         $a1, 12($a0)
    lhu        $v0, 6($a0)
    sll        $v1, $t0, 1
    addu       $v0, $v0, $a1
    addu       $v0, $v0, $v1
    sw         $v0, -20($fp)
    lw         $v1, 8($a0)
    nop
    srl        $v0, $v1, 16
    andi       $v1, $v1, 0xffff
    addu       $v1, $v1, $a1
    addu       $v0, $v0, $a1
    addu       $t8, $v0, $t0
    sw         $v1, -16($fp)
    lbu        $s4, 2($s7)
    lhu        $s6, 0($a0)
    beq        $s4, $zero, .LKawaiBuildBoneMatrices_1
     addiu     $a2, $a1, 4
    addu       $s5, $a2, $zero
# Each bone uses its parent matrix or the root transform from scratchpad.
.LKawaiBuildBoneMatrices_26:
    sll        $v0, $s3, 2
    lw         $v1, 28($s7)
    sll        $t1, $s3, 5
    addu       $a2, $v0, $v1
    addiu      $v1, $t1, 32
    lw         $t4, 0($a2)
    addu       $t0, $fp, $v1
    sll        $v0, $t4, 8
    sra        $v0, $v0, 24
    sra        $v1, $t4, 24
    sll        $v0, $v0, 5
    addiu      $v0, $v0, 32
    beq        $v1, $zero, .LKawaiBuildBoneMatrices_4
     addu      $t2, $fp, $v0
    lw         $v0, 32($s7)
    j          .LKawaiBuildBoneMatrices_5
     addu      $t3, $t1, $v0
.LKawaiBuildBoneMatrices_4:
    addu       $t3, $zero, $zero
.LKawaiBuildBoneMatrices_5:
    sll        $v0, $t4, 16
    sra        $v0, $v0, 16
    sw         $v0, 28($t0)
    lw         $t5, 0($t2)
    lw         $t6, 4($t2)
    ctc2       $t5, $0
    ctc2       $t6, $1
    lw         $t5, 8($t2)
    lw         $t6, 12($t2)
    lw         $t7, 16($t2)
    ctc2       $t5, $2
    ctc2       $t6, $3
    ctc2       $t7, $4
    lw         $t5, 20($t2)
    lw         $t6, 24($t2)
    ctc2       $t5, $5
    lw         $t7, 28($t2)
    ctc2       $t6, $6
    ctc2       $t7, $7
    lw         $a0, 0($s5)
    nop
    sll        $a2, $a0, 16
    srl        $a2, $a2, 24
    sll        $v1, $a0, 8
    srl        $v1, $v1, 24
    srl        $t2, $a0, 24
    andi       $v0, $v1, 0xff
    mtc2       $s6, $8
    mtc2       $a2, $9
    mtc2       $v0, $10
    mtc2       $t2, $11
    nop
    nop
    gpf0
    andi       $v0, $a0, 0x1
    beq        $v0, $zero, .LKawaiBuildBoneMatrices_6
     andi      $v0, $a0, 0x2
    mfc2       $v0, $25
    nop
    addu       $v0, $t8, $v0
    lbu        $a2, 0($v0)
    andi       $v0, $a0, 0x2
.LKawaiBuildBoneMatrices_6:
    beq        $v0, $zero, .LKawaiBuildBoneMatrices_7
     andi      $v0, $a0, 0x4
    mfc2       $v0, $26
    nop
    addu       $v0, $t8, $v0
    lbu        $v1, 0($v0)
    andi       $v0, $a0, 0x4
.LKawaiBuildBoneMatrices_7:
    beq        $v0, $zero, .LKawaiBuildBoneMatrices_8
     sll       $v0, $a2, 2
    mfc2       $v0, $27
    nop
    addu       $v0, $t8, $v0
    lbu        $t2, 0($v0)
    sll        $v0, $a2, 2
.LKawaiBuildBoneMatrices_8:
    addu       $v0, $v0, $t9
    lw         $t1, 0($v0)
    sll        $v0, $v1, 2
    addu       $v0, $v0, $t9
    lw         $a2, 0($v0)
    sll        $v0, $t2, 2
    addu       $v0, $v0, $t9
    lw         $a1, 0($v0)
    srl        $s0, $t1, 16
    addu       $t2, $t1, $zero
    srl        $a3, $a2, 16
    addu       $v1, $a2, $zero
    srl        $s2, $a1, 16
    mtc2       $s0, $8
    andi       $t5, $v1, 0xffff
    mtc2       $t5, $9
    mtc2       $a3, $10
    addu       $s1, $a1, $zero
    subu       $v0, $zero, $t1
    gpf12
    mfc2       $t5, $25
    nop
    andi       $t5, $t5, 0xffff
    mtc2       $t5, $9
    andi       $t6, $v0, 0xffff
    mtc2       $t6, $10
    mfc2       $t7, $26
    nop
    andi       $t7, $t7, 0xffff
    mtc2       $t7, $11
    nop
    nop
    rtir12
    sw         $zero, 20($t0)
    sw         $zero, 24($t0)
    mfc2       $t5, $9
    mfc2       $t6, $10
    mfc2       $t7, $11
    mtc2       $t2, $8
    andi       $t4, $v1, 0xffff
    mtc2       $t4, $9
    mtc2       $a3, $10
    sh         $t5, 4($t0)
    sh         $t6, 10($t0)
    gpf12
    beq        $t3, $zero, .LKawaiBuildBoneMatrices_9
     sh        $t7, 16($t0)
    sh         $t5, 4($t3)
.LKawaiBuildBoneMatrices_9:
    mfc2       $t1, $25
    nop
    andi       $t1, $t1, 0xffff
    mfc2       $t2, $26
    nop
    andi       $t2, $t2, 0xffff
    mtc2       $s1, $8
    mtc2       $t1, $9
    mtc2       $s0, $10
    mtc2       $t2, $11
    nop
    nop
    gpf0
    beq        $t3, $zero, .LKawaiBuildBoneMatrices_10
     nop
    nop
    sh         $t6, 10($t3)
.LKawaiBuildBoneMatrices_10:
    mtc2       $s2, $8
    mtc2       $a3, $9
    mtc2       $zero, $10
    subu       $v0, $zero, $a2
    andi       $v0, $v0, 0xffff
    mtc2       $v0, $11
    nop
    nop
    gpl0
    beq        $t3, $zero, .LKawaiBuildBoneMatrices_11
     nop
    nop
    sh         $t7, 16($t3)
.LKawaiBuildBoneMatrices_11:
    mfc2       $t5, $25
    nop
    sra        $t5, $t5, 12
    andi       $t5, $t5, 0xffff
    mtc2       $t5, $9
    mfc2       $t6, $26
    nop
    sra        $t6, $t6, 12
    andi       $t6, $t6, 0xffff
    mtc2       $t6, $10
    mfc2       $t7, $27
    nop
    sra        $t7, $t7, 12
    andi       $t7, $t7, 0xffff
    mtc2       $t7, $11
    nop
    nop
    rtir12
    mfc2       $t5, $9
    mfc2       $t6, $10
    mfc2       $t7, $11
    mtc2       $s2, $8
    mtc2       $t1, $9
    mtc2       $s0, $10
    mtc2       $t2, $11
    sh         $t5, 0($t0)
    sh         $t6, 6($t0)
    gpf0
    sh         $t7, 12($t0)
    beq        $t3, $zero, .LKawaiBuildBoneMatrices_12
     nop
    nop
    sh         $t5, 0($t3)
.LKawaiBuildBoneMatrices_12:
    mtc2       $s1, $8
    sll        $a3, $a3, 16
    sra        $a3, $a3, 16
    sub        $v0, $zero, $a3
    andi       $v0, $v0, 0xffff
    mtc2       $v0, $9
    mtc2       $zero, $10
    andi       $t4, $v1, 0xffff
    mtc2       $t4, $11
    nop
    nop
    gpl0
    beq        $t3, $zero, .LKawaiBuildBoneMatrices_13
     addiu     $v1, $t0, 2
    sh         $t6, 6($t3)
.LKawaiBuildBoneMatrices_13:
    mfc2       $t5, $25
    nop
    sra        $t5, $t5, 12
    andi       $t5, $t5, 0xffff
    mtc2       $t5, $9
    mfc2       $t6, $26
    nop
    sra        $t6, $t6, 12
    andi       $t6, $t6, 0xffff
    mtc2       $t6, $10
    mfc2       $t4, $27
    nop
    sra        $t4, $t4, 12
    andi       $t4, $t4, 0xffff
    mtc2       $t4, $11
    nop
    nop
    rtir12
    beq        $t3, $zero, .LKawaiBuildBoneMatrices_14
     nop
    nop
    sh         $t7, 12($t3)
.LKawaiBuildBoneMatrices_14:
    mfc2       $t5, $9
    mfc2       $t6, $10
    mfc2       $t7, $11
    lw         $v0, -32($fp)
    nop
    andi       $v0, $v0, 0x1
    beq        $v0, $zero, .LKawaiBuildBoneMatrices_15
     andi      $v0, $a0, 0x40
    mtc2       $s6, $8
    lw         $a2, 4($s5)
    lui        $t4, 0xff
    beq        $v0, $zero, .LKawaiBuildBoneMatrices_16
     and       $v1, $a2, $t4
    srl        $v0, $v1, 16
    mtc2       $v0, $9
    lw         $v1, 28($t0)
    nop
    gpf0
    lw         $t4, -20($fp)
    mfc2       $v0, $25
    j          .LKawaiBuildBoneMatrices_17
     sll       $v0, $v0, 1
.LKawaiBuildBoneMatrices_16:
    beq        $v1, $t4, .LKawaiBuildBoneMatrices_18
     srl       $v0, $v1, 15
    lw         $t4, -16($fp)
    lw         $v1, 28($t0)
.LKawaiBuildBoneMatrices_17:
    addu       $v0, $v0, $t4
    lh         $v0, 0($v0)
    nop
    addu       $v0, $v0, $v1
    sw         $v0, 28($t0)
.LKawaiBuildBoneMatrices_18:
    andi       $v0, $a0, 0x10
    beq        $v0, $zero, .LKawaiBuildBoneMatrices_19
     andi      $v1, $a2, 0xff
    mtc2       $v1, $9
    lw         $t4, -20($fp)
    nop
    gpf0
    mfc2       $v0, $25
    j          .LKawaiBuildBoneMatrices_20
     sll       $v0, $v0, 1
.LKawaiBuildBoneMatrices_19:
    ori        $v0, $zero, 0xff
    beq        $v1, $v0, .LKawaiBuildBoneMatrices_21
     sll       $v0, $v1, 1
    lw         $t4, -16($fp)
.LKawaiBuildBoneMatrices_20:
    nop
    addu       $v0, $v0, $t4
    lh         $v0, 0($v0)
    nop
    sw         $v0, 20($t0)
.LKawaiBuildBoneMatrices_21:
    andi       $v0, $a0, 0x20
    beq        $v0, $zero, .LKawaiBuildBoneMatrices_22
     andi      $v1, $a2, 0xff00
    srl        $v0, $v1, 8
    mtc2       $v0, $9
    lw         $t4, -20($fp)
    nop
    gpf0
    mfc2       $v0, $25
    j          .LKawaiBuildBoneMatrices_23
     sll       $v0, $v0, 1
.LKawaiBuildBoneMatrices_22:
    ori        $v0, $zero, 0xff00
    beq        $v1, $v0, .LKawaiBuildBoneMatrices_15
     srl       $v0, $v1, 7
    lw         $t4, -16($fp)
.LKawaiBuildBoneMatrices_23:
    nop
    addu       $v0, $v0, $t4
    lh         $v0, 0($v0)
    nop
    sw         $v0, 24($t0)
.LKawaiBuildBoneMatrices_15:
    lhu        $t4, 24($t0)
    lhu        $v1, 20($t0)
    sll        $t4, $t4, 16
    or         $v1, $v1, $t4
    mtc2       $v1, $0
    lwc2       $1, 28($t0)
    sh         $t5, 2($t0)
    sh         $t6, 8($t0)
    rtv0tr
    sh         $t7, 14($t0)
    beq        $t3, $zero, .LKawaiBuildBoneMatrices_24
     nop
    nop
    sh         $t5, 2($t3)
    sh         $t6, 8($t3)
    sh         $t7, 14($t3)
.LKawaiBuildBoneMatrices_24:
    swc2       $9, 20($t0)
    swc2       $10, 24($t0)
    swc2       $11, 28($t0)
    beq        $t3, $zero, .LKawaiBuildBoneMatrices_25
     addiu     $s3, $s3, 1
    swc2       $9, 20($t3)
    swc2       $10, 24($t3)
    swc2       $11, 28($t3)
.LKawaiBuildBoneMatrices_25:
    slt        $v0, $s3, $s4
    bne        $v0, $zero, .LKawaiBuildBoneMatrices_26
     addiu     $s5, $s5, 8
.LKawaiBuildBoneMatrices_1:
    lw         $fp, 104($sp)
    lw         $s7, 100($sp)
    lw         $s6, 96($sp)
    lw         $s5, 92($sp)
    lw         $s4, 88($sp)
    lw         $s3, 84($sp)
    lw         $s2, 80($sp)
    lw         $s1, 76($sp)
    lw         $s0, 72($sp)
    addiu      $sp, $sp, 112
    jr         $ra
     nop
endlabel KawaiBuildBoneMatrices
