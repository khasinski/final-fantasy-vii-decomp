//! PSYQ=3.3 CC1=2.6.3
#include "deadsef.h"

#define PARTY 3
#define DARK_FRAMES 10
#define LIGHT_FRAME 60
#define SPLIT_FRAME 200 // from here on the shards are drawn in place of the actor
#define SHARDS_FRAMES 510
#define WHITE_FRAME 450 // of the shards
#define PULSES 3        // of the actor's colour before he splits

typedef struct {
    u8 pad0[0xC];
    s16 flags;
    u8 padE[0x66];
} MagicActorState;

#define ACTOR_ANIM_STOPPED 2 // the animation of the actor stands still

extern MagicActorState g_BattleActorStates[];
extern s16 g_MagicCameraScript[];
extern MATRIX g_MagicCameraView;
extern u8 g_BattleMenuLocked;

void MagicSpawnCamera(void* script, MATRIX* view, s32 target);

void MagicUpdateSequence(void) {
    MagicEffectSlot* effect = CURRENT_EFFECT;
    s32 frame;
    s32 i;

    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < SPLIT_FRAME) {
            if (frame == 0) {
                g_BattleStageFarColor.r = 0;
                g_BattleStageFarColor.g = 0;
                g_BattleStageFarColor.b = 0;
                BattleFixedPointRampUpdateInit(0x400, DARK_FRAMES);
                g_BattleActorStates[DEAD_ACTOR].flags |= ACTOR_ANIM_STOPPED;
                BattleEffectRegister(MagicUpdateFlicker);
                g_BattleModels[DEAD_ACTOR].colorR = 0xFF;
                g_BattleModels[DEAD_ACTOR].colorG = 0xFF;
                g_BattleModels[DEAD_ACTOR].colorB = 0xFF;
                g_BattleModels[DEAD_ACTOR].blendAlpha = 0;
            }
            if (frame == LIGHT_FRAME) {
                BattleEffectRegister(MagicAddRays);
                BattleEffectRegister(MagicAddFlashes);
            }
            if (frame == SPLIT_FRAME - 1) {
                MagicSplitActor();
                g_BattleModels[DEAD_ACTOR].specialFlags |= BATTLE_MODEL_INACTIVE;
                g_BattleActorStates[DEAD_ACTOR].flags &= ~ACTOR_ANIM_STOPPED;
            }
            g_BattleModels[DEAD_ACTOR].blendAlpha =
                (u32)((rsin((frame << 12) * PULSES / SPLIT_FRAME + 0xC00) + 0x1000) / 2) >> 1;
        } else if ((frame -= SPLIT_FRAME) < SHARDS_FRAMES) {
            if (frame == 0) {
                BattleEffectRegister(MagicDrawShards);
            }
            if (frame == WHITE_FRAME) {
                BattleDetachedRegister(MagicDrawWhite);
            }
        } else {
            g_BattleModels[DEAD_ACTOR].specialFlags =
                (g_BattleModels[DEAD_ACTOR].specialFlags & ~BATTLE_MODEL_INACTIVE) | BATTLE_MODEL_HIDDEN;
            for (i = 0; i < PARTY; i++) {
                g_BattleModels[i].specialFlags =
                    (g_BattleModels[i].specialFlags & ~BATTLE_MODEL_INACTIVE) | BATTLE_MODEL_HIDDEN;
            }
            g_BattleMenuLocked = 0;
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

void MagicStart(void) {
    s32 i;

    BattleGetPartPosition(DEAD_ACTOR, g_BattleModels[DEAD_ACTOR].boneIndices[0], &g_MagicActorPos);
    g_MagicLight.vx = g_MagicActorPos.vx;
    g_MagicLight.vy = g_MagicActorPos.vy;
    g_MagicCameraView.t[0] = g_MagicActorPos.vx;
    g_MagicCameraView.t[1] = g_MagicActorPos.vy;
    g_MagicLight.vz = g_MagicActorPos.vz;
    g_MagicCameraView.t[2] = g_MagicActorPos.vz;
    BattleEffectRegister(MagicUpdateSequence);
    for (i = 0; i < PARTY; i++) {
        g_BattleModels[i].specialFlags |= BATTLE_MODEL_INACTIVE;
    }
    MagicSpawnCamera(g_MagicCameraScript, &g_MagicCameraView, 0);
    g_BattleMenuLocked = 1;
    BattleAkaoCommand(AKAO_PLAY_TWO_SOUNDS, AKAO_PAN_CENTER, 0x2DA, 0x2DB);
}
