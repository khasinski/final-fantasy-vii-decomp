//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"
#include "effect_prims.h"
#include <psxsdk/inline_c.h>

// Sandstorm (sdust): particles live in their own arrays instead of effect slots.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle;
    s16 pad0E;
    s16 size; // or the radius of the target
    s16 speed;
    s16 pad14[3];
    s16 target; // index into g_BattleTargetSlots
    s16 pad1C[2];
} MagicSandEffect;

typedef struct {
    s16 active;
    s16 frame;
    SVECTOR pos;      // pad holds the angle
    SVECTOR velocity; // pad: how the fall changes; it goes down by one a frame, so that the fall ends
    s16 spin;         // or the number of rays
    s16 size;
} MagicSandParticle;

#define GRAIN_COUNT 180
#define STONE_COUNT 120
#define PUFF_COUNT 120
#define SPECK_COUNT 30

// Grains, stones and puffs: how long each one lives, and how long new ones come.
#define PARTICLE_FRAMES 31
#define SPAWN_FRAMES 25

// Work area in the scratchpad.
typedef struct {
    u8 pad00[8];
    s32 otz;
    s32 pad0C;
    SVECTOR points[24];
    SVECTOR center;
    SVECTOR offset;
    s32 screen[32];
    MATRIX matrix;
    VECTOR scale;
} MagicSandWork;

extern MagicSandEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicHit;
extern s32 g_MagicBannerModel[];
extern VECTOR g_MagicBannerDirection;
extern s32 g_MagicRingModel[];
extern s32 g_MagicRandom[256];
extern SpriteRenderDesc g_MagicGrain;
extern SpriteRenderDesc g_MagicStone;
extern SpriteRenderDesc g_MagicPebble;
extern SpriteRenderDesc g_MagicPuff;
extern SpriteRenderDesc g_MagicHeavyPuff;
extern s32 g_MagicTargets;
extern MagicSandParticle g_MagicGrains[GRAIN_COUNT];
extern MagicSandParticle g_MagicStones[STONE_COUNT];
extern MagicSandParticle g_MagicPuffs[PUFF_COUNT];
extern MagicSandParticle g_MagicSpecks[SPECK_COUNT];
extern s32 g_MagicRandomIndex;
extern s16* g_MagicPageTask;
extern u_long g_MagicTexture[];
extern u8 g_BattleTargetSlots[];
extern u16 g_BattleSennkokuCandidateMask;

MATRIX* BattleSetMatrixPosition(SVECTOR* pos, s32 depthBias, MATRIX* m);
void MagicSelectPage(void);

#define NEXT_INDEX() (g_MagicRandomIndex = (g_MagicRandomIndex + 1) & 0xFF)

void MagicDrawHit(void) {
    MagicSandEffect* effect = CURRENT_EFFECT;

    g_MagicHit.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 4));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicHit, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 3) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicSpawnHits(void) {
    MagicSandEffect* effect;
    MagicSandEffect* hit;
    s32 radius;
    s32 scale;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    radius = effect->size;
    scale = 0xC80;
    for (i = 0; i < 4; i++) {
        hit = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHit)];
        hit->pos.vx = effect->pos.vx + rand() % (radius * 2) - radius;
        hit->pos.vy = effect->pos.vy + rand() % (radius * 2) - radius;
        hit->pos.vz = effect->pos.vz + rand() % (radius * 2) - radius;
        hit->size = (scale * (rand() % 0x1000 + 0x800)) >> 12;
    }
    if (effect->frame >= 4) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// Slides across the screen, faster and faster.
void MagicDrawBanner(void) {
    MagicSandEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX view;
    VECTOR scale;
    VECTOR direction;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = effect->angle;
    RotMatrix(&rotation, &view);
    view.t[0] = effect->pos.vx;
    view.t[1] = effect->pos.vy;
    view.t[2] = 0x200;
    ApplyMatrixLV(&view, &g_MagicBannerDirection, &direction);
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&view, &scale);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SCRATCH_MODEL->model = g_MagicBannerModel;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, &g_cDb->ot[0xFFE], 0, g_MagicPrimBuffer);
    if (effect->frame >= 20) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += (effect->speed * direction.vx) >> 12;
        effect->pos.vy += (effect->speed * direction.vy) >> 12;
        effect->speed += effect->speed >> 4;
        effect->frame++;
    }
}

