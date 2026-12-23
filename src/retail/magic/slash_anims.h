// The slashes of kama, kama2 and kien: two pictures of six frames, also mirrored, and a third one.
#ifndef RETAIL_MAGIC_SLASH_ANIMS_H
#define RETAIL_MAGIC_SLASH_ANIMS_H

#include "effect_data.h"

static SPRITE_ANIM(6) s_SequenceAnim0 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_PLAIN_ROW_64(SPRITE_TRANS, 0, TPAGE(0, 1, 768, 0), getClut(128, 480)),
        SPRITE_PLAIN_CELL(64, SPRITE_TRANS, 0, 1, TPAGE(0, 1, 768, 0), getClut(128, 480)),
        SPRITE_PLAIN_CELL(64, SPRITE_TRANS, 1, 1, TPAGE(0, 1, 768, 0), getClut(128, 480)),
    },
};

static SPRITE_ANIM(6) s_SequenceAnim1 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_PLAIN_ROW_64(SPRITE_FLIP_V | SPRITE_TRANS, 0, TPAGE(0, 1, 768, 0), getClut(128, 480)),
        SPRITE_PLAIN_CELL(64, SPRITE_FLIP_V | SPRITE_TRANS, 0, 1, TPAGE(0, 1, 768, 0), getClut(128, 480)),
        SPRITE_PLAIN_CELL(64, SPRITE_FLIP_V | SPRITE_TRANS, 1, 1, TPAGE(0, 1, 768, 0), getClut(128, 480)),
    },
};

static SPRITE_ANIM(6) s_SequenceAnim2 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_PLAIN_ROW_64(SPRITE_TRANS, 2, TPAGE(0, 1, 768, 0), getClut(128, 480)),
        SPRITE_PLAIN_CELL(64, SPRITE_TRANS, 0, 3, TPAGE(0, 1, 768, 0), getClut(128, 480)),
        SPRITE_PLAIN_CELL(64, SPRITE_TRANS, 1, 3, TPAGE(0, 1, 768, 0), getClut(128, 480)),
    },
};

static SPRITE_ANIM(6) s_SequenceAnim3 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_PLAIN_ROW_64(SPRITE_FLIP_U | SPRITE_TRANS, 2, TPAGE(0, 1, 768, 0), getClut(128, 480)),
        SPRITE_PLAIN_CELL(64, SPRITE_FLIP_U | SPRITE_TRANS, 0, 3, TPAGE(0, 1, 768, 0), getClut(128, 480)),
        SPRITE_PLAIN_CELL(64, SPRITE_FLIP_U | SPRITE_TRANS, 1, 3, TPAGE(0, 1, 768, 0), getClut(128, 480)),
    },
};

static SPRITE_ANIM(6) s_SequenceAnim4 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_PLAIN_ROW_64(SPRITE_TRANS, 0, TPAGE(0, 1, 832, 0), getClut(128, 480)),
        SPRITE_PLAIN_CELL(64, SPRITE_TRANS, 0, 1, TPAGE(0, 1, 832, 0), getClut(128, 480)),
        SPRITE_PLAIN_CELL(64, SPRITE_TRANS, 1, 1, TPAGE(0, 1, 832, 0), getClut(128, 480)),
    },
};

#endif
