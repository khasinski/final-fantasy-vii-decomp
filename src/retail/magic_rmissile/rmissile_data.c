//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect rmissile.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has rmissile_data_jp.c
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 481 + (row))

extern s32 g_RmissileBlastModel[];
extern s32 g_RmissileWhirlModel[]; // g_MagicWhirlModel of the code
extern s32 g_RmissileMissileModel[];

SPRITE_ANIM(3) g_MagicFlameFrames = {
#include "../magic/anim_flame_3.h"
};

static SPRITE_ANIM(6) s_SmokeAnim = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
    },
};

static SPRITE_ANIM(7) s_DebrisAnim = {
#include "../magic/anim_debris_7.h"
};

// g_MagicBattleImpactFrameCount is its number of frames.
static SPRITE_ANIM(8) s_BattleImpactAnim = {
#include "../magic/anim_impact_8.h"
};

// g_MagicImpactFrameCount is its number of frames.
static SPRITE_ANIM(8) s_ImpactAnim = {
#include "../magic/anim_impact_8.h"
};

SpriteRenderDesc g_MagicImpact = {(SpriteAnim*)&s_ImpactAnim, {64, 64, 64, SPRITE_POLY}};
SpriteRenderDesc g_MagicBattleImpact = {(SpriteAnim*)&s_BattleImpactAnim, {64, 64, 64, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicDebris = {(SpriteAnim*)&s_DebrisAnim, {128, 128, 128, SPRITE_POLY}};
SVECTOR g_MagicBlastRotation = {0, 0, 0};
ModelRenderDesc g_MagicBlast = {g_RmissileBlastModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
s16 g_MagicWhirlLevel = 16;
ModelRenderDesc g_MagicWhirl = {g_RmissileWhirlModel, 0, 0, 128, TPAGE(0, 1, 0, 0), 0};
VECTOR g_MagicMissileScale = {0x800, 0x800, 0x800};
ModelRenderDesc g_MagicMissile = {g_RmissileMissileModel, MODEL_DEPTH_CUE, 0, 128, TPAGE(0, 1, 0, 0), 0};
SpriteRenderDesc g_MagicFlame = {(SpriteAnim*)&g_MagicFlameFrames, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicSmoke = {(SpriteAnim*)&s_SmokeAnim, {128, 128, 128, SPRITE_POLY}};
#endif
