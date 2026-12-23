//! PSYQ=3.3 CC1=2.6.3
#include "alex_beam.h"

#define RING_COUNT 20
#define RUBBLE_COUNT 40
#define SWEEP_STEPS 30
#define SWEEP_SPEED (0xE00 / SWEEP_STEPS)

// Has a file of the effect loaded while the effect runs.
typedef struct {
    s16 pad00[6];
    u_long* buffer;
    s16 file;
} AlexLoadEvent;

typedef union {
    EffectModelStartEvent start;
    AlexLoadEvent load;
} AlexEvent;

extern SVECTOR g_MagicFootPos[2];
extern SVECTOR* g_MagicCrackCenter;
extern u_long g_MagicBeamTexture[];

void BattleWaitCdrom(void);
void MagicShakeCamera(void);
void MagicDrawPit(void);
void MagicSpawnSwirlSmoke(void);
void MagicSpawnDebris(void);
s32 MagicSpawnFallingSmoke(void);

void MagicUpdateAlexander(void) {
    AlexEffect* effect = CURRENT_EFFECT;
    AlexEffect* child;
    AlexEvent* event;
    s32 frame;
    s32 i;
    s32 j;
    s32 angle;
    s32 distance;

    CompMatrix(&g_BattleWorldView.m, &g_MagicScene, &g_MagicView);
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 105) {
        g_BattleStageFarColor.r = 0;
        g_BattleStageFarColor.g = 0;
        g_BattleStageFarColor.b = 0;
        BattleFixedPointRampUpdateInit(0x400, 50);
    }
    frame = effect->frame;
    if (frame < 5) {
    } else if ((frame -= 5) < 10) {
        if (frame == 0) {
            BattleEffectRegister(MagicDrawPit);
            BattleEffectRegister(MagicSpawnSwirlSmoke);
            BattleEffectRegister(MagicShakeCamera);
            BattleAkaoCommand(0x22, 0x40, 0x20D, 0x20E, 0x20F);
        }
    } else if ((frame -= 10) < 30) {
        if (frame == 28) {
            event = (AlexEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
            event->start.Pos.vx = 0;
            event->start.Pos.vy = 20000;
            event->start.Pos.vz = g_MagicScene.t[2];
            event->start.RotY = g_MagicSceneRotation.vy + 0x800;
        }
        if (frame == 29) {
            g_BattleModels[ALEX_MODEL].colorR = g_BattleModels[ALEX_MODEL].colorG =
                g_BattleModels[ALEX_MODEL].colorB = 0;
            g_BattleModels[ALEX_MODEL].blendAlpha = 0x1000;
            BattleEffectRegister(MagicRaiseAlexander);
        }
    } else if ((frame -= 30) < 30) {
    } else if ((frame -= 30) < 30) {
        if (frame == 0) {
            BattleEffectRegister(MagicSpawnDebris);
        }
        if (frame == 10) {
            BattleAkaoCommand(0x22, 0x40, 0x210, 0x211, 0x212);
        }
    } else if ((frame -= 30) < 40) {
        if (frame == 0) {
            BattleEffectRegister((void (*)(void))MagicSpawnFallingSmoke);
        }
    } else if ((frame -= 40) < 10) {
    } else if ((frame -= 10) < 35) {
        if (frame == 24) {
            // He comes down on his feet: a ring of dust around each of them.
            BattleEffectRegister(MagicJoltCamera);
            for (i = 0; i < RING_COUNT; i++) {
                for (j = 0; j < 2; j++) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDampedSmoke)];
                    angle = (i << 12) / RING_COUNT + rand() % 204;
                    child->pos.vx = g_MagicFootPos[j].vx + ((rsin(angle) * 800) >> 12);
                    child->pos.vy = 0;
                    child->pos.vz = g_MagicFootPos[j].vz + ((rcos(angle) * 800) >> 12);
                    distance = rand() % 50 + 50;
                    child->velocity.vx = (distance * rsin(angle)) >> 12;
                    child->velocity.vy = -(rand() % 20 + 30);
                    child->velocity.vz = (distance * rcos(angle)) >> 12;
                    child->scale = rand() % 0x2000 + 0x2000;
                }
            }
        }
        if (frame == 0) {
            BattleAkaoCommand(0x22, 0x40, 0x213, 0x214, 0x215);
        }
    } else if ((frame -= 35) < 25) {
        if (frame == 0) {
            BattleEffectRegister((void (*)(void))MagicSpawnMouthSmoke);
        }
    } else if ((frame -= 25) < 30) {
        if (frame == 0) {
            BattleSetLoadTimToVram(g_MagicBeamTexture, 0, 0, 0);
        }
        if (frame == 1) {
            // The texture of the ground is loaded over the used one.
            event = (AlexEvent*)BattleEventQueuePush(BATTLE_EVENT_LOAD_FILE);
            event->load.file = 1;
            event->load.buffer = g_MagicTexture;
        }
        if (frame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicSweepBeam)];
            child->startFrame = 0;
            angle = child->pos.vx = rand() & 0xFFF;
            child->velocity.vx = SWEEP_SPEED;
            child->pos.vy = rand() % 0x800 - 0x400;
            child->velocity.vy = -(rand() % 0x2000 + 0x1000) / SWEEP_STEPS;
            child->pos.vz = rand() % 0x100 + 0x180;
            child->scale = rand() % 1000 + 1000;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicSweepBeam)];
            child->startFrame = 1;
            child->pos.vx = angle + (rand() & 0x7FF) + 0x400;
            child->velocity.vx = SWEEP_SPEED;
            child->pos.vy = rand() % 0x800 - 0x400;
            child->velocity.vy = (rand() % 0x2000 + 0x1000) / SWEEP_STEPS;
            child->pos.vz = -(rand() % 0x100 + 0x180);
            child->scale = rand() % 1000 + 1000;
            BattleAkaoCommand(0x22, 0x40, 0x216, 0x217, 0x218);
        }
    } else if ((frame -= 30) < 5) {
        if (frame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlastBall)];
            child->pos.vx = 0;
            child->pos.vy = 0;
            child->pos.vz = ALEX_TARGET_Z;
            BattleEffectRegister(MagicSpawnSpikes);
        }
    } else if ((frame -= 5) < 20) {
        if (frame == 0) {
            BattleEffectRegister(MagicDrawPillar);
            for (i = 0; i < RUBBLE_COUNT; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRubble)];
                child->startFrame = rand() % 3;
                angle = rand() & 0xFFF;
                distance = rand() % 4500 + 500;
                child->pos.vx = (distance * rsin(angle)) >> 12;
                child->pos.vy = 0;
                child->pos.vz = ((distance * rcos(angle)) >> 12) + ALEX_TARGET_Z;
                child->velocity.vy = -(rand() % 600 + 100);
                child->rise = -(rand() % 600 + 200);
                child->scale = rand() % 0x200 + 80;
                child->spin.all = rand() & 0xFFFFFF;
            }
            for (i = 0; i < CRACK_COUNT; i++) {
                angle = rand() & 0xFFF;
                distance = rand() % 4500 + 500;
                g_MagicCrackCenter->vx = (distance * rsin(angle)) >> 12;
                g_MagicCrackCenter->vz = ((distance * rcos(angle)) >> 12) + ALEX_TARGET_Z;
                for (j = 0; j < 3; j++) {
                    angle += rand() % 0x500 + 0x200;
                    g_MagicCracks[i][j].vx = g_MagicCrackCenter->vx + ((rsin(angle) * 1000) >> 12);
                    g_MagicCracks[i][j].vy = 0;
                    g_MagicCracks[i][j].vz = g_MagicCrackCenter->vz + ((rcos(angle) * 1000) >> 12);
                }
            }
            BattleEffectRegister(MagicDrawCracks);
        }
        if (frame == 19) {
            BattleWaitCdrom();
            BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
        }
    } else if ((frame -= 20) < 21) {
        if (frame == 0) {
            BattleEffectRegister(MagicDrawWhiteout);
        }
        if (frame == 2) {
            BattleFixedPointRampInit(10);
        }
        if (frame == 19) {
            BattleFixedPointRampUpdateInit(0, 1);
            BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
        }
    } else {
        g_BattleStageHideFlags = 0;
        BattleFixedPointRampReconfigure(8);
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
