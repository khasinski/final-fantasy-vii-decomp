// Included by geki2_wave.c and geki2_jp.c.

void MagicDrawCrack(void) {
    MATRIX view;
    MATRIX matrix;
    MagicQuakeEffect* effect = CURRENT_EFFECT;

    RotMatrixYXZ(&g_MagicCrackRotation, &matrix);
    g_MagicCrackScale.vx = g_MagicCrackScale.vz = effect->frame << 9;
    ScaleMatrix(&matrix, &g_MagicCrackScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicCrack.color = 128 - effect->frame * 6;
    g_MagicCrack.model = g_MagicCrackModels[effect->frame % 4];
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCrack, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
