//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect bacume, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 832, 0)
#define PALETTE(row) getClut(128, 496 + (row))

extern s32 g_BacumeMouthModel[];

static SPRITE_ANIM(2) s_SparkAnim = {
    SPRITE_ANIM_MARK, 2, {
        SPRITE_CELL(32, 0, 0, 0, PAGE, PALETTE(0)),
        SPRITE_FRAME(0, -8, -8, 40, 8, PAGE, PALETTE(0), 16, 16, 16, 16),
    },
};

SpriteRenderDesc g_MagicSpark = {(SpriteAnim*)&s_SparkAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
s16 g_MagicMouthLevel = 0;
VECTOR g_MagicMouthScale = {0x7000, 0x7000, 0x7000};
ModelRenderDesc g_MagicMouth = {g_BacumeMouthModel, MODEL_SEMI_TRANS, 0, 128, TPAGE(0, 1, 0, 0), 0};
