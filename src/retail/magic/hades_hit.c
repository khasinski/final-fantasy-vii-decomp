//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"

#include "glow_quads.h"

#define MAX_TARGET_RADIUS 1900

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 pad0C;
    s16 angle;
    s16 pad10;
    s16 spin;
    s16 scale; // or the radius of the target
    s16 scaleStep;
    s16 color;
    s16 colorFrames; // from one colour to the next
    s16 unused1C; // set, but nothing reads it
    s16 pad1E;
} HadesHitEffect;

// The colours of the glow are set as words.
typedef union {
    GlowWork glow;
    struct {
        u8 pad00[0x138];
        s32 color;
        s32 farColor;
    } words;
} HadesGlowWork;

extern HadesHitEffect g_BattleEffectSlots[];
extern u8 g_MagicHitModel[];
extern s32 g_MagicHitColors[4];

// A glowing shell that turns and grows around a target. Its colour changes and then fades.
void MagicDrawHitGlow(void) {
    SVECTOR rot;
    MATRIX mat;
    VECTOR scale;
    HadesHitEffect* slot;
    HadesGlowWork* work;
    s32 step;
    s32 next;
    s32 fade;

    slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    rot.vx = 0;
    rot.vy = slot->angle;
    rot.vz = 0;
    RotMatrix(&rot, &mat);
    mat.t[0] = slot->pos.vx;
    mat.t[1] = slot->pos.vy;
    mat.t[2] = slot->pos.vz;
    scale.vx = scale.vy = scale.vz = slot->scale;
    ScaleMatrix(&mat, &scale);
    CompMatrix(&g_BattleWorldView.m, &mat, &mat);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);

    work = (HadesGlowWork*)HADES_SCRATCHPAD;
    work->glow.model = g_MagicHitModel;
    work->glow.shift = 12;
    work->glow.ot = (u_long*)g_cDb->ot;
    work->glow.prim = g_BattlePrim;
    if (slot->frame < 22) {
        next = slot->color + 1;
        step = slot->frame % slot->colorFrames;
        if (next >= 4) {
            next = 0;
        }
        fade = 0x1000 / slot->colorFrames * step;
        work->words.color = g_MagicHitColors[slot->color];
        work->words.farColor = g_MagicHitColors[next];
        
        if (step == slot->colorFrames - 1 && !g_BattlePaused) {
            slot->color++;
            if (slot->color >= 4) {
                slot->color = 0;
            }
        }
    } else {
        next = slot->color + 1;
        step = 22 % slot->colorFrames;
        if (next >= 4) {
            next = 0;
        }
        fade = 0x1000 / slot->colorFrames * step;
        work->words.color = g_MagicHitColors[slot->color];
        work->words.farColor = g_MagicHitColors[next];
        
        SetFarColor(work->glow.farColor.r, work->glow.farColor.g, work->glow.farColor.b);
        DpqColor(&work->glow.color, fade, &work->glow.color);
        work->glow.farColor.r = work->glow.farColor.g = work->glow.farColor.b = 0;
        fade = (slot->frame - 22) * 682;
    }
    g_BattlePrim = MagicAddGlowModel(&work->glow, fade);
    if (slot->frame >= 28) {
        slot->state = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        slot->angle += slot->spin;
        slot->scale += slot->scaleStep;
        slot->frame++;
    }
}

// Puts one glow, sized for the target, at once. Nothing calls it.
void MagicSpawnHitGlow(s32 target) {
    SVECTOR pos;
    HadesHitEffect* child;
    s32 radius;
    s32 height;
    s32 scale;
    s32 i;

    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &pos);
    radius = g_BattleModels[target].collisionRadius + 0x100;
    if (radius > MAX_TARGET_RADIUS) {
        radius = MAX_TARGET_RADIUS;
    }
    scale = (radius << 12) / 1250;
    for (i = 0; i < 1; i++) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHitGlow)];
        child->pos = pos;
        child->pos.pad = rand() % 8 + 1; // nothing reads it
        height = radius * (i + 1);
        child->pos.vy += rand() % height - (height >> 1);
        child->angle = 0;
        child->spin = rand() % 100 + 40;
        child->scale = (scale * (rand() % 1536 + 0x800 + (i << 8))) >> 12;
        child->scaleStep = child->scale / 20;
        child->color = 0;
        child->unused1C = 0;
        child->colorFrames = 5;
    }
}

void MagicUpdateHitGlows(void) {
    HadesHitEffect* slot;
    HadesHitEffect* child;

    if (!g_BattlePaused) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if ((s16)(slot->frame % 11) == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHitGlow)];
            child->pos = slot->pos;
            child->pos.vy += rand() % slot->scale - (slot->scale >> 1);
            child->angle = rand() % 4096;
            child->spin = rand() % 100 + 40;
            child->scale = 3604;
            child->scaleStep = 180;
            child->color = 0;
            child->colorFrames = 5;
        }
        if (slot->frame >= 44) {
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}

void MagicHitTarget(s32 target, s32 caster) {
    HadesHitEffect* slot = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateHitGlows)];
    s32 radius;

    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &slot->pos);
    radius = g_BattleModels[target].collisionRadius + 0x100;
    if (radius > MAX_TARGET_RADIUS) {
        radius = MAX_TARGET_RADIUS;
    }
    slot->scale = radius;
}

// Takes the model of Hades away and starts the glows on the targets.
void MagicStartHits(void) {
    HadesHitEffect* slot;

    if (!g_BattlePaused) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if (slot->frame == 1) {
            BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
            g_MagicFinished |= 0x80000000;
        }
        if (slot->frame == 2) {
            MagicAnimationRegister(g_MagicTargets, g_MagicCaster, 2, MagicHitTarget);
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}

void MagicQueueImpacts(void) {
    HadesHitEffect* slot;
    s32 i;

    if (!g_BattlePaused) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if (slot->frame == 42) {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if ((1 << i) & g_MagicTargets) {
                    BattleQueueTargetImpact(i);
                }
            }
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}