// A speck on the screen, 32 by 32, one of two pictures.
void MagicAddSpeck(SVECTOR* pos, s32 second, s32 color) {
    POLY_FT4* poly = g_MagicPrimBuffer;

    poly->x0 = poly->x2 = pos->vx;
    poly->y0 = poly->y1 = pos->vy;
    poly->x1 = poly->x3 = poly->x0 + 32;
    poly->y2 = poly->y3 = poly->y0 + 32;
    if (second) {
        *(u_long*)&poly->u0 = 0x78C80000;
        *(u_long*)&poly->u1 = 0x002D001F;
        *(u_long*)&poly->u2 = 0x1F00;
        *(u_long*)&poly->u3 = 0x1F;
    } else {
        *(u_long*)&poly->u0 = 0x78C80020;
        *(u_long*)&poly->u1 = 0x002D003F;
        *(u_long*)&poly->u2 = 0x1F20;
        *(u_long*)&poly->u3 = 0x3F;
    }
    *(u_long*)&poly->r0 = color | (PRIM_POLY_FT4 << 24);
    setlen(poly, 9);
    addPrim(&g_cDb->ot[0xFFF], poly);
    poly++;
    g_MagicPrimBuffer = poly;
}

// Specks stick to the screen for the whole effect.
void MagicUpdateSpecks(void) {
    MagicSandEffect* effect = CURRENT_EFFECT;
    s32 level;
    s32 n;
    s32 i; // also the colour: the registers show that the original has both in one variable

    if (effect->frame < 8) {
        level = effect->frame * 16;
    } else if (effect->frame >= 57) {
        level = 128 - (effect->frame - 57) * 16;
    } else {
        level = 128;
    }
    i = (level << 16) | (level << 8) | level;
    for (n = 0; n < SPECK_COUNT; n++) {
        if (g_MagicSpecks[n].active) {
            MagicAddSpeck(&g_MagicSpecks[n].pos, g_MagicSpecks[n].frame, i);
        }
    }
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= 65) {
        effect->startFrame = EFFECT_DONE;
    }
    if (effect->frame == 0) {
        for (n = 0; n < 24; n++) {
            for (i = 0; i < SPECK_COUNT; i++) {
                if (!g_MagicSpecks[i].active) {
                    break;
                }
            }
            if (i >= SPECK_COUNT) {
                break;
            }
            g_MagicSpecks[i].active = 1;
            g_MagicSpecks[i].frame = NEXT_INDEX();
            g_MagicSpecks[i].pos.vx = rand() % 300;
            g_MagicSpecks[i].pos.vy = rand() % 150;
        }
    }
    effect->frame++;
}

void MagicDrawRing(void) {
    MagicSandEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX view;
    VECTOR scale;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &view);
    view.t[0] = effect->pos.vx;
    view.t[1] = effect->pos.vy;
    view.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&view, &scale);
    CompMatrix(&g_BattleWorldView.m, &view, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SCRATCH_MODEL->model = g_MagicRingModel;
    SCRATCH_MODEL->flags = MODEL_SEMI_TRANS | MODEL_DEPTH_CUE;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    if (effect->frame >= 4) {
        SCRATCH_MODEL->color = (effect->frame - 4) * 0x200;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 12) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size += effect->speed;
        effect->frame++;
    }
}

// 70 to 170 to either side.
#define SET_RAY_OFFSET(component)                                                                                      \
    length = NEXT_INDEX();                                                                                             \
    length = g_MagicRandom[length] % 200 - 100;                                                                        \
    work->offset.component = length > 0 ? length + 70 : length - 70

