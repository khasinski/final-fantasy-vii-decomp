# Drawing of the field models and the matrices of their bones
.include "macro.inc"

.set noat
.set noreorder

.section .text, "ax"

glabel FieldModelPrepareRender
    addiu      $sp, $sp, -0x3C
    sw         $s2, 0x20($sp)
    addu       $s2, $a0, $zero
    sw         $ra, 0x38($sp)
    sw         $s7, 0x34($sp)
    sw         $s6, 0x30($sp)
    sw         $s5, 0x2C($sp)
    sw         $s4, 0x28($sp)
    sw         $s3, 0x24($sp)
    sw         $s1, 0x1C($sp)
    sw         $s0, 0x18($sp)
    lw         $s5, 0x0($s2)
    nop
    andi       $v0, $s5, 0xFF
    beqz       $v0, .LFieldModelPrepareRender_5
     nop
    lhu        $v0, 0x18($s2)
    lw         $v1, 0x1C($s2)
    nop
    addu       $a0, $v0, $v1
    srl        $v0, $s5, 24
    lw         $s1, 0x20($s2)
    beqz       $v0, .LFieldModelPrepareRender_5
     addu      $s3, $zero, $zero
    lui        $s4, 0x1F80
    addu       $s0, $a0, $zero
.LFieldModelPrepareRender_1:
    lw         $s6, 0x0($s0)
    nop
    andi       $v0, $s6, 0xFF
    beqz       $v0, .LFieldModelPrepareRender_4
     addiu     $v0, $zero, -0x1
    sll        $v1, $s5, 16
    sra        $v1, $v1, 24
    beq        $v1, $v0, .LFieldModelPrepareRender_2
     nop
    lw         $t5, 0x0($s1)
    lw         $t6, 0x4($s1)
    ctc2       $t5, $0
    ctc2       $t6, $1
    lw         $t5, 0x8($s1)
    lw         $t6, 0xC($s1)
    lw         $t7, 0x10($s1)
    ctc2       $t5, $2
    ctc2       $t6, $3
    ctc2       $t7, $4
    lw         $t5, 0x14($s1)
    lw         $t6, 0x18($s1)
    ctc2       $t5, $5
    lw         $t7, 0x1C($s1)
    ctc2       $t6, $6
    ctc2       $t7, $7
    sll        $v0, $s6, 16
    srl        $v0, $v0, 19
    addu       $t4, $s1, $v0
    lhu        $t5, 0x0($t4)
    lhu        $t6, 0x6($t4)
    lhu        $t7, 0xC($t4)
    mtc2       $t5, $9
    mtc2       $t6, $10
    mtc2       $t7, $11
    nop
    nop
    mvmva      1, 0, 3, 3, 0
    mfc2       $v0, $9
    mfc2       $a1, $10
    mfc2       $s7, $11
    lhu        $t5, 0x2($t4)
    lhu        $t6, 0x8($t4)
    lhu        $t7, 0xE($t4)
    mtc2       $t5, $9
    mtc2       $t6, $10
    mtc2       $t7, $11
    nop
    nop
    mvmva      1, 0, 3, 3, 0
    sh         $v0, 0x0($s4)
    sh         $a1, 0x6($s4)
    sh         $s7, 0xC($s4)
    mfc2       $v0, $9
    mfc2       $a1, $10
    mfc2       $s7, $11
    lhu        $t5, 0x4($t4)
    lhu        $t6, 0xA($t4)
    lhu        $t7, 0x10($t4)
    mtc2       $t5, $9
    mtc2       $t6, $10
    mtc2       $t7, $11
    nop
    nop
    mvmva      1, 0, 3, 3, 0
    sh         $v0, 0x2($s4)
    sh         $a1, 0x8($s4)
    sh         $s7, 0xE($s4)
    mfc2       $v0, $9
    mfc2       $a1, $10
    mfc2       $s7, $11
    lhu        $t6, 0x18($t4)
    lhu        $t5, 0x14($t4)
    sll        $t6, $t6, 16
    or         $t5, $t5, $t6
    mtc2       $t5, $0
    lwc2       $1, 0x1C($t4)
    nop
    nop
    mvmva      1, 0, 0, 0, 0
    sh         $v0, 0x4($s4)
    sh         $a1, 0xA($s4)
    sh         $s7, 0x10($s4)
    swc2       $9, 0x14($s4)
    swc2       $10, 0x18($s4)
    swc2       $11, 0x1C($s4)
    lw         $t5, 0x0($s4)
    lw         $t6, 0x4($s4)
    ctc2       $t5, $0
    ctc2       $t6, $1
    lw         $t5, 0x8($s4)
    lw         $t6, 0xC($s4)
    lw         $t7, 0x10($s4)
    ctc2       $t5, $2
    ctc2       $t6, $3
    ctc2       $t7, $4
    lw         $t5, 0x14($s4)
    lw         $t6, 0x18($s4)
    ctc2       $t5, $5
    lw         $t7, 0x1C($s4)
    ctc2       $t6, $6
    ctc2       $t7, $7
    j          .LFieldModelPrepareRender_3
     nop
.LFieldModelPrepareRender_2:
    andi       $v0, $s6, 0xFF00
    sll        $v0, $v0, 16
    srl        $v0, $v0, 19
    addu       $v0, $s1, $v0
    lw         $t5, 0x0($v0)
    lw         $t6, 0x4($v0)
    ctc2       $t5, $0
    ctc2       $t6, $1
    lw         $t5, 0x8($v0)
    lw         $t6, 0xC($v0)
    lw         $t7, 0x10($v0)
    ctc2       $t5, $2
    ctc2       $t6, $3
    ctc2       $t7, $4
    lw         $t5, 0x14($v0)
    lw         $t6, 0x18($v0)
    ctc2       $t5, $5
    lw         $t7, 0x1C($v0)
    ctc2       $t6, $6
    ctc2       $t7, $7
.LFieldModelPrepareRender_3:
    jal        FieldModelAddToRender
     addu      $a0, $s0, $zero
.LFieldModelPrepareRender_4:
    srl        $v0, $s5, 24
    addiu      $s3, $s3, 0x1
    sltu       $v0, $s3, $v0
    bnez       $v0, .LFieldModelPrepareRender_1
     addiu     $s0, $s0, 0x20
.LFieldModelPrepareRender_5:
    lw         $ra, 0x38($sp)
    lw         $s7, 0x34($sp)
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
endlabel FieldModelPrepareRender

