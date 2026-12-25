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

// A vector and the matrix that turns it. Many tasks keep the angles in the vector first, then what is turned.
typedef struct {
    SVECTOR vector;
    MATRIX matrix;
} VectorWork;

// Of a comet or a meteor that throws off sparks
typedef struct {
    MATRIX world;
    MATRIX view;
    MATRIX rock;
    SVECTOR offset; // of a spark from the rock
    VECTOR pos;
} CometWork;

// Two edges of a face and what is at right angles to them
typedef struct {
    VECTOR edges[2];
    VECTOR normal;
} FaceWork;

typedef struct {
    s32 otz;
    s32 p;
    s32 flag;
} ProjectWork;

#endif
