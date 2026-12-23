//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 scale;
    s16 width;
    s16 pad18[4];
} MagicOdinEffect;

extern MagicOdinEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicStageRotation;
extern MATRIX g_MagicStageMatrix;
extern SVECTOR g_MagicRiderPos;
extern SVECTOR* g_MagicRiderWork; // in the scratchpad

SVECTOR* ApplyMatrixSV(MATRIX* matrix, SVECTOR* in, SVECTOR* out);

// Odin himself: fades in while he comes closer, stands, and fades out after the throw.
void MagicUpdateRider(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    BattleModel* model = &g_BattleModels[3];
    EffectModelStartEvent* event;
    s32 frame;

    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame == 0) {
        event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
        ApplyMatrixSV(&g_MagicStageMatrix, &g_MagicRiderPos, g_MagicRiderWork);
        event->Pos.vx = g_MagicStageMatrix.t[0] + g_MagicRiderWork->vx;
        event->Pos.vy = g_MagicStageMatrix.t[1] + g_MagicRiderWork->vy;
        event->Pos.vz = g_MagicStageMatrix.t[2] + g_MagicRiderWork->vz;
        event->RotY = g_MagicStageRotation.vy + 0x800;
        g_BattleModels[3].colorR = g_BattleModels[3].colorG = g_BattleModels[3].colorB = 0;
    }
    if (frame < 30) {
        g_MagicRiderPos.vy += 33;
        g_MagicRiderPos.vz += 100;
        g_BattleModels[3].blendAlpha = ((((frame + 1) << 12) / 30 * -0x1000) >> 12) + 0x1000;
    } else {
        frame -= 30;
        if (frame >= 150) {
            frame -= 150;
            if (frame < 35) {
                if (frame == 0) {
                    g_BattleModels[3].specialFlags |= 2;
                }
            } else {
                frame -= 35;
                if (frame < 40) {
                    if (frame == 0) {
                        g_BattleModels[3].specialFlags &= ~2;
                    }
                    if (frame == 24) {
                        BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
                        effect->startFrame = EFFECT_DONE;
                    }
                }
            }
        }
    }
    ApplyMatrixSV(&g_MagicStageMatrix, &g_MagicRiderPos, g_MagicRiderWork);
    model->rootTrans.vx = g_MagicStageMatrix.t[0] + g_MagicRiderWork->vx;
    model->rootTrans.vy = g_MagicStageMatrix.t[1] + g_MagicRiderWork->vy;
    model->rootTrans.vz = g_MagicStageMatrix.t[2] + g_MagicRiderWork->vz;
    effect->frame++;
}
