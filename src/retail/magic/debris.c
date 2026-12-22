//! PSYQ=3.3 CC1=2.6.3

#include <common.h>
#include <battle/battle.h>
#include <magic/magic_private.h>

#ifndef DEBRIS_SCALE
#define DEBRIS_SCALE 0x2000
#endif
#ifndef DEBRIS_LIFETIME
#define DEBRIS_LIFETIME 20
#endif

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
#ifdef DEBRIS_LATE_ANGLE
    s16 pad14;
#endif
    s16 angle;
#ifdef DEBRIS_LATE_SPRITE
    s16 pad18;
#endif
    s16 sprite;
#if defined(DEBRIS_LATE_SPRITE)
    u8 pad1C[4];
#elif defined(DEBRIS_LATE_ANGLE)
    u8 pad1A[6];
#else
    u8 pad18[8];
#endif
} MagicDebrisEffect;

#ifdef DEBRIS_DETACHED
extern MagicDebrisEffect g_BattleDetachedSlots[];
extern s16 g_BattleDetachedCursor;
#else
extern MagicDebrisEffect g_BattleEffectSlots[];
#endif
extern SpriteRenderDesc g_MagicDebris;

void MagicDrawDebris(void) {
    MATRIX rotation;
    MATRIX transform;
    SVECTOR angles;
    s32 flag;
    s16 i;
    s16 brightness;
#ifdef DEBRIS_DETACHED
    MagicDebrisEffect* effect = &g_BattleDetachedSlots[g_BattleDetachedCursor];
#else
    MagicDebrisEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
#endif

    for (i = 0; i < 3; i++) {
        transform.m[0][i] = transform.m[1][i] = transform.m[2][i] = 0;
    }
    // Switch to semi-transparent quads as the sprite fades out.
    brightness = effect->frame < DEBRIS_LIFETIME - 8 ? 8 : DEBRIS_LIFETIME - effect->frame;
    angles.vx = angles.vy = 0;
    angles.vz = effect->angle;
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->pos, (VECTOR*)transform.t, &flag);
    transform.m[0][0] = transform.m[1][1] = transform.m[2][2] = DEBRIS_SCALE;
    RotMatrixYXZ(&angles, &rotation);
    MulMatrix(&transform, &rotation);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    g_MagicDebris.frameIndex = effect->sprite;
    g_MagicDebris.color.cd = brightness == 8 ? 0x2C : 0x2E;
    g_MagicDebris.color.r = g_MagicDebris.color.g = g_MagicDebris.color.b = brightness << 4;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicDebris, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (effect->pos.vy > 0) {
            effect->pos.vy = 0;
            effect->velocity.vy *= -1;
        }
        effect->velocity.vy += 20;
        effect->angle += 512;
        if (++effect->frame == DEBRIS_LIFETIME) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