// Pairs of rays from a grain to both sides, in random directions.
void MagicAddRays(MagicSandWork* work, SVECTOR* pos, s32 count, u8 level) {
    LINE_G2* line;
    s32 length;
    s32 color;
    s32 n;
    s32 i;

    gte_SetRotMatrix(&g_BattleWorldView.m);
    gte_SetTransMatrix(&g_BattleWorldView.m);
    work->center = *pos;
    work->points[0] = work->center;
    n = 1;
    for (i = 0; i < count; i++) {
        SET_RAY_OFFSET(vx);
        SET_RAY_OFFSET(vy);
        SET_RAY_OFFSET(vz);
        gte_ldv0(&work->points[n - 1]);
        gte_rtps();
        work->points[n].vx = work->center.vx + work->offset.vx;
        work->points[n].vy = work->center.vy + work->offset.vy;
        work->points[n].vz = work->center.vz + work->offset.vz;
        gte_stsxy(&work->screen[n - 1]);
        n++;
        gte_ldv0(&work->points[n - 1]);
        gte_rtps();
        work->points[n].vx = work->center.vx - work->offset.vx;
        work->points[n].vy = work->center.vy - work->offset.vy;
        work->points[n].vz = work->center.vz - work->offset.vz;
        gte_stsxy(&work->screen[n - 1]);
        n++;
    }
    gte_ldv0(&work->points[n - 1]);
    gte_rtps();
    gte_stsxy(&work->screen[n - 1]);
    line = g_MagicPrimBuffer;
    color = (level << 16) | (level << 8) | level | 0x52000000;
    for (n = 1; n <= count * 2; n++) {
        *(s32*)&line->x0 = work->screen[0];
        *(s32*)&line->x1 = work->screen[n];
        *(s32*)&line->r0 = color;
        *(s32*)&line->r1 = 0;
        setlen(line, 4);
        addPrim(&g_cDb->ot[work->otz], line);
        g_BattleSennkokuCandidateMask++; // left from debugging: counts the lines in a mask of the battle
        line++;
    }
    g_MagicPrimBuffer = line;
}

// Shining grains that fall slower and slower while they drift outwards.
void MagicUpdateGrains(void) {
    MagicSandWork* work = (MagicSandWork*)0x1F800000;
    MagicSandEffect* effect = CURRENT_EFFECT;
    s32 count;
    s32 random;
    s32 length;
    s32 scale;
    u8 level;
    s32 n;
    s32 i;

    for (i = 0; i < GRAIN_COUNT; i++) {
        if (g_MagicGrains[i].active) {
            level = 128 - (u8)g_MagicGrains[i].frame * 4;
            g_MagicGrain.color.r = g_MagicGrain.color.g = g_MagicGrain.color.b = level;
            work->otz = BattleSetBillboardMatrix(&g_MagicGrains[i].pos, g_MagicGrains[i].size,
                                                 -(g_MagicGrains[i].size >> 3))->t[2] >> 4;
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicGrain, g_cDb->ot, 12, g_MagicPrimBuffer);
            MagicAddRays(work, &g_MagicGrains[i].pos, g_MagicGrains[i].spin, g_MagicGrain.color.r);
            if (!g_BattlePaused) {
                g_MagicGrains[i].pos.vx += g_MagicGrains[i].velocity.vx;
                g_MagicGrains[i].pos.vy += g_MagicGrains[i].velocity.vy;
                g_MagicGrains[i].pos.vz += g_MagicGrains[i].velocity.vz;
                g_MagicGrains[i].velocity.vy += g_MagicGrains[i].velocity.pad;
                if (g_MagicGrains[i].velocity.vy < 0) {
                    g_MagicGrains[i].velocity.vy = 0;
                } else {
                    g_MagicGrains[i].velocity.pad -= 1;
                }
                if (g_MagicGrains[i].pos.vy > 0 || g_MagicGrains[i].frame >= PARTICLE_FRAMES) {
                    g_MagicGrains[i].active = 0;
                }
                g_MagicGrains[i].frame++;
            }
        }
    }
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= SPAWN_FRAMES + PARTICLE_FRAMES - 1) {
        effect->startFrame = EFFECT_DONE;
    }
    if (effect->frame < SPAWN_FRAMES) {
        count = 8 - (effect->frame >> 1);
        if (count < 4) {
            count = 4;
        }
        scale = 0xF33;
        for (n = 0; n < count; n++) {
            for (i = 0; i < GRAIN_COUNT; i++) {
                if (!g_MagicGrains[i].active) {
                    break;
                }
            }
            if (i >= GRAIN_COUNT) {
                break;
            }
            g_MagicGrains[i].active = 1;
            g_MagicGrains[i].frame = 0;
            random = rand() % 0x1000;
            length = rand() % 180 + 80;
            g_MagicGrains[i].pos.vx = effect->pos.vx + ((rcos(random) * length) >> 12);
            g_MagicGrains[i].pos.vy = effect->pos.vy;
            g_MagicGrains[i].pos.vz = effect->pos.vz + ((rsin(random) * length) >> 12);
            length = rand() % 80 + 50;
            g_MagicGrains[i].velocity.vx = (rcos(random) * length) >> 12;
            g_MagicGrains[i].velocity.vy = rand() % 110 + 220;
            g_MagicGrains[i].velocity.vz = (rsin(random) * length) >> 12;
            g_MagicGrains[i].velocity.pad = -(rand() % 4 + 4);
            g_MagicGrains[i].spin = rand() % 5 + 3;
            random = rand() % 0x1000 + 0xA00 - effect->frame * 20;
            g_MagicGrains[i].size = (scale * random) >> 12;
        }
    }
    effect->frame++;
}

