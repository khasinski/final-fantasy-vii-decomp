#ifndef RETAIL_MAGIC_WORK_TYPES_H
#define RETAIL_MAGIC_WORK_TYPES_H

#include <common.h>
#include <libgte.h>

// Work areas in the scratchpad of tasks that place a model themselves: a matrix and what it is made of.
typedef struct {
    SVECTOR rotation;
    MATRIX matrix;
} TurnWork;

typedef struct {
    VECTOR scale;
    MATRIX matrix;
} ScaleWork;

typedef struct {
    SVECTOR rotation;
    VECTOR scale;
    MATRIX matrix;
} ModelWork;

typedef struct {
    s32 otz;
    s32 p;
    s32 flag;
} ProjectWork;

#endif