glabel FieldModelAddToRender
    addiu      $sp, $sp, -0x70
    sw         $s7, 0x64($sp)
    addu       $s7, $a0, $zero
    lui        $v1, 0xAAAA
    sw         $fp, 0x68($sp)
    sw         $s6, 0x60($sp)
    sw         $s5, 0x5C($sp)
    sw         $s4, 0x58($sp)
    sw         $s3, 0x54($sp)
    sw         $s2, 0x50($sp)
    sw         $s1, 0x4C($sp)
    sw         $s0, 0x48($sp)
    lbu        $a2, 0x2($s7)
    ori        $v1, $v1, 0xAAAB
    multu      $a2, $v1
    lui        $s0, 0x1F80
    ori        $s0, $s0, 0x8
    addu       $a3, $zero, $zero
    lw         $v0, 0x18($s7)
    lui        $s2, %hi(g_FieldCurrentRenderData)
    lw         $s2, %lo(g_FieldCurrentRenderData)($s2)
    addiu      $t0, $v0, 0x4
    mfhi       $v0
    lui        $a1, 0x1F80
    ori        $a1, $a1, 0x8
    srl        $v0, $v0, 1
    andi       $s1, $v0, 0xFF
    beqz       $s1, .LFieldModelAddToRender_2
     nop
.LFieldModelAddToRender_1:
    lwc2       $0, 0x0($t0)
    lwc2       $1, 0x4($t0)
    lwc2       $2, 0x8($t0)
    lwc2       $3, 0xC($t0)
    lwc2       $4, 0x10($t0)
    lwc2       $5, 0x14($t0)
    nop
    nop
    rtpt
    addiu      $t0, $t0, 0x18
    addiu      $a3, $a3, 0x1
    swc2       $12, 0x0($a1)
    swc2       $13, 0x8($a1)
    swc2       $14, 0x10($a1)
    swc2       $17, 0x4($a1)
    swc2       $18, 0xC($a1)
    swc2       $19, 0x14($a1)
    sltu       $v0, $a3, $s1
    bnez       $v0, .LFieldModelAddToRender_1
     addiu     $a1, $a1, 0x18
.LFieldModelAddToRender_2:
    sll        $v1, $s1, 1
    addu       $a3, $v1, $s1
    sltu       $v0, $a3, $a2
    beqz       $v0, .LFieldModelAddToRender_4
     sll       $v0, $a3, 3
.LFieldModelAddToRender_3:
    lwc2       $0, 0x0($t0)
    lwc2       $1, 0x4($t0)
    nop
    nop
    rtps
    addiu      $t0, $t0, 0x8
    addiu      $a3, $a3, 0x1
    swc2       $14, 0x0($a1)
    swc2       $19, 0x4($a1)
    sltu       $v0, $a3, $a2
    bnez       $v0, .LFieldModelAddToRender_3
     addiu     $a1, $a1, 0x8
.LFieldModelAddToRender_4:
    lui        $v0, %hi(g_FieldPrimitiveBufferIndex)
    lbu        $v0, %lo(g_FieldPrimitiveBufferIndex)($v0)
    lw         $a2, 0x1C($s7)
    beqz       $v0, .LFieldModelAddToRender_5
     addu      $a3, $zero, $zero
    lhu        $v0, 0x16($s7)
    nop
    addu       $a2, $a2, $v0
.LFieldModelAddToRender_5:
    lw         $fp, 0x4($s7)
    lui        $s6, 0xFF00
    lui        $s3, 0xFF
    ori        $s3, $s3, 0xFFFF
    andi       $s1, $fp, 0xFF
    beqz       $s1, .LFieldModelAddToRender_10
     andi      $v0, $fp, 0xFF00
    addiu      $t8, $a2, 0x2C
.LFieldModelAddToRender_6:
    lw         $v1, 0x0($t0)
    nop
    andi       $v0, $v1, 0xFF
    sll        $v0, $v0, 3
    addu       $t9, $s0, $v0
    andi       $v0, $v1, 0xFF00
    srl        $v0, $v0, 5
    addu       $t3, $s0, $v0
    srl        $v0, $v1, 13
    andi       $v0, $v0, 0x7F8
    addu       $t2, $s0, $v0
    srl        $v1, $v1, 24
    sll        $v1, $v1, 3
    addu       $t1, $s0, $v1
    lw         $v0, 0x0($t9)
    lw         $v1, 0x0($t3)
    lw         $a0, 0x0($t2)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    addiu      $a3, $a3, 0x1
    addiu      $t0, $t0, 0x18
    nclip
    lw         $s4, 0x0($a2)
    sw         $v0, -0x24($t8)
    sw         $v1, -0x18($t8)
    sw         $a0, -0xC($t8)
    and        $t6, $s4, $s6
    addiu      $t8, $t8, 0x34
    mfc2       $v0, $24
    nop
    bgtz       $v0, .LFieldModelAddToRender_7
     lw        $a1, 0x0($t1)
    j          .LFieldModelAddToRender_9
     sw        $t6, 0x0($a2)
.LFieldModelAddToRender_7:
    lw         $v1, 0x4($t9)
    sw         $a1, -0x34($t8)
    lw         $s5, 0x4($t3)
    lw         $v0, 0x4($t2)
    lw         $a0, 0x4($t1)
    addu       $v1, $v1, $s5
    addu       $v1, $v1, $v0
    addu       $v0, $v1, $a0
    bgez       $v0, .LFieldModelAddToRender_8
     nop
    addiu      $v0, $v0, 0xF
.LFieldModelAddToRender_8:
    sra        $v0, $v0, 4
    sll        $v0, $v0, 2
    addu       $t4, $v0, $s2
    lw         $t5, 0x0($t4)
    nop
    and        $v0, $t5, $s3
    or         $v1, $t6, $v0
    sw         $v1, 0x0($a2)
    and        $a0, $a2, $s3
    and        $v1, $t5, $s6
    or         $v1, $v1, $a0
    sw         $v1, 0x0($t4)
.LFieldModelAddToRender_9:
    sltu       $v0, $a3, $s1
    bnez       $v0, .LFieldModelAddToRender_6
     addiu     $a2, $a2, 0x34
    andi       $v0, $fp, 0xFF00
.LFieldModelAddToRender_10:
    srl        $s1, $v0, 8
    beqz       $s1, .LFieldModelAddToRender_14
     addu      $a3, $zero, $zero
    addiu      $t8, $a2, 0x20
    lw         $t6, 0x0($t0)
