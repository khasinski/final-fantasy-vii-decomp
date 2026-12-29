//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "object.h"

extern s32 g_Buffer;
extern s32 g_DepthBits;
extern GsOT g_OrderingTables[2];

void GsGetLs(DisplayNode* node, MATRIX* result);
void GsInitCoordinate2(DisplayNode* parent, DisplayNode* node);
void GsLinkObject4(u32* objects, DisplayModel* model, s32 index);
void GsMapModelingData(u32* tmd);
void GsSetLightMatrix(MATRIX* matrix);
void GsSetLsMatrix(MATRIX* matrix);
void GsSortObject4(DisplayModel* model, GsOT* table, s32 shift, u32* scratch);

void GuideSetObjectPosition(GuideObject* object, s32 x, s32 y, s32 z) {
    object->model->node->local.t[0] = x;
    object->model->node->local.t[1] = y;
    object->model->node->local.t[2] = z;
    object->model->node->updated = 0;
}

void GuideMoveObject(GuideObject* object, s32 x, s32 y, s32 z) {
    object->model->node->local.t[0] += x;
    object->model->node->local.t[1] += y;
    object->model->node->local.t[2] += z;
    object->model->node->updated = 0;
}

#define KEEP_POSITION(object, matrix)                          \
    (matrix).t[0] = (object)->model->node->local.t[0];       \
    (matrix).t[1] = (object)->model->node->local.t[1];       \
    (matrix).t[2] = (object)->model->node->local.t[2]

void GuideSetObjectAngles(GuideObject* object, s16 x, s16 y, s16 z) {
    SVECTOR copy;
    SVECTOR angles;
    MATRIX matrix;
    LongMatrix rotation;

    memset(&angles, 0, sizeof(angles));
    angles.vx = object->angleX = x;
    angles.vy = object->angleY = y;
    angles.vz = object->angleZ = z;
    copy = angles;
    KEEP_POSITION(object, matrix);
    GuideLongRotation(&copy, &rotation);
    object->rotation = rotation;
    GuideFromLongMatrix(&matrix, &rotation);
    object->model->node->local = matrix;
    object->model->node->updated = 0;
}

void GuideAddObjectAngles(GuideObject* object, s16 x, s16 y, s16 z) {
    SVECTOR angles;
    MATRIX matrix;

    angles.vx = object->angleX += x;
    angles.vy = object->angleY += y;
    angles.vz = object->angleZ += z;
    RotMatrix(&angles, &matrix);
    KEEP_POSITION(object, matrix);
    object->model->node->local = matrix;
    object->model->node->updated = 0;
}

void GuideAddObjectAnglesYXZ(GuideObject* object, s16 x, s16 y, s16 z) {
    SVECTOR angles;
    MATRIX matrix;

    angles.vx = object->angleX += x;
    angles.vy = object->angleY += y;
    angles.vz = object->angleZ += z;
    RotMatrixYXZ(&angles, &matrix);
    KEEP_POSITION(object, matrix);
    object->model->node->local = matrix;
    object->model->node->updated = 0;
}

// Turns the object around the axes of its parent.
void GuideTurnObject(GuideObject* object, s16 x, s16 y, s16 z) {
    SVECTOR angles;
    MATRIX matrix;
    LongMatrix rotation;

    angles.vx = x;
    angles.vy = y;
    angles.vz = z;
    GuideLongRotation(&angles, &rotation);
    GuideMulLongMatrix(&rotation, &object->rotation);
    GuideFromLongMatrix(&matrix, &rotation);
    MatrixNormal(&matrix, &matrix);
    object->rotation = rotation;
    KEEP_POSITION(object, matrix);
    object->model->node->local = matrix;
    object->model->node->updated = 0;
}

