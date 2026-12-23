//! PSYQ=3.3 CC1=2.6.3
// Animations and settings of the effect riva.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 896, 0)
#define PALETTE(row) getClut(128, 484 + (row))

typedef struct MagicSplash MagicSplash;

extern SVECTOR g_RivaTidalShape[];
extern SVECTOR g_RivaTidalShape2[];
extern SVECTOR g_RivaTidalShape3[];
extern SVECTOR g_RivaTidalShape4[];
extern SVECTOR g_RivaTidalShape5[];
extern SVECTOR g_RivaTidalShape6[];
extern SVECTOR g_RivaTidalShape7[];
extern u_long g_RivaTexture[]; // g_MagicTexture of the code

SVECTOR* g_MagicTidalShapes[7] = {
    g_RivaTidalShape, g_RivaTidalShape2, g_RivaTidalShape3, g_RivaTidalShape4, g_RivaTidalShape5, g_RivaTidalShape6,
    g_RivaTidalShape7,
};

// g_MagicSprayFrames is its number of frames.
SPRITE_ANIM(8) g_RivaSprayAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 224, PAGE, PALETTE(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -18, 32, 224, PAGE, PALETTE(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -20, 64, 224, PAGE, PALETTE(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -22, 96, 224, PAGE, PALETTE(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -24, 128, 224, PAGE, PALETTE(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -26, 160, 224, PAGE, PALETTE(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -28, 192, 224, PAGE, PALETTE(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -30, 224, 224, PAGE, PALETTE(0), 32, 31, 32, 31),
    },
};

SVECTOR* g_MagicTidalSteps = (SVECTOR*)g_RivaTexture;
MagicSplash* g_MagicSplashes = (MagicSplash*)g_RivaTexture;
SVECTOR g_MagicSceneRotation = {0, 0, 0};