.LFieldModelAddToRender_11:
    nop
    andi       $v0, $t6, 0xFF
    sll        $v0, $v0, 3
    addu       $t3, $s0, $v0
    andi       $v0, $t6, 0xFF00
    srl        $v0, $v0, 5
    addu       $t2, $s0, $v0
    srl        $v1, $t6, 13
    andi       $v1, $v1, 0x7F8
    addu       $a1, $s0, $v1
    lw         $v0, 0x0($t3)
    lw         $v1, 0x0($t2)
    lw         $a0, 0x0($a1)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    addiu      $a3, $a3, 0x1
    addiu      $t0, $t0, 0x14
    nclip
    lw         $s4, 0x0($a2)
    sw         $v0, -0x18($t8)
    sw         $v1, -0xC($t8)
    sw         $a0, 0x0($t8)
    addiu      $t8, $t8, 0x28
    mfc2       $v0, $24
    nop
    bgtz       $v0, .LFieldModelAddToRender_12
     nop
    and        $v0, $s4, $s6
    sw         $v0, 0x0($a2)
    j          .LFieldModelAddToRender_13
     lw        $t6, 0x0($t0)
.LFieldModelAddToRender_12:
    lwc2       $17, 0x4($t3)
    lwc2       $18, 0x4($t2)
    lwc2       $19, 0x4($a1)
    nop
    nop
    avsz3
    lw         $t6, 0x0($t0)
    and        $v1, $s4, $s6
    and        $s5, $a2, $s3
    mfc2       $v0, $7
    nop
    sll        $v0, $v0, 2
    addu       $t4, $v0, $s2
    lw         $t5, 0x0($t4)
    nop
    and        $v0, $t5, $s3
    or         $v1, $v1, $v0
    sw         $v1, 0x0($a2)
    and        $v0, $t5, $s6
    or         $v0, $v0, $s5
    sw         $v0, 0x0($t4)
.LFieldModelAddToRender_13:
    sltu       $v0, $a3, $s1
    bnez       $v0, .LFieldModelAddToRender_11
     addiu     $a2, $a2, 0x28
.LFieldModelAddToRender_14:
    srl        $v0, $fp, 16
    andi       $s1, $v0, 0xFF
    beqz       $s1, .LFieldModelAddToRender_19
     addu      $a3, $zero, $zero
    addiu      $t8, $a2, 0x20
.LFieldModelAddToRender_15:
    lw         $v1, 0x0($t0)
    nop
    andi       $v0, $v1, 0xFF
    sll        $v0, $v0, 3
    addu       $t9, $s0, $v0
    andi       $v0, $v1, 0xFF00
    srl        $v0, $v0, 5
    addu       $t3, $s0, $v0
    srl        $v0, $v1, 13
    andi       $v0, $v0, 0x7F8
    addu       $t2, $s0, $v0
    srl        $v1, $v1, 24
    sll        $v1, $v1, 3
    addu       $t1, $s0, $v1
    lw         $v0, 0x0($t9)
    lw         $v1, 0x0($t3)
    lw         $a0, 0x0($t2)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    addiu      $a3, $a3, 0x1
    addiu      $t0, $t0, 0xC
    nclip
    lw         $s4, 0x0($a2)
    sw         $v0, -0x18($t8)
    sw         $v1, -0x10($t8)
    sw         $a0, -0x8($t8)
    and        $t6, $s4, $s6
    addiu      $t8, $t8, 0x28
    mfc2       $v0, $24
    nop
    bgtz       $v0, .LFieldModelAddToRender_16
     lw        $a1, 0x0($t1)
    j          .LFieldModelAddToRender_18
     sw        $t6, 0x0($a2)
.LFieldModelAddToRender_16:
    lw         $v1, 0x4($t9)
    sw         $a1, -0x28($t8)
    lw         $s5, 0x4($t3)
    lw         $v0, 0x4($t2)
    lw         $a0, 0x4($t1)
    addu       $v1, $v1, $s5
    addu       $v1, $v1, $v0
    addu       $v0, $v1, $a0
    bgez       $v0, .LFieldModelAddToRender_17
     nop
    addiu      $v0, $v0, 0xF
.LFieldModelAddToRender_17:
    sra        $v0, $v0, 4
    sll        $v0, $v0, 2
    addu       $t4, $v0, $s2
    lw         $t5, 0x0($t4)
    nop
    and        $v0, $t5, $s3
    or         $v1, $t6, $v0
    sw         $v1, 0x0($a2)
    and        $a0, $a2, $s3
    and        $v1, $t5, $s6
    or         $v1, $v1, $a0
    sw         $v1, 0x0($t4)
.LFieldModelAddToRender_18:
    sltu       $v0, $a3, $s1
    bnez       $v0, .LFieldModelAddToRender_15
     addiu     $a2, $a2, 0x28
.LFieldModelAddToRender_19:
    srl        $s1, $fp, 24
    beqz       $s1, .LFieldModelAddToRender_23
     addu      $a3, $zero, $zero
    addiu      $t8, $a2, 0x18
    lw         $t6, 0x0($t0)
.LFieldModelAddToRender_20:
    nop
    andi       $v0, $t6, 0xFF
    sll        $v0, $v0, 3
    addu       $t3, $s0, $v0
    andi       $v0, $t6, 0xFF00
    srl        $v0, $v0, 5
    addu       $t2, $s0, $v0
    srl        $v1, $t6, 13
    andi       $v1, $v1, 0x7F8
    addu       $a1, $s0, $v1
    lw         $v0, 0x0($t3)
    lw         $v1, 0x0($t2)
    lw         $a0, 0x0($a1)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    addiu      $a3, $a3, 0x1
    addiu      $t0, $t0, 0xC
    nclip
    lw         $s4, 0x0($a2)
    sw         $v0, -0x10($t8)
    sw         $v1, -0x8($t8)
    sw         $a0, 0x0($t8)
    addiu      $t8, $t8, 0x20
    mfc2       $v0, $24
    nop
    bgtz       $v0, .LFieldModelAddToRender_21
     nop
    and        $v0, $s4, $s6
    sw         $v0, 0x0($a2)
    j          .LFieldModelAddToRender_22
     lw        $t6, 0x0($t0)
.LFieldModelAddToRender_21:
    lwc2       $17, 0x4($t3)
    lwc2       $18, 0x4($t2)
    lwc2       $19, 0x4($a1)
    and        $v1, $s4, $s6
    and        $s5, $a2, $s3
    avsz3
    lw         $t6, 0x0($t0)
    mfc2       $v0, $7
    nop
    sll        $v0, $v0, 2
    addu       $t4, $v0, $s2
    lw         $t5, 0x0($t4)
    nop
    and        $v0, $t5, $s3
    or         $v1, $v1, $v0
    sw         $v1, 0x0($a2)
    and        $v0, $t5, $s6
    or         $v0, $v0, $s5
    sw         $v0, 0x0($t4)