// Unused: turning stones that fall evenly.
void MagicUpdateStones(void) {
    MagicSandWork* work = (MagicSandWork*)0x1F800000;
    MagicSandEffect* effect = CURRENT_EFFECT;
    s32 count;
    s32 random;
    s32 length;
    s32 scale;
    u8 level;
    s32 n;
    s32 i;

    work->center.vx = 0;
    work->center.vy = 0;
    work->center.vz = 0;
    for (i = 0; i < STONE_COUNT; i++) {
        if (g_MagicStones[i].active) {
            if (g_MagicStones[i].frame >= 16) {
                level = 128 - ((u8)g_MagicStones[i].frame - 16) * 8;
                g_MagicStone.color.r = g_MagicStone.color.g = g_MagicStone.color.b = level;
            } else {
                g_MagicStone.color.r = g_MagicStone.color.g = g_MagicStone.color.b = 128;
            }
            work->center.vz = g_MagicStones[i].velocity.pad;
            RotMatrix(&work->center, &work->matrix);
            work->scale.vx = work->scale.vy = work->scale.vz = g_MagicStones[i].size;
            ScaleMatrix(&work->matrix, &work->scale);
            BattleSetMatrixPosition(&g_MagicStones[i].pos, -(g_MagicStones[i].size >> 3), &work->matrix);
            SetRotMatrix(&work->matrix);
            SetTransMatrix(&work->matrix);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicStone, g_cDb->ot, 12, g_MagicPrimBuffer);
            if (!g_BattlePaused) {
                g_MagicStones[i].pos.vx += g_MagicStones[i].velocity.vx;
                g_MagicStones[i].pos.vy += g_MagicStones[i].velocity.vy;
                g_MagicStones[i].pos.vz += g_MagicStones[i].velocity.vz;
                g_MagicStones[i].velocity.pad += g_MagicStones[i].spin;
                if (g_MagicStones[i].pos.vy > 0 || g_MagicStones[i].frame >= PARTICLE_FRAMES) {
                    g_MagicStones[i].active = 0;
                }
                g_MagicStones[i].frame++;
            }
        }
    }
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= SPAWN_FRAMES + PARTICLE_FRAMES - 1) {
        effect->startFrame = EFFECT_DONE;
    }
    if (effect->frame < SPAWN_FRAMES) {
        count = 6 - (effect->frame >> 1);
        if (count < 3) {
            count = 3;
        }
        scale = 0x10E0;
        for (n = 0; n < count; n++) {
            for (i = 0; i < STONE_COUNT; i++) {
                if (!g_MagicStones[i].active) {
                    break;
                }
            }
            if (i >= STONE_COUNT) {
                break;
            }
            g_MagicStones[i].active = 1;
            g_MagicStones[i].frame = 0;
            random = rand() % 0x1000;
            length = rand() % 180 + 80;
            g_MagicStones[i].pos.vx = effect->pos.vx + ((rcos(random) * length) >> 12);
            g_MagicStones[i].pos.vy = effect->pos.vy + length;
            g_MagicStones[i].pos.vz = effect->pos.vz + ((rsin(random) * length) >> 12);
            length = rand() % 110 + 90;
            g_MagicStones[i].velocity.vx = (rcos(random) * length) >> 12;
            g_MagicStones[i].velocity.vy = rand() % 170 + 130;
            g_MagicStones[i].velocity.vz = (rsin(random) * length) >> 12;
            g_MagicStones[i].velocity.pad = NEXT_INDEX();
            g_MagicStones[i].spin = rand() % 220 + 150;
            if (g_MagicStones[i].velocity.pad & 1) {
                g_MagicStones[i].spin = -g_MagicStones[i].spin;
            }
            random = rand() % 0x1400 + 0x800 - effect->frame * 4;
            g_MagicStones[i].size = (scale * random) >> 12;
        }
    }
    effect->frame++;
}

