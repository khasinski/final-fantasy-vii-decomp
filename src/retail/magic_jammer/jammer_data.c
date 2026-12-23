//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect jammer, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/jammer_anims.h"

extern s32 g_JammerPulseModel[];

SpriteRenderDesc g_MagicPuff = {0, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteAnim* g_MagicPuffAnims[3] = {(SpriteAnim*)&s_PuffAnim0, (SpriteAnim*)&s_PuffAnim1, (SpriteAnim*)&s_PuffAnim2};
ModelRenderDesc g_MagicPulseModel = {
    g_JammerPulseModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 128, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicPulseRotation = {-0x400, 0, 0};
SpriteRenderDesc g_MagicChip = {0, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteAnim* g_MagicChipFrames[7] = {
    (SpriteAnim*)&s_ChipAnim0,
    (SpriteAnim*)&s_ChipAnim1,
    (SpriteAnim*)&s_ChipAnim2,
    (SpriteAnim*)&s_ChipAnim3,
    (SpriteAnim*)&s_ChipAnim4,
    (SpriteAnim*)&s_ChipAnim5,
    (SpriteAnim*)&s_ChipAnim6,
};
