// Included by saikyo_wave.c and tbreath_blast.c.

// A stone that rises and gets dark.
void MagicDrawStone(void) {
    STONE_EFFECT* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicStone.frameIndex = effect->kind;
    g_MagicStone.color.r = g_MagicStone.color.g = g_MagicStone.color.b = 128 - effect->frame * 8;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicStone, g_CurrentDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy -= 300;
        if (++effect->frame == 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
