# These routines follow the initialized data on the disc.
.include "macro.inc"
.include "src/retail/project.inc"

.set noat
.set noreorder
.text

# The collision test uses six centres. Three RTPTs store eight screen positions.
glabel JetProjectBox
    LoadTriangle
    nop
    nop
    rtpt
    swc2       $12, 0($a1)
    swc2       $13, 4($a1)
    swc2       $14, 8($a1)
    ori        $t0, $zero, 0x18
    ori        $t1, $zero, 0xc
    add        $a0, $a0, $t0
    add        $a1, $a1, $t1
    LoadTriangle
    nop
    nop
    rtpt
    swc2       $12, 0($a1)
    swc2       $13, 4($a1)
    swc2       $14, 8($a1)
    ori        $t0, $zero, 0x18
    ori        $t1, $zero, 0xc
    add        $a0, $a0, $t0
    add        $a1, $a1, $t1
    LoadTriangle
    nop
    nop
    rtpt
    swc2       $12, 0($a1)
    swc2       $13, 4($a1)
    jr         $ra
     nop
endlabel JetProjectBox

glabel JetProject3Points
    LoadTriangle
    nop
    nop
    rtpt
    swc2       $12, 0($a1)
    swc2       $13, 4($a1)
    swc2       $14, 8($a1)
    jr         $ra
     nop
endlabel JetProject3Points

# Depth-cue the vertex colours and insert triangles at their average depth.
glabel JetDrawModelTris
    LoadModelDrawArgs
.LJetDrawModelTrisLoop:
    ProjectModelTriangle
    bltz       $t0, .LJetDrawModelTrisNext
     avsz3
    mfc2       $t7, $7
    nop
    blez       $t7, .LJetDrawModelTrisNext
     addu      $t0, $t7, $zero
    addi       $t0, $t0, -4096
    bgtz       $t0, .LJetDrawModelTrisNext
     swc2      $12, 8($a1)
    swc2       $13, 16($a1)
    swc2       $14, 24($a1)
    lwc2       $6, 32($a0)
    sll        $t7, $t7, 2
    add        $t7, $t7, $a2
    nop
    dpcs
    mtc2       $t3, $8
    lwc2       $6, 28($a0)
    swc2       $22, 20($a1)
    nop
    dpcs
    mtc2       $t2, $8
    lwc2       $6, 24($a0)
    swc2       $22, 12($a1)
    nop
    dpcs
    mfc2       $t6, $22
    nop
    sb         $t6, 4($a1)
    sw         $t6, 4($a1)
    LinkGpuPacket
    addi       $a1, $a1, 28
.LJetDrawModelTrisNext:
    addi       $a0, $a0, 36
    addi       $v1, $v1, -1
    bne        $zero, $v1, .LJetDrawModelTrisLoop
     addu      $v0, $a1, $zero
    jr         $ra
     nop
endlabel JetDrawModelTris

# The UI version divides the average depth by 16 before selecting an OT slot.
glabel JetDrawModelTrisUI
    LoadModelDrawArgs
.LJetDrawModelTrisUILoop:
    ProjectModelTriangle
    bltz       $t0, .LJetDrawModelTrisUINext
     avsz3
    mfc2       $t7, $7
    nop
    srl        $t7, $t7, 4
    nop
    blez       $t7, .LJetDrawModelTrisUINext
     addu      $t0, $t7, $zero
    addi       $t0, $t0, -4096
    bgtz       $t0, .LJetDrawModelTrisUINext
     swc2      $12, 8($a1)
    swc2       $13, 16($a1)
    swc2       $14, 24($a1)
    lwc2       $6, 32($a0)
    sll        $t7, $t7, 2
    add        $t7, $t7, $a2
    nop
    dpcs
    mtc2       $t3, $8
    lwc2       $6, 28($a0)
    swc2       $22, 20($a1)
    nop
    dpcs
    mtc2       $t2, $8
    lwc2       $6, 24($a0)
    swc2       $22, 12($a1)
    nop
    dpcs
    mfc2       $t6, $22
    nop
    sb         $t6, 4($a1)
    sw         $t6, 4($a1)
    LinkGpuPacket
    addi       $a1, $a1, 28
.LJetDrawModelTrisUINext:
    addi       $a0, $a0, 36
    addi       $v1, $v1, -1
    bne        $zero, $v1, .LJetDrawModelTrisUILoop
     addu      $v0, $a1, $zero
    jr         $ra
     nop
endlabel JetDrawModelTrisUI

glabel JetDrawTriangle
    ProjectModelTriangle
    bltz       $t0, .LJetDrawTriangleReturn
     avsz3
    mfc2       $t7, $7
    nop
    blez       $t7, .LJetDrawTriangleReturn
     addu      $t6, $t7, $zero
    addi       $t6, $t6, -4000
    bgtz       $t6, .LJetDrawTriangleReturn
     swc2      $12, 8($a1)
    swc2       $13, 16($a1)
    swc2       $14, 24($a1)
    lwc2       $6, 32($a0)
    sll        $t7, $t7, 2
    add        $t7, $t7, $a2
    dpcs
    lwc2       $6, 28($a0)
    swc2       $22, 20($a1)
    mtc2       $t3, $8
    dpcs
    lwc2       $6, 24($a0)
    swc2       $22, 12($a1)
    mtc2       $t2, $8
    dpcs
    mfc2       $t6, $22
    nop
    sb         $t6, 4($a1)
    sw         $t6, 4($a1)
    LinkGpuPacket
    addi       $a1, $a1, 28
.LJetDrawTriangleReturn:
    addu       $v0, $a1, $zero
    jr         $ra
     nop
endlabel JetDrawTriangle

glabel JetDrawTrackQuad
    lwc2       $0, 0($a0)
    lwc2       $1, 4($a0)
    lwc2       $2, 8($a3)
    lwc2       $3, 12($a3)
    lwc2       $4, 64($a0)
    lwc2       $5, 68($a0)
    rtpt
    avsz3
    mfc2       $t7, $7
    nop
    blez       $t7, .LJetDrawTrackQuadReturn
     addu      $t6, $t7, $zero
    addi       $t6, $t6, -4000
    bgtz       $t6, .LJetDrawTrackQuadReturn
     swc2      $12, 8($a1)
    swc2       $13, 16($a1)
    swc2       $14, 24($a1)
    lwc2       $0, 72($a3)
    lwc2       $1, 76($a3)
    rtps
    swc2       $14, 32($a1)
    ori        $t6, $zero, 0x2c
    lui        $t5, 0x80
    ori        $t5, $t5, 0x8080
    mtc2       $t5, $6
    sll        $t7, $t7, 2
    add        $t7, $t7, $a2
    dpcs
    swc2       $22, 4($a1)
    sb         $t6, 7($a1)
    lui        $t5, 0x7801
    lui        $t6, 0x2c
    ori        $t6, $t6, 0x1f
    sw         $t5, 12($a1)
    sw         $t6, 20($a1)
    ori        $t5, $zero, 0x1f00
    ori        $t6, $zero, 0x1f1f
    sw         $t5, 28($a1)
    sw         $t6, 36($a1)
    LinkGpuPacket
    addi       $a1, $a1, 40
.LJetDrawTrackQuadReturn:
    addu       $v0, $a1, $zero
    jr         $ra
    # The disc ends at jr. Its empty delay slot lies beyond the file.
endlabel JetDrawTrackQuad
