#include "effect.h"

// Healing Wind (Iyashi): ribbons swirl around the glowing hands of the caster, then sparkles
// circle every target.

#define GLOW_FADE_FRAMES 10
#define GLOW_HOLD_FRAMES 30
#define GLOW_SCALE 0x800

#define SPARKLE_SPAWN_FRAMES 30
#define SHINE_LIFETIME 4

#define TRAIL_LENGTH 8
#define RIBBON_COUNT 100
#define RIBBON_FRAMES 20
#define RIBBON_WIDTH_STEP 20

// The two bones the glow stays between.
#define HAND_BONE1 12
#define HAND_BONE2 17

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 target;
    s16 pad0;
    SVECTOR pos;
    u16 angle;
    u16 angleStep;
    SpriteAnim* frames;
    s16 scale;
    s16 pad1A[3];
} MagicHealEffect;

typedef struct {
    s16 used;
    s16 head; // next entry of trail to write
    u16 angle;
    u16 angleStep;
    s16 frame;
    s16 pad0;
    SVECTOR offset; // from the caster, before turning
    s16 pad14[4];
    SVECTOR trail[TRAIL_LENGTH];
} MagicRibbon;

extern MagicHealEffect g_BattleEffectSlots[];
extern s32 g_MagicCaster;
extern BattleModel* g_MagicCasterModel;
extern SVECTOR* g_MagicCasterPos;
extern s32 g_MagicTargets;
extern MagicRibbon g_MagicRibbons[RIBBON_COUNT];