.LFieldModelAddToRender_22:
    sltu       $v0, $a3, $s1
    bnez       $v0, .LFieldModelAddToRender_20
     addiu     $a2, $a2, 0x20
.LFieldModelAddToRender_23:
    lw         $fp, 0x8($s7)
    nop
    andi       $s1, $fp, 0xFF
    beqz       $s1, .LFieldModelAddToRender_27
     addu      $a3, $zero, $zero
    addiu      $t8, $a2, 0x10
    lw         $t6, 0x0($t0)
.LFieldModelAddToRender_24:
    nop
    andi       $v0, $t6, 0xFF
    sll        $v0, $v0, 3
    addu       $t3, $s0, $v0
    andi       $v0, $t6, 0xFF00
    srl        $v0, $v0, 5
    addu       $t2, $s0, $v0
    srl        $v1, $t6, 13
    andi       $v1, $v1, 0x7F8
    addu       $a1, $s0, $v1
    lw         $v0, 0x0($t3)
    lw         $v1, 0x0($t2)
    lw         $a0, 0x0($a1)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    addiu      $a3, $a3, 0x1
    addiu      $t0, $t0, 0x8
    nclip
    lw         $s4, 0x0($a2)
    sw         $v0, -0x8($t8)
    sw         $v1, -0x4($t8)
    sw         $a0, 0x0($t8)
    addiu      $t8, $t8, 0x14
    mfc2       $v0, $24
    nop
    bgtz       $v0, .LFieldModelAddToRender_25
     nop
    and        $v0, $s4, $s6
    sw         $v0, 0x0($a2)
    j          .LFieldModelAddToRender_26
     lw        $t6, 0x0($t0)
.LFieldModelAddToRender_25:
    lwc2       $17, 0x4($t3)
    lwc2       $18, 0x4($t2)
    lwc2       $19, 0x4($a1)
    and        $v1, $s4, $s6
    and        $s5, $a2, $s3
    avsz3
    lw         $t6, 0x0($t0)
    mfc2       $v0, $7
    nop
    sll        $v0, $v0, 2
    addu       $t4, $v0, $s2
    lw         $t5, 0x0($t4)
    nop
    and        $v0, $t5, $s3
    or         $v1, $v1, $v0
    sw         $v1, 0x0($a2)
    and        $v0, $t5, $s6
    or         $v0, $v0, $s5
    sw         $v0, 0x0($t4)
.LFieldModelAddToRender_26:
    sltu       $v0, $a3, $s1
    bnez       $v0, .LFieldModelAddToRender_24
     addiu     $a2, $a2, 0x14
.LFieldModelAddToRender_27:
    andi       $v0, $fp, 0xFF00
    srl        $s1, $v0, 8
    beqz       $s1, .LFieldModelAddToRender_32
     addu      $a3, $zero, $zero
    addiu      $t8, $a2, 0x14
.LFieldModelAddToRender_28:
    lw         $v1, 0x0($t0)
    nop
    andi       $v0, $v1, 0xFF
    sll        $v0, $v0, 3
    addu       $t9, $s0, $v0
    andi       $v0, $v1, 0xFF00
    srl        $v0, $v0, 5
    addu       $t3, $s0, $v0
    srl        $v0, $v1, 13
    andi       $v0, $v0, 0x7F8
    addu       $t2, $s0, $v0
    srl        $v1, $v1, 24
    sll        $v1, $v1, 3
    addu       $t1, $s0, $v1
    lw         $v0, 0x0($t9)
    lw         $v1, 0x0($t3)
    lw         $a0, 0x0($t2)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    addiu      $t0, $t0, 0x8
    addiu      $a3, $a3, 0x1
    nclip
    lw         $s4, 0x0($a2)
    sw         $v0, -0xC($t8)
    sw         $v1, -0x8($t8)
    sw         $a0, -0x4($t8)
    and        $t6, $s4, $s6
    addiu      $t8, $t8, 0x18
    mfc2       $v0, $24
    nop
    bgtz       $v0, .LFieldModelAddToRender_29
     lw        $a1, 0x0($t1)
    j          .LFieldModelAddToRender_31
     sw        $t6, 0x0($a2)
.LFieldModelAddToRender_29:
    lw         $v1, 0x4($t9)
    sw         $a1, -0x18($t8)
    lw         $s5, 0x4($t3)
    lw         $v0, 0x4($t2)
    lw         $a0, 0x4($t1)
    addu       $v1, $v1, $s5
    addu       $v1, $v1, $v0
    addu       $v0, $v1, $a0
    bgez       $v0, .LFieldModelAddToRender_30
     nop
    addiu      $v0, $v0, 0xF
.LFieldModelAddToRender_30:
    sra        $v0, $v0, 4
    sll        $v0, $v0, 2
    addu       $t4, $v0, $s2
    lw         $t5, 0x0($t4)
    nop
    and        $v0, $t5, $s3
    or         $v1, $t6, $v0
    sw         $v1, 0x0($a2)
    and        $a0, $a2, $s3
    and        $v1, $t5, $s6
    or         $v1, $v1, $a0
    sw         $v1, 0x0($t4)
.LFieldModelAddToRender_31:
    sltu       $v0, $a3, $s1
    bnez       $v0, .LFieldModelAddToRender_28
     addiu     $a2, $a2, 0x18
.LFieldModelAddToRender_32:
    srl        $v0, $fp, 16
    andi       $s1, $v0, 0xFF
    beqz       $s1, .LFieldModelAddToRender_36
     addu      $a3, $zero, $zero
    addiu      $t8, $a2, 0x18
    lw         $t6, 0x0($t0)
.LFieldModelAddToRender_33:
    nop
    andi       $v0, $t6, 0xFF
    sll        $v0, $v0, 3
    addu       $t3, $s0, $v0
    andi       $v0, $t6, 0xFF00
    srl        $v0, $v0, 5
    addu       $t2, $s0, $v0
    srl        $v1, $t6, 13
    andi       $v1, $v1, 0x7F8
    addu       $a1, $s0, $v1
    lw         $v0, 0x0($t3)
    lw         $v1, 0x0($t2)
    lw         $a0, 0x0($a1)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    addiu      $a3, $a3, 0x1
    addiu      $t0, $t0, 0x10
    nclip
    lw         $s4, 0x0($a2)
    sw         $v0, -0x10($t8)
    sw         $v1, -0x8($t8)
    sw         $a0, 0x0($t8)
    addiu      $t8, $t8, 0x1C
    mfc2       $v0, $24
    nop
    bgtz       $v0, .LFieldModelAddToRender_34
     nop
    and        $v0, $s4, $s6
    sw         $v0, 0x0($a2)
    j          .LFieldModelAddToRender_35
     lw        $t6, 0x0($t0)
