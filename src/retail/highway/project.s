.include "macro.inc"
.include "src/retail/project.inc"

.set noat
.set noreorder
.text

# Drawing routines of the motorcycle game. Four of them are never called: HighwayDrawBackdropGT3, HighwayDrawDepthGT3,
# HighwayProject3Points and HighwayCopyQuadUVs.

# POLY_G3* HighwayDrawModelTris(JetModelDrawArgs* args)
# Draw G3 triangles with depth cueing. Cull back faces and reject out-of-range OT slots.
glabel HighwayDrawModelTris
    LoadModelDrawArgs
.LHighwayDrawModelTrisLoop:
    ProjectModelTriangle
    bltz       $t0, .LHighwayDrawModelTrisNext
     avsz3
    mfc2       $t7, $7
    nop
    blez       $t7, .LHighwayDrawModelTrisNext
     addu      $t0, $t7, $zero
    addi       $t0, $t0, -4096
    bgtz       $t0, .LHighwayDrawModelTrisNext
     swc2      $12, 8($a1)
    swc2       $13, 16($a1)
    swc2       $14, 24($a1)
    lwc2       $6, 32($a0)                  # colour of the third vertex, IR0 still belongs to it
    sll        $t7, $t7, 2
    add        $t7, $t7, $a2
    dpcs
    swc2       $22, 20($a1)
    mtc2       $t3, $8                      # IR0 of the second vertex
    lwc2       $6, 28($a0)
    nop
    nop
    dpcs
    swc2       $22, 12($a1)
    mtc2       $t2, $8                      # IR0 of the first vertex
    lwc2       $6, 24($a0)
    nop
    nop
    dpcs
    mfc2       $t6, $22
    nop
    sb         $t6, 4($a1)                  # overwritten at once
    sw         $t6, 4($a1)
    LinkGpuPacket
    addi       $a1, $a1, 28
.LHighwayDrawModelTrisNext:
    addi       $a0, $a0, 36
    addi       $v1, $v1, -1
    bne        $zero, $v1, .LHighwayDrawModelTrisLoop
     addu      $v0, $a1, $zero
    jr         $ra
     nop
endlabel HighwayDrawModelTris

# POLY_G3* HighwayDrawBackdropTris(JetModelDrawArgs* args)
# The triangles of the backdrop keep their colours and all go to the slot in args->ot.
glabel HighwayDrawBackdropTris
    LoadModelDrawArgs
.LHighwayDrawBackdropTrisLoop:
    ProjectModelTriangle
    bltz       $t0, .LHighwayDrawBackdropTrisNext
     addu      $t7, $a2, $zero
    swc2       $12, 8($a1)
    swc2       $13, 16($a1)
    swc2       $14, 24($a1)
    lw         $t6, 32($a0)
    lw         $t5, 28($a0)
    lw         $t4, 24($a0)
    sw         $t6, 20($a1)
    sw         $t5, 12($a1)
    sw         $t4, 4($a1)
    LinkGpuPacket
    addi       $a1, $a1, 28
.LHighwayDrawBackdropTrisNext:
    addi       $a0, $a0, 36
    addi       $v1, $v1, -1
    bne        $zero, $v1, .LHighwayDrawBackdropTrisLoop
     addu      $v0, $a1, $zero
    jr         $ra
     nop
endlabel HighwayDrawBackdropTris

# One textured triangle of the backdrop: vertices at 0, texture coordinates at 28. 0x36808080 is the code of a
# half-transparent POLY_GT3 with neutral grey.
glabel HighwayDrawBackdropGT3
    LoadTriangle
    rtpt
    nclip
    mfc2       $t0, $24
    avsz3
    bltz       $t0, .LHighwayDrawBackdropGT3Return
     addu      $t7, $a2, $zero
    swc2       $12, 8($a1)
    swc2       $13, 20($a1)
    swc2       $14, 32($a1)
    lui        $t0, 0x3680
    ori        $t0, $t0, 0x8080
    sw         $t0, 4($a1)
    sw         $t0, 16($a1)
    sw         $t0, 28($a1)
    lw         $t5, 28($a0)
    lw         $t6, 32($a0)
    lw         $t4, 36($a0)
    sw         $t5, 12($a1)
    sw         $t6, 24($a1)
    sw         $t4, 36($a1)
    LinkGpuPacket
    addi       $a1, $a1, 40
.LHighwayDrawBackdropGT3Return:
    addu       $v0, $a1, $zero
    jr         $ra
     nop
endlabel HighwayDrawBackdropGT3

# POLY_FT3* HighwayDrawBackdropFT3(JetTexturedTriangle* triangle, POLY_FT3* prim, OT_TYPE* ot)
# The same as a flat triangle (0x26808080).
glabel HighwayDrawBackdropFT3
    LoadTriangle
    rtpt
    nclip
    mfc2       $t0, $24
    avsz3
    bltz       $t0, .LHighwayDrawBackdropFT3Return
     swc2      $12, 8($a1)
    swc2       $13, 16($a1)
    swc2       $14, 24($a1)
    lui        $t0, 0x2680
    ori        $t0, $t0, 0x8080
    addu       $t7, $a2, $zero
    sw         $t0, 4($a1)
    lw         $t5, 28($a0)
    lw         $t6, 32($a0)
    lw         $t4, 36($a0)
    sw         $t5, 12($a1)
    sw         $t6, 20($a1)
    sw         $t4, 28($a1)
    LinkGpuPacket
    addi       $a1, $a1, 32
