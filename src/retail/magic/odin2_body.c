//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    u8 pad0[0x2E];
    s16 textureOffset; // set by the texture scripts
    u8 pad30[0x44];
} MagicActorState;

#define PICTURE_OT_SIZE 0x1000

extern DB g_db[2];
extern void* g_BattlePrim;
extern TILE g_MagicPictureClear;
extern SVECTOR g_MagicPictureCenter;
extern u_long* g_MagicPictureOt[PICTURE_OT_SIZE];
extern u16 g_MagicPictureOffset[2];
extern DR_OFFSET g_MagicPictureDrawOffset;
extern DR_AREA g_MagicPictureArea;
extern DR_ENV g_MagicPictureEnv; // back to the screen
extern MagicActorState g_BattleActorStates[];

void* MagicAddFlatPrims(ModelRenderDesc* desc, u_long** ot, s32 shift, void* prim);

// Every bone of a unit, into a table of our own.
void* MagicAddUnitPrims(s32 actor, u_long** ot, s32 shift, void* prim) {
    ModelRenderDesc desc;
    BattleModel* model = &g_BattleModels[actor];
    MATRIX* matrix;
    s32 i;

    for (i = 0; i < model->numBones; i++) {
        if (model->boneModels[i] != NULL) {
            matrix = &model->boneTransforms[i].m;
            SetRotMatrix(matrix);
            SetTransMatrix(matrix);
            desc.model = model->boneModels[i];
            desc.flags = model->boneFlags[i] | MODEL_DEPTH_CUE | MODEL_NO_DEPTH_CUE;
            desc.uvOffset = g_BattleActorStates[actor].textureOffset;
            desc.color = 0;
            desc.tpage = 0x20;
            desc.clut = model->clutOffset;
            prim = MagicAddFlatPrims(&desc, ot, shift, prim);
        }
    }
    return prim;
}

// Draws a unit into the middle of a part of the video memory, and gives its place on the screen.
void MagicDrawUnitPicture(s32 actor, RECT* rect, SVECTOR* place) {
    s32 offsetX;
    s32 offsetY;
    long p;
    long flag;
    MATRIX* matrix;

    ClearOTagR(g_MagicPictureOt, PICTURE_OT_SIZE);
    g_MagicPictureClear.w = rect->w;
    g_MagicPictureClear.h = rect->h;
    AddPrim(&g_MagicPictureOt[PICTURE_OT_SIZE - 2], &g_MagicPictureClear);
    SetDrawArea(&g_MagicPictureArea, rect);
    AddPrim(&g_MagicPictureOt[PICTURE_OT_SIZE - 2], &g_MagicPictureArea);
    g_MagicPictureOffset[0] = rect->x;
    g_MagicPictureOffset[1] = rect->y;
    SetDrawOffset(&g_MagicPictureDrawOffset, g_MagicPictureOffset);
    AddPrim(&g_MagicPictureOt[PICTURE_OT_SIZE - 2], &g_MagicPictureDrawOffset);
    ReadGeomOffset(&offsetX, &offsetY);
    matrix = &g_BattleModels[actor].boneTransforms[g_BattleModels[actor].boneIndices[0]].m;
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    place->vz = RotTransPers(&g_MagicPictureCenter, (long*)&place->vx, &p, &flag);
    SetGeomOffset(rect->w / 2 - (place->vx - offsetX), rect->h / 2 - (place->vy - offsetY));
    g_BattlePrim = MagicAddUnitPrims(actor, g_MagicPictureOt, 12, g_BattlePrim);
    SetGeomOffset(offsetX, offsetY);
    SetDrawEnv(&g_MagicPictureEnv, &g_db[g_dbIndex ^ 1].draw);
    AddPrim(&g_MagicPictureOt[1], &g_MagicPictureEnv);
    AddPrims(&g_cDb->otFront[1], &g_MagicPictureOt[PICTURE_OT_SIZE - 1], g_MagicPictureOt);
}
