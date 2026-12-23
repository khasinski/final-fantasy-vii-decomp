//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect reiki.
#include "../magic/effect_data.h"

#define PAGE(blend) TPAGE(0, blend, 960, 0)
#define PALETTE(row) getClut(128, 483 + (row))

extern s32 g_ReikiOrbModel[];
extern s32 g_ReikiOrbModel2[];
extern s32 g_ReikiOrbModel3[];
extern s32 g_ReikiOrbModel4[];
extern s32 g_ReikiOrbModel5[];
extern s32 g_ReikiOrbModel6[];
extern s32 g_ReikiOrbModel7[];
extern s32 g_ReikiOrbModel8[];
extern s32 g_ReikiOrbModel9[];
extern s32 g_ReikiOrbModel10[];
extern s32 g_ReikiSwirlModel[];
extern s32 g_ReikiSwirlModel2[];
extern s32 g_ReikiSwirlModel3[];
extern s32 g_ReikiSwirlModel4[];
extern s32 g_ReikiWaveModel[];

static SPRITE_ANIM(20) s_SparkAnim = {
    SPRITE_ANIM_MARK, 20, {
        SPRITE_CELL(32, 0, 4, 0, PAGE(1), PALETTE(1)),
        SPRITE_CELL(32, 0, 5, 0, PAGE(1), PALETTE(1)),
        SPRITE_CELL(32, 0, 6, 0, PAGE(1), PALETTE(1)),
        SPRITE_CELL(32, 0, 7, 0, PAGE(1), PALETTE(1)),
        SPRITE_CELL(16, 0, 8, 2, PAGE(1), PALETTE(1)),
        SPRITE_CELL(16, 0, 9, 2, PAGE(1), PALETTE(1)),
        SPRITE_CELL(16, 0, 10, 2, PAGE(1), PALETTE(1)),
        SPRITE_CELL(16, 0, 11, 2, PAGE(1), PALETTE(1)),
        SPRITE_CELL(16, 0, 12, 2, PAGE(1), PALETTE(1)),
        SPRITE_CELL(16, 0, 13, 2, PAGE(1), PALETTE(1)),
        SPRITE_CELL(16, 0, 14, 2, PAGE(1), PALETTE(1)),
        SPRITE_CELL(16, 0, 15, 2, PAGE(1), PALETTE(1)),
        SPRITE_CELL(16, 0, 8, 3, PAGE(1), PALETTE(1)),
        SPRITE_CELL(16, 0, 9, 3, PAGE(1), PALETTE(1)),
        SPRITE_CELL(16, 0, 10, 3, PAGE(1), PALETTE(1)),
        SPRITE_CELL(16, 0, 11, 3, PAGE(1), PALETTE(1)),
        SPRITE_CELL(16, 0, 12, 3, PAGE(1), PALETTE(1)),
        SPRITE_CELL(16, 0, 13, 3, PAGE(1), PALETTE(1)),
        SPRITE_CELL(16, 0, 14, 3, PAGE(1), PALETTE(1)),
        SPRITE_CELL(16, 0, 15, 3, PAGE(1), PALETTE(1)),
    },
};

// g_MagicImpactFrameCount is its number of frames.
static SPRITE_ANIM(8) s_ImpactAnim = {
#include "../magic/anim_impact_8.h"
};

static SPRITE_ANIM(1) s_OrbGlowAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_CELL(64, SPRITE_TRANS, 0, 2, PAGE(1), PALETTE(2)),
    },
};

static SPRITE_ANIM_OF(1, 4) s_WaveGlowAnim = {
    SPRITE_ANIM_MARK, 1, {
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -120, -120, 0, 0, PAGE(2), PALETTE(0), 120, 120, 120, 120),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_TRANS, 0, -120, 0, 0, PAGE(2), PALETTE(0), 120, 120, 120, 120),
            SPRITE_QUAD(SPRITE_FLIP_V | SPRITE_TRANS, -120, 0, 0, 0, PAGE(2), PALETTE(0), 120, 120, 120, 120),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 0, 0, 0, 0, PAGE(2), PALETTE(0), 120, 120, 120,
                120),
        }},
    },
};

s16 g_MagicFlashLevel = 0;
ModelRenderDesc g_MagicOrb = {0, 0, 0, 0, TPAGE(0, 1, 0, 0), 0};
s32* g_MagicOrbModels[10] = {
    g_ReikiOrbModel, g_ReikiOrbModel2, g_ReikiOrbModel3, g_ReikiOrbModel4, g_ReikiOrbModel5, g_ReikiOrbModel6,
    g_ReikiOrbModel7, g_ReikiOrbModel8, g_ReikiOrbModel9, g_ReikiOrbModel10,
};
SpriteRenderDesc g_MagicOrbGlow = {(SpriteAnim*)&s_OrbGlowAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
s16 g_MagicOrbLevel = 16;
SpriteRenderDesc g_MagicImpact = {(SpriteAnim*)&s_ImpactAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
ModelRenderDesc g_MagicSwirl = {0, 0, 0, 0, TPAGE(0, 1, 0, 0), 0};
s32* g_MagicSwirlModels[4] = {g_ReikiSwirlModel, g_ReikiSwirlModel2, g_ReikiSwirlModel3, g_ReikiSwirlModel4};
SpriteRenderDesc g_MagicSpark = {(SpriteAnim*)&s_SparkAnim, {128, 128, 128, SPRITE_POLY}};
ModelRenderDesc g_MagicWave = {g_ReikiWaveModel, MODEL_SEMI_TRANS | MODEL_NO_CULL, 0, 128, TPAGE(0, 1, 0, 0), 0};
SpriteRenderDesc g_MagicWaveGlow = {(SpriteAnim*)&s_WaveGlowAnim, {128, 128, 128, SPRITE_POLY}};
