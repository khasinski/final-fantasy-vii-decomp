//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[8];
    KnightSkeleton* knight;
    s16 pad18[4];
} KnightEffect;

typedef struct {
    MATRIX mats[2];
    s32 flag;
} KnightBeamWork;

extern KnightEffect g_BattleEffectSlots[];
extern KnightRingDesc g_MagicArthurRing;
extern ModelRenderDesc g_MagicArthurBeam;
extern SVECTOR g_MagicArthurBeamPosA;
extern SVECTOR g_MagicArthurBeamPosB;
extern MATRIX g_MagicArthurBeamScale;
extern KnightBeamWork* g_MagicArthurBeamWork;
extern s32 g_MagicArthurModel[]; // parameter of the model effect

void MagicSpawnSlashRing(KnightRingDesc* desc, SVECTOR* pos);
void MagicSpawnImpactFromBone(KnightSkeleton* skel);
void MagicStepKnightSkeleton(KnightSkeleton* skel);
void MagicSpawnKnightModel(KnightSkeleton* model, s32 flags, s32* param);
void MagicDrawKnight(KnightSkeleton* knight);
void MagicQueueKnightDamage(void);
void MagicDrawArthurFlash(void);

void MagicSpawnArthurRing(s32 actor) {
    SVECTOR pos;

    MagicGetBoneLocalPos(actor, g_BattleModels[actor].boneIndices[0], &pos);
    MagicSpawnSlashRing(&g_MagicArthurRing, &pos);
}

// Two columns of light that become wide and flat.
void MagicDrawArthurBeams(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 t;

    if (frame < 5) {
        t = (frame << 12) / 5;
        g_MagicArthurBeamScale.m[0][0] = g_MagicArthurBeamScale.m[1][1] = g_MagicArthurBeamScale.m[2][2] =
            (MagicEaseZero(t, 0x1F0) * 0x400) >> 12;
    } else if ((frame -= 5) < 20) {
        t = (frame << 12) / 20;
        g_MagicArthurBeamScale.m[0][0] = 0x400 + ((0x7C00 * MagicEaseZero(t, -0x1F0)) >> 12);
        g_MagicArthurBeamScale.m[1][1] = 0x400 + ((-0x400 * MagicEaseZero(t, 0x4FF)) >> 12);
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    RotTrans(&g_MagicArthurBeamPosA, (VECTOR*)g_MagicArthurBeamWork->mats[0].t, &g_MagicArthurBeamWork->flag);
    RotTrans(&g_MagicArthurBeamPosB, (VECTOR*)g_MagicArthurBeamWork->mats[1].t, &g_MagicArthurBeamWork->flag);
    SetRotMatrix(&g_MagicArthurBeamScale);
    SetTransMatrix(&g_MagicArthurBeamWork->mats[0]);
    g_BattlePrim = BattleModelAddPrims(&g_MagicArthurBeam, &g_cDb->otFront[1], 0, g_BattlePrim);
    SetTransMatrix(&g_MagicArthurBeamWork->mats[1]);
    g_BattlePrim = BattleModelAddPrims(&g_MagicArthurBeam, &g_cDb->otFront[1], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// King Arthur, the last knight: descends and strikes all targets.
// The result is never set, but the type is visible in the code.
s32 MagicUpdateArthur(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    KnightSkeleton* knight = effect->knight;
    s32 frame;
    s32 t;

    if (effect->frame != 0) {
        MagicDrawKnight(knight);
    } else {
        MagicSpawnKnightModel(knight, 0x78, g_MagicArthurModel);
    }
    if (!g_BattlePaused) {
        if (effect->frame == 0x6E) {
            BattleEffectRegister(MagicDrawArthurFlash);
        }
        if (effect->frame == 0x70) {
            MagicAnimationRegister(g_MagicTargets, 0, 0, MagicSpawnArthurRing);
            MagicSpawnImpactFromBone(knight);
            MagicQueueKnightDamage();
        }
        frame = effect->frame;
        if (frame < 48) {
            if (frame == 0) {
                knight->pos.vz = -5000;
                knight->pos.vx = 0;
                knight->rot.vy = 0x800;
            }
            t = MagicEaseZero((frame << 12) / 48, 0x180);
            knight->pos.vy = 10000 + ((-12000 * t) >> 12);
            knight->depthCue = 0x1000 - t;
            knight->scale = t;
        } else if ((frame -= 48) < 18) {
            if (frame == 0) {
                knight->pos.vy = -2000;
                knight->depthCue = 0;
                knight->scale = 0x1000;
            }
            if (frame == 5) {
                BattleEffectRegister(MagicDrawArthurBeams);
            }
        } else if ((frame -= 18) >= 54) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        if (effect->frame < 48 || effect->frame >= 48 + 18) {
            MagicStepKnightSkeleton(knight);
        }
        effect->frame++;
    }
}
