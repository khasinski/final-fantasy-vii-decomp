#ifndef MAGIC_ERAVE_H
#define MAGIC_ERAVE_H

#include "effect.h"

#define HIT_COUNT 5
#define SPRAY_LENGTH 100

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos; // pad: speed
    union {
        struct {
            VECTOR direction;
            s16 width;
            s16 length;
        } ray;
        struct {
            s16 angle;
            s16 spin;
            s16 size;
            s16 shrink;
        } ring;
        struct {
            s16 padC;
            s16 fall;
            s32 pad10;
            s16 angleX;
            s16 spinX;
            s16 angleZ;
            s16 spinZ;
            s16 size;
            s16 model;
        } rock;
        struct {
            s32 padC[2];
            s16 flicker;
            s16 sound;
            s16 target; // of a hit: which one in the row it is
            s16 hit;    // of a hit: what it does to the target
            s32 pad1C;
        } attack;
    } u;
} MagicEraveEffect;

typedef struct {
    s16 active;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // pad: gravity
    s16 pad14;
    s16 size;
} MagicSpray;

// BattleTargetEffectSettings, with a signed damage
typedef struct {
    s16 damage;
    s16 pad2[5];
} MagicTargetResult;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define ERAVE_MODEL ((ModelRenderDesc*)0x1F800000)

extern MagicEraveEffect g_BattleEffectSlots[];
extern u8 g_BattleTargetSlots[]; // targets in the order they are hit
extern MagicTargetResult g_BattleTargetEffects[];
extern MagicEraveEffect* g_MagicPageTask;
extern u8 g_MagicTexture[];
extern s32 g_MagicTargets;
extern s32 g_MagicSource;
extern VECTOR g_MagicRayAxis;
extern s32* g_MagicRockModels[4];
extern s32 g_MagicRingModel[];
extern SpriteRenderDesc g_MagicSpraySprite;
extern SpriteRenderDesc g_MagicRaySprite;
extern s32 g_MagicMoveFrames[HIT_COUNT];
extern s32 g_MagicHitFrames[HIT_COUNT];
extern s32 g_MagicFlickerFrames[];
extern s32 g_MagicSoundFrames[];
extern s32 g_MagicSounds[];
extern MagicSpray g_MagicSprays[HIT_COUNT][SPRAY_LENGTH];
extern SVECTOR g_MagicSourcePos;
extern SVECTOR g_MagicNextPos; // pad: the yaw there
extern SVECTOR g_MagicStep;
extern SVECTOR g_MagicSavedPos;
extern SVECTOR g_MagicSavedRotation;

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);
void MagicSelectPage(void);
void MagicDrawSpray(void);
void MagicUpdateHit(void);

#endif