// Turning stones that fall slower and slower.
void MagicUpdatePebbles(void) {
    MagicSandWork* work = (MagicSandWork*)0x1F800000;
    MagicSandEffect* effect = CURRENT_EFFECT;
    s32 count;
    s32 random;
    s32 length;
    s32 scale;
    u8 level;
    s32 n;
    s32 i;

    work->center.vx = 0;
    work->center.vy = 0;
    work->center.vz = 0;
    for (i = 0; i < STONE_COUNT; i++) {
        if (g_MagicStones[i].active) {
            if (g_MagicStones[i].frame >= 16) {
                level = 128 - ((u8)g_MagicStones[i].frame - 16) * 8;
                g_MagicPebble.color.r = g_MagicPebble.color.g = g_MagicPebble.color.b = level;
            } else {
                g_MagicPebble.color.r = g_MagicPebble.color.g = g_MagicPebble.color.b = 128;
            }
            work->center.vz = g_MagicStones[i].pos.pad;
            RotMatrix(&work->center, &work->matrix);
            work->scale.vx = work->scale.vy = work->scale.vz = g_MagicStones[i].size;
            ScaleMatrix(&work->matrix, &work->scale);
            BattleSetMatrixPosition(&g_MagicStones[i].pos, -(g_MagicStones[i].size >> 3), &work->matrix);
            SetRotMatrix(&work->matrix);
            SetTransMatrix(&work->matrix);
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPebble, g_cDb->ot, 12, g_MagicPrimBuffer);
            if (!g_BattlePaused) {
                g_MagicStones[i].pos.vx += g_MagicStones[i].velocity.vx;
                g_MagicStones[i].pos.vy += g_MagicStones[i].velocity.vy;
                g_MagicStones[i].pos.vz += g_MagicStones[i].velocity.vz;
                g_MagicStones[i].velocity.vy += g_MagicStones[i].velocity.pad;
                g_MagicStones[i].pos.pad += g_MagicStones[i].spin;
                if (g_MagicStones[i].velocity.vy < 0) {
                    g_MagicStones[i].velocity.vy = 0;
                } else {
                    g_MagicStones[i].velocity.pad -= 1;
                }
                if (g_MagicStones[i].pos.vy > 0 || g_MagicStones[i].frame >= PARTICLE_FRAMES) {
                    g_MagicStones[i].active = 0;
                }
                g_MagicStones[i].frame++;
            }
        }
    }
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= SPAWN_FRAMES + PARTICLE_FRAMES - 1) {
        effect->startFrame = EFFECT_DONE;
    }
    if (effect->frame < SPAWN_FRAMES) {
        count = 6 - (effect->frame >> 1);
        if (count < 3) {
            count = 3;
        }
        scale = 0x10E0;
        for (n = 0; n < count; n++) {
            for (i = 0; i < STONE_COUNT; i++) {
                if (!g_MagicStones[i].active) {
                    break;
                }
            }
            if (i >= STONE_COUNT) {
                break;
            }
            g_MagicStones[i].active = 1;
            g_MagicStones[i].frame = 0;
            random = rand() % 0x1000;
            length = rand() % 180 + 80;
            g_MagicStones[i].pos.vx = effect->pos.vx + ((rcos(random) * length) >> 12);
            g_MagicStones[i].pos.vy = effect->pos.vy + length;
            g_MagicStones[i].pos.vz = effect->pos.vz + ((rsin(random) * length) >> 12);
            g_MagicStones[i].pos.pad = NEXT_INDEX();
            length = rand() % 85 + 50;
            g_MagicStones[i].velocity.vx = (rcos(random) * length) >> 12;
            g_MagicStones[i].velocity.vy = rand() % 130 + 200;
            g_MagicStones[i].velocity.vz = (rsin(random) * length) >> 12;
            g_MagicStones[i].velocity.pad = -(rand() % 4 + 4);
            g_MagicStones[i].spin = rand() % 220 + 150;
            if (g_MagicStones[i].pos.pad & 1) {
                g_MagicStones[i].spin = -g_MagicStones[i].spin;
            }
            random = rand() % 0x1400 + 0x800 - effect->frame * 4;
            g_MagicStones[i].size = (scale * random) >> 12;
        }
    }
    effect->frame++;
}

