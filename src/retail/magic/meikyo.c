//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define PARTICLE_COUNT 300

#define RAY_FRAMES 10
#define GLINT_FRAMES 16
#define MIRROR_RAY_FRAMES 20 // of a mirror: rays run into it
#define MIRROR_BURST_FRAME 35
#define MIRROR_FRAMES 40
#define MIRROR_MAX_GROWTH 800
#define GLINTS_PER_RING 16
#define MIRROR_FRAME 60 // of the attack
#define HIT_FRAME 100
#define ATTACK_FRAMES 110

enum { PARTICLE_FREE, PARTICLE_RAY, PARTICLE_GLINT };

typedef struct {
    s16 type;
    s16 frame;
    SVECTOR pos;
    SVECTOR motion; // the velocity of a glint, the rotation of a ray
} MagicParticle;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[6];
    s16 growth;
    s16 pad1A[3];
} MagicMirrorEffect;

extern MagicMirrorEffect g_BattleEffectSlots[];
extern MagicParticle g_MagicParticles[PARTICLE_COUNT];
extern s16 g_MagicTargets;
extern SpriteRenderDesc g_MagicGlint;
extern ModelRenderDesc g_MagicMirror;
extern s32 g_MagicMirrorModel[];
extern s32 g_MagicMirrorGlowModel[];
extern SVECTOR g_MagicMirrorRotation;
extern u_long g_MagicTexture[];

void MagicDrawGlint(MagicParticle* glint) {
    BattleSetBillboardMatrix(&glint->pos, 0x800, 0);
    g_MagicGlint.color.r = g_MagicGlint.color.g = g_MagicGlint.color.b = 128 - glint->frame * 8;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicGlint, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        glint->pos.vx += glint->motion.vx;
        glint->pos.vy += glint->motion.vy;
        glint->pos.vz += glint->motion.vz;
        if (++glint->frame == GLINT_FRAMES) {
            glint->type = PARTICLE_FREE;
        }
    }
}

// A line that runs in to its centre, dark at the far end.
void MagicDrawRay(MagicParticle* ray) {
    MATRIX matrix;
    SVECTOR from;
    SVECTOR to;
    s32 flag;
    s32 p;
    LINE_G2* line;
    s32 z;

    RotMatrixYXZ(&ray->motion, &matrix);
    matrix.t[0] = ray->pos.vx;
    matrix.t[1] = ray->pos.vy;
    matrix.t[2] = ray->pos.vz;
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    from.vz = (RAY_FRAMES - ray->frame) * 600;
    from.vx = from.vy = 0;
    RotTransSV(&from, &from, &flag);
    to.vz = (RAY_FRAMES - ray->frame) * 200;
    to.vx = to.vy = 0;
    RotTransSV(&to, &to, &flag);
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    line = g_MagicPrimBuffer;
    SetLineG2(line);
    SetSemiTrans(line, 1);
    z = RotTransPers(&from, (s32*)&line->x0, &p, &flag);
    if (z > 0) {
        line->r0 = line->g0 = line->b0 = 0;
        line->r1 = 0;
        line->g1 = line->b1 = 128;
        RotTransPers(&to, (s32*)&line->x1, &p, &flag);
        AddPrim(&g_cDb->ot[z >> 2], line);
        g_MagicPrimBuffer = line + 1;
    }
    if (!g_BattlePaused) {
        if (++ray->frame == RAY_FRAMES) {
            ray->type = PARTICLE_FREE;
        }
    }
}

void MagicDrawParticles(void) {
    MagicParticle* particle;
    s16 i;

    for (i = 0, particle = g_MagicParticles; i < PARTICLE_COUNT; i++, particle++) {
        switch (particle->type) {
        case PARTICLE_RAY:
            MagicDrawRay(particle);
            break;
        case PARTICLE_GLINT:
            MagicDrawGlint(particle);
            break;
        }
    }
}

MagicParticle* MagicAddParticle(s16 type) {
    s16 i;

    for (i = 0; i < PARTICLE_COUNT; i++) {
        if (g_MagicParticles[i].type == PARTICLE_FREE) {
            g_MagicParticles[i].type = type;
            g_MagicParticles[i].frame = 0;
            return &g_MagicParticles[i];
        }
    }
    return NULL;
}

