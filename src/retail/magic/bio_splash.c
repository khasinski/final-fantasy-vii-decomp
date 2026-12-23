// Included by bio.c, biora.c and bioga2.c.

// The splash that a bubble leaves.
void MagicDrawSplash(void) {
    MagicBioraEffect* effect = CURRENT_EFFECT;

    g_MagicSplash.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->size, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSplash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= 6) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
