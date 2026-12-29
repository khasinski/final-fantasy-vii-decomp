#ifndef GUIDE_OBJECT_H
#define GUIDE_OBJECT_H

#include "display.h"

// An object in a TMD file
typedef struct {
    u8* vertices;
    u32 vertexCount;
    u8* normals;
    u32 normalCount;
    u16* primitives;
    u32 primitiveCount;
    s32 scale;
} TmdModel;

// A rotation with 30 fractional bits. MATRIX has 12, too few to turn an object a little in every frame.
typedef struct {
    s32 m[3][3];
} LongMatrix;

typedef struct {
    u32 attribute;
    DisplayNode* node;
    u32* tmd;
    s32 id;
} DisplayModel;

// The work area of the routines that divide polygons, see libgte/tmd_divide.h. Only its head is filled in here.
typedef struct {
    u32 depth;
    u32 width, height;
} DivisionWork;

typedef struct GuideObject {
    DisplayModel* model;
    s32 pad04[3];
    s32 angleX, angleY, angleZ;
    LongMatrix rotation;
    void (*draw)(struct GuideObject*);
    void (*setPosition)(struct GuideObject*, s32, s32, s32);
    void (*setAngles)(struct GuideObject*, s16, s16, s16);
    void (*move)(struct GuideObject*, s32, s32, s32);
    void (*addAngles)(struct GuideObject*, s16, s16, s16);
    void (*addAnglesYXZ)(struct GuideObject*, s16, s16, s16);
    void (*turn)(struct GuideObject*, s16, s16, s16);
    void (*turnLocal)(struct GuideObject*, s16, s16, s16);
    void (*setMatrix)(struct GuideObject*, MATRIX*);
    u32* (*tmd)(struct GuideObject*);
    s32 pad68[2];
    s32 count;
    s32 pad74[3];
} GuideObject;

void GsGetLs(DisplayNode* node, MATRIX* result);
void GsInitCoordinate2(DisplayNode* parent, DisplayNode* node);
void GsLinkObject4(u32* objects, DisplayModel* model, s32 index);
void GsMapModelingData(u32* tmd);
void GsSetLightMatrix(MATRIX* matrix);
void GsSetLsMatrix(MATRIX* matrix);
void GsSortObject4J(DisplayModel* model, GsOT* table, s32 shift, DivisionWork* scratch);
void GsSortObject4(DisplayModel* model, GsOT* table, s32 shift, DivisionWork* scratch);

void GuideLongRotation(SVECTOR* angles, LongMatrix* m);
void GuideToLongMatrix(LongMatrix* dst, MATRIX* src);
void GuideFromLongMatrix(MATRIX* dst, LongMatrix* src);
void GuideMulLongMatrix(LongMatrix* left, LongMatrix* right);

void GuideSetObjectPosition(GuideObject* object, s32 x, s32 y, s32 z);
void GuideMoveObject(GuideObject* object, s32 x, s32 y, s32 z);
void GuideSetObjectAngles(GuideObject* object, s16 x, s16 y, s16 z);
void GuideAddObjectAngles(GuideObject* object, s16 x, s16 y, s16 z);
void GuideAddObjectAnglesYXZ(GuideObject* object, s16 x, s16 y, s16 z);
void GuideTurnObject(GuideObject* object, s16 x, s16 y, s16 z);
void GuideTurnObjectLocal(GuideObject* object, s16 x, s16 y, s16 z);
void GuideDrawObject(GuideObject* object);
u32* GuideObjectTmd(GuideObject* object);
void GuideSetObjectMatrix(GuideObject* object, MATRIX* matrix);

#endif
