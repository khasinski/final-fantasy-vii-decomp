//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[4];
    s16 rotXVel;
    s16 rotZVel;
    s16 velY;
    s16 accelY;
    s16 target;
    s16 pad16[5];
} TifaThrownEffect;

extern TifaThrownEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicDolphinOrigin;
extern SVECTOR g_MagicTargetRotation;
extern u8 g_MagicTargetFlags;
extern SVECTOR g_MagicDolphinTop;
extern SVECTOR g_MagicDolphinBottom;
extern SVECTOR g_MagicTargetCenter;
extern SVECTOR g_MagicTargetPos;
extern s32 g_MagicAttached[NUM_BATTLE_ACTOR];
extern s32 g_MagicAttachedCount;
extern u8 g_MagicAttachedFlags[NUM_BATTLE_ACTOR];

void MagicGetModelExtent(s16 id, s16* top, s16* bottom);

#define THROWN_FLAGS (BATTLE_MODEL_NO_CURSOR | BATTLE_MODEL_NO_SHADOW)

// Throws the target up. It turns about its middle and falls down again; models at the same place, the other parts of
// a large enemy, move with it.
void MagicTifaDolphinTarget(void) {
    SVECTOR offset;
    SVECTOR turned;
    SVECTOR pos;
    MATRIX matrix;
    TifaThrownEffect* effect;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == 0) {
        g_MagicDolphinOrigin = g_BattleModels[effect->target].rootTrans;
        g_MagicTargetRotation = g_BattleModels[effect->target].rootRot;
        g_MagicTargetFlags = g_BattleModels[effect->target].specialFlags;
        g_BattleModels[effect->target].specialFlags |= THROWN_FLAGS;
        g_MagicAttachedCount = 0;
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if (i != effect->target && g_BattleModels[i].rootTrans.vx == g_MagicDolphinOrigin.vx &&
                g_BattleModels[i].rootTrans.vz == g_MagicDolphinOrigin.vz) {
                g_MagicAttachedFlags[i] = g_BattleModels[i].specialFlags;
                g_BattleModels[i].specialFlags |= THROWN_FLAGS;
                g_MagicAttached[g_MagicAttachedCount] = i;
                g_MagicAttachedCount++;
            }
        }
        MagicGetModelExtent(effect->target, &g_MagicDolphinTop.vx, &g_MagicDolphinBottom.vx);
        BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &g_MagicTargetCenter);
        effect->rotXVel = rand() % 180 + 168;
        effect->rotZVel = rand() % 208 + 150;
        effect->velY = -(rand() % 100 + 650);
        effect->accelY = rand() % 14 + 38;
        g_MagicTargetPos.vy = g_MagicDolphinOrigin.vy;
    } else {
        g_MagicTargetPos.vy += effect->velY;
        effect->velY += effect->accelY;
        effect->accelY += effect->accelY >> 4;
        g_BattleModels[effect->target].rootRot.vx += effect->rotXVel;
        g_BattleModels[effect->target].rootRot.vz += effect->rotZVel;
        RotMatrixYXZ(&((BattleModelSub*)&g_BattleModels[effect->target].stageMatrix)->rot, &matrix);
        offset.vx = g_MagicTargetCenter.vx - g_MagicDolphinOrigin.vx;
        offset.vy = g_MagicTargetCenter.vy - g_MagicDolphinOrigin.vy;
        offset.vz = g_MagicTargetCenter.vz - g_MagicDolphinOrigin.vz;
        ApplyMatrixSV(&matrix, &offset, &turned);
        pos.vx = g_MagicDolphinOrigin.vx + offset.vx - turned.vx;
        pos.vy = g_MagicDolphinOrigin.vy + offset.vy - turned.vy + g_MagicTargetPos.vy - g_MagicTargetCenter.vy;
        pos.vz = g_MagicDolphinOrigin.vz + offset.vz - turned.vz;
        if (g_MagicTargetPos.vy < g_MagicDolphinOrigin.vy) {
            if (effect->rotXVel != 0) {
                g_BattleModels[effect->target].rootTrans = pos;
            }
        } else if (effect->rotXVel != 0 && effect->rotZVel != 0) {
            g_BattleModels[effect->target].rootTrans = g_MagicDolphinOrigin;
            g_BattleModels[effect->target].rootTrans.vy = g_MagicDolphinTop.vy;
            g_BattleModels[effect->target].rootRot.vx = 0x800;
            g_BattleModels[effect->target].rootRot.vy = (effect->rotXVel + effect->rotZVel) << 2;
            g_BattleModels[effect->target].rootRot.vz = 0;
            effect->rotXVel = effect->rotZVel = 0;
            BattleQueueTargetImpact(effect->target);
        }
        if (effect->rotZVel < 6) {
            g_BattleWorldView.u.trans.vy = (effect->frame & 1) * 300;
            effect->rotZVel++;
        } else if (effect->rotZVel < 8 && !(effect->frame & 1)) {
            g_BattleWorldView.u.trans.vy = 0;
        }
        for (i = 0; i < g_MagicAttachedCount; i++) {
            g_BattleModels[g_MagicAttached[i]].rootTrans = g_BattleModels[effect->target].rootTrans;
            g_BattleModels[g_MagicAttached[i]].rootRot = g_BattleModels[effect->target].rootRot;
        }
        if (effect->frame >= 31) {
            g_BattleWorldView.u.trans.vy = 0;
            g_BattleModels[effect->target].rootTrans = g_MagicDolphinOrigin;
            g_BattleModels[effect->target].rootRot = g_MagicTargetRotation;
            if (!(g_MagicTargetFlags & BATTLE_MODEL_NO_SHADOW)) {
                g_BattleModels[effect->target].specialFlags &= ~BATTLE_MODEL_NO_SHADOW;
            }
            if (!(g_MagicTargetFlags & BATTLE_MODEL_NO_CURSOR)) {
                g_BattleModels[effect->target].specialFlags &= ~BATTLE_MODEL_NO_CURSOR;
            }
            for (i = 0; i < g_MagicAttachedCount; i++) {
                s32 model = g_MagicAttached[i];

                g_BattleModels[model].rootTrans = g_MagicDolphinOrigin;
                g_BattleModels[model].rootRot = g_MagicTargetRotation;
                if (!(g_MagicAttachedFlags[model] & BATTLE_MODEL_NO_SHADOW)) {
                    g_BattleModels[model].specialFlags &= ~BATTLE_MODEL_NO_SHADOW;
                }
                if (!(g_MagicAttachedFlags[model] & BATTLE_MODEL_NO_CURSOR)) {
                    g_BattleModels[model].specialFlags &= ~BATTLE_MODEL_NO_CURSOR;
                }
            }
            effect->startFrame = EFFECT_DONE;
        }
    }
    effect->frame++;
}
