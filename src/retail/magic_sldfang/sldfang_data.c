//! PSYQ=3.3 CC1=2.6.3
// The trail of the short claws and the descriptors of the effect sldfang.
#include "../magic/effect_data.h"
#include "../magic/sldfang_claw.h"

extern SpriteAnim g_SldfangDustAnim;
extern SpriteAnim g_SldfangSparkAnim;

// The width as an angle and the radius of the trail, from its newest point to the oldest.
MagicClawEdge g_MagicShortClawShape[SHORT_TRAIL_LENGTH] = {
    {0, 0}, {64, 50}, {96, 150}, {128, 270}, {148, 340}, {168, 400}, {180, 450}, {198, 490}, {208, 520},
    {216, 540}, {224, 565}, {228, 580}, {240, 605}, {255, 625}, {270, 645}, {285, 665},
};

SpriteRenderDesc g_MagicDust = {&g_SldfangDustAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicSparkSprite = {&g_SldfangSparkAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
