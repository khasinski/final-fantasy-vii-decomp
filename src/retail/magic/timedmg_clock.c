//! PSYQ=3.3 CC1=2.6.3
#include "timedmg.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[14];
} TimeDmgClockEffect;

extern TimeDmgClockEffect g_BattleEffectSlots[];

// The two hands in front of the target: the long one turns a sixteenth of a circle a frame, the short one twelve
// times slower.
void MagicDrawClockHands(void) {
    TimeDmgClockEffect* effect = CURRENT_EFFECT;
    MATRIX* mat = (MATRIX*)0x1F800000;
    SVECTOR* rot = (SVECTOR*)0x1F800020;
    s32 frame = effect->frame;
    s32 ox;
    s32 oy;

    if (frame < CLOCK_OPEN_FRAMES) {
        g_MagicHandDesc.color.cd = 0x2E;
        g_MagicHandDesc.color.r = g_MagicHandDesc.color.g = g_MagicHandDesc.color.b = (frame << 7) / 10;
    } else {
        frame -= CLOCK_OPEN_FRAMES;
        if (frame < CLOCK_RUN_FRAMES) {
            *(u32*)&g_MagicHandDesc.color = 0x2C808080;
        } else {
            frame -= CLOCK_RUN_FRAMES;
            if (frame < CLOCK_CLOSE_FRAMES) {
                g_MagicHandDesc.color.cd = 0x2E;
                g_MagicHandDesc.color.r = g_MagicHandDesc.color.g = g_MagicHandDesc.color.b =
                    (-(frame << 7)) / 10 + 0x80;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }

    ReadGeomOffset(&ox, &oy);
    rot->vx = 0;
    rot->vy = 0;
    rot->vz = effect->frame * 0x100;
    RotMatrixYXZ(rot, mat);
    ScaleMatrix(mat, &g_MagicHandScale0);
    mat->t[0] = (g_MagicScreenPos.vx - ox) * 4;
    mat->t[1] = (g_MagicScreenPos.vy - oy) * 4;
    mat->t[2] = ReadGeomScreen() * 4;
    SetRotMatrix(mat);
    SetTransMatrix(mat);
    g_MagicPrim = BattleSpriteAnimAdd((SpriteRenderDesc*)&g_MagicHandDesc, &g_cDb->otFront[1], 0, g_MagicPrim);

    rot->vz = rot->vz / 12;
    RotMatrixYXZ(rot, mat);
    ScaleMatrix(mat, &g_MagicHandScale1);
    SetRotMatrix(mat);
    g_MagicPrim = BattleSpriteAnimAdd((SpriteRenderDesc*)&g_MagicHandDesc, &g_cDb->otFront[1], 0, g_MagicPrim);

    if (!g_BattlePaused) {
        effect->frame++;
    }
}