// Unused: puffs of dust that fall evenly.
void MagicUpdatePuffs(void) {
    MagicSandEffect* effect = CURRENT_EFFECT;
    s32 count;
    s32 random;
    s32 length;
    s32 scale;
    u8 level;
    s32 n;
    s32 i;

    for (i = 0; i < PUFF_COUNT; i++) {
        if (g_MagicPuffs[i].active) {
            level = 128 - (u8)g_MagicPuffs[i].frame * 4;
            g_MagicPuff.color.r = g_MagicPuff.color.g = g_MagicPuff.color.b = level;
            BattleSetBillboardMatrix(&g_MagicPuffs[i].pos, g_MagicPuffs[i].size, -(g_MagicPuffs[i].size >> 3));
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
            if (!g_BattlePaused) {
                g_MagicPuffs[i].pos.vx += g_MagicPuffs[i].velocity.vx;
                g_MagicPuffs[i].pos.vy += g_MagicPuffs[i].velocity.vy;
                g_MagicPuffs[i].pos.vz += g_MagicPuffs[i].velocity.vz;
                if (g_MagicPuffs[i].pos.vy > 0 || g_MagicPuffs[i].frame >= PARTICLE_FRAMES) {
                    g_MagicPuffs[i].active = 0;
                }
                g_MagicPuffs[i].frame++;
            }
        }
    }
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= SPAWN_FRAMES + PARTICLE_FRAMES - 1) {
        effect->startFrame = EFFECT_DONE;
    }
    if (effect->frame < SPAWN_FRAMES) {
        count = 6 - (effect->frame >> 1);
        if (count < 3) {
            count = 3;
        }
        scale = 0x1400;
        for (n = 0; n < count; n++) {
            for (i = 0; i < PUFF_COUNT; i++) {
                if (!g_MagicPuffs[i].active) {
                    break;
                }
            }
            if (i >= PUFF_COUNT) {
                break;
            }
            g_MagicPuffs[i].active = 1;
            g_MagicPuffs[i].frame = 0;
            random = rand() % 0x1000;
            length = rand() % 180 + 80;
            g_MagicPuffs[i].pos.vx = effect->pos.vx + ((rcos(random) * length) >> 12);
            g_MagicPuffs[i].pos.vy = effect->pos.vy + length;
            g_MagicPuffs[i].pos.vz = effect->pos.vz + ((rsin(random) * length) >> 12);
            length = rand() % 110 + 90;
            g_MagicPuffs[i].velocity.vx = (rcos(random) * length) >> 12;
            g_MagicPuffs[i].velocity.vy = rand() % 180 + 120;
            g_MagicPuffs[i].velocity.vz = (rsin(random) * length) >> 12;
            random = rand() % 0x1200 + 0xA00;
            g_MagicPuffs[i].size = (scale * random) >> 12;
        }
    }
    effect->frame++;
}

