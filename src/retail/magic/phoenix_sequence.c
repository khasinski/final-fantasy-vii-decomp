//! PSYQ=3.3 CC1=2.6.3
#include "phoenix.h"
#include "phoenix_work.h"

#define SEAT_BONE 10 // of the bird that carries the camera

// The parts of the summon, in frames. MagicUpdateSequence walks through them.
#define PICTURE_FRAMES 10 // the ground is drawn into its texture
#define FLAME_FRAMES 45
#define PILLAR_FRAMES 20
#define RISE_FRAMES 20
#define RIDE_FRAMES 25
#define BURST_FRAMES 10
#define GLOW_FRAMES 20
#define PASS_FRAMES 20
#define LEAVE_FRAMES 45

typedef struct {
    s16 pad[2];
    SVECTOR pos;
    s16 padC[2];
    s16 direction;
} MagicSummonEvent;

extern SVECTOR g_BattleCameraPos;
extern SVECTOR g_MagicGroundCenter; // vy: how far above it the picture is taken
extern RECT g_MagicGroundRect;
extern SVECTOR g_MagicSeat[2];
extern MagicWork* g_MagicWork;

void MagicRenderGround(SVECTOR* pos, RECT* rect);
void MagicBuildGround(void);
void MagicDrawGround(void);
void MagicDrawFlame(void);
void MagicDrawPillar(void);
void MagicAddEmbers(void);
void MagicAddFeathers(void);
void MagicRaiseModel(void);
void MagicDrawHalo(void);
void MagicDrawBurst(void);
void MagicDrawGlow(void);
void MagicAddRays(void);
void MagicDrawBird(void);
void MagicAddWaves(void);

// Runs the summon: each part starts what belongs to it in its first frame.
void MagicUpdateSequence(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    MagicSpriteEffect* added;
    MagicSummonEvent* event;
    s32 frame;
    s32 i;

    CompMatrix(&g_BattleWorldView.m, &g_MagicLocal, &g_MagicView);
    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < PICTURE_FRAMES) {
            if (frame == 0) {
                g_MagicGroundCenter.vy = ReadGeomScreen() * 24;
                MagicRenderGround(&g_MagicGroundCenter, &g_MagicGroundRect);
                MagicBuildGround();
            }
        } else if ((frame -= PICTURE_FRAMES) < FLAME_FRAMES) {
            if (frame == 0) {
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlame)];
                added->pos.vx = 0;
                added->pos.vy = -3125;
                added->pos.vz = 0;
                added->velocity.vx = 0;
                added->velocity.vy = 156;
                added->velocity.vz = 0;
                added->scale = 0x1000;
                BattleEffectRegister(MagicDrawGround);
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x1F1, 0x1F2, 0x1F3);
            }
        } else if ((frame -= FLAME_FRAMES) < PILLAR_FRAMES) {
            if (frame == 0) {
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x1F4, 0x1F5, 0x1F6);
            }
            if (frame == 0) {
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPillar)];
                added->pos.vx = 0;
                added->pos.vy = 0;
                added->pos.vz = 0;
            }
            if (frame == PILLAR_FRAMES - 1) {
                event = (MagicSummonEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
                event->pos.vx = g_MagicLocal.t[0];
                event->pos.vy = -1000;
                event->pos.vz = g_MagicLocal.t[2];
                event->direction = g_MagicAngles.vy ^ 0x800;
            }
        } else if ((frame -= PILLAR_FRAMES) < RISE_FRAMES) {
            if (frame == 0) {
                BattleEffectRegister(MagicAddEmbers);
                BattleEffectRegister(MagicAddFeathers);
                BattleEffectRegister(MagicRaiseModel);
                BattleEffectRegister(MagicDrawHalo);
            }
        } else if ((frame -= RISE_FRAMES) < RIDE_FRAMES) {
            if (frame < 15) {
                // The camera rides on the bird.
                BattleComputeRelativeMatrix(&g_BattleWorldView.m,
                                            &g_BattleModels[EFFECT_MODEL_SLOT].boneTransforms[SEAT_BONE].m, &g_MagicWork->matrix);
                SetRotMatrix(&g_MagicLocal);
                SetTransMatrix(&g_MagicWork->matrix);
                RotTrans(&g_MagicSeat[0], &g_MagicWork->world, (long*)&g_MagicWork->flag);
                g_BattleCameraTarget.vx = g_MagicWork->world.vx;
                g_BattleCameraTarget.vy = g_MagicWork->world.vy;
                g_BattleCameraTarget.vz = g_MagicWork->world.vz;
                RotTrans(&g_MagicSeat[1], &g_MagicWork->world, (long*)&g_MagicWork->flag);
                g_BattleCameraPos.vx = g_MagicWork->world.vx;
                g_BattleCameraPos.vy = g_MagicWork->world.vy;
                g_BattleCameraPos.vz = g_MagicWork->world.vz;
            }
        } else if ((frame -= RIDE_FRAMES) < BURST_FRAMES) {
            if (frame == 0) {
                BattleEffectRegister(MagicDrawBurst);
                for (i = 0; i < BURST_SPARKS; i++) {
                    g_MagicBurst[i].pos.vx = 0;
                    g_MagicBurst[i].pos.vy = -2000;
                    g_MagicBurst[i].pos.vz = 0;
                    g_MagicBurst[i].scale = rand() % 1024 + 512;
                    g_MagicWork->point.vx = rand() & 0x1FF;
                    g_MagicWork->point.vy = 0;
                    g_MagicWork->point.vz = rand() % 4096;
                    RotMatrixYXZ(&g_MagicWork->point, &g_MagicWork->matrix);
                    g_MagicWork->point.vx = 0;
                    g_MagicWork->point.vy = -(rand() % 200 + 300);
                    g_MagicWork->point.vz = 0;
                    ApplyMatrixSV(&g_MagicWork->matrix, &g_MagicWork->point, &g_MagicBurst[i].velocity);
                }
            }
        } else if ((frame -= BURST_FRAMES) < GLOW_FRAMES) {
            if (frame == 0) {
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlow)];
                added->pos.vx = 0;
                added->pos.vy = -3000;
                added->pos.vz = 0;
            }
        } else if ((frame -= GLOW_FRAMES) < PASS_FRAMES) {
            if (frame == 0) {
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x1F7, 0x1F8, 0x1F9);
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicAddRays)];
                added->pos.vx = 0;
                added->pos.vy = -3000;
                added->pos.vz = -1000;
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBird)];
                added->pos.vx = 0;
                added->pos.vy = -3000;
                added->pos.vz = 14000;
                added->velocity.vx = 0;
                added->velocity.vy = -3000;
                added->velocity.vz = -7000;
                BattleEffectRegister(MagicAddWaves);
            }
        } else if ((frame -= PASS_FRAMES) < LEAVE_FRAMES) {
            if (frame == 43) {
                BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
            }
        } else {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if ((g_MagicTargets >> i) & 1) {
                    BattleQueueTargetImpact(i);
                }
            }
            g_BattleStageHideFlags = 0;
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}
