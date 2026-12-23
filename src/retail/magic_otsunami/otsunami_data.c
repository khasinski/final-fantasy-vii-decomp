//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect otsunami, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

static SPRITE_ANIM(12) s_SequenceAnim0 = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 832, 0), getClut(128, 481)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 832, 0), getClut(128, 481)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 832, 0), getClut(128, 481)),
    },
};

static SPRITE_ANIM(8) s_SequenceAnim1 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 192, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 224, 64, PAGE(1, 768, 256), getClut(112, 502), 32, 31, 32, 31),
    },
};

s16 g_MagicWaveDirection = 1;
SpriteRenderDesc g_MagicSequence = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicAnimations[2] = {(SpriteAnim*)&s_SequenceAnim0, (SpriteAnim*)&s_SequenceAnim1};
s16 g_MagicWaveLevel = 0;
s16 g_MagicWaveSpeed = 400;