.LFieldModelAddToRender_34:
    lwc2       $17, 0x4($t3)
    lwc2       $18, 0x4($t2)
    lwc2       $19, 0x4($a1)
    and        $v1, $s4, $s6
    and        $s5, $a2, $s3
    avsz3
    lw         $t6, 0x0($t0)
    mfc2       $v0, $7
    nop
    sll        $v0, $v0, 2
    addu       $t4, $v0, $s2
    lw         $a0, 0x0($t4)
    nop
    and        $v0, $a0, $s3
    or         $v1, $v1, $v0
    sw         $v1, 0x0($a2)
    and        $v0, $a0, $s6
    or         $v0, $v0, $s5
    sw         $v0, 0x0($t4)
.LFieldModelAddToRender_35:
    sltu       $v0, $a3, $s1
    bnez       $v0, .LFieldModelAddToRender_33
     addiu     $a2, $a2, 0x1C
.LFieldModelAddToRender_36:
    srl        $s1, $fp, 24
    beqz       $s1, .LFieldModelAddToRender_41
     addu      $a3, $zero, $zero
    addiu      $t8, $a2, 0x20
.LFieldModelAddToRender_37:
    lw         $v1, 0x0($t0)
    nop
    andi       $v0, $v1, 0xFF
    sll        $v0, $v0, 3
    addu       $t9, $s0, $v0
    andi       $v0, $v1, 0xFF00
    srl        $v0, $v0, 5
    addu       $t3, $s0, $v0
    srl        $v0, $v1, 13
    andi       $v0, $v0, 0x7F8
    addu       $t2, $s0, $v0
    srl        $v1, $v1, 24
    sll        $v1, $v1, 3
    addu       $t1, $s0, $v1
    lw         $v0, 0x0($t9)
    lw         $v1, 0x0($t3)
    lw         $a0, 0x0($t2)
    mtc2       $v0, $12
    mtc2       $a0, $14
    mtc2       $v1, $13
    addiu      $a3, $a3, 0x1
    addiu      $t0, $t0, 0x14
    nclip
    lw         $s4, 0x0($a2)
    sw         $v0, -0x18($t8)
    sw         $v1, -0x10($t8)
    sw         $a0, -0x8($t8)
    and        $t6, $s4, $s6
    addiu      $t8, $t8, 0x24
    mfc2       $v0, $24
    nop
    bgtz       $v0, .LFieldModelAddToRender_38
     lw        $a1, 0x0($t1)
    j          .LFieldModelAddToRender_40
     sw        $t6, 0x0($a2)
.LFieldModelAddToRender_38:
    lw         $v1, 0x4($t9)
    sw         $a1, -0x24($t8)
    lw         $s5, 0x4($t3)
    lw         $v0, 0x4($t2)
    lw         $a0, 0x4($t1)
    addu       $v1, $v1, $s5
    addu       $v1, $v1, $v0
    addu       $v0, $v1, $a0
    bgez       $v0, .LFieldModelAddToRender_39
     nop
    addiu      $v0, $v0, 0xF
.LFieldModelAddToRender_39:
    sra        $v0, $v0, 4
    sll        $v0, $v0, 2
    addu       $t4, $v0, $s2
    lw         $t5, 0x0($t4)
    nop
    and        $v0, $t5, $s3
    or         $v1, $t6, $v0
    sw         $v1, 0x0($a2)
    and        $a0, $a2, $s3
    and        $v1, $t5, $s6
    or         $v1, $v1, $a0
    sw         $v1, 0x0($t4)
.LFieldModelAddToRender_40:
    sltu       $v0, $a3, $s1
    bnez       $v0, .LFieldModelAddToRender_37
     addiu     $a2, $a2, 0x24
.LFieldModelAddToRender_41:
    lw         $fp, 0x68($sp)
    lw         $s7, 0x64($sp)
    lw         $s6, 0x60($sp)
    lw         $s5, 0x5C($sp)
    lw         $s4, 0x58($sp)
    lw         $s3, 0x54($sp)
    lw         $s2, 0x50($sp)
    lw         $s1, 0x4C($sp)
    lw         $s0, 0x48($sp)
    addiu      $sp, $sp, 0x70
    jr         $ra
     nop
endlabel FieldModelAddToRender