.LHighwayDrawBackdropFT3Return:
    addu       $v0, $a1, $zero
    jr         $ra
     nop
endlabel HighwayDrawBackdropFT3

# One textured triangle, sorted by its average depth from the base slot in $a2.
glabel HighwayDrawDepthGT3
    LoadTriangle
    rtpt
    nclip
    mfc2       $t0, $24
    nop
    bltz       $t0, .LHighwayDrawDepthGT3Return
     avsz3
    mfc2       $t7, $7
    nop
    blez       $t7, .LHighwayDrawDepthGT3Return
     swc2      $12, 8($a1)
    swc2       $13, 20($a1)
    swc2       $14, 32($a1)
    sll        $t7, $t7, 2
    add        $t7, $t7, $a2
    lui        $t6, 0x3680
    ori        $t6, $t6, 0x8080
    nop
    sw         $t6, 4($a1)
    sw         $t6, 16($a1)
    sw         $t6, 28($a1)
    lw         $t5, 28($a0)
    lw         $t6, 32($a0)
    sw         $t5, 12($a1)
    sw         $t6, 24($a1)
    lw         $t5, 36($a0)
    nop
    sw         $t5, 36($a1)
    LinkGpuPacket
    addi       $a1, $a1, 40
.LHighwayDrawDepthGT3Return:
    addu       $v0, $a1, $zero
    jr         $ra
     nop
endlabel HighwayDrawDepthGT3

# POLY_FT3* HighwayDrawDepthFT3(JetTexturedTriangle* triangle, POLY_FT3* prim, OT_TYPE* ot)
glabel HighwayDrawDepthFT3
    LoadTriangle
    rtpt
    nclip
    mfc2       $t0, $24
    nop
    bltz       $t0, .LHighwayDrawDepthFT3Return
     avsz3
    mfc2       $t7, $7
    lui        $t6, 0x2680
    ori        $t6, $t6, 0x8080
    blez       $t7, .LHighwayDrawDepthFT3Return
     swc2      $12, 8($a1)
    swc2       $13, 16($a1)
    swc2       $14, 24($a1)
    sll        $t7, $t7, 2
    add        $t7, $t7, $a2
    sw         $t6, 4($a1)
    lw         $t5, 28($a0)
    lw         $t6, 32($a0)
    sw         $t5, 12($a1)
    sw         $t6, 20($a1)
    lw         $t5, 36($a0)
    nop
    sw         $t5, 28($a1)
    LinkGpuPacket
    addi       $a1, $a1, 32
.LHighwayDrawDepthFT3Return:
    addu       $v0, $a1, $zero
    jr         $ra
     nop
endlabel HighwayDrawDepthFT3

# Screen positions of three vertices.
glabel HighwayProject3Points
    LoadTriangle
    nop
    nop
    rtpt
    swc2       $12, 0($a1)
    swc2       $13, 4($a1)
    swc2       $14, 8($a1)
    jr         $ra
     nop
endlabel HighwayProject3Points

# Copy the four texture words in $a1 to the POLY_FT4 in $a3 if the largest of the four values at 16, 20, 80 and 84 of
# $a0 is at most 4096.
glabel HighwayCopyQuadUVs
    lw         $t0, 16($a0)
    lw         $t1, 20($a0)
    addu       $v0, $t0, $zero
    sub        $t2, $t1, $t0
    bltz       $t2, .LHighwayCopyQuadUVsThird
     nop
    addu       $v0, $t1, $zero
.LHighwayCopyQuadUVsThird:
    lw         $t1, 80($a0)
    nop
    sub        $t2, $t1, $v0
    bltz       $t2, .LHighwayCopyQuadUVsFourth
     nop
    addu       $v0, $t1, $zero
.LHighwayCopyQuadUVsFourth:
    lw         $t1, 84($a0)
    ori        $t3, $zero, 0x1000
    sub        $t2, $t1, $v0
    bltz       $t2, .LHighwayCopyQuadUVsCheck
     nop
    addu       $v0, $t1, $zero
.LHighwayCopyQuadUVsCheck:
    sub        $t3, $t3, $v0
    bltz       $t3, .LHighwayCopyQuadUVsReturn
     lw        $t0, 0($a1)
    lw         $t1, 4($a1)
    lw         $t2, 8($a1)
    lw         $t3, 12($a1)
    sw         $t0, 12($a3)
    sw         $t1, 20($a3)
    sw         $t2, 28($a3)
    sw         $t3, 36($a3)
.LHighwayCopyQuadUVsReturn:
    jr         $ra
     nop
endlabel HighwayCopyQuadUVs
