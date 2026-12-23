//! PSYQ=3.3 CC1=2.6.3
// Data of the effect kujata between its pictures and models.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

SPRITE_ANIM(1) g_KujataSmokeAnim0 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 0, 128, PAGE(1, 768, 0), getClut(128, 481), 64, 63, 64, 62),
    },
};

SPRITE_ANIM(1) g_KujataSmokeAnim9 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 64, 128, PAGE(1, 832, 0), getClut(128, 490), 64, 63, 64, 62),
    },
};

SPRITE_ANIM(1) g_KujataSmokeAnim10 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 128, 128, PAGE(1, 832, 0), getClut(128, 491), 64, 63, 64, 62),
    },
};

SPRITE_ANIM(1) g_KujataSmokeAnim11 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 192, 128, PAGE(1, 832, 0), getClut(128, 492), 64, 63, 64, 62),
    },
};

SPRITE_ANIM(1) g_KujataSmokeAnim12 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 0, 192, PAGE(1, 832, 0), getClut(128, 493), 64, 63, 64, 61),
    },
};

SPRITE_ANIM(1) g_KujataSmokeAnim13 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 64, 192, PAGE(1, 832, 0), getClut(128, 494), 64, 63, 64, 61),
    },
};

SPRITE_ANIM(1) g_KujataSmokeAnim14 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 128, 192, PAGE(1, 832, 0), getClut(128, 495), 64, 63, 64, 61),
    },
};

SPRITE_ANIM(1) g_KujataSmokeAnim15 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 192, 192, PAGE(1, 832, 0), getClut(128, 496), 64, 63, 64, 61),
    },
};

SPRITE_ANIM(1) g_KujataSmokeAnim1 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 64, 128, PAGE(1, 768, 0), getClut(128, 482), 64, 63, 64, 62),
    },
};

SPRITE_ANIM(1) g_KujataSmokeAnim2 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 128, 128, PAGE(1, 768, 0), getClut(128, 483), 64, 63, 64, 62),
    },
};

SPRITE_ANIM(1) g_KujataSmokeAnim3 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 192, 128, PAGE(1, 768, 0), getClut(128, 484), 64, 63, 64, 62),
    },
};

SPRITE_ANIM(1) g_KujataSmokeAnim4 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 0, 192, PAGE(1, 768, 0), getClut(128, 485), 64, 63, 64, 61),
    },
};

SPRITE_ANIM(1) g_KujataSmokeAnim5 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 64, 192, PAGE(1, 768, 0), getClut(128, 486), 64, 63, 64, 61),
    },
};

SPRITE_ANIM(1) g_KujataSmokeAnim6 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 128, 192, PAGE(1, 768, 0), getClut(128, 487), 64, 63, 64, 61),
    },
};

SPRITE_ANIM(1) g_KujataSmokeAnim7 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 192, 192, PAGE(1, 768, 0), getClut(128, 488), 64, 63, 64, 61),
    },
};

SPRITE_ANIM(1) g_KujataSmokeAnim8 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -32, 0, 128, PAGE(1, 832, 0), getClut(128, 489), 64, 63, 64, 62),
    },
};

SPRITE_ANIM(8) g_MagicSparkFrames = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 0, PAGE(1, 768, 256), getClut(112, 480), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 0, PAGE(1, 768, 256), getClut(112, 480), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 0, PAGE(1, 768, 256), getClut(112, 480), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 0, PAGE(1, 768, 256), getClut(112, 480), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 0, PAGE(1, 768, 256), getClut(112, 480), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 0, PAGE(1, 768, 256), getClut(112, 480), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 192, 0, PAGE(1, 768, 256), getClut(112, 480), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 224, 0, PAGE(1, 768, 256), getClut(112, 480), 32, 31, 32, 31),
    },
};
