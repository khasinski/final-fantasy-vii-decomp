# Pushes the old code out of the instruction cache by running through as much of it
.include "macro.inc"

.set noat
.set noreorder

.section .text, "ax"

glabel BattleFlushInstructionCache
    .rept 1024
    nop
    .endr
    jr         $ra
     nop
endlabel BattleFlushInstructionCache
