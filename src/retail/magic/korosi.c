//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define TARGET_COUNT 10
#define STAB_COUNT 3
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 size;
    s16 width;
    s16 height;
    s16 depth;
    s16 stab;
    s16 pad16[5];
} MagicStabEffect;

extern MagicStabEffect g_BattleEffectSlots[];
extern VECTOR g_MagicForward;
extern VECTOR g_MagicStabOffsets[STAB_COUNT];
extern SpriteRenderDesc g_MagicSkull;
extern SpriteRenderDesc g_MagicStab;
extern s32 g_MagicTarget;
extern MATRIX g_MagicFacing;
extern s32 g_MagicFacingPending;
extern SVECTOR g_BattleCameraPos;
extern MagicStabEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);
s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);

void MagicDrawSkull(void) {
    MagicStabEffect* effect = CURRENT_EFFECT;
    MATRIX* view;
    DR_MODE* mode;
    s32 level;

    if (effect->frame < 6) {
        level = effect->frame * 16;
    } else if (effect->frame >= 17) {
        level = 0x60 - (effect->frame - 17) * 12;
    } else {
        level = 0x60;
    }
    g_MagicSkull.color.r = g_MagicSkull.color.g = g_MagicSkull.color.b = level;
    view = BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 2));
    if (view->t[2] > 0) {
        mode = g_MagicPrimBuffer;
        SetDrawMode(mode, 0, 1, 0x20, 0);
        addPrim(&g_cDb->ot[view->t[2] >> 4], mode);
        mode++;
    }
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSkull, g_cDb->ot, 12, mode);
    if (effect->frame >= 25) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawStab(void) {
    MagicStabEffect* effect = CURRENT_EFFECT;

    g_MagicStab.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 2));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicStab, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 11) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Three stabs around the target on the plane that faces the camera, then the skull.
void MagicUpdateStabs(void) {
    MagicStabEffect* effect;
    MagicStabEffect* child;
    VECTOR direction;
    VECTOR toCamera;
    VECTOR axis;
    SVECTOR offset;
    s32 distance;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == 2 || effect->frame == 6 || effect->frame == 9) {
        if (g_MagicFacingPending) {
            direction.vx = g_BattleCameraPos.vx - effect->pos.vx;
            direction.vy = 0;
            direction.vz = g_BattleCameraPos.vz - effect->pos.vz;
            VectorNormal(&direction, &toCamera);
            MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicForward, &toCamera, &axis), &g_MagicFacing, &axis);
            g_MagicFacingPending = 0;
        }
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawStab)];
        child->pos = effect->pos;
        distance = rand() % (effect->size >> 1) + (effect->size >> 1);
        offset.vx = (distance * g_MagicStabOffsets[effect->stab].vx) >> 12;
        offset.vy = (distance * g_MagicStabOffsets[effect->stab].vy) >> 12;
        offset.vz = 0;
        ApplyMatrixSV(&g_MagicFacing, &offset, &offset);
        child->pos.vx += offset.vx;
        child->pos.vy += offset.vy;
        child->pos.vz += offset.vz;
        distance = rand() % 2048 + 0xA00;
        child->size = ((effect->size << 12) / 350 * distance) >> 12;
        effect->stab++;
    }
    if (effect->frame == 2) {
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x1A5);
    }
    if (effect->frame == 12) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSkull)];
        child->pos = effect->pos;
        child->size = (effect->size << 12) / 800;
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x1A4);
    }
    if (effect->frame == 35) {
        BattleQueueTargetImpact(g_MagicTarget);
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x1A8);
    }
    if (effect->frame >= 40) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicBeginAnimation(void) {
    MagicStabEffect* effect;
    s32 radius;
    s32 i;

    effect = CURRENT_EFFECT;
    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateStabs)];
    BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &effect->pos);
    radius = g_BattleModels[g_MagicTarget].collisionRadius + 224;
    if (radius > 1266) {
        radius = 1266;
    }
    effect->size = radius;
    effect->width = radius * 2;
    effect->stab = 0;
    effect->height = -(effect->pos.vy >> 1);
    effect->depth = effect->height * 2;
    for (i = 0; i < STAB_COUNT; i++) {
        VectorNormal(&g_MagicStabOffsets[i], &g_MagicStabOffsets[i]);
    }
}

// Only the first target is struck.
void MagicStart(s32 targets, s32 caster) {
    s32 count;
    s32 i;

    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    for (i = 0, count = 0; i < TARGET_COUNT; i++) {
        if ((targets >> i) & 1) {
            count++;
            if (count == 1) {
                g_MagicTarget = i;
            }
        }
    }
    BattleEffectRegister(MagicBeginAnimation);
    g_MagicFacingPending = 1;
}