# Builds the bone matrices of one animation frame in the scratchpad and copies those of the bones that carry a
# part into the model.
glabel FieldModelAnimCalcMtrxs
    addiu      $sp, $sp, -0x70
    sw         $s7, 0x64($sp)
    addu       $s7, $a0, $zero
    addu       $t3, $a2, $zero
    addu       $t0, $a3, $zero
    sw         $fp, 0x68($sp)
    sw         $s6, 0x60($sp)
    sw         $s5, 0x5C($sp)
    sw         $s4, 0x58($sp)
    sw         $s3, 0x54($sp)
    sw         $s2, 0x50($sp)
    sw         $s1, 0x4C($sp)
    sw         $s0, 0x48($sp)
    lbu        $v0, 0x0($s7)
    nop
    beqz       $v0, .LFieldModelAnimCalcMtrxs_26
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
    addu       $t4, $a1, $zero
    lw         $t5, 0x14($t4)
    lw         $t6, 0x18($t4)
    ctc2       $t5, $5
    lw         $t7, 0x1C($t4)
    ctc2       $t6, $6
    ctc2       $t7, $7
    lui        $fp, 0x1F80
    lw         $v0, 0x0($fp)
    lui        $t9, %hi(g_FieldSinCosTable)
    addiu      $t9, $t9, %lo(g_FieldSinCosTable)
    andi       $v0, $v0, 0x2
    beqz       $v0, .LFieldModelAnimCalcMtrxs_1
     ori       $fp, $fp, 0x20
    lhu        $t6, 0xC($s7)
    lhu        $t5, 0x8($s7)
    sll        $t6, $t6, 16
    or         $t5, $t5, $t6
    mtc2       $t5, $0
    lwc2       $1, 0x10($s7)
    nop
    nop
    mvmva      1, 0, 0, 0, 0
    lw         $t4, 0x4($s7)
    nop
    sll        $v0, $t4, 16
    srl        $v0, $v0, 24
    swc2       $9, 0x14($fp)
    swc2       $10, 0x18($fp)
    swc2       $11, 0x1C($fp)
    sll        $v0, $v0, 2
    sll        $v1, $t4, 8
    srl        $v1, $v1, 24
    addu       $v0, $v0, $t9
    sll        $v1, $v1, 2
    addu       $v1, $v1, $t9
    lw         $t1, 0x0($v0)
    srl        $v0, $t4, 24
    lw         $a2, 0x0($v1)
    sll        $v0, $v0, 2
    addu       $v0, $v0, $t9
    lw         $a1, 0x0($v0)
    srl        $v0, $t1, 16
    addu       $s0, $v0, $zero
    addu       $t2, $t1, $zero
    srl        $a3, $a2, 16
    addu       $v1, $a2, $zero
    sra        $v0, $t1, 16
    negu       $v0, $v0
    srl        $s2, $a1, 16
    addu       $s1, $a1, $zero
    mtc2       $v0, $8
    andi       $v1, $v1, 0xFFFF
    mtc2       $v1, $9
    andi       $a3, $a3, 0xFFFF
    mtc2       $a3, $10
    ori        $s4, $zero, 0x1F80
    sll        $s4, $s4, 16
    gpf        1
    mfc2       $t5, $25
    nop
    andi       $t5, $t5, 0xFFFF
    mtc2       $t5, $9
    andi       $t6, $t2, 0xFFFF
    mtc2       $t6, $10
    mfc2       $t7, $26
    nop
    andi       $t7, $t7, 0xFFFF
    mtc2       $t7, $11
    ori        $s4, $s4, 0x22
    nop
    mvmva      1, 0, 3, 3, 0
    mfc2       $t5, $9
    mfc2       $t6, $10
    mfc2       $t7, $11
    mtc2       $t2, $8
    mtc2       $v1, $9
    mtc2       $a3, $10
    sh         $t5, 0x0($s4)
    sh         $t6, 0x6($s4)
    gpf        1
    sh         $t7, 0xC($s4)
    mfc2       $t1, $25
    nop
    andi       $t1, $t1, 0xFFFF
    mfc2       $t2, $26
    nop
    andi       $t2, $t2, 0xFFFF
    mtc2       $s1, $8
    mtc2       $t1, $9
    mtc2       $s0, $10
    mtc2       $t2, $11
    negu       $a0, $a2
    andi       $t7, $a0, 0xFFFF
    gpf        0
    mtc2       $s2, $8
    mtc2       $a3, $9
    mtc2       $zero, $10
    mtc2       $t7, $11
    nop
    nop
    gpl        0
    mfc2       $t5, $25
    mfc2       $t6, $26
    mfc2       $t7, $27
    sra        $t5, $t5, 12
    andi       $t5, $t5, 0xFFFF
    mtc2       $t5, $9
    sra        $t6, $t6, 12
    andi       $t6, $t6, 0xFFFF
    mtc2       $t6, $10
    sra        $t7, $t7, 12
    andi       $t7, $t7, 0xFFFF
    mtc2       $t7, $11
    nop
    nop
    mvmva      1, 0, 3, 3, 0
    mfc2       $t5, $9
    mfc2       $t6, $10
    mfc2       $t7, $11
    mtc2       $s2, $8
    mtc2       $t1, $9
    mtc2       $s0, $10
    mtc2       $t2, $11
    sh         $t5, 0x0($fp)
    sh         $t6, 0x6($fp)
    gpf        0
    sh         $t7, 0xC($fp)
    sll        $v0, $a1, 16
    sra        $v0, $v0, 16
    negu       $v0, $v0
    mtc2       $v0, $8
    mtc2       $a3, $9
    mtc2       $zero, $10
    andi       $t7, $a0, 0xFFFF
    mtc2       $t7, $11
    nop
    nop
    gpl        0
    mfc2       $t5, $25
    mfc2       $t6, $26
    mfc2       $t7, $27
    sra        $t5, $t5, 12
    andi       $t5, $t5, 0xFFFF
    mtc2       $t5, $9
    sra        $t6, $t6, 12
    andi       $t6, $t6, 0xFFFF
    mtc2       $t6, $10
    sra        $t7, $t7, 12
    andi       $t7, $t7, 0xFFFF
    mtc2       $t7, $11
    nop
    nop
    mvmva      1, 0, 3, 3, 0
    mfc2       $t5, $9
    mfc2       $t6, $10
    mfc2       $t7, $11
    sh         $t5, 0x4($fp)
    sh         $t6, 0xA($fp)
    sh         $t7, 0x10($fp)
    j          .LFieldModelAnimCalcMtrxs_2
     nop
.LFieldModelAnimCalcMtrxs_1:
    lw         $v0, 0x0($a1)
    lw         $a0, 0x4($a1)
    sw         $v0, 0x0($fp)
    sw         $a0, 0x4($fp)
    lw         $v0, 0x8($a1)
    lw         $a0, 0xC($a1)
    sw         $v0, 0x8($fp)
    sw         $a0, 0xC($fp)
    lw         $v0, 0x10($a1)
    lw         $a0, 0x14($a1)
    sw         $v0, 0x10($fp)
    sw         $a0, 0x14($fp)
    lw         $v0, 0x18($a1)
    lw         $a0, 0x1C($a1)
    sw         $v0, 0x18($fp)
    sw         $a0, 0x1C($fp)
.LFieldModelAnimCalcMtrxs_2:
    lhu        $a0, 0x1A($s7)
    lw         $v0, 0x1C($s7)
    addu       $s3, $zero, $zero
    addu       $a0, $a0, $v0
    sll        $v0, $t3, 4
    addu       $a0, $a0, $v0
    lw         $a1, 0xC($a0)
    lhu        $v0, 0x6($a0)
    sll        $v1, $t0, 1
    addu       $v0, $v0, $a1
    addu       $v0, $v0, $v1
    sw         $v0, -0x14($fp)
    lw         $v1, 0x8($a0)
    nop
    srl        $v0, $v1, 16
    andi       $v1, $v1, 0xFFFF
    addu       $v1, $v1, $a1
    addu       $v0, $v0, $a1
    addu       $t8, $v0, $t0
    sw         $v1, -0x10($fp)
    lbu        $s4, 0x2($s7)
    lhu        $s6, 0x0($a0)
    beqz       $s4, .LFieldModelAnimCalcMtrxs_26
     addiu     $a2, $a1, 0x4
    addu       $s5, $a2, $zero
