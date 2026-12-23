//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect cometeo, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 960, 0)
#define PALETTE(row) getClut(128, 484 + (row))

extern s32 g_CometeoCometCoreModel[];
extern s32 g_CometeoCometTailModel[];
extern s32 g_BattleShadowModel[];
extern s32 g_CometeoCraterModel[]; // g_MagicCraterRingModel of the code
extern s32 g_CometeoRockModel[]; // g_MagicRockModel of the code

// g_MagicBurstFrameCount is its number of frames.
static SPRITE_ANIM(8) s_BurstAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE, PALETTE(0)),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 64, PAGE, PALETTE(0), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 64, PAGE, PALETTE(0), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 64, PAGE, PALETTE(0), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 64, PAGE, PALETTE(0), 64, 63, 64, 63),
    },
};

ModelRenderDesc g_MagicCometCore = {g_CometeoCometCoreModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 0, 0, 0), 0};
ModelRenderDesc g_MagicCometTail = {
    g_CometeoCometTailModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicCometRotation = {0, 0, 0};
VECTOR g_MagicCometScale = {0xA00, 0xA00, 0xA00};
MATRIX g_MagicCometShadowMatrix = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
ModelRenderDesc g_MagicCometShadow = {
    g_BattleShadowModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 2, 0, 0), 0,
};
ModelRenderDesc g_MagicCrater = {g_CometeoCraterModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicCraterMatrix = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
ModelRenderDesc g_MagicRock = {g_CometeoRockModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicRockShadowMatrix = {{{0x500, 0, 0}, {0, 0x500, 0}, {0, 0, 0x500}}, {0, 0, 0}};
ModelRenderDesc g_MagicRockShadow = {
    g_BattleShadowModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 2, 0, 0), 0,
};
SpriteRenderDesc g_MagicBurst = {(SpriteAnim*)&s_BurstAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