// Puffs of dust that fall slower and slower.
void MagicUpdateHeavyPuffs(void) {
    MagicSandEffect* effect = CURRENT_EFFECT;
    s32 count;
    s32 random;
    s32 length;
    s32 scale;
    u8 level;
    s32 n;
    s32 i;

    for (i = 0; i < PUFF_COUNT; i++) {
        if (g_MagicPuffs[i].active) {
            level = 128 - (u8)g_MagicPuffs[i].frame * 4;
            g_MagicHeavyPuff.color.r = g_MagicHeavyPuff.color.g = g_MagicHeavyPuff.color.b = level;
            BattleSetBillboardMatrix(&g_MagicPuffs[i].pos, g_MagicPuffs[i].size, -(g_MagicPuffs[i].size >> 3));
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicHeavyPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
            if (!g_BattlePaused) {
                g_MagicPuffs[i].pos.vx += g_MagicPuffs[i].velocity.vx;
                g_MagicPuffs[i].pos.vy += g_MagicPuffs[i].velocity.vy;
                g_MagicPuffs[i].pos.vz += g_MagicPuffs[i].velocity.vz;
                g_MagicPuffs[i].velocity.vy += g_MagicPuffs[i].velocity.pad;
                if (g_MagicPuffs[i].velocity.vy < 0) {
                    g_MagicPuffs[i].velocity.vy = 0;
                } else {
                    g_MagicPuffs[i].velocity.pad -= 1;
                }
                if (g_MagicPuffs[i].pos.vy > 0 || g_MagicPuffs[i].frame >= PARTICLE_FRAMES) {
                    g_MagicPuffs[i].active = 0;
                }
                g_MagicPuffs[i].frame++;
            }
        }
    }
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= SPAWN_FRAMES + PARTICLE_FRAMES - 1) {
        effect->startFrame = EFFECT_DONE;
    }
    if (effect->frame < SPAWN_FRAMES) {
        count = 6 - (effect->frame >> 1);
        if (count < 3) {
            count = 3;
        }
        scale = 0x1400;
        for (n = 0; n < count; n++) {
            for (i = 0; i < PUFF_COUNT; i++) {
                if (!g_MagicPuffs[i].active) {
                    break;
                }
            }
            if (i >= PUFF_COUNT) {
                break;
            }
            g_MagicPuffs[i].active = 1;
            g_MagicPuffs[i].frame = 0;
            random = rand() % 0x1000;
            length = rand() % 180 + 80;
            g_MagicPuffs[i].pos.vx = effect->pos.vx + ((rcos(random) * length) >> 12);
            g_MagicPuffs[i].pos.vy = effect->pos.vy + length;
            g_MagicPuffs[i].pos.vz = effect->pos.vz + ((rsin(random) * length) >> 12);
            length = rand() % 90 + 50;
            g_MagicPuffs[i].velocity.vx = (rcos(random) * length) >> 12;
            g_MagicPuffs[i].velocity.vy = rand() % 130 + 200;
            g_MagicPuffs[i].velocity.vz = (rsin(random) * length) >> 12;
            g_MagicPuffs[i].velocity.pad = -(rand() % 4 + 4);
            random = rand() % 0x1000 + 0x800;
            g_MagicPuffs[i].size = (scale * random) >> 12;
        }
    }
    effect->frame++;
}

// Unused: bars down the screen, each brighter by a step.
void MagicAddGradient(s32 step, s32 y, s32 height) {
    POLY_G4* poly = g_MagicPrimBuffer;
    s32 color = 0;
    s32 right;
    s32 i;

    y <<= 16;
    right = y + 319;
    height <<= 16;
    for (i = 0; i < 70; i++) {
        *(s32*)&poly->x0 = y;
        y += height;
        *(s32*)&poly->x1 = right;
        right += height;
        if ((y & 0xFFFF0000) > 0xAA0000) {
            color += step;
            continue;
        }
        *(s32*)&poly->r1 = color;
        *(s32*)&poly->r0 = color;
        color += step;
        *(s32*)&poly->x2 = y;
        *(s32*)&poly->x3 = right;
        if (color > 0xE0E0E0) {
            color = 0xE0E0E0;
        }
        *(s32*)&poly->r3 = color;
        *(s32*)&poly->r2 = color;
        setPolyG4(poly);
        addPrim(&g_cDb->ot[0xFFF], poly);
        poly++;
    }
    g_MagicPrimBuffer = poly;
}

// Unused: the same grey over the upper part of the screen.
void MagicAddGreyBars(s32 level) {
    POLY_G4* poly = g_MagicPrimBuffer;
    s32 left = 0;
    s32 right = 319;
    s32 height = 4 << 16;
    s32 color = (level << 16) | (level << 8) | level;
    s32 i;

    for (i = 0; i < 42; i++) {
        *(s32*)&poly->x0 = left;
        left += height;
        *(s32*)&poly->x1 = right;
        right += height;
        *(s32*)&poly->x2 = left;
        *(s32*)&poly->x3 = right;
        *(s32*)&poly->r3 = color;
        *(s32*)&poly->r2 = color;
        *(s32*)&poly->r1 = color;
        *(s32*)&poly->r0 = color;
        setPolyG4(poly);
        addPrim(&g_cDb->ot[0xFFF], poly);
        poly++;
    }
    g_MagicPrimBuffer = poly;
}

