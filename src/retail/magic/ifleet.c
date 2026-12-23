//! PSYQ=3.5
#include "ifleet.h"

#define ACTOR_COUNT 10
#define MOUTH_BONE 5
#define SMOKE_COUNT 2 // puffs in a frame, one to each side

// Phases of the summon, in frames. MagicUpdateIfleet walks through them.
#define DARKEN_LENGTH 4
#define COCOON_LENGTH 10
#define APPEAR_LENGTH 10
#define RISE_LENGTH 20
#define ROAR_LENGTH 50
#define PAUSE_LENGTH 21
#define BREATHE_LENGTH 29
#define DIVE_LENGTH 18
#define CHARGE_LENGTH 20
#define BURN_LENGTH 15
#define IMPACT_LENGTH 15

typedef struct {
    MATRIX matrix;
    VECTOR pos;
    long flag;
} IfleetMouthWork;

extern IfleetEffect g_BattleEffectSlots[];
extern u8 g_BattleStageHideFlags;
extern u_long g_MagicTexture[];
extern s16 g_MagicCameraScript1[];
extern s16 g_MagicCameraScript2[];
extern SVECTOR g_MagicPlaceAngles;
extern s32 g_MagicTargets;
extern SpriteRenderDesc g_MagicSmoke;
extern SVECTOR* g_MagicSmokeWork;
extern SVECTOR g_MagicSmokeVelocities[SMOKE_COUNT];
extern SVECTOR g_MagicMouthOffset;
extern IfleetMouthWork* g_MagicMouthWork;

void MagicDrawIfleetCocoon(void);
void MagicDrawIfleetPillar(void);
void MagicDrawIfleetShells(void);
void MagicMoveIfrit(void);
void MagicDrawIfleetRing(void);
void MagicDrawIfleetFireball(void);
void MagicDrawIfleetCharge(void);
void MagicSpawnIfleetFlames(void);
void MagicDrawIfleetHeat(void);
void MagicSpawnCamera(s16* script, MATRIX* place, s32 actor);

// A puff of smoke that slows down and falls.
void MagicDrawIfleetSmoke(void) {
    IfleetEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    BattleSetBillboardMatrix(&slot->pos, slot->scale, 0);
    g_MagicSmoke.frameIndex = slot->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= 16) {
            slot->state = EFFECT_DONE;
            return;
        }
        ApplyMatrixSV(&g_MagicPlace, &slot->velocity, g_MagicSmokeWork);
        slot->pos.vx -= g_MagicSmokeWork->vx;
        slot->pos.vy += g_MagicSmokeWork->vy;
        slot->pos.vz -= g_MagicSmokeWork->vz;
        slot->velocity.vx = slot->velocity.vx * 15 >> 4;
        slot->velocity.vy = slot->velocity.vy * 15 >> 4;
        slot->velocity.vz = (slot->velocity.vz * 15 >> 4) + 5;
    }
}

