//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 scale;
    s16 growth;
    s16 pad18[4];
} MagicSummonEffect;

#define SUMMON 3

extern MagicSummonEffect g_BattleEffectSlots[];
extern MATRIX g_MagicPlace;
extern SVECTOR g_MagicPlaceAngle;
extern SVECTOR g_MagicSummonPos;
extern SVECTOR* g_MagicSummonWork;
extern s32 g_MagicTargets;
extern u8 g_BattleStageHideFlags;
extern u_long g_MagicTexture[];
extern s16 g_MagicPathA[];
extern s16 g_MagicPathB[];

s32 MagicEaseCamera(s32 t, s32 weights);
void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);
void MagicUpdateScene(void);

// The dragon comes down, rises a little and stays until it leaves.
void MagicMoveSummon(void) {
    MagicSummonEffect* effect = CURRENT_EFFECT;
    BattleModel* model = &g_BattleModels[SUMMON];
    EffectModelStartEvent* event;
    s32 frame;
    s32 t;

    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 84) {
            // not there yet
        } else if ((frame -= 84) < 60) {
            if (frame == 0) {
                event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
                ApplyMatrixSV(&g_MagicPlace, &g_MagicSummonPos, g_MagicSummonWork);
                event->Pos.vx = g_MagicSummonWork->vx + g_MagicPlace.t[0];
                event->Pos.vy = g_MagicSummonWork->vy + g_MagicPlace.t[1];
                event->Pos.vz = g_MagicSummonWork->vz + g_MagicPlace.t[2];
                event->RotY = g_MagicPlaceAngle.vy + 0x800;
                g_BattleModels[SUMMON].scale = 0xC00;
            }
            t = MagicEaseCamera((frame << 12) / 60, 0x280);
            g_MagicSummonPos.vy = (t * 23500 >> 12) - 27500;
        } else if ((frame -= 60) < 65) {
            t = MagicEaseCamera((frame << 12) / 65, -0x1FF);
            g_MagicSummonPos.vy = (t * -3000 >> 12) - 4000;
        } else if ((frame -= 65) < 105) {
            if (frame == 0) {
                g_MagicSummonPos.vy = -7000;
            }
            if (frame == 104) {
                BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
                effect->startFrame = EFFECT_DONE;
            }
        }
        ApplyMatrixSV(&g_MagicPlace, &g_MagicSummonPos, g_MagicSummonWork);
        model->rootTrans.vx = g_MagicSummonWork->vx + g_MagicPlace.t[0];
        model->rootTrans.vy = g_MagicSummonWork->vy + g_MagicPlace.t[1];
        model->rootTrans.vz = g_MagicSummonWork->vz + g_MagicPlace.t[2];
        effect->frame++;
    }
}

void MagicStart(s32 targets, s32 caster) {
    SVECTOR center;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &center);
    if (center.vz < g_BattleModels[caster].rootTrans.vz) {
        g_MagicPlace.t[2] = center.vz + 10000;
        g_MagicPlaceAngle.vy = 0x800;
    } else {
        g_MagicPlace.t[2] = center.vz - 10000;
    }
    RotMatrixYXZ(&g_MagicPlaceAngle, &g_MagicPlace);
    BattleEffectRegister(MagicMoveSummon);
    BattleEffectRegister(MagicUpdateScene);
    if (rand() & 0x100) {
        MagicSpawnCamera(g_MagicPathA, &g_MagicPlace, caster);
    } else {
        MagicSpawnCamera(g_MagicPathB, &g_MagicPlace, caster);
    }
    g_BattleStageHideFlags |= 8;
}
