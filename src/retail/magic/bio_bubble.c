// Included by bio.c, biora.c, bioga1.c and bioga2.c.

#ifndef BUBBLE_FADE_FRAMES
#define BUBBLE_FADE_FRAMES 10
#endif

// A bubble that rises, then fades.
void MagicDrawBubble(void) {
    MagicBioraEffect* effect = CURRENT_EFFECT;
    s32 frame;

    frame = effect->frame;
    if (frame < 10) {
        *(s32*)&g_MagicBubble.color = 0x2C808080;
    } else if ((frame -= 10) < BUBBLE_FADE_FRAMES) {
        g_MagicBubble.color.cd = 0x2E;
        g_MagicBubble.color.r = g_MagicBubble.color.g = g_MagicBubble.color.b =
            -(frame * 0x80) / BUBBLE_FADE_FRAMES - 0x80;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicBubble.frameIndex = effect->frame % 7;
    BattleSetBillboardMatrix(&effect->pos, effect->size, 0);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBubble, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vy -= effect->speed;
    }
}
