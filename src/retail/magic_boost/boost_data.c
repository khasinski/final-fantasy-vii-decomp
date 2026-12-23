//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect boost, after its pictures and models.
#include "../magic/effect_data.h"

extern SpriteAnim g_BoostBattleImpactAnim;
extern SpriteAnim g_MagicSparkFrames;

SpriteRenderDesc g_MagicBattleImpact = {&g_BoostBattleImpactAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicSpark = {&g_MagicSparkFrames, {128, 128, 128, SPRITE_POLY_TRANS}};
