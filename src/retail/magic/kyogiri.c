//! PSYQ=3.3 CC1=2.6.3
#include "kyogiri.h"

MATRIX* BattleSetMatrixPosition(SVECTOR* pos, s32 depth, MATRIX* matrix);

void MagicDrawFlash(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;
    SpriteRenderDesc sprite;
    VECTOR scale;
    MATRIX matrix;
    SVECTOR rotation;

    sprite.frames = effect->frames;
    sprite.frameIndex = 0;
    sprite.color.r = sprite.color.g = sprite.color.b = -(effect->frame << 7) / 8 + 0x80;
    sprite.color.cd = 0x2E;
    scale.vx = scale.vy = scale.vz = effect->startFrame * 0x6FFF / 8 + 0x1000;
    rotation.vx = rotation.vy = 0;
    rotation.vz = effect->startFrame * 256;
    RotMatrixYXZ(&rotation, &matrix);
    ScaleMatrix(&matrix, &scale);
    BattleSetMatrixPosition(&effect->pos, effect->depth, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&sprite, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= 8) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
