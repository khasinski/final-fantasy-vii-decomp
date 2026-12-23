# GTE projection and DMA packet insertion shared by JET and HIGHWAY.

# Load three SVECTORs into V0, V1 and V2.
.macro LoadTriangle
    lwc2       $0, 0($a0)
    lwc2       $1, 4($a0)
    lwc2       $2, 8($a0)
    lwc2       $3, 12($a0)
    lwc2       $4, 16($a0)
    lwc2       $5, 20($a0)
.endm

# Read vertex, packet and OT pointers and the triangle count.
.macro LoadModelDrawArgs
    lw         $a3, 12($a0)
    lw         $a2, 8($a0)
    lw         $a1, 4($a0)
    lw         $a0, 0($a0)
    lh         $v1, 4($a3)
    nop
.endm

# Preserve IR0 from the first two vertices for per-vertex depth cueing.
.macro ProjectModelTriangle
    lwc2       $0, 0($a0)
    lwc2       $1, 4($a0)
    rtps
    mfc2       $t2, $8
    lwc2       $0, 8($a0)
    lwc2       $1, 12($a0)
    rtps
    mfc2       $t3, $8
    lwc2       $0, 16($a0)
    lwc2       $1, 20($a0)
    rtps
    nclip
    mfc2       $t0, $24
    nop
.endm

# Insert the packet in a1 at OT slot t7, preserving both length bytes.
.macro LinkGpuPacket
    lw         $t1, 0($t7)
    lw         $t0, 0($a1)
    addu       $t3, $t1, $zero
    lui        $at, 0xff00
    and        $t0, $t0, $at
    lui        $at, 0xff
    ori        $at, $at, 0xffff
    and        $t1, $t1, $at
    or         $t2, $t0, $t1
    sw         $t2, 0($a1)
    lui        $at, 0xff
    ori        $at, $at, 0xffff
    and        $a1, $a1, $at
    lui        $at, 0xff00
    and        $t3, $t3, $at
    or         $t2, $a1, $t3
    sw         $t2, 0($t7)
.endm
