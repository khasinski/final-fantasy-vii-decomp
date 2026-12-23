//! PSYQ=3.3 CC1=2.6.3
#include "alex_beam.h"
#include <psxsdk/inline_o.h>

// Missing from inline_o.h: the depth cueing value of the last point
#define gte_stdp(r1)                                                                                                   \
    {                                                                                                                  \
        __asm__ volatile("move  $12,%0" : : "r"(r1) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("swc2  $8,0($12)" : : : "$12", "$13", "$14", "$15", "memory");                                \
    }

#define BEAM_FRAMES 6
#define SWEEP_FRAMES 15
#define COLOR_STEP (0x1000 / 3)
#define FIRE_NEAR_DEPTH 100
#define FIRE_FAR_DEPTH 1000
#define PRIM_G3_BLEND 0x32000000
#define PRIM_G4_BLEND 0x3A000000

typedef struct {
    s32 otz;
    s32 p;
    s32 flag;
} AlexBeamWork;

typedef struct {
    SVECTOR verts[4];
    long p;
    long flag;
} AlexFireWork;

typedef struct {
    SVECTOR to; // also the angles of the sweep
    SVECTOR from;
    MATRIX rot;
} AlexSweepWork;

extern SVECTOR g_MagicEyePos[2];
extern AlexBeamWork* g_MagicBeamWork;
extern AlexFireWork* g_MagicFireWork;
extern AlexSweepWork* g_MagicSweepWork;
extern POLY_G3* g_MagicBeamPoly;
extern POLY_G4* g_MagicFirePoly;

// White, then blue, then black.
s32 MagicCalcBeamColor(s32 t) {
    u8 r;
    u8 g;
    u8 b;

    if (t < COLOR_STEP) {
        t *= 3;
        r = (-(t * 0x80) >> 12) + 0x80;
        g = (-(t * 0x40) >> 12) + 0x80;
        b = 0x80;
    } else if ((t -= COLOR_STEP) < COLOR_STEP) {
        t *= 3;
        r = (t * 0x20) >> 12;
        g = (-(t * 0x40) >> 12) + 0x40;
        b = (-(t * 0x40) >> 12) + 0x80;
    } else if ((t -= COLOR_STEP) < COLOR_STEP) {
        t *= 3;
        r = (-(t * 0x20) >> 12) + 0x20;
        g = 0;
        b = (-(t * 0x40) >> 12) + 0x40;
    } else {
        return 0;
    }
    return r | (g << 8) | (b << 16);
}

// One slice of the beam: a triangle from an eye to the line that the beam swept over the ground.
void MagicDrawBeam(void) {
    AlexEffect* effect = CURRENT_EFFECT;
    s32 from;
    s32 to;
    s32 color;
    s32 t;
    POLY_G3* poly;

    g_MagicBeamPoly = g_BattlePrim;
    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    gte_ldv3(&g_MagicEyePos[effect->startFrame], &effect->pos, &effect->velocity);
    gte_rtpt();
    gte_stsxy3(&g_MagicBeamPoly->x0, &g_MagicBeamPoly->x1, &g_MagicBeamPoly->x2);
    gte_stdp(&g_MagicBeamWork->p);
    gte_stflg(&g_MagicBeamWork->flag);
    gte_avsz3();
    gte_stotz(&g_MagicBeamWork->otz);
    if (!(g_MagicBeamWork->flag & GTE_CLIP_FLAGS)) {
        t = (effect->frame << 12) / BEAM_FRAMES;
        from = effect->colorTo + (((0x1000 - effect->colorTo) * t) >> 12);
        t = ((effect->frame + 1) << 12) / BEAM_FRAMES;
        to = effect->colorFrom + (((0x1000 - effect->colorFrom) * t) >> 12);
        color = MagicCalcBeamColor(from);
        to = MagicCalcBeamColor(to);
        poly = g_MagicBeamPoly;
        *(s32*)&poly->r0 = color | PRIM_G3_BLEND;
        *(s32*)&poly->r1 = color;
        *(s32*)&poly->r2 = to;
        poly->tag = 0x06000000;
        AddPrim(&g_cDb->ot[g_MagicBeamWork->otz >> 2], poly);
        g_BattlePrim = g_MagicBeamPoly + 1;
    }
    if (!g_BattlePaused) {
        effect->frame += 2;
        if (effect->frame >= BEAM_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The ground burns along the line of the beam: a band that grows and turns red.
void MagicDrawGroundFire(void) {
    AlexEffect* effect = CURRENT_EFFECT;
    s32 depth;
    s32 color;
    s32 t;
    POLY_G4* poly;

    g_MagicFirePoly = g_BattlePrim;
    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    t = effect->frame + effect->startFrame;
    if (t < 15) {
        depth = FIRE_NEAR_DEPTH;
        color = 0x808080;
    } else if ((t -= 15) < 15) {
        s32 part = (t << 12) / 15;
        s32 shade = (-(part * 0x80) >> 12) + 0x80;

        depth = ((part * (FIRE_FAR_DEPTH - FIRE_NEAR_DEPTH)) >> 12) + FIRE_NEAR_DEPTH;
        color = 0x80 | (shade << 8) | (shade << 16);
    } else {
        depth = FIRE_FAR_DEPTH;
        color = 0x80;
    }
    g_MagicFireWork->verts[0].vx = g_MagicFireWork->verts[2].vx = effect->pos.vx;
    g_MagicFireWork->verts[0].vz = effect->pos.vz - depth;
    g_MagicFireWork->verts[2].vz = effect->pos.vz;
    g_MagicFireWork->verts[0].vy = g_MagicFireWork->verts[2].vy = 0;
    g_MagicFireWork->verts[1].vx = g_MagicFireWork->verts[3].vx = effect->velocity.vx;
    g_MagicFireWork->verts[1].vz = effect->velocity.vz - depth;
    g_MagicFireWork->verts[3].vz = effect->velocity.vz;
    g_MagicFireWork->verts[1].vy = g_MagicFireWork->verts[3].vy = 0;
    RotTransPers4(&g_MagicFireWork->verts[0], &g_MagicFireWork->verts[1], &g_MagicFireWork->verts[2],
                  &g_MagicFireWork->verts[3], (long*)&g_MagicFirePoly->x0, (long*)&g_MagicFirePoly->x1,
                  (long*)&g_MagicFirePoly->x2, (long*)&g_MagicFirePoly->x3, &g_MagicFireWork->p,
                  &g_MagicFireWork->flag);
    if (!(g_MagicFireWork->flag & GTE_CLIP_FLAGS)) {
        poly = g_MagicFirePoly;
        *(s32*)&poly->r0 = *(s32*)&poly->r1 = PRIM_G4_BLEND;
        *(s32*)&poly->r2 = *(s32*)&poly->r3 = color;
        poly->tag = 0x08000000;
        AddPrim(&g_cDb->ot[0xFFF], poly);
        g_MagicFirePoly++;
    }
    g_MagicFireWork->verts[0].vz += depth;
    g_MagicFireWork->verts[2].vz += depth;
    g_MagicFireWork->verts[1].vz += depth;
    g_MagicFireWork->verts[3].vz += depth;
    RotTransPers4(&g_MagicFireWork->verts[0], &g_MagicFireWork->verts[1], &g_MagicFireWork->verts[2],
                  &g_MagicFireWork->verts[3], (long*)&g_MagicFirePoly->x0, (long*)&g_MagicFirePoly->x1,
                  (long*)&g_MagicFirePoly->x2, (long*)&g_MagicFirePoly->x3, &g_MagicFireWork->p,
                  &g_MagicFireWork->flag);
    if (!(g_MagicFireWork->flag & GTE_CLIP_FLAGS)) {
        poly = g_MagicFirePoly;
        *(s32*)&poly->r0 = *(s32*)&poly->r1 = color | PRIM_G4_BLEND;
        *(s32*)&poly->r2 = *(s32*)&poly->r3 = PRIM_G4_BLEND;
        poly->tag = 0x08000000;
        AddPrim(&g_cDb->ot[0xFFF], poly);
        g_MagicFirePoly++;
    }
    g_BattlePrim = g_MagicFirePoly;
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame + effect->startFrame >= 35) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Moves the end of a beam along a waving line on the ground, two steps each frame. Here pos holds the angle on
// the line, the phase of the wave and the direction, velocity the speed of the first two.
void MagicSweepBeam(void) {
    AlexEffect* effect = CURRENT_EFFECT;
    AlexEffect* child;
    s32 step;
    s32 i;

    if (!g_BattlePaused) {
        g_MagicSweepWork->to.vx = 0;
        g_MagicSweepWork->to.vy = effect->pos.vz;
        g_MagicSweepWork->to.vz = 0;
        RotMatrixYXZ(&g_MagicSweepWork->to, &g_MagicSweepWork->rot);
        for (i = 0; i < 2; i++) {
            g_MagicSweepWork->from.vx = (rcos(effect->pos.vx) * 3000) >> 12;
            g_MagicSweepWork->from.vy = 0;
            g_MagicSweepWork->from.vz =
                ((rsin(effect->pos.vx) * 1000) >> 12) + ((effect->scale * rsin(effect->pos.vy)) >> 12);
            ApplyMatrixSV(&g_MagicSweepWork->rot, &g_MagicSweepWork->from, &g_MagicSweepWork->from);
            g_MagicSweepWork->from.vz += ALEX_TARGET_Z;
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            g_MagicSweepWork->to.vx = (rcos(effect->pos.vx) * 3000) >> 12;
            g_MagicSweepWork->to.vy = 0;
            g_MagicSweepWork->to.vz =
                ((rsin(effect->pos.vx) * 1000) >> 12) + ((effect->scale * rsin(effect->pos.vy)) >> 12);
            ApplyMatrixSV(&g_MagicSweepWork->rot, &g_MagicSweepWork->to, &g_MagicSweepWork->to);
            g_MagicSweepWork->to.vz += ALEX_TARGET_Z;

            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeam)];
            child->startFrame = effect->startFrame;
            child->frame = 1 - i;
            if (effect->frame < 10) {
                child->colorTo = 0;
                child->colorFrom = 0;
            } else {
                step = (effect->frame - 10) * 2 + i;
                child->colorFrom = (step << 12) / 10;
                child->colorTo = ((step + 1) << 12) / 10;
            }
            child->pos = g_MagicSweepWork->to;
            child->velocity = g_MagicSweepWork->from;

            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGroundFire)];
            child->startFrame = effect->frame;
            child->pos = g_MagicSweepWork->to;
            child->velocity = g_MagicSweepWork->from;
        }
        effect->frame++;
        if (effect->frame >= SWEEP_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
