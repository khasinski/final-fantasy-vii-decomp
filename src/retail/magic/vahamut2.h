#ifndef RETAIL_MAGIC_VAHAMUT2_H
#define RETAIL_MAGIC_VAHAMUT2_H

#include "effect.h"

typedef struct {
    u8 pad00[0x8];
    s16 frame;
} Vahamut2SpriteDesc;

typedef struct {
    u8 pad00[0x4];
    CVECTOR color;
} Vahamut2ColorSpriteDesc;

typedef struct {
    u8 pad00[0x188];
    SVECTOR verts[24];
} Vahamut2RimModel;

typedef struct {
    u8 pad00[0x10];
    MATRIX mat;
} Vahamut2DomeWork;

// Where the faces of the broken ground are projected
typedef struct {
    SVECTOR corners[4];
    SVECTOR middle;
    s32 otz;
    s32 opz;
    s32 flag;
} Vahamut2FaceWork;

extern Vahamut2SpriteDesc g_MagicSmokeDesc;
extern u8 g_MagicSmokeMaxFrame;
extern Vahamut2RimModel g_MagicRimModel;
extern Vahamut2SpriteDesc g_MagicSparkDesc;
extern u8 g_MagicSparkMaxFrame;
extern MATRIX g_MagicView;
extern MATRIX g_MagicDomeMat;
extern Vahamut2DomeWork* g_MagicDomeWork;
extern ModelRenderDesc g_MagicDomeModel;
extern MATRIX g_MagicOverlayMat;
extern ModelRenderDesc g_MagicOverlayModel;
extern CVECTOR g_MagicOrbBaseColor;
extern Vahamut2ColorSpriteDesc g_MagicOrbDesc;
extern SVECTOR g_MagicChargePos;
extern ModelRenderDesc g_MagicChargeModel;
extern void* g_BattlePrim;

MATRIX* MagicSetBillboardAt(SVECTOR* pos, s32 scale, s32 zOffset);
void MagicUpdateDebris(void);

#endif
