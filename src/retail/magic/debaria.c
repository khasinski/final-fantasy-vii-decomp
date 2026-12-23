//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"
#include "debaria.h"

// A barrier flashes up in front of the target and shatters.
#define BARRIER_FRAMES 30
#define HIT_FRAME 22
#define FLASH_FRAMES 3
#define FLASH_DISTANCE 250 // in front of the barrier
#define MAX_DISTANCE 1900
#define MAX_RADIUS 1266
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 yaw;
    s16 distance;
    s16 size;
    s16 target;
    s16 barrier;
    s16 pad16[5];
} MagicBarrierEffect;


extern MagicBarrierEffect g_BattleEffectSlots[];
extern s32 g_MagicBarrierModel[];
extern s32 g_MagicFlashModel[];
extern s32 g_MagicBarrierCount;
extern s32* g_MagicPageTask;

void MagicSelectPage(void);

void MagicDrawBarrier(void) {
    MagicBarrierEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    SVECTOR offset;
    MATRIX matrix;
    VECTOR scale; // unused: left over, MagicDrawDisc in mytyg.c scales its model by it

    SetFarColor(0, 0, 0);
    SHARD_WORK->model = g_MagicBarrierModel;
    SHARD_WORK->otLen = 12;
    SHARD_WORK->ot = g_cDb->ot;
    SHARD_WORK->prim = g_MagicPrimBuffer;
    SHARD_WORK->barrier = effect->barrier;
    rotation.vx = 0;
    rotation.vy = effect->yaw;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    offset.vx = 0;
    offset.vy = 0;
    offset.vz = -effect->distance;
    ApplyMatrix(&matrix, &offset, (VECTOR*)matrix.t);
    matrix.t[0] += effect->pos.vx;
    matrix.t[1] += effect->pos.vy;
    matrix.t[2] += effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &SHARD_WORK->view);
    SHARD_WORK->scale.vx = SHARD_WORK->scale.vy = SHARD_WORK->scale.vz = effect->size;
    ScaleMatrix(&SHARD_WORK->view, &SHARD_WORK->scale);
    g_MagicPrimBuffer = MagicAddBarrier(SHARD_WORK, effect->frame);
    if (effect->frame >= BARRIER_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame == HIT_FRAME) {
            BattleQueueTargetImpact(effect->target);
        }
        effect->frame++;
    }
}

void MagicDrawFlash(void) {
    MagicBarrierEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    SVECTOR facing; // unused, like `turn`: left over, MagicDrawGem in sailess.c moves its model by them
    SVECTOR pos;
    MATRIX matrix;
    MATRIX turn;
    s16 size;

    rotation.vx = 0;
    rotation.vy = effect->yaw;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    pos.vx = 0;
    pos.vy = 0;
    pos.vz = -effect->distance;
    ApplyMatrixSV(&matrix, &pos, &pos);
    pos.vx += effect->pos.vx;
    pos.vy += effect->pos.vy;
    pos.vz += effect->pos.vz;
    switch (effect->frame) {
    case 1:
    case 2:
        size = effect->size;
        break;
    case 0:
    case 3:
        size = effect->size >> 1;
        break;
    default:
        size = 0;
        break;
    }
    BattleSetBillboardMatrix(&pos, size, 0);
    SCRATCH_MODEL->model = g_MagicFlashModel;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= FLASH_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame == 1) {
            BattleFixedPointRampInit(1);
        }
        if (effect->frame == 2) {
            BattleFixedPointRampReconfigure(1);
        }
        effect->frame++;
    }
}

void MagicStartBarrier(s32 target, s32 caster) {
    MagicBarrierEffect* flash;
    MagicBarrierEffect* barrier;
    s32 radius;

    flash = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
    barrier = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBarrier)];
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &flash->pos);
    barrier->pos = flash->pos;
    flash->yaw = barrier->yaw = g_BattleModels[target].rootRot.vy;
    radius = g_BattleModels[target].collisionRadius + 224;
    if (radius > MAX_DISTANCE) {
        radius = MAX_DISTANCE;
    }
    barrier->distance = radius;
    flash->distance = radius + FLASH_DISTANCE;
    if (radius > MAX_RADIUS) {
        radius = MAX_RADIUS;
    }
    flash->size = (radius << 12) / 375;
    barrier->size = (radius << 12) / 500;
    barrier->target = target;
    barrier->barrier = g_MagicBarrierCount;
    SHARD_WORK->model = g_MagicBarrierModel;
    g_MagicBarrierCount++;
    SHARD_WORK->barrier = barrier->barrier;
    MagicBreakBarrier(SHARD_WORK);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&flash->pos), 0x7F);
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    MagicAnimationRegister(targets, caster, 3, MagicStartBarrier);
    g_MagicBarrierCount = 0;
}
