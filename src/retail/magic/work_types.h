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

// The same with the matrix first
typedef struct {
    MATRIX matrix;
    VECTOR scale;
} MatrixScaleWork;

typedef struct {
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
} PieceWork;

// A vector and the matrix that turns it: first the angles, then the direction
typedef struct {
    SVECTOR vector;
    MATRIX matrix;
} VectorWork;

typedef struct {
    s32 otz;
    s32 p;
    s32 flag;
} ProjectWork;

#endif
