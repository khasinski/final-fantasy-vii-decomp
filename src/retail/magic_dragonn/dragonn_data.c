//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect dragonn, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/dragonn.h"

extern SpriteAnim g_DragonnCircleAnim;
extern s32 g_DragonnClosingRingsModel1[];
extern s32 g_DragonnClosingRingsModel2[];
extern s32 g_DragonnClosingRingsModel3[];
extern s32 g_DragonnClosingRingsModel4[];

SpriteRenderDesc g_MagicCircle = {&g_DragonnCircleAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
s32* g_MagicClosingRings[CLOSING_RINGS] = {
    g_DragonnClosingRingsModel1, g_DragonnClosingRingsModel2, g_DragonnClosingRingsModel3, g_DragonnClosingRingsModel4,
};
s32* g_MagicOpeningRings[RING_COUNT - CLOSING_RINGS] = {
    g_DragonnClosingRingsModel1, g_DragonnClosingRingsModel2, g_DragonnClosingRingsModel3, g_DragonnClosingRingsModel4,
};
s16 g_MagicRingFrames[RING_COUNT] = {1, 5, 9, 13, 18, 22, 26, 30};
