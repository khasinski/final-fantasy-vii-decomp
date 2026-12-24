#ifndef RETAIL_MAGIC_MOVE_PRIM_H
#define RETAIL_MAGIC_MOVE_PRIM_H

#include <common.h>
#include <libgpu.h>

// A DR_MOVE: copies a part of the video memory.
typedef struct {
    O_TAG;
    u_long code[2];
    s16 fromX;
    s16 fromY;
    RECT to;
} MagicMovePrim;

// The library function sets the length and the commands only. It ignores its other arguments, so they are left out.
#define SET_MOVE_PRIM(prim) ((void (*)(MagicMovePrim*))SetDrawMove)(prim)

#endif
