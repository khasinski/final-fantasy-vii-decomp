//! PSYQ=3.3 CC1=2.6.3

#include "bolt.h"

extern u_long g_MagicTexture[]; // the sprites follow the picture
extern MATRIX g_MagicBoltMatrix;

// The bolt stands at its full width for a frame, then fades in eight.
void MagicDrawBolt(void) {
    SpriteRenderDesc bolt = {(SpriteAnim*)&g_MagicTexture[0x8038], {0x80, 0x80, 0x80, 0x2E}};
    MagicBoltEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = effect->frame;

    if (frame < 0) {
        g_MagicBoltMatrix.m[0][0] = 0x100;
    } else if (frame < 1) {
        g_MagicBoltMatrix.m[0][0] = 0x2500;
    } else {
        frame--;
        if (frame < 8) {
            g_MagicBoltMatrix.m[0][0] = 0x2500;
            bolt.color.r = bolt.color.g = bolt.color.b = 128 - frame * 16;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    BattleSetMatrixPosition(&effect->pos, effect->depthBias, &g_MagicBoltMatrix);
    SetRotMatrix(&g_MagicBoltMatrix);
    SetTransMatrix(&g_MagicBoltMatrix);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&bolt, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
