//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define SCRATCH_SPRITE ((BattleSpriteDesc*)0x1F800000)

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle;
    s16 pad0E[2];
    s16 target;
    s16 part;
    s16 tpage;
    s16 pad18[4];
} MagicDanceEffect;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    u8 pad0C;
    u8 row; // of the texture, one shape on each
    s16 clut;
    s16 scale;
    s16 pad12[2];
    s16 tpage;
    s16 pad18[4];
} MagicSparkleEffect;

#define SPARKLES_PER_FRAME 2
#define SPARKLE_FRAMES 30 // on one target
#define APPEAR_FRAME 6
#define TURN_FRAME 36
#define LEAVE_FRAME 50

extern MagicDanceEffect g_BattleEffectSlots[];
extern u8 g_MagicSparkleColumns[];
extern s16 g_MagicSparkleCluts[];
extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern MagicDanceEffect* g_MagicPageTask;

void MagicSelectPage(void);

void MagicDrawSparkle(void) {
    MagicSparkleEffect* effect = (MagicSparkleEffect*)CURRENT_EFFECT;
    s32 frame;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, -500);
    SCRATCH_SPRITE->x = SCRATCH_SPRITE->y = -16;
    SCRATCH_SPRITE->u = g_MagicSparkleColumns[effect->frame];
    SCRATCH_SPRITE->v = effect->row;
    SCRATCH_SPRITE->w = 31;
    SCRATCH_SPRITE->h = 31;
    SCRATCH_SPRITE->tpage = effect->tpage;
    *(u32*)&SCRATCH_SPRITE->r = 0x2E808080;
    SCRATCH_SPRITE->clut = effect->clut;
    g_MagicPrimBuffer = BattleEffectSpriteAdd(SCRATCH_SPRITE, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        frame = ++effect->frame;
        if (effect->row == 0x80 ? frame >= 8 : frame >= 9) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Sparkles on random parts of the target.
void MagicUpdateSparkles(void) {
    MagicDanceEffect* effect = CURRENT_EFFECT;
    MagicSparkleEffect* sparkle;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < SPARKLES_PER_FRAME; i++) {
        sparkle = (MagicSparkleEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparkle)];
        effect->part = (effect->part + (rand() & 3) + 1) % g_BattleModels[effect->target].numBones;
        BattleGetPartPosition(effect->target, effect->part, &sparkle->pos);
        sparkle->pos.vx += -250 + rand() % 500;
        sparkle->pos.vy += -250 + rand() % 500;
        sparkle->pos.vz += -250 + rand() % 500;
        sparkle->row = rand() % 3 * 32;
        sparkle->clut = g_MagicSparkleCluts[rand() % 5];
        sparkle->scale = (rand() & 0xFFF) + 0x1000;
        sparkle->tpage = effect->tpage;
    }
    if (++effect->frame >= SPARKLE_FRAMES) {
        BattleQueueTargetImpact(effect->target);
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicSpawnSparkles(s16 target, s16 caster) {
    MagicDanceEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparkles)];

    effect->target = target;
    effect->part = 0;
    effect->tpage = 0x3A;
}

void MagicStartSparkles(s32 targets, s32 caster) {
    MagicAnimationRegister(targets, caster, BattleCountSetBits(targets) >= 5 ? 10 : 0, MagicSpawnSparkles);
    BattleAkaoCommand(AKAO_PLAY_SLOT1, BattleEntityGetStereoPan(targets), 8);
}

// The moogle: it turns around half way through its dance.
void MagicUpdateDancer(void) {
    MagicDanceEffect* effect;
    EffectModelStartEvent* event;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == APPEAR_FRAME) {
        event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
        event->Pos = effect->pos;
        event->RotY = effect->angle + 0x800;
    }
    // its steps
    if (effect->frame == 21 || effect->frame == 29 || effect->frame == 37 || effect->frame == 44 ||
        effect->frame == 50) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x263);
    }
    if (effect->frame == TURN_FRAME) {
        g_BattleModels[EFFECT_MODEL_SLOT].rootRot.vy += 0x800;
    }
    if (effect->frame == LEAVE_FRAME) {
        BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
        effect->startFrame = EFFECT_DONE;
    }
    if (effect->frame == LEAVE_FRAME - 2) {
        MagicStartSparkles(g_MagicTargets, g_MagicCaster);
    }
    effect->frame++;
}

void MagicBeginDance(void) {
    MagicDanceEffect* effect = CURRENT_EFFECT;

    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDancer)];
    BattleEntityGetCenter(g_MagicTargets, &effect->pos);
    effect->angle = g_BattleModels[g_MagicCaster].rootRot.vy;
    if (effect->angle == 0x800) {
        effect->pos.vz += 900;
    } else {
        effect->pos.vz -= 900;
    }
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleEffectRegister(MagicBeginDance);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
}
