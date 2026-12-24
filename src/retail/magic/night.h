#ifndef RETAIL_MAGIC_NIGHT_H
#define RETAIL_MAGIC_NIGHT_H

#include "effect.h"
#define GLOW_PAD20_SIZE 68
#define GLOW_PAD_VERTICES_SIZE 80
#define GLOW_PAD_SHADED_SIZE 4
#include "glow_quads.h"
#include "trail.h"

#define SOUL_COUNT 4
#define SOUL_TRAIL_LENGTH 8

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos; // pad delays a soul
    s16 angle;
    s16 spin;
    s16 width; // or the tilt of a ring, or the distance of a soul from the axis
    s16 widthGrowth;
    s16 height; // or the roll of a ring
    s16 heightGrowth;
    s16 size;
    s16 growth;   // or the climb of a soul, or the palette of the smoke
    s16 duration; // or the number of the soul
    s16 wait;
} MagicNightEffect;

#define NIGHT_MODEL ((ModelRenderDesc*)0x1F800000)
#define NIGHT_GLOW ((GlowWork*)0x1F800000)

extern MagicNightEffect g_BattleEffectSlots[];
extern s32 g_MagicSoulModel[];
extern s32 g_MagicPillarModel[];
extern s32 g_MagicRingModel[];
extern VECTOR g_MagicForward;
extern SpriteRenderDesc g_MagicSoul;
extern SpriteRenderDesc g_MagicSmoke;
extern MagicTrail g_MagicTrails[SOUL_COUNT];
extern SVECTOR g_MagicTrailPoints[SOUL_COUNT][20];
extern s32 g_MagicFirstTarget;

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);
void MagicWrapPillar(void* work);

void MagicDrawSoul(void);
void MagicUpdateAttack(void);

#endif