.LFieldModelAnimCalcMtrxs_3:
    sll        $v0, $s3, 2
    lw         $v1, 0x1C($s7)
    sll        $t1, $s3, 5
    addu       $a2, $v0, $v1
    addiu      $v1, $t1, 0x20
    lw         $t4, 0x0($a2)
    addu       $t0, $fp, $v1
    sll        $v0, $t4, 8
    sra        $v0, $v0, 24
    sra        $v1, $t4, 24
    sll        $v0, $v0, 5
    addiu      $v0, $v0, 0x20
    beqz       $v1, .LFieldModelAnimCalcMtrxs_4
     addu      $t2, $fp, $v0
    lw         $v0, 0x20($s7)
    j          .LFieldModelAnimCalcMtrxs_5
     addu      $t3, $t1, $v0
.LFieldModelAnimCalcMtrxs_4:
    addu       $t3, $zero, $zero
.LFieldModelAnimCalcMtrxs_5:
    sll        $v0, $t4, 16
    sra        $v0, $v0, 16
    sw         $v0, 0x1C($t0)
    lw         $t5, 0x0($t2)
    lw         $t6, 0x4($t2)
    ctc2       $t5, $0
    ctc2       $t6, $1
    lw         $t5, 0x8($t2)
    lw         $t6, 0xC($t2)
    lw         $t7, 0x10($t2)
    ctc2       $t5, $2
    ctc2       $t6, $3
    ctc2       $t7, $4
    lw         $t5, 0x14($t2)
    lw         $t6, 0x18($t2)
    ctc2       $t5, $5
    lw         $t7, 0x1C($t2)
    ctc2       $t6, $6
    ctc2       $t7, $7
    lw         $a0, 0x0($s5)
    nop
    sll        $a2, $a0, 16
    srl        $a2, $a2, 24
    sll        $v1, $a0, 8
    srl        $v1, $v1, 24
    srl        $t2, $a0, 24
    andi       $v0, $v1, 0xFF
    mtc2       $s6, $8
    mtc2       $a2, $9
    mtc2       $v0, $10
    mtc2       $t2, $11
    nop
    nop
    gpf        0
    andi       $v0, $a0, 0x1
    beqz       $v0, .LFieldModelAnimCalcMtrxs_6
     andi      $v0, $a0, 0x2
    mfc2       $v0, $25
    nop
    addu       $v0, $t8, $v0
    lbu        $a2, 0x0($v0)
    andi       $v0, $a0, 0x2
.LFieldModelAnimCalcMtrxs_6:
    beqz       $v0, .LFieldModelAnimCalcMtrxs_7
     andi      $v0, $a0, 0x4
    mfc2       $v0, $26
    nop
    addu       $v0, $t8, $v0
    lbu        $v1, 0x0($v0)
    andi       $v0, $a0, 0x4
.LFieldModelAnimCalcMtrxs_7:
    beqz       $v0, .LFieldModelAnimCalcMtrxs_8
     sll       $v0, $a2, 2
    mfc2       $v0, $27
    nop
    addu       $v0, $t8, $v0
    lbu        $t2, 0x0($v0)
    sll        $v0, $a2, 2
.LFieldModelAnimCalcMtrxs_8:
    addu       $v0, $v0, $t9
    lw         $t1, 0x0($v0)
    sll        $v0, $v1, 2
    addu       $v0, $v0, $t9
    lw         $a2, 0x0($v0)
    sll        $v0, $t2, 2
    addu       $v0, $v0, $t9
    lw         $a1, 0x0($v0)
    srl        $s0, $t1, 16
    addu       $t2, $t1, $zero
    srl        $a3, $a2, 16
    addu       $v1, $a2, $zero
    srl        $s2, $a1, 16
    mtc2       $s0, $8
    andi       $t5, $v1, 0xFFFF
    mtc2       $t5, $9
    mtc2       $a3, $10
    addu       $s1, $a1, $zero
    negu       $v0, $t1
    gpf        1
    mfc2       $t5, $25
    nop
    andi       $t5, $t5, 0xFFFF
    mtc2       $t5, $9
    andi       $t6, $v0, 0xFFFF
    mtc2       $t6, $10
    mfc2       $t7, $26
    nop
    andi       $t7, $t7, 0xFFFF
    mtc2       $t7, $11
    nop
    nop
    mvmva      1, 0, 3, 3, 0
    sw         $zero, 0x14($t0)
    sw         $zero, 0x18($t0)
    mfc2       $t5, $9
    mfc2       $t6, $10
    mfc2       $t7, $11
    mtc2       $t2, $8
    andi       $t4, $v1, 0xFFFF
    mtc2       $t4, $9
    mtc2       $a3, $10
    sh         $t5, 0x4($t0)
    sh         $t6, 0xA($t0)
    gpf        1
    beqz       $t3, .LFieldModelAnimCalcMtrxs_9
     sh        $t7, 0x10($t0)
    sh         $t5, 0x4($t3)
.LFieldModelAnimCalcMtrxs_9:
    mfc2       $t1, $25
    nop
    andi       $t1, $t1, 0xFFFF
    mfc2       $t2, $26
    nop
    andi       $t2, $t2, 0xFFFF
    mtc2       $s1, $8
    mtc2       $t1, $9
    mtc2       $s0, $10
    mtc2       $t2, $11
    nop
    nop
    gpf        0
    beqz       $t3, .LFieldModelAnimCalcMtrxs_10
     nop
    nop
    sh         $t6, 0xA($t3)
.LFieldModelAnimCalcMtrxs_10:
    mtc2       $s2, $8
    mtc2       $a3, $9
    mtc2       $zero, $10
    negu       $v0, $a2
    andi       $v0, $v0, 0xFFFF
    mtc2       $v0, $11
    nop
    nop
    gpl        0
    beqz       $t3, .LFieldModelAnimCalcMtrxs_11
     nop
    nop
    sh         $t7, 0x10($t3)
.LFieldModelAnimCalcMtrxs_11:
    mfc2       $t5, $25
    nop
    sra        $t5, $t5, 12
    andi       $t5, $t5, 0xFFFF
    mtc2       $t5, $9
    mfc2       $t6, $26
    nop
    sra        $t6, $t6, 12
    andi       $t6, $t6, 0xFFFF
    mtc2       $t6, $10
    mfc2       $t7, $27
    nop
    sra        $t7, $t7, 12
    andi       $t7, $t7, 0xFFFF
    mtc2       $t7, $11
    nop
    nop
    mvmva      1, 0, 3, 3, 0
    mfc2       $t5, $9
    mfc2       $t6, $10
    mfc2       $t7, $11
    mtc2       $s2, $8
    mtc2       $t1, $9
    mtc2       $s0, $10
    mtc2       $t2, $11
    sh         $t5, 0x0($t0)
    sh         $t6, 0x6($t0)
    gpf        0
    sh         $t7, 0xC($t0)
    beqz       $t3, .LFieldModelAnimCalcMtrxs_12
     nop
    nop
    sh         $t5, 0x0($t3)
