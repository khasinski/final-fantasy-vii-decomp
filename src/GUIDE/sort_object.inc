// Draws the polygons of a model with the ROUTINES for their kinds. The including file names the function SORT_OBJECT.
#include "object.h"

// A primitive of a TMD starts with the number of primitives of the same kind. The next halfword has flags and the kind.
#define PRIMITIVE_COUNT(primitive) ((primitive)[0])
#define PRIMITIVE_MODE(primitive) (((u8*)(primitive))[3])
#define PRIMITIVE_GRADIENT 4 // a flag: every corner has its own color

typedef u8* (*LitRoutine)(u16* primitives, u8* vertices, u8* normals, u8* packets, s32 count, s32 shift, GsOT* table,
                          DivisionWork* scratch);
typedef u8* (*UnlitRoutine)(u16* primitives, u8* vertices, u8* packets, s32 count, s32 shift, GsOT* table,
                            DivisionWork* scratch);

// The routines for one kind of polygon: by division, then by kind of light.
typedef struct {
    LitRoutine lit[2][3];
    UnlitRoutine unlit[2];
} PolygonRoutines;

typedef struct {
    PolygonRoutines polygons[8]; // by KIND
    LitRoutine gradients[4][3];  // by GRADIENT, then by kind of light
} ModelRoutines;

extern ModelRoutines ROUTINES;
extern s32 g_ObjectMaterial, g_ObjectLight, g_ObjectLightSet, g_ObjectUnlit, g_ObjectDivision;
extern u_long GsTON; // nonzero for translucent polygons

enum { GRADIENT_F3, GRADIENT_G3, GRADIENT_F4, GRADIENT_G4 };
enum { KIND_F3, KIND_G3, KIND_TF3, KIND_TG3, KIND_F4, KIND_G4, KIND_TF4, KIND_TG4 };

#define DRAW_LIT(routine, size)                                                                          \
    g_PacketCursor = (routine)(primitive, vertices, normals, g_PacketCursor, PRIMITIVE_COUNT(primitive), \
                               shift, table, scratch);                                                   \
    left -= PRIMITIVE_COUNT(primitive);                                                        \
    primitive += PRIMITIVE_COUNT(primitive) * ((size) / 2)

#define DRAW_UNLIT(kind, size)                                                                           \
    g_PacketCursor = ROUTINES.polygons[kind].unlit[division](primitive, vertices, g_PacketCursor,        \
                                                             PRIMITIVE_COUNT(primitive), shift, table, scratch); \
    left -= PRIMITIVE_COUNT(primitive);                                                        \
    primitive += PRIMITIVE_COUNT(primitive) * ((size) / 2)

void SORT_OBJECT(DisplayModel* model, GsOT* table, s32 shift, DivisionWork* scratch) {
    u16* primitive;
    u8 *vertices, *normals;
    s32 left;
    s32 division, light;
    s32 mode;

    if ((s32)model->attribute < 0) {
        return;
    }
    g_ObjectMaterial = model->attribute & 7;
    g_ObjectLight = model->attribute >> 3 & 3;
    g_ObjectLightSet = model->attribute >> 5 & 1;
    g_ObjectUnlit = model->attribute >> 6 & 1;
    g_ObjectDivision = model->attribute >> 9 & 7;
    GsTON = model->attribute >> 30 & 1;
    if (g_ObjectDivision) {
        division = 1;
        scratch->depth = g_ObjectDivision;
        scratch->width = g_ScreenWidth;
        scratch->height = g_ScreenHeight;
    } else {
        division = 0;
    }
    if (g_ObjectUnlit == 1) {
        light = 2;
    } else if ((g_ObjectLightSet == 0 && g_LightMode & 1) || (g_ObjectLightSet == 1 && g_ObjectLight & 1)) {
        light = 1;
    } else {
        light = 0;
    }
    primitive = ((TmdModel*)model->tmd)->primitives;
    left = ((TmdModel*)model->tmd)->primitiveCount;
    vertices = ((TmdModel*)model->tmd)->vertices;
    normals = ((TmdModel*)model->tmd)->normals;
    while (left) {
        mode = PRIMITIVE_MODE(primitive) & 0xFD;
        switch (mode) {
        case 0x20:
            if (primitive[1] & PRIMITIVE_GRADIENT) {
                DRAW_LIT(ROUTINES.gradients[GRADIENT_F3][light], 24);
            } else {
                DRAW_LIT(ROUTINES.polygons[KIND_F3].lit[division][light], 16);
            }
            break;
        case 0x24:
            DRAW_LIT(ROUTINES.polygons[KIND_TF3].lit[division][light], 24);
            break;
        case 0x30:
            if (primitive[1] & PRIMITIVE_GRADIENT) {
                DRAW_LIT(ROUTINES.gradients[GRADIENT_G3][light], 28);
            } else {
                DRAW_LIT(ROUTINES.polygons[KIND_G3].lit[division][light], 20);
            }
            break;
        case 0x34:
            DRAW_LIT(ROUTINES.polygons[KIND_TG3].lit[division][light], 28);
            break;
        case 0x28:
            if (primitive[1] & PRIMITIVE_GRADIENT) {
                DRAW_LIT(ROUTINES.gradients[GRADIENT_F4][light], 32);
            } else {
                DRAW_LIT(ROUTINES.polygons[KIND_F4].lit[division][light], 20);
            }
            break;
        case 0x2C:
            DRAW_LIT(ROUTINES.polygons[KIND_TF4].lit[division][light], 32);
            break;
        case 0x38:
            if (primitive[1] & PRIMITIVE_GRADIENT) {
                DRAW_LIT(ROUTINES.gradients[GRADIENT_G4][light], 36);
            } else {
                DRAW_LIT(ROUTINES.polygons[KIND_G4].lit[division][light], 24);
            }
            break;
        case 0x3C:
            DRAW_LIT(ROUTINES.polygons[KIND_TG4].lit[division][light], 36);
            break;
        case 0x21:
            DRAW_UNLIT(KIND_F3, 16);
            break;
        case 0x29:
            DRAW_UNLIT(KIND_F4, 16);
            break;
        case 0x31:
            DRAW_UNLIT(KIND_G3, 24);
            break;
        case 0x25:
            DRAW_UNLIT(KIND_TF3, 28);
            break;
        case 0x35:
            DRAW_UNLIT(KIND_TG3, 36);
            break;
        case 0x39:
            DRAW_UNLIT(KIND_G4, 28);
            break;
        case 0x2D:
            DRAW_UNLIT(KIND_TF4, 32);
            break;
        case 0x3D:
            DRAW_UNLIT(KIND_TG4, 44);
            break;
        default:
            printf("non supported code %x %x\n", mode, primitive);
            break;
        }
    }
}
