#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the whole effect: where the target is
    s16 pad14;
    s16 picture;
    s16 pad18[2];
    s16 target;
    s16 caster;
} MagicFlameEffect;

extern MagicFlameEffect g_BattleEffectSlots[];
extern MagicFlameEffect g_BattleDetachedSlots[];
extern void* g_BattlePrim;
extern SpriteRenderDesc g_MagicBlast;
extern SpriteAnim* g_MagicBlastFrames[3];
extern SVECTOR g_MagicBallRotation;
extern VECTOR g_MagicBallScale;
extern ModelRenderDesc g_MagicBall;
extern SpriteRenderDesc g_MagicGlow;
extern s32* g_MagicBallModels[8];

void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* matrix);
void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);
void MagicRandomOffset(s32 length, s32 spread, SVECTOR* offset);
void MagicDrawDebris(void);
void MagicUpdateFlames(void);

void MagicDrawBlast(void);
