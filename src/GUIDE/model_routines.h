#ifndef GUIDE_MODEL_ROUTINES_H
#define GUIDE_MODEL_ROUTINES_H

#include "object.h"

typedef u8* LitRoutine(u16* primitives, u8* vertices, u8* normals, u8* packets, s32 count, s32 shift, GsOT* table,
                       DivisionWork* scratch);
typedef u8* UnlitRoutine(u16* primitives, u8* vertices, u8* packets, s32 count, s32 shift, GsOT* table,
                         DivisionWork* scratch);

// The routines for one kind of polygon: by division, then by kind of light.
typedef struct {
    LitRoutine* lit[2][3];
    UnlitRoutine* unlit[2];
} PolygonRoutines;

typedef struct {
    PolygonRoutines polygons[8]; // by KIND
    LitRoutine* gradients[4][3]; // by GRADIENT, then by kind of light
} ModelRoutines;

enum { GRADIENT_F3, GRADIENT_G3, GRADIENT_F4, GRADIENT_G4 };
enum { KIND_F3, KIND_G3, KIND_TF3, KIND_TG3, KIND_F4, KIND_G4, KIND_TF4, KIND_TG4 };

enum { DIVIDE_NONE, DIVIDE };
enum { LIGHT_NORMAL, LIGHT_FOG, LIGHT_NONE };

#endif