// Of the mirror, before each of its two models
#define SET_MIRROR_MATRIX()                                                                                            \
    RotMatrix(&g_MagicMirrorRotation, &matrix);                                                                        \
    scale.vx = scale.vy = scale.vz = effect->growth * effect->frame;                                                   \
    ScaleMatrix(&matrix, &scale);                                                                                      \
    matrix.t[0] = effect->pos.vx;                                                                                      \
    matrix.t[1] = 0;                                                                                                   \
    matrix.t[2] = effect->pos.vz;                                                                                      \
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);                                                                  \
    SetRotMatrix(&view);                                                                                               \
    SetTransMatrix(&view)

// The mirror grows around the target and fades. Rays run into it, then two rings of glints fly off.
void MagicDrawMirror(void) {
    MATRIX matrix;
    MATRIX view;
    VECTOR scale;
    SVECTOR spread;
    SVECTOR rotation;
    s32 flag;
    MagicMirrorEffect* effect = CURRENT_EFFECT;
    MagicParticle* particle;
    s16 i;
    s16 j;

    SET_MIRROR_MATRIX();
    SetFarColor(0, 0, 0);
    g_MagicMirror.color = effect->frame * 100;
    g_MagicMirror.model = g_MagicMirrorModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicMirror, g_cDb->ot, 12, g_MagicPrimBuffer);

    SET_MIRROR_MATRIX();
    g_MagicMirror.model = g_MagicMirrorGlowModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicMirror, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < MIRROR_RAY_FRAMES) {
            for (i = 0; i < (MIRROR_RAY_FRAMES - effect->frame) / 4 + 1; i++) {
                particle = MagicAddParticle(PARTICLE_RAY);
                particle->pos.vx = effect->pos.vx;
                particle->pos.vy = effect->pos.vy;
                particle->pos.vz = effect->pos.vz;
                particle->motion.vx = rand() % 4096;
                particle->motion.vy = rand() % 4096;
                particle->motion.vz = 0;
            }
        }
        if (effect->frame == MIRROR_BURST_FRAME) {
            for (i = 0; i < 2; i++) {
                for (j = 0; j < GLINTS_PER_RING; j++) {
                    particle = MagicAddParticle(PARTICLE_GLINT);
                    if (particle != NULL) {
                        particle->pos.vx = effect->pos.vx;
                        particle->pos.vy = effect->pos.vy;
                        particle->pos.vz = effect->pos.vz;
                        spread.vx = (rsin(j * (0x1000 / GLINTS_PER_RING)) * 200) >> 12;
                        spread.vy = 0;
                        spread.vz = (rcos(j * (0x1000 / GLINTS_PER_RING)) * 200) >> 12;
                        rotation.vx = rotation.vy = 0;
                        rotation.vz = i * 1024 - 512;
                        RotMatrixZYX(&rotation, &matrix);
                        matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
                        SetRotMatrix(&matrix);
                        SetTransMatrix(&matrix);
                        RotTransSV(&spread, &particle->motion, &flag);
                    }
                }
            }
        }
        if (++effect->frame == MIRROR_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateMirrors(void) {
    MagicMirrorEffect* effect = CURRENT_EFFECT;
    MagicMirrorEffect* mirror;
    SVECTOR unused[6]; // the original reserves this space
    s16 i;

    MagicDrawParticles();
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == MIRROR_FRAME) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                mirror = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMirror)];
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &mirror->pos);
                mirror->growth = (s16)g_BattleModels[i].collisionRadius / 2;
                if (mirror->growth > MIRROR_MAX_GROWTH) {
                    mirror->growth = MIRROR_MAX_GROWTH;
                }
            }
        }
        BattlePlaySoundAtActor(0x130, -1, AKAO_PAN_CENTER);
    }
    if (effect->frame == HIT_FRAME) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
        BattlePlaySoundAtActor(0x6C, -1, AKAO_PAN_CENTER);
    }
    if (++effect->frame == ATTACK_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    s16 i;

    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targets;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicUpdateMirrors);
    for (i = 0; i < PARTICLE_COUNT; i++) {
        g_MagicParticles[i].type = PARTICLE_FREE;
    }
}
