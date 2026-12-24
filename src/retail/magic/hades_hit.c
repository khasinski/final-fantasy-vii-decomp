//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"
#include "glow_quads.h"

#define MAX_TARGET_RADIUS 1900
#define HIT_COLOR_COUNT 4
#define COLOR_FRAMES 5 // from one colour to the next
#define GLOW_FADE 22   // the frame in which a glow begins to fade
#define GLOW_FADE_FRAMES 6
#define GLOW_INTERVAL 11
#define GLOW_SPAWN_FRAMES 44
#define IMPACT_FRAME 42

// The colours of the glow are set as words.
typedef union {
    GlowWork glow;
    struct {
        u8 pad00[0x138];
        s32 color;
        s32 farColor;
    } words;
} HadesGlowWork;

extern u8 g_MagicHitModel[];
extern s32 g_MagicHitColors[HIT_COLOR_COUNT];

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

    slot = &CURRENT_EFFECT->hit;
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
    if (slot->frame < GLOW_FADE) {
        next = slot->color + 1;
        step = slot->frame % slot->colorFrames;
        if (next >= HIT_COLOR_COUNT) {
            next = 0;
        }
        fade = 0x1000 / slot->colorFrames * step;
        work->words.color = g_MagicHitColors[slot->color];
        work->words.farColor = g_MagicHitColors[next];

        if (step == slot->colorFrames - 1 && !g_BattlePaused) {
            slot->color++;
            if (slot->color >= HIT_COLOR_COUNT) {
                slot->color = 0;
            }
        }
    } else {
        next = slot->color + 1;
        step = GLOW_FADE % slot->colorFrames;
        if (next >= HIT_COLOR_COUNT) {
            next = 0;
        }
        fade = 0x1000 / slot->colorFrames * step;
        work->words.color = g_MagicHitColors[slot->color];
        work->words.farColor = g_MagicHitColors[next];

        SetFarColor(work->glow.farColor.r, work->glow.farColor.g, work->glow.farColor.b);
        DpqColor(&work->glow.color, fade, &work->glow.color);
        work->glow.farColor.r = work->glow.farColor.g = work->glow.farColor.b = 0;
        fade = (slot->frame - GLOW_FADE) * (0x1000 / GLOW_FADE_FRAMES);
    }
    g_BattlePrim = MagicAddGlowModel(&work->glow, fade);
    if (slot->frame >= GLOW_FADE + GLOW_FADE_FRAMES) {
        slot->startFrame = EFFECT_DONE;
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
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHitGlow)].hit;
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
        child->colorFrames = COLOR_FRAMES;
    }
}

void MagicUpdateHitGlows(void) {
    HadesHitEffect* slot;
    HadesHitEffect* child;

    if (!g_BattlePaused) {
        slot = &CURRENT_EFFECT->hit;
        if ((s16)(slot->frame % GLOW_INTERVAL) == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHitGlow)].hit;
            child->pos = slot->pos;
            child->pos.vy += rand() % slot->scale - (slot->scale >> 1);
            child->angle = rand() % 4096;
            child->spin = rand() % 100 + 40;
            child->scale = 3604;
            child->scaleStep = 180;
            child->color = 0;
            child->colorFrames = COLOR_FRAMES;
        }
        if (slot->frame >= GLOW_SPAWN_FRAMES) {
            slot->startFrame = EFFECT_DONE;
        }
        slot->frame++;
    }
}

void MagicHitTarget(s32 target, s32 caster) {
    HadesHitEffect* slot = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateHitGlows)].hit;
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
        slot = &CURRENT_EFFECT->hit;
        if (slot->frame == 1) {
            BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
            g_MagicFinished |= 0x80000000;
        }
        if (slot->frame == 2) {
            MagicAnimationRegister(g_MagicTargets, g_MagicCaster, 2, MagicHitTarget);
            slot->startFrame = EFFECT_DONE;
        }
        slot->frame++;
    }
}

void MagicQueueImpacts(void) {
    HadesHitEffect* slot;
    s32 i;

    if (!g_BattlePaused) {
        slot = &CURRENT_EFFECT->hit;
        if (slot->frame == IMPACT_FRAME) {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if ((1 << i) & g_MagicTargets) {
                    BattleQueueTargetImpact(i);
                }
            }
            slot->startFrame = EFFECT_DONE;
        }
        slot->frame++;
    }
}
