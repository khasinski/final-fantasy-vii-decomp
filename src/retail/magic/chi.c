//! PSYQ=3.3 CC1=2.6.3
#include "chi.h"

#define ROUND_COUNT 10
#define ATTACK_FRAMES 130
#define TARGET_DISTANCE 1500 // of the caster, from the edge of the target
#define MODEL_POS(index) ((SVECTOR*)((u8*)&g_BattleModels->rootTrans + (index) * sizeof(BattleModel)))
#define MODEL_ROTATION(index) ((SVECTOR*)((u8*)&g_BattleModels->rootRot + (index) * sizeof(BattleModel)))

extern s16 g_MagicRoundFrames[ROUND_COUNT + 2];
extern s16 g_MagicHitFrames[ROUND_COUNT];
extern s16 g_MagicRound;
extern s16 g_MagicHitDelay;
extern SVECTOR g_MagicTargetPos;
extern SVECTOR g_MagicBeside;
extern s16 g_MagicTarget;
extern s16 g_MagicCaster;
extern s16 g_MagicTargets;
extern SVECTOR g_MagicCenter;
extern u_long g_MagicTexture[];
extern u8 g_BattleTargetSlots[]; // targets in the order they are hit

void BattleSpawnBlinkEffect(BattleModelSub* bone, s16 length, s32 color, s16 fadeFrames, s32 duration);
void MagicDrawBattleImpact(void);

// The caster is put beside a target, anywhere around it, before every hit.
void MagicUpdateDash(void) {
    MagicDashEffect* effect = CURRENT_EFFECT;
    TargetSequenceEvent* event;
    SVECTOR* targetPos;
    s16 angle;
    s16 distance;

    if (g_BattlePaused) {
        return;
    }
    if (g_MagicRound < ROUND_COUNT && effect->frame == g_MagicRoundFrames[g_MagicRound]) {
        g_MagicCaster = effect->caster;
        g_MagicTarget = g_BattleTargetSlots[g_MagicRound];
        targetPos = MODEL_POS(g_MagicTarget);
        g_MagicTargetPos.vx = targetPos->vx;
        g_MagicTargetPos.vy = targetPos->vy;
        g_MagicTargetPos.vz = targetPos->vz;
        angle = rand() % 4096;
        distance = g_BattleModels[g_MagicTarget].collisionRadius + TARGET_DISTANCE;
        g_MagicBeside.vx = g_MagicTargetPos.vx += (rsin(angle) * distance) >> 12;
        g_MagicBeside.vy = 0;
        g_MagicBeside.vz = g_MagicTargetPos.vz += (rcos(angle) * distance) >> 12;
        MODEL_POS(effect->caster)->vx = g_MagicBeside.vx;
        MODEL_POS(effect->caster)->vy = g_MagicBeside.vy;
        MODEL_POS(effect->caster)->vz = g_MagicBeside.vz;
        MODEL_ROTATION(effect->caster)->vx = 0;
        MODEL_ROTATION(effect->caster)->vy = angle;
        MODEL_ROTATION(effect->caster)->vz = 0;
        g_MagicHitDelay = g_MagicHitFrames[g_MagicRound] - g_MagicRoundFrames[g_MagicRound];
        BattleSpawnBlinkEffect(
            &g_BattleModels[g_MagicCaster].boneTransforms[g_BattleModels[g_MagicCaster].boneIndices[6]],
            200, 0x208020, 4,
            g_MagicRoundFrames[g_MagicRound + 1] - g_MagicRoundFrames[g_MagicRound]);
    }
    if (g_MagicHitDelay > 0 && --g_MagicHitDelay == 0) {
        event = (TargetSequenceEvent*)BattleEventQueuePush(BATTLE_EVENT_TARGET_SEQUENCE);
        event->target = g_MagicTarget;
        event->hit = g_MagicRound;
        BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0],
                              &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBattleImpact)].pos);
        g_AkaoCmd.opcode = AKAO_PLAY_TWO_SOUNDS;
        g_AkaoCmd.params[0] = BattlePositionToStereoPan(&g_MagicBeside);
        g_AkaoCmd.params[1] = 0x159;
        g_AkaoCmd.params[2] = 0x142;
        AkaoExec();
        g_MagicRound++;
    }
    if (++effect->frame == ATTACK_FRAMES) {
        BattleFixedPointRampUpdateInit(0, 10);
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &g_MagicCenter);
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDash)].caster = caster;
    g_BattleStageFarColor.b = g_BattleStageFarColor.g = 0;
    g_BattleStageFarColor.r = 0x40;
    BattleFixedPointRampUpdateInit(0x1000, 10);
}
