#ifndef RETAIL_MAGIC_CLUB2_H
#define RETAIL_MAGIC_CLUB2_H

#include "effect.h"
#include "card.h"

// The strong form of the Club card: rays leave the card for the target, and clubs fly to places
// around it and burst into rings.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;      // pad holds the frames a club flies
    SVECTOR velocity; // of a ray: its end. pad holds the shape of a club
    s16 pitch;
    s16 pitchSpin;
    s16 roll;
    s16 rollSpin;
    s16 size;
    s16 growth; // of a ring: its height
} MagicClubEffect;

#define CLUB_EFFECTS ((MagicClubEffect*)g_BattleEffectSlots)
#define CLUB_MODEL ((ModelRenderDesc*)0x1F800000)

extern s32 g_MagicRingModel[];
extern s32* g_MagicClubModels[6];

void MagicDrawRing(void);
void MagicDrawClub(void);

#endif
