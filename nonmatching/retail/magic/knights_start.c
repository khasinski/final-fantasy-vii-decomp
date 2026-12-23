//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

#define KNIGHTS 13

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[8];
    KnightModel* knight;
    s16 pad18[4];
} KnightStartEffect;

typedef struct {
    SVECTOR target;
    SVECTOR eye;
} KnightView;

extern KnightStartEffect g_BattleEffectSlots[];
extern MATRIX g_MagicCasterPlace;
extern s16 g_MagicKnightSwordBones[];
extern s32 g_MagicKnightParams[];
extern KnightView g_MagicKnightViews[KNIGHTS];
extern s32 g_MagicKnightCount;
extern VECTOR g_BattleCameraUp;

void BattleLookAt(MATRIX* m, SVECTOR* eye, SVECTOR* target, VECTOR* up);
void BattleWaitCdrom(void);

// Sets the next knight up. The file starts with the offsets of its parts, in words.
void MagicStartKnight(s32* file, KnightModel* knight, void (*update)(void)) {
    SVECTOR target;
    SVECTOR eye;
    MATRIX look;
    KnightStartEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(update)];

    BattleWaitCdrom();
    MagicInitKnightSkeleton((KnightSkeletonInit*)(file + file[1]), knight);
    knight->animData = file + file[2];
    knight->animCursor = 0;
    knight->rot.vx = knight->rot.vy = knight->rot.vz = 0;
    knight->aim = KNIGHT_AIM_ROTATION;
    knight->tilt.vx = knight->tilt.vy = knight->tilt.vz = 0;
    knight->scale = 0x1000;
    knight->swordBone = g_MagicKnightSwordBones[g_MagicKnightCount];
    knight->fade = 0;
    knight->param = g_MagicKnightParams[g_MagicKnightCount];
    knight->flags = 0;
    effect->knight = knight;

    ApplyMatrixSV(&g_MagicCasterPlace, &g_MagicKnightViews[g_MagicKnightCount].target, &target);
    target.vx += g_MagicCasterPlace.t[0];
    target.vy += g_MagicCasterPlace.t[1];
    target.vz += g_MagicCasterPlace.t[2];
    ApplyMatrixSV(&g_MagicCasterPlace, &g_MagicKnightViews[g_MagicKnightCount].eye, &eye);
    eye.vx += g_MagicCasterPlace.t[0];
    eye.vy += g_MagicCasterPlace.t[1];
    eye.vz += g_MagicCasterPlace.t[2];
    BattleLookAt(&look, &eye, &target, &g_BattleCameraUp);
    CompMatrix(&look, &g_MagicCasterPlace, &knight->place);
    g_MagicKnightCount++;
}
