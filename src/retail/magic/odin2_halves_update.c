//! PSYQ=3.3 CC1=2.6.3
#define MAGIC_CAMERA_RECHECK_PAUSE // g_BattlePaused is volatile here too
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame; // the unit that was cut
    s16 frame;
    SVECTOR pos; // on the screen
    s16 pad0C[10];
} MagicOdinEffect;

extern MagicOdinEffect g_BattleEffectSlots[];
extern u8 g_MagicTargetFlags[];
extern RECT g_MagicPictureRect;
extern POLY_FT4 g_MagicHalves[2][2]; // by frame
extern s32 g_MagicHalvesFrame;
extern s32 g_MagicCutSlope;
extern s32 g_MagicUpperOffset;
extern s32 g_MagicLowerOffset;
extern s32 g_MagicHalfSpeed;
extern s32 g_MagicHalfColor;
extern s32 g_MagicHalfFade;

void MagicDrawUnitPicture(s32 actor, RECT* rect, SVECTOR* place);
void MagicInitHalves(SVECTOR* pos, s32 slope);
void MagicMoveHalf(s32 offset, s32 slope, s32 frame, s32 half);
void BattleModelDeactivate(u8 actor);

// Puts a picture of the unit in its place, whose halves slide apart.
void MagicUpdateHalves(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame == 0) {
        if (!g_BattlePaused) {
            MagicDrawUnitPicture(effect->startFrame, &g_MagicPictureRect, &effect->pos);
            g_BattleModels[effect->startFrame].specialFlags = g_MagicTargetFlags[effect->startFrame];
            BattleModelDeactivate(effect->startFrame);
            g_MagicCutSlope = 0;
            MagicInitHalves(&effect->pos, 0);
            g_MagicUpperOffset = 0;
            g_MagicLowerOffset = 0;
            g_MagicHalfSpeed = 8;
            g_MagicHalfColor = 0x2C808080;
            g_MagicHalfFade = 0x404040;
            BattleFixedPointRampInit(1);
        }
    } else if (frame > 0) {
        frame--;
        if (frame < 6) {
            if (frame == 0) {
                BattleFixedPointRampReconfigure(3);
            }
            g_MagicUpperOffset += g_MagicHalfSpeed;
            g_MagicLowerOffset -= g_MagicHalfSpeed;
            g_MagicHalfSpeed = (g_MagicHalfSpeed * 0xFF0) >> 12;
            MagicMoveHalf(g_MagicUpperOffset, g_MagicCutSlope, g_MagicHalvesFrame, 0);
            MagicMoveHalf(g_MagicLowerOffset, g_MagicCutSlope, g_MagicHalvesFrame, 1);
            AddPrim(&g_cDb->ot[effect->pos.vz >> 2], &g_MagicHalves[g_MagicHalvesFrame][0]);
            AddPrim(&g_cDb->ot[effect->pos.vz >> 2], &g_MagicHalves[g_MagicHalvesFrame][1]);
            g_MagicHalvesFrame ^= 1;
        } else {
            frame -= 6;
            if (frame < 2) {
                g_MagicUpperOffset += g_MagicHalfSpeed;
                g_MagicLowerOffset -= g_MagicHalfSpeed;
                g_MagicHalfSpeed = (g_MagicHalfSpeed * 0xFF0) >> 12;
                g_MagicHalfColor -= g_MagicHalfFade;
                MagicMoveHalf(g_MagicUpperOffset, g_MagicCutSlope, g_MagicHalvesFrame, 0);
                MagicMoveHalf(g_MagicLowerOffset, g_MagicCutSlope, g_MagicHalvesFrame, 1);
                AddPrim(&g_cDb->ot[effect->pos.vz >> 2], &g_MagicHalves[g_MagicHalvesFrame][0]);
                AddPrim(&g_cDb->ot[effect->pos.vz >> 2], &g_MagicHalves[g_MagicHalvesFrame][1]);
                g_MagicHalvesFrame ^= 1;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
