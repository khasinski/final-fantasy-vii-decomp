//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect bioga1, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/bioga1.h"

#define PAGE TPAGE(0, 1, 896, 0)
#define PALETTE(row) getClut(128, 485 + (row))

extern MagicVertexList g_Bioga1LayerModel1[];
extern MagicVertexList g_Bioga1LayerModel2[];
extern MagicVertexList g_Bioga1LayerModel3[];
extern MagicVertexList g_Bioga1LayerModel4[];
extern MagicVertexList g_Bioga1LayerModel5[];
extern MagicVertexList g_Bioga1LayerModel6[];
extern MagicVertexList g_Bioga1LayerModel7[];
extern MagicVertexList g_Bioga1LayerModel8[];
extern s32 g_Bioga1DomeModel[];

static SPRITE_ANIM(7) s_BubbleAnim = {
    SPRITE_ANIM_MARK, 7, {
        SPRITE_CELL(32, 0, 0, 4, PAGE, PALETTE(0)),
        SPRITE_FRAME(0, -16, -32, 48, 144, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_FRAME(0, -39, -64, 96, 128, PAGE, PALETTE(0), 64, 64, 64, 64),
        SPRITE_FRAME(0, -40, -80, 176, 128, PAGE, PALETTE(0), 80, 79, 64, 64),
        SPRITE_FRAME(0, -56, -96, 0, 192, PAGE, PALETTE(0), 112, 112, 64, 63),
        SPRITE_FRAME(0, -32, -112, 112, 192, PAGE, PALETTE(0), 64, 64, 48, 48),
        SPRITE_FRAME(0, -16, -112, 192, 208, PAGE, PALETTE(0), 32, 32, 32, 32),
    },
};

ModelRenderDesc g_MagicLayer = {0, MODEL_SEMI_TRANS, 0, 128, TPAGE(0, 1, 0, 0), 0};
MagicVertexList* g_MagicLayerModels[LAYER_COUNT] = {
    g_Bioga1LayerModel1, g_Bioga1LayerModel2, g_Bioga1LayerModel3, g_Bioga1LayerModel4,
};
MagicVertexList* g_MagicLayerShapes[LAYER_COUNT] = {
    g_Bioga1LayerModel5, g_Bioga1LayerModel6, g_Bioga1LayerModel7, g_Bioga1LayerModel8,
};
MATRIX g_MagicLayerMatrix = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
ModelRenderDesc g_MagicDome = {g_Bioga1DomeModel, MODEL_SEMI_TRANS, 0, 128, TPAGE(0, 1, 0, 0), 0};
MATRIX g_MagicDomeMatrix = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
// not used: the place of a palette
RECT g_MagicUnusedClutArea = {128, 484, 16, 1};
SpriteRenderDesc g_MagicBubble = {(SpriteAnim*)&s_BubbleAnim, {128, 128, 128, SPRITE_POLY}};