.LFieldModelAnimCalcMtrxs_12:
    mtc2       $s1, $8
    sll        $a3, $a3, 16
    sra        $a3, $a3, 16
    neg        $v0, $a3
    andi       $v0, $v0, 0xFFFF
    mtc2       $v0, $9
    mtc2       $zero, $10
    andi       $t4, $v1, 0xFFFF
    mtc2       $t4, $11
    nop
    nop
    gpl        0
    beqz       $t3, .LFieldModelAnimCalcMtrxs_13
     addiu     $v1, $t0, 0x2
    sh         $t6, 0x6($t3)
.LFieldModelAnimCalcMtrxs_13:
    mfc2       $t5, $25
    nop
    sra        $t5, $t5, 12
    andi       $t5, $t5, 0xFFFF
    mtc2       $t5, $9
    mfc2       $t6, $26
    nop
    sra        $t6, $t6, 12
    andi       $t6, $t6, 0xFFFF
    mtc2       $t6, $10
    mfc2       $t4, $27
    nop
    sra        $t4, $t4, 12
    andi       $t4, $t4, 0xFFFF
    mtc2       $t4, $11
    nop
    nop
    mvmva      1, 0, 3, 3, 0
    beqz       $t3, .LFieldModelAnimCalcMtrxs_14
     nop
    nop
    sh         $t7, 0xC($t3)
.LFieldModelAnimCalcMtrxs_14:
    mfc2       $t5, $9
    mfc2       $t6, $10
    mfc2       $t7, $11
    lw         $v0, -0x20($fp)
    nop
    andi       $v0, $v0, 0x1
    beqz       $v0, .LFieldModelAnimCalcMtrxs_23
     andi      $v0, $a0, 0x40
    mtc2       $s6, $8
    lw         $a2, 0x4($s5)
    lui        $t4, 0xFF
    beqz       $v0, .LFieldModelAnimCalcMtrxs_15
     and       $v1, $a2, $t4
    srl        $v0, $v1, 16
    mtc2       $v0, $9
    lw         $v1, 0x1C($t0)
    nop
    gpf        0
    lw         $t4, -0x14($fp)
    mfc2       $v0, $25
    j          .LFieldModelAnimCalcMtrxs_16
     sll       $v0, $v0, 1
.LFieldModelAnimCalcMtrxs_15:
    beq        $v1, $t4, .LFieldModelAnimCalcMtrxs_17
     srl       $v0, $v1, 15
    lw         $t4, -0x10($fp)
    lw         $v1, 0x1C($t0)
.LFieldModelAnimCalcMtrxs_16:
    addu       $v0, $v0, $t4
    lh         $v0, 0x0($v0)
    nop
    addu       $v0, $v0, $v1
    sw         $v0, 0x1C($t0)
.LFieldModelAnimCalcMtrxs_17:
    andi       $v0, $a0, 0x10
    beqz       $v0, .LFieldModelAnimCalcMtrxs_18
     andi      $v1, $a2, 0xFF
    mtc2       $v1, $9
    lw         $t4, -0x14($fp)
    nop
    gpf        0
    mfc2       $v0, $25
    j          .LFieldModelAnimCalcMtrxs_19
     sll       $v0, $v0, 1
.LFieldModelAnimCalcMtrxs_18:
    ori        $v0, $zero, 0xFF
    beq        $v1, $v0, .LFieldModelAnimCalcMtrxs_20
     sll       $v0, $v1, 1
    lw         $t4, -0x10($fp)
.LFieldModelAnimCalcMtrxs_19:
    nop
    addu       $v0, $v0, $t4
    lh         $v0, 0x0($v0)
    nop
    sw         $v0, 0x14($t0)
.LFieldModelAnimCalcMtrxs_20:
    andi       $v0, $a0, 0x20
    beqz       $v0, .LFieldModelAnimCalcMtrxs_21
     andi      $v1, $a2, 0xFF00
    srl        $v0, $v1, 8
    mtc2       $v0, $9
    lw         $t4, -0x14($fp)
    nop
    gpf        0
    mfc2       $v0, $25
    j          .LFieldModelAnimCalcMtrxs_22
     sll       $v0, $v0, 1
.LFieldModelAnimCalcMtrxs_21:
    ori        $v0, $zero, 0xFF00
    beq        $v1, $v0, .LFieldModelAnimCalcMtrxs_23
     srl       $v0, $v1, 7
    lw         $t4, -0x10($fp)
.LFieldModelAnimCalcMtrxs_22:
    nop
    addu       $v0, $v0, $t4
    lh         $v0, 0x0($v0)
    nop
    sw         $v0, 0x18($t0)
.LFieldModelAnimCalcMtrxs_23:
    lhu        $t4, 0x18($t0)
    lhu        $v1, 0x14($t0)
    sll        $t4, $t4, 16
    or         $v1, $v1, $t4
    mtc2       $v1, $0
    lwc2       $1, 0x1C($t0)
    sh         $t5, 0x2($t0)
    sh         $t6, 0x8($t0)
    mvmva      1, 0, 0, 0, 0
    sh         $t7, 0xE($t0)
    beqz       $t3, .LFieldModelAnimCalcMtrxs_24
     nop
    nop
    sh         $t5, 0x2($t3)
    sh         $t6, 0x8($t3)
    sh         $t7, 0xE($t3)
.LFieldModelAnimCalcMtrxs_24:
    swc2       $9, 0x14($t0)
    swc2       $10, 0x18($t0)
    swc2       $11, 0x1C($t0)
    beqz       $t3, .LFieldModelAnimCalcMtrxs_25
     addiu     $s3, $s3, 0x1
    swc2       $9, 0x14($t3)
    swc2       $10, 0x18($t3)
    swc2       $11, 0x1C($t3)
.LFieldModelAnimCalcMtrxs_25:
    slt        $v0, $s3, $s4
    bnez       $v0, .LFieldModelAnimCalcMtrxs_3
     addiu     $s5, $s5, 0x8
.LFieldModelAnimCalcMtrxs_26:
    lw         $fp, 0x68($sp)
    lw         $s7, 0x64($sp)
    lw         $s6, 0x60($sp)
    lw         $s5, 0x5C($sp)
    lw         $s4, 0x58($sp)
    lw         $s3, 0x54($sp)
    lw         $s2, 0x50($sp)
    lw         $s1, 0x4C($sp)
    lw         $s0, 0x48($sp)
    addiu      $sp, $sp, 0x70
    jr         $ra
     nop
endlabel FieldModelAnimCalcMtrxs
