# Drawing routines of the roller coaster. They follow the initialized data on the disc: the source probably had
# no .text, so that the assembler left them in the data section. Code from the C compiler never lands there.
.include "macro.inc"
.include "src/retail/project.inc"

.set noat
.set noreorder
.text

# void JetProjectBox(SVECTOR* points, u_long* screen)
# Screen positions of the six face centres of a hit box. Three RTPTs project nine points and store eight of them, so
# the last two overwrite what follows the six words of the caller.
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

# void JetProject3Points(SVECTOR* points, u_long* screen)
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

# POLY_G3* JetDrawModelTris(JetModelDrawArgs* args)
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

# POLY_G3* JetDrawModelTrisUI(JetModelDrawArgs* args)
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

# POLY_G3* JetDrawTriangle(JetTriangle* triangle, POLY_G3* prim, OT_TYPE* ot, JetTriangle* sameTriangle)
# One triangle of the background, visible up to a depth of 4000.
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

# POLY_FT4* JetDrawTrackQuad(SVECTOR* left, POLY_FT4* prim, OT_TYPE* ot, SVECTOR* right)
# One piece of the track between left[0], right[1], left[8] and right[9]: a grey that fades with the depth and always
# the same 32 x 32 texture. The packet needs a second projection for its fourth corner.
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