void MagicUpdateSandstorm(void) {
    MagicSandEffect* effect = CURRENT_EFFECT;
    MagicSandEffect* child;
    BattleEvent* event;
    s32 fade;
    s32 size; // of the cloud, then of a ring
    s32 target; // also the speed of a ring: the registers show that the original has both in one variable

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 31) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateGrains)];
        child->pos = effect->pos;
        BattleAkaoCommand(AKAO_PLAY_SLOT1, BattlePositionToStereoPan(&effect->pos), 0x265);
    }
    if (effect->frame == 31) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePebbles)];
        child->pos = effect->pos;
    }
    if (effect->frame == 31) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateHeavyPuffs)];
        child->pos = effect->pos;
    }
    if (effect->frame == 8) {
        g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSpecks)].pos = effect->pos;
    }
    if (effect->frame == 54) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBanner)];
        child->pos.vx = 170;
        child->pos.vy = -80;
        child->angle = -0x4D2;
        child->size = 0x28F;
        child->speed = 16;
    }
    if (effect->frame >= 40 && effect->frame < 61 && (effect->frame & 1)) {
        size = effect->size;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos.vx = effect->pos.vx + rand() % (size * 2) - size;
        child->pos.vy = 0;
        child->pos.vz = effect->pos.vz + rand() % (size * 2) - size;
        size = 0x1174;
        target = rand() % 0xA00 + 0x800;
        child->size = 0;
        child->speed = ((target * size) >> 12) / 6;
    }
    if (effect->frame < 8) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        fade = effect->frame << 9;
    } else if (effect->frame >= 72) {
        g_BattleStageHideFlags &= (u8)~STAGE_HIDE_SCENE;
        fade = 0x1000 - ((effect->frame - 72) << 9);
    } else {
        g_BattleStageHideFlags |= STAGE_HIDE_SCENE;
        fade = 0x1000;
    }
    if (effect->frame >= 38 && effect->frame % 4 == 0) {
        target = g_BattleTargetSlots[effect->target];
        if (target != 0xFF) {
            event = BattleEventQueuePush(BATTLE_EVENT_TARGET_SEQUENCE);
            event->target = target;
            event->u.hit = effect->target;
            effect->target++;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicSpawnHits)];
            BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &child->pos);
            child->size = g_BattleModels[target].collisionRadius;
        }
    }
    if (effect->frame >= 80) {
        fade = 0;
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        effect->startFrame = EFFECT_DONE;
        BattleAkaoCommand(AKAO_PLAY_SLOT2, BattlePositionToStereoPan(&effect->pos), 0);
    }
    SET_STAGE_FADE(fade);
    effect->frame++;
}

void MagicStartSandstorm(void) {
    MagicSandEffect* effect;
    s32 i;

    effect = CURRENT_EFFECT;
    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSandstorm)];
    BattleEntityGetCenter(g_MagicTargets, &effect->pos);
    effect->pos.vy = -0x10E0;
    effect->size = 0x900;
    effect->target = 0;
    for (i = 0; i < GRAIN_COUNT; i++) {
        g_MagicGrains[i].active = 0;
    }
    for (i = 0; i < STONE_COUNT; i++) {
        g_MagicStones[i].active = 0;
    }
    for (i = 0; i < PUFF_COUNT; i++) {
        g_MagicPuffs[i].active = 0;
    }
    for (i = 0; i < SPECK_COUNT; i++) {
        g_MagicSpecks[i].active = 0;
    }
    g_MagicRandomIndex = rand() % 256;
    BattleAkaoCommand(AKAO_PLAY_SLOT2, BattlePositionToStereoPan(&effect->pos), 0x128);
}

void MagicStart(s32 targetMask) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)].startFrame;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicStartSandstorm);
    g_MagicTargets = targetMask;
}