// Plays the summon: starts each part of the scene at its frame.
void MagicUpdateIfleet(void) {
    IfleetEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    IfleetEffect* child;
    EffectModelStartEvent* event;
    s32 frame;
    s32 i;

    CompMatrix(&g_BattleWorldView.m, &g_MagicPlace, &g_MagicView);
    if (g_BattlePaused) {
        return;
    }
    frame = slot->frame;
    if (frame < DARKEN_LENGTH) {
        if (frame == 0) {
            BattleFixedPointRampUpdateInit(0x400, DARKEN_LENGTH);
            g_BattleStageFarColor.r = 0x80;
            g_BattleStageFarColor.g = 0;
            g_BattleStageFarColor.b = 0;
        }
    } else if ((frame -= DARKEN_LENGTH) < COCOON_LENGTH) {
        if (frame == 0) {
            BattleEffectRegister(MagicDrawIfleetCocoon);
            BattleAkaoCommand(0x22, 0x40, 0x1AC, 0x1AD, 0x1AE);
        }
    } else if ((frame -= COCOON_LENGTH) < APPEAR_LENGTH) {
        if (frame == 0) {
            event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
            event->Pos.vx = g_MagicPlace.t[0];
            event->Pos.vy = g_MagicPlace.t[1];
            event->Pos.vz = g_MagicPlace.t[2];
            event->RotY = g_MagicPlaceAngles.vy ^ 0x800;
            BattleEffectRegister(MagicDrawIfleetPillar);
            BattleEffectRegister(MagicDrawIfleetShells);
            BattleEffectRegister(MagicMoveIfrit);
        }
    } else if ((frame -= APPEAR_LENGTH) < RISE_LENGTH) {
    } else if ((frame -= RISE_LENGTH) < ROAR_LENGTH) {
        if (frame == 0) {
            BattleAkaoCommand(0x22, 0x40, 0x1AF, 0x1B0, 0x1B1);
        }
        if (frame < 5) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawIfleetRing)];
            child->pos.vx = 0;
            child->pos.vy = rand() % 1000 - 3500;
            child->pos.vz = 0;
            child->velocity.vx = 0;
            child->velocity.vy = rand() & 0xFFF;
            child->velocity.vz = 0;
            child->scale = rand() % 128 + 0x180;
        }
    } else if ((frame -= ROAR_LENGTH) < PAUSE_LENGTH) {
        if (frame == 0) {
            BattleAkaoCommand(0x22, 0x40, 0x1B2, 0x1B3, 0x1B4);
        }
    } else if ((frame -= PAUSE_LENGTH) < BREATHE_LENGTH) {
        BattleComputeRelativeMatrix(&g_BattleWorldView.m,
                                    &g_BattleModels[EFFECT_MODEL_SLOT].boneTransforms[MOUTH_BONE].m,
                                    &g_MagicMouthWork->matrix);
        SetRotMatrix(&g_MagicMouthWork->matrix);
        SetTransMatrix(&g_MagicMouthWork->matrix);
        RotTrans(&g_MagicMouthOffset, &g_MagicMouthWork->pos, &g_MagicMouthWork->flag);
        for (i = 0; i < SMOKE_COUNT; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawIfleetSmoke)];
            child->pos.vx = g_MagicMouthWork->pos.vx;
            child->pos.vy = g_MagicMouthWork->pos.vy;
            child->pos.vz = g_MagicMouthWork->pos.vz;
            child->velocity.vx = g_MagicSmokeVelocities[i].vx + rand() % 10 - 5;
            child->velocity.vy = g_MagicSmokeVelocities[i].vy + rand() % 10 - 5;
            child->velocity.vz = g_MagicSmokeVelocities[i].vz + rand() % 10 - 5;
            child->scale = rand() % 512 + 0x200;
        }
    } else if ((frame -= BREATHE_LENGTH) < DIVE_LENGTH) {
        if (frame == 0) {
            BattleEffectRegister(MagicDrawIfleetFireball);
        }
    } else if ((frame -= DIVE_LENGTH) < CHARGE_LENGTH) {
        if (frame == 0) {
            BattleEffectRegister(MagicDrawIfleetCharge);
            BattleAkaoCommand(0x22, 0x40, 0x1B5, 0x1B6, 0x1B7);
        }
    } else if ((frame -= CHARGE_LENGTH) < BURN_LENGTH) {
        if (frame == 0) {
            BattleEffectRegister(MagicSpawnIfleetFlames);
            BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
        }
    } else if ((frame -= BURN_LENGTH) < IMPACT_LENGTH) {
        if (frame == 0) {
            for (i = 0; i < ACTOR_COUNT; i++) {
                if ((g_MagicTargets >> i) & 1) {
                    BattleQueueTargetImpact(i);
                }
            }
            BattleEffectRegister(MagicDrawIfleetHeat);
        }
    } else {
        BattleFixedPointRampUpdateInit(0, DARKEN_LENGTH);
        g_BattleStageHideFlags = 0;
        slot->state = EFFECT_DONE;
    }
    slot->frame++;
}

void MagicStart(s32 targets, s32 caster) {
    SVECTOR* center = (SVECTOR*)0x1F800000;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicPlace.t[0] = g_MagicPlace.t[1] = 0;
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, center);
    if (center->vz < g_BattleModels[caster].rootTrans.vz) {
        g_MagicPlace.t[2] = center->vz + 5000;
        g_MagicPlaceAngles.vy = 0x800;
    } else {
        g_MagicPlace.t[2] = center->vz - 5000;
    }
    RotMatrixYXZ(&g_MagicPlaceAngles, &g_MagicPlace);
    BattleEffectRegister(MagicUpdateIfleet);
    if (rand() & 0x100) {
        MagicSpawnCamera(g_MagicCameraScript1, &g_MagicPlace, caster);
    } else {
        MagicSpawnCamera(g_MagicCameraScript2, &g_MagicPlace, caster);
    }
    g_BattleStageHideFlags |= 8;
}
