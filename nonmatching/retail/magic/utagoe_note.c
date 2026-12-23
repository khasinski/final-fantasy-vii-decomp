//! PSYQ=3.3 CC1=2.6.3
// utagoe
#include "utagoe.h"

extern SpriteRenderDesc g_MagicNote;

void MagicDrawNote(void) {
    MagicNoteEffect* effect = CURRENT_EFFECT;
    u8 level;
    s32 offset;

    if (effect->frame >= 14) {
        level = -0x80 - (effect->frame - 14) * 16;
    } else {
        level = 0x80;
    }
    g_MagicNote.color.r = g_MagicNote.color.g = g_MagicNote.color.b = level;
    BattleSetBillboardMatrix(&effect->pos, effect->scale, -(effect->scale >> 2));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicNote, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 22) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        offset = (effect->swing * rsin(effect->angle)) >> 12;
        offset -= effect->pos.pad;
        effect->angle = effect->velocity.pad + effect->angle;
        effect->swing += effect->swing >> 4;
        effect->pos.pad = offset;
        effect->pos.vy -= offset;
        if (effect->frame < 13) {
            effect->scale += effect->growth;
        }
        effect->frame++;
    }
}
