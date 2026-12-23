//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect tail.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 483 + (row))

extern s32 g_TailBeamModel[];
extern s32 g_TailRingModel[];
extern s32 g_TailMuzzleGlowModel[];

// g_MagicMuzzleFrames is its number of frames.
static SPRITE_ANIM(2) s_MuzzleAnim = {
    SPRITE_ANIM_MARK, 2, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 192, 224, PAGE(1, 896, 0), PALETTE(7), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 224, 224, PAGE(1, 896, 0), PALETTE(7), 32, 31, 32, 31),
    },
};

static SPRITE_ANIM(20) s_DebrisAnim = {
#include "../magic/anim_debris_20.h"
};

static SPRITE_ANIM(8) s_SpriteAnim0 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 64, PAGE(1, 896, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 64, PAGE(1, 896, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 192, 64, PAGE(1, 896, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 224, 64, PAGE(1, 896, 0), PALETTE(0), 32, 31, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 96, PAGE(1, 896, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 96, PAGE(1, 896, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 192, 96, PAGE(1, 896, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 224, 96, PAGE(1, 896, 0), PALETTE(0), 32, 31, 32, 32),
    },
};

static SPRITE_ANIM(8) s_SpriteAnim1 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -16, -16, 128, 64, PAGE(1, 896, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -16, -16, 160, 64, PAGE(1, 896, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -16, -16, 192, 64, PAGE(1, 896, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -16, -16, 224, 64, PAGE(1, 896, 0), PALETTE(0), 32, 31, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -16, -16, 128, 96, PAGE(1, 896, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -16, -16, 160, 96, PAGE(1, 896, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -16, -16, 192, 96, PAGE(1, 896, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -16, -16, 224, 96, PAGE(1, 896, 0), PALETTE(0), 32, 31, 32, 32),
    },
};

static SPRITE_ANIM(8) s_SpriteAnim2 = {
#include "../magic/anim_sprite_8_3.h"
};

static SPRITE_ANIM(8) s_SpriteAnim3 = {
#include "../magic/anim_sprite_8_4.h"
};

static SPRITE_ANIM(16) s_SpriteAnim4 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 0, PAGE(1, 832, 0), PALETTE(8), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 0, PAGE(1, 832, 0), PALETTE(8), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 0, PAGE(1, 832, 0), PALETTE(8), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 0, PAGE(1, 832, 0), PALETTE(8), 64, 63, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 64, PAGE(1, 832, 0), PALETTE(8), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 64, PAGE(1, 832, 0), PALETTE(8), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 64, PAGE(1, 832, 0), PALETTE(8), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 64, PAGE(1, 832, 0), PALETTE(8), 64, 63, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 128, PAGE(1, 832, 0), PALETTE(8), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 128, PAGE(1, 832, 0), PALETTE(8), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 128, PAGE(1, 832, 0), PALETTE(8), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 128, PAGE(1, 832, 0), PALETTE(8), 64, 63, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 192, PAGE(1, 832, 0), PALETTE(8), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 192, PAGE(1, 832, 0), PALETTE(8), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 192, PAGE(1, 832, 0), PALETTE(8), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 192, PAGE(1, 832, 0), PALETTE(8), 64, 63, 64, 63),
    },
};

static SPRITE_ANIM(8) s_SpriteAnim5 = {
#include "../magic/anim_impact_8.h"
};

static SPRITE_ANIM(8) s_SpikeAnim = {
#include "../magic/anim_spike_8.h"
};

static SPRITE_ANIM(8) s_DustAnim = {
#include "../magic/anim_dust_8.h"
};

SpriteRenderDesc g_MagicSequence = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicAnimations[6] = {
    (SpriteAnim*)&s_SpriteAnim0,
    (SpriteAnim*)&s_SpriteAnim1,
    (SpriteAnim*)&s_SpriteAnim2,
    (SpriteAnim*)&s_SpriteAnim3,
    (SpriteAnim*)&s_SpriteAnim4,
    (SpriteAnim*)&s_SpriteAnim5,
};
SpriteRenderDesc g_MagicDust = {(SpriteAnim*)&s_DustAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicDebris = {(SpriteAnim*)&s_DebrisAnim, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicSpike = {(SpriteAnim*)&s_SpikeAnim, {128, 128, 128, SPRITE_POLY}};
ModelRenderDesc g_MagicBeam = {
    g_TailBeamModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 128, TPAGE(0, 1, 0, 0), 0,
};
VECTOR g_MagicBeamScale = {0x1000, 0x1000, 0x1000};
SVECTOR g_MagicBeamAngles = {-0x400, 0, 0};
ModelRenderDesc g_MagicRing = {g_TailRingModel, MODEL_SEMI_TRANS | MODEL_NO_CULL, 0, 128, TPAGE(0, 1, 0, 0), 0};
#ifndef RETAIL_JP
VECTOR g_MagicRingScale = {0x2000, 0x2000, 0x2000};
SVECTOR g_MagicRingAngles = {0, 0, 0};
#endif
SpriteRenderDesc g_MagicMuzzle = {(SpriteAnim*)&s_MuzzleAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
ModelRenderDesc g_MagicMuzzleGlow = {
    g_TailMuzzleGlowModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 128, TPAGE(0, 1, 0, 0), 0,
};