// Turns the object around its own axes.
void GuideTurnObjectLocal(GuideObject* object, s16 x, s16 y, s16 z) {
    SVECTOR angles;
    LongMatrix rotation;

    angles.vx = x;
    angles.vy = y;
    angles.vz = z;
    GuideLongRotation(&angles, &rotation);
    GuideMulLongMatrix(&object->rotation, &rotation);
    GuideFromLongMatrix(&object->model->node->local, &object->rotation);
    MatrixNormal(&object->model->node->local, &object->model->node->local);
    object->model->node->updated = 0;
}

void GuideDrawObject(GuideObject* object) {
    MATRIX screen;

    GsGetLs(object->model->node, &screen);
    GsSetLightMatrix(&screen);
    GsSetLsMatrix(&screen);
    GsSortObject4(object->model, &g_OrderingTables[g_Buffer], 14 - g_DepthBits, (u32*)0x1F800000);
}

u32* GuideObjectTmd(GuideObject* object) { return object->model->tmd; }

void GuideSetObjectMatrix(GuideObject* object, MATRIX* matrix) {
    GuideToLongMatrix(&object->rotation, matrix);
    object->model->node->local = *matrix;
    object->model->node->updated = 0;
}

// Words of a TMD: identifier, flags, number of objects, then 7 for each object.
#define TMD_OBJECT_WORDS 7

s32 GuideInitObjects(GuideObject* object, DisplayModel* model, DisplayNode* node, DisplayNodeParam* param, u32* tmd) {
    s32 count;
    u32* objects;
    s32 i, j;

    tmd++;
    GsMapModelingData(tmd);
    tmd++;
    count = *tmd++;
    objects = tmd;
    printf("tmdobjnum = %d\n", count);
    for (i = 0; i < count; i++) {
        GsLinkObject4(objects, model, i);
        for (j = 0; j < 9; j++) {
            object->rotation.m[0][j] = 0;
        }
        object->model = model;
        object->count = count;
        model->tmd = tmd;
        model->attribute = 0;
        model->node = node;
        if (param) {
            node->param = param;
        }
        GsInitCoordinate2(NULL, model->node);
        object->draw = GuideDrawObject;
        object->setPosition = GuideSetObjectPosition;
        object->setAngles = GuideSetObjectAngles;
        object->move = GuideMoveObject;
        object->addAngles = GuideAddObjectAngles;
        object->addAnglesYXZ = GuideAddObjectAnglesYXZ;
        object->turn = GuideTurnObject;
        object->turnLocal = GuideTurnObjectLocal;
        object->tmd = GuideObjectTmd;
        object->setMatrix = GuideSetObjectMatrix;
        object->setPosition(object, 0, 0, 512);
        object->setAngles(object, 0, 0, 0);
        tmd += TMD_OBJECT_WORDS;
        object++;
        model++;
        node++;
        if (param) {
            param++;
        }
    }
    return i;
}

// Unused. The models already have their nodes.
s32 GuideInitModelObjects(GuideObject* object, DisplayModel* model, u32* tmd) {
    s32 count;
    u32* objects;
    s32 i;

    tmd++;
    GsMapModelingData(tmd);
    tmd++;
    count = *tmd++;
    objects = tmd;
    for (i = 0; i < count; i++) {
        GsLinkObject4(objects, model, i);
        object->model = model;
        model->tmd = tmd;
        model->attribute = 0;
        GsInitCoordinate2(NULL, model->node);
        object->draw = GuideDrawObject;
        object->setPosition = GuideSetObjectPosition;
        object->setAngles = GuideSetObjectAngles;
        object->move = GuideMoveObject;
        object->addAngles = GuideAddObjectAngles;
        object->addAnglesYXZ = GuideAddObjectAnglesYXZ;
        object->turn = GuideTurnObject;
        object->turnLocal = GuideTurnObjectLocal;
        object->tmd = GuideObjectTmd;
        object->setPosition(object, -1, -1, 1000);
        object->setAngles(object, 1024, 0, 0);
        tmd += TMD_OBJECT_WORDS;
        object++;
        model++;
    }
    return i;
}
