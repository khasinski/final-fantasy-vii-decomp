//! PSYQ=3.3 CC1=2.6.3
#include "lgirl.h"

#define KISS_COPIES 6 // points of its trail
#define GLOW_FADE_FRAME 42
#define GLOW_FRAMES 50

// Of the attack
#define GLOW_FRAME 6
#define KISS_FRAME 14
#define RING_FRAME 30
#define HIT_FRAME 55
#define ATTACK_FRAMES 60

extern SpriteRenderDesc g_MagicGlow;
extern SpriteRenderDesc g_MagicKiss;
extern SVECTOR g_MagicTrailPoints[][TRAIL_CAPACITY];
extern SpriteRenderDesc g_MagicRing;
extern MagicGirlEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

// Only a translucent picture can fade.
void MagicDrawGlow(void) {
    MagicGirlEffect* effect = CURRENT_EFFECT;
    s32 translucent;
    u8 level;
    s32 count;
    s32 i;

    if (effect->frame < 8) {
        g_MagicGlow.color.cd = 0x2E; // POLY_FT4, semi-transparent
        translucent = 1;
        level = effect->frame * 16;
    } else if (effect->frame >= GLOW_FADE_FRAME) {
        g_MagicGlow.color.cd = 0x2E; // POLY_FT4, semi-transparent
        translucent = 1;
        level = 0x80 - (effect->frame - GLOW_FADE_FRAME) * 16;
    } else {
        g_MagicGlow.color.cd = 0x2C; // POLY_FT4
        translucent = 0;
        level = 0x80;
    }
    g_MagicGlow.color.r = g_MagicGlow.color.g = g_MagicGlow.color.b = level;
    count = g_MagicPicture.quadCount;
    for (i = 0; i < count; i++) {
        g_MagicPicture.quads[i].translucent = (g_MagicPicture.quads[i].translucent & ~1) | translucent;
    }
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= GLOW_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// A kiss that flies out in a spiral, with smaller and darker copies behind it.
void MagicDrawKiss(void) {
    MagicGirlEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX base;
    MATRIX matrix;
    VECTOR scale;
    MagicTrail* trail = &g_MagicTrails[effect->trail];
    SVECTOR* points = g_MagicTrailPoints[effect->trail];
    SVECTOR* point;
    s32 n; // whether the picture is translucent, then the number of copies
    s32 i; // or the index of a point
    s32 copy;
    s32 count;
    s32 size;
    u8 level;

    if (!g_BattlePaused) {
        points[trail->write] = effect->pos;
        MagicTrailPush(trail, &points[trail->write]);
    }
    if (effect->frame < 6) {
        g_MagicKiss.color.cd = 0x2E; // POLY_FT4, semi-transparent
        n = 1;
        level = effect->frame * 21;
    } else if (effect->frame >= 14) {
        g_MagicKiss.color.cd = 0x2E; // POLY_FT4, semi-transparent
        n = 1;
        level = 0x80 - (effect->frame - 14) * 21;
    } else {
        g_MagicKiss.color.cd = 0x2C; // POLY_FT4
        n = 0;
        level = 0x80;
    }
    g_MagicKiss.color.r = g_MagicKiss.color.g = g_MagicKiss.color.b = level;
    count = g_MagicPicture.quadCount;
    for (i = 0; i < count; i++) {
        g_MagicPicture.quads[i].translucent = (g_MagicPicture.quads[i].translucent & ~1) | n;
    }
    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &base);
    BattleSetMatrixPosition(&g_MagicSourcePos, 0, &base);
    matrix = base;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz - (effect->size >> 3);
    CompMatrix(&base, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicKiss, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (trail->count >= 2) {
        n = trail->count - 1;
        i = trail->previous;
        size = effect->size;
        for (copy = 1; copy <= n; copy++) {
            if (i < 0) {
                i = trail->length - 1;
            }
            point = trail->points[i];
            matrix = base;
            size = size / 3 * 2;
            scale.vx = scale.vy = scale.vz = size;
            ScaleMatrix(&matrix, &scale);
            matrix.t[0] = point->vx;
            matrix.t[1] = point->vy;
            matrix.t[2] = point->vz;
            CompMatrix(&base, &matrix, &matrix);
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            i--;
            level = level / 3 * 2;
            g_MagicKiss.color.r = g_MagicKiss.color.g = g_MagicKiss.color.b = level;
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicKiss, g_cDb->ot, 12, g_MagicPrimBuffer);
        }
    }
    if (effect->frame >= 20) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->center.vx -= (effect->center.pad * rsin(0x514)) >> 12;
        effect->center.vy += (effect->center.pad * rcos(0x514)) >> 12;
        effect->center.pad += effect->center.pad >> 4;
        effect->pos.vx = effect->center.vx;
        effect->pos.vy = effect->center.vy + ((effect->pos.pad * rsin(effect->angle)) >> 12);
        effect->pos.pad += effect->pos.pad >> 4;
        effect->size += effect->growth;
        effect->angle += effect->turn;
        effect->turn -= effect->turn >> 4;
        effect->frame++;
    }
}

void MagicDrawRing(void) {
    MagicGirlEffect* effect = CURRENT_EFFECT;
    u8 level;

    if (effect->frame >= 6) {
        level = 0x80 - (effect->frame - 6) * 21;
    } else {
        level = 0x80;
    }
    g_MagicRing.color.r = g_MagicRing.color.g = g_MagicRing.color.b = level;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 12) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size = (effect->growth * rsin(effect->angle)) >> 12;
        effect->angle += effect->turn;
        effect->turn -= effect->turn / 6;
        effect->frame++;
    }
}

void MagicUpdateKiss(void) {
    MagicGirlEffect* effect;
    MagicGirlEffect* child;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == GLOW_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlow)];
        child->pos = g_MagicSourcePos;
        child->size = 0xC00;
    }
    if (effect->frame == KISS_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawKiss)];
        child->pos.vx = 230;
        child->pos.vy = -270;
        child->pos.vz = -600;
        child->pos.pad = 200;
        child->center = child->pos;
        child->center.pad = 60;
        child->size = child->growth = 409;
        child->angle = 0x800;
        child->turn = 500;
        child->trail = 0;
        g_MagicTrails[0].write = g_MagicTrails[0].read = g_MagicTrails[0].count = 0;
        g_MagicTrails[0].last = -1;
        g_MagicTrails[0].length = KISS_COPIES;
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_MagicSourcePos), 0x10D);
    }
    if (effect->frame == RING_FRAME) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                child->size = 0;
                child->growth = 0x4B00;
                child->angle = child->turn = 350;
            }
        }
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargets), 0x11C);
    }
    if (effect->frame == HIT_FRAME) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= ATTACK_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnKiss(void) {
    CURRENT_EFFECT->startFrame = EFFECT_DONE;
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &g_MagicSourcePos);
    g_MagicSourcePos.vy -= 800;
    BattleEffectRegister(MagicUpdateKiss);
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicSpawnKiss);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
}
