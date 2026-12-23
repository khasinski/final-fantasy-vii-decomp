//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define HIT_COUNT 15
#define COPY_POSITION(to, from)                                                                                        \
    (to)->vx = (from)->vx, (to)->vy = (from)->vy, (to)->vz = (from)->vz

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14[3];
    s16 kind;
    s16 pad1C;
    s16 caster;
} MagicSwordEffect;

extern MagicSwordEffect g_BattleEffectSlots[];
extern u8 g_BattleTargetSlots[];
extern void* g_BattlePrim;
extern s16 g_MagicJumpFrames[HIT_COUNT + 1];
extern s16 g_MagicHitFrames[HIT_COUNT + 1];
extern s16 g_MagicHit;
extern s16 g_MagicHitDelay;
extern SVECTOR g_MagicPoint;
extern SVECTOR g_MagicCasterPos;
extern s16 g_MagicTarget;
extern s16 g_MagicCaster;

typedef struct {
    s16 slot;
    s16 pad2[7];
    s16 hit;
} MagicHitEvent;

void RotMatrixZYX(SVECTOR* rotation, MATRIX* m);
void BattleSpawnFloatingIconAtPart(s16 actor, s32 icon, s32 scale);
void MagicDrawSequence(void);
void MagicDrawSpark(void);
void MagicUpdatePillar(void);

// The caster appears next to one target after the other, facing it, and strikes: fifteen times in all.
void MagicUpdateSword(void) {
    MagicSwordEffect* effect = CURRENT_EFFECT;
    MagicSwordEffect* child;
    MATRIX matrix;
    SVECTOR rotation;
    s32 flag;
    MagicHitEvent* event;
    s16 angle;
    s16 radius;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (g_MagicHit < HIT_COUNT && effect->frame == g_MagicJumpFrames[g_MagicHit]) {
        g_MagicCaster = effect->caster;
        g_MagicTarget = g_BattleTargetSlots[g_MagicHit];
        COPY_POSITION(&g_MagicPoint, &g_BattleModels[g_MagicTarget].rootTrans);
        angle = rand() % 4096;
        radius = g_BattleModels[g_MagicTarget].collisionRadius + 1500;
        g_MagicCasterPos.vx = g_MagicPoint.vx + ((rsin(angle) * radius) >> 12);
        g_MagicCasterPos.vy = 0;
        g_MagicCasterPos.vz = g_MagicPoint.vz + ((rcos(angle) * radius) >> 12);
        COPY_POSITION(&g_BattleModels[effect->caster].rootTrans, &g_MagicCasterPos);
        setVector(&g_BattleModels[effect->caster].rootRot, 0, angle, 0);
        g_MagicHitDelay = g_MagicHitFrames[g_MagicHit] - g_MagicJumpFrames[g_MagicHit];
        BattleSpawnBlinkEffect(
            &g_BattleModels[g_MagicCaster].boneTransforms[g_BattleModels[g_MagicCaster].boneIndices[6]], 200, 0x208020,
            4, g_MagicJumpFrames[g_MagicHit + 1] - g_MagicJumpFrames[g_MagicHit]);
    }
    if (g_MagicHitDelay > 0 && --g_MagicHitDelay == 0) {
        event = (MagicHitEvent*)BattleEventQueuePush(10);
        event->slot = g_MagicTarget;
        event->hit = g_MagicHit;
        BattleSpawnFloatingIconAtPart(g_MagicTarget, 0x23, 0xC00);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSequence)];
        BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &child->pos);
        child->kind = rand() % 3;
        for (i = 0; i < 30; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
            BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &child->pos);
            g_MagicPoint.vx = 0;
            g_MagicPoint.vy = 0;
            g_MagicPoint.vz = rand() % 200 + 200;
            rotation.vx = rand() % 4096;
            rotation.vy = rand() % 4096;
            rotation.vz = 0;
            RotMatrixZYX(&rotation, &matrix);
            matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            RotTransSV(&g_MagicPoint, &child->velocity, &flag);
            child->kind = rand() % 3;
        }
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePillar)];
        BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &child->pos);
        child->pos.vy = 0;
        g_AkaoCmd.opcode = 0x21;
        g_AkaoCmd.params[0] = BattlePositionToStereoPan(&g_MagicPoint);
        g_AkaoCmd.params[1] = 0x155;
        g_AkaoCmd.params[2] = 0x142;
        AkaoExec();
        g_BattlePrim = BattleAddScreenFlash(0x80, 0x80, 0x80);
        g_MagicHit++;
    }
    if (++effect->frame == 170) {
        BattleFixedPointRampUpdateInit(0, 10);
        effect->startFrame = EFFECT_DONE;
    }
}
