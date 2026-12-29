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

extern LitRoutine GsTMDfastF3GL, GsTMDfastF3GLFG, GsTMDfastF3GNL, GsTMDfastF3M, GsTMDfastF3MFG, GsTMDfastF4GL,
    GsTMDfastF4GLFG, GsTMDfastF4GNL, GsTMDfastF4M, GsTMDfastF4MFG, GsTMDfastG3GL, GsTMDfastG3GLFG, GsTMDfastG3GNL,
    GsTMDfastG3M, GsTMDfastG3MFG, GsTMDfastG4GL, GsTMDfastG4GLFG, GsTMDfastG4GNL, GsTMDfastG4M, GsTMDfastG4MFG,
    GsTMDfastTF3L, GsTMDfastTF3M, GsTMDfastTF3MFG, GsTMDfastTF4L, GsTMDfastTF4M, GsTMDfastTF4MFG, GsTMDfastTG3M,
    GsTMDfastTG3MFG, GsTMDfastTG4M, GsTMDfastTG4MFG, dmyGsTMDdivF3L, dmyGsTMDdivF3LFG, dmyGsTMDdivF3NL, dmyGsTMDdivF4L,
    dmyGsTMDdivF4LFG, dmyGsTMDdivF4NL, dmyGsTMDdivG3L, dmyGsTMDdivG3LFG, dmyGsTMDdivG3NL, dmyGsTMDdivG4L,
    dmyGsTMDdivG4LFG, dmyGsTMDdivG4NL, dmyGsTMDdivTF3L, dmyGsTMDdivTF3LFG, dmyGsTMDdivTF3NL, dmyGsTMDdivTF4L,
    dmyGsTMDdivTF4LFG, dmyGsTMDdivTF4NL, dmyGsTMDdivTG3L, dmyGsTMDdivTG3LFG, dmyGsTMDdivTG3NL, dmyGsTMDdivTG4L,
    dmyGsTMDdivTG4LFG, dmyGsTMDdivTG4NL, dmyGsTMDfastF3NL, dmyGsTMDfastF4NL, dmyGsTMDfastG3NL, dmyGsTMDfastG4NL,
    dmyGsTMDfastTF3NL, dmyGsTMDfastTF4NL, dmyGsTMDfastTG3NL, dmyGsTMDfastTG4NL;
extern UnlitRoutine GsTMDfastNF3, GsTMDfastNF4, GsTMDfastTNF3, GsTMDfastTNF4, GsTMDfastTNG3, GsTMDfastTNG4,
    dmyGsTMDdivNF3, dmyGsTMDdivNF4, dmyGsTMDdivNG3, dmyGsTMDdivNG4, dmyGsTMDdivTNF3, dmyGsTMDdivTNF4, dmyGsTMDdivTNG3,
    dmyGsTMDdivTNG4, dmyGsTMDfastNG3, dmyGsTMDfastNG4, dmyGsTMDfastTNF3, dmyGsTMDfastTNG3, dmyGsTMDfastTNG4;

#endif
