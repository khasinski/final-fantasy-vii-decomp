//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect netsu, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

extern s32 g_NetsuOrbModel1[];
extern s32 g_NetsuOrbModel2[];
extern s32 g_NetsuOrbModel3[];
extern s32 g_NetsuOrbModel4[];
extern s32 g_NetsuOrbModel5[];
extern s32 g_NetsuOrbModel6[];
extern s32 g_NetsuOrbModel7[];
extern s32 g_NetsuOrbModel8[];
extern s32 g_NetsuOrbModel9[];
extern s32 g_NetsuOrbModel10[];
extern s32 g_NetsuSwirlModel1[];
extern s32 g_NetsuSwirlModel2[];
extern s32 g_NetsuSwirlModel3[];
extern s32 g_NetsuSwirlModel4[];
extern s32 g_NetsuWaveModel[];

static SPRITE_ANIM(20) s_SparkAnim = {
    SPRITE_ANIM_MARK, 20, {
        SPRITE_CELL(32, 0, 4, 0, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(32, 0, 5, 0, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(32, 0, 6, 0, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(32, 0, 7, 0, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(16, 0, 8, 2, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(16, 0, 9, 2, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(16, 0, 10, 2, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(16, 0, 11, 2, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(16, 0, 12, 2, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(16, 0, 13, 2, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(16, 0, 14, 2, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(16, 0, 15, 2, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(16, 0, 8, 3, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(16, 0, 9, 3, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(16, 0, 10, 3, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(16, 0, 11, 3, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(16, 0, 12, 3, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(16, 0, 13, 3, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(16, 0, 14, 3, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_CELL(16, 0, 15, 3, PAGE(1, 960, 0), getClut(128, 484)),
    },
};

// g_MagicImpactFrameCount is its number of frames.
static SPRITE_ANIM(8) s_ImpactAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_32(SPRITE_TRANS | SPRITE_PALETTE(7), 5, PAGE(1, 640, 256), getClut(112, 487)),
    },
};

static SPRITE_ANIM(1) s_OrbGlowAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_CELL(64, SPRITE_TRANS, 0, 2, PAGE(1, 960, 0), getClut(128, 485)),
    },
};

static SPRITE_ANIM_OF(1, 4) s_WaveGlowAnim = {
    SPRITE_ANIM_MARK, 1, {
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -120, -120, 0, 0, PAGE(2, 960, 0), getClut(128, 483), 120, 120, 120, 120),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_TRANS, 0, -120, 0, 0, PAGE(2, 960, 0), getClut(128, 483), 120, 120, 120,
                120),
            SPRITE_QUAD(SPRITE_FLIP_V | SPRITE_TRANS, -120, 0, 0, 0, PAGE(2, 960, 0), getClut(128, 483), 120, 120, 120,
                120),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 0, 0, 0, 0, PAGE(2, 960, 0), getClut(128, 483),
                120, 120, 120, 120),
        }},
    },
};

s16 g_MagicFlareLevel = 0;
ModelRenderDesc g_MagicOrb = {0, 0, 0, 0, TPAGE(0, 1, 0, 0), 0};
s32* g_MagicOrbModels[10] = {
    g_NetsuOrbModel1, g_NetsuOrbModel2, g_NetsuOrbModel3, g_NetsuOrbModel4, g_NetsuOrbModel5, g_NetsuOrbModel6,
    g_NetsuOrbModel7, g_NetsuOrbModel8, g_NetsuOrbModel9, g_NetsuOrbModel10,
};
SpriteRenderDesc g_MagicOrbGlow = {(SpriteAnim*)&s_OrbGlowAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
s16 g_MagicOrbLevel = 16;
SpriteRenderDesc g_MagicImpact = {(SpriteAnim*)&s_ImpactAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
VECTOR g_MagicSwirlScale = {0x1000, 0x1000, 0x1000};
ModelRenderDesc g_MagicSwirl = {0, 0, 0, 0, TPAGE(0, 1, 0, 0), 0};
s32* g_MagicSwirlModels[4] = {g_NetsuSwirlModel1, g_NetsuSwirlModel2, g_NetsuSwirlModel3, g_NetsuSwirlModel4};
SpriteRenderDesc g_MagicSpark = {(SpriteAnim*)&s_SparkAnim, {128, 128, 128, SPRITE_POLY}};
ModelRenderDesc g_MagicWave = {g_NetsuWaveModel, MODEL_SEMI_TRANS | MODEL_NO_CULL, 0, 128, TPAGE(0, 1, 0, 0), 0};
SpriteRenderDesc g_MagicWaveGlow = {(SpriteAnim*)&s_WaveGlowAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
