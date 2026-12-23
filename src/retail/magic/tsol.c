//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define SPARK_COUNT 6
#define MARCH_START 26
#define MARCH_FRAMES 13
#define SHOT_FRAME 58

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 speedX;
    s16 pad0E;
    s16 speedZ;
    s16 pad12[7];
} MagicSoldierEffect;

extern MagicSoldierEffect g_BattleEffectSlots[];
extern BattleSpriteDesc g_MagicSpark;
extern s32 g_MagicSparkStates[SPARK_COUNT]; // 0: over, 1: not begun, else the row of the texture and the frame
extern s32 g_MagicSparkOffsets[SPARK_COUNT];
extern MATRIX g_MagicSparkMatrix;
extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern SVECTOR g_MagicTargetPos;
extern SVECTOR g_MagicCasterPos;
extern MATRIX g_MagicMatrix;
extern MATRIX g_MagicView;
extern MagicSoldierEffect* g_MagicPageTask;

void MagicSelectPage(void);
void BattleSpawnFloatingIcon(s32 target, s32 icon);

// The sparks at the gun: each begins by chance and shows two pictures.
void MagicDrawSparks(void) {
    MagicSoldierEffect* effect = CURRENT_EFFECT;
    MATRIX matrix;
    s32 chance;
    s32 i;

    CompMatrix(&g_BattleWorldView.m, &g_MagicMatrix, &g_MagicView);
    for (i = 0; i < SPARK_COUNT; i++) {
        if (g_MagicSparkStates[i] == 0) {
            continue;
        }
        if (g_MagicSparkStates[i] == 1) {
            chance = rand() % 2;
            if (chance || effect->frame >= 3) {
                g_MagicSparkStates[i] = (rand() % 6 + 1) << 5;
            }
            continue;
        }
        g_MagicSpark.u = g_MagicSparkStates[i] & 0xF0;
        g_MagicSparkMatrix.t[0] = g_MagicSparkOffsets[i];
        g_MagicSparkMatrix.t[1] = -50;
        g_MagicSparkMatrix.t[2] = -110;
        CompMatrix(&g_MagicView, &g_MagicSparkMatrix, &matrix);
        SetRotMatrix(&g_MagicSparkMatrix);
        SetTransMatrix(&matrix);
        g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
        if (!g_BattlePaused) {
            g_MagicSparkStates[i]++;
        }
        if ((g_MagicSparkStates[i] & 0xF) >= 2) {
            g_MagicSparkStates[i] = 0;
        }
    }
    if (effect->frame >= 4) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// The toy soldier marches three steps from the caster and shoots.
void MagicUpdateSoldier(void) {
    MagicSoldierEffect* effect;
    EffectModelStartEvent* event;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == 4) {
        event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
        event->Pos = effect->pos;
        event->RotY = effect->pos.pad;
    }
    if (effect->frame >= MARCH_START && effect->frame < MARCH_START + MARCH_FRAMES) {
        g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vx += effect->speedX;
        g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vz += effect->speedZ;
        g_MagicMatrix.t[0] = g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vx;
        g_MagicMatrix.t[1] = 0;
        g_MagicMatrix.t[2] = g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vz;
    }
    if (effect->frame == 28 || effect->frame == 33 || effect->frame == 38) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_BattleModels[EFFECT_MODEL_SLOT].rootTrans),
                          0xCC);
    }
    if (effect->frame == SHOT_FRAME) {
        BattleEffectRegister(MagicDrawSparks);
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_BattleModels[EFFECT_MODEL_SLOT].rootTrans),
                          0x1C6);
    }
    if (effect->frame == 70) {
        BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
    }
    if (effect->frame == SHOT_FRAME + 2) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
                BattleSpawnFloatingIcon(i, ((rand() % 2) << 8) | 0x29);
            }
        }
    }
    if (effect->frame >= 75) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// Puts the soldier beside the caster, with the way to the targets.
void MagicBeginMarch(void) {
    MagicSoldierEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    VECTOR scale;
    s32 angle;
    s32 yaw;

    effect->startFrame = EFFECT_DONE;
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &g_MagicCasterPos);
    BattleEntityGetCenter(g_MagicTargets, &g_MagicTargetPos);
    angle = ratan2(g_MagicCasterPos.vx - g_MagicTargetPos.vx, g_MagicCasterPos.vz - g_MagicTargetPos.vz);
    angle = 0x800 - angle;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSoldier)];
    effect->pos = g_MagicCasterPos;
    effect->pos.vx -= (rsin(angle) * 330) >> 12;
    effect->pos.vy = 0;
    effect->pos.vz += (rcos(angle) * 330) >> 12;
    yaw = 0x800 - angle;
    effect->pos.pad = yaw;
    effect->speedX = -((rsin(angle) * 45) >> 12);
    effect->speedZ = (rcos(angle) * 45) >> 12;
    rotation.vx = 0;
    rotation.vy = yaw;
    rotation.vz = 0;
    RotMatrix(&rotation, &g_MagicMatrix);
    scale.vx = scale.vy = scale.vz = 0x4000;
    ScaleMatrix(&g_MagicMatrix, &scale);
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleEffectRegister(MagicBeginMarch);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
}
