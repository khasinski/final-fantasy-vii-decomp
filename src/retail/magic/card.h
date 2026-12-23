#ifndef RETAIL_MAGIC_CARD_H
#define RETAIL_MAGIC_CARD_H

#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos; // pad holds the orbit radius during the draw
    SVECTOR velocity;
    s16 yaw;
    s16 pad16;
    s16 scale;
    u8 pad1A[6];
} MagicCardEffect;

// The card is drawn beside the caster, turns in front of the camera, and flies at the target. What it does to the
// target starts when it is gone. All in frames of the sequence.
#define CARD_DRAW_FRAME 2
#define CARD_TURN_FRAME 24
#define CARD_STRIKE_FRAME 72
#define CARD_RESOLVE_FRAME 90

extern MagicCardEffect g_BattleEffectSlots[];
extern SVECTOR g_BattleCameraPos;
extern s32 g_MagicFirstTarget;
extern s32 g_MagicCaster;
extern SVECTOR g_MagicCardOrigin;
extern VECTOR g_MagicCardForward;
extern VECTOR g_MagicCardAxis;
extern VECTOR g_MagicCardWorldForward;
extern VECTOR g_MagicCardWorldAxis;
extern s32 g_MagicCardModel[];
void BattleSpawnFloatingIcon(s32 actor, s32 iconId);
s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);
void MagicCardDraw(void);
void MagicCardTurn(void);
void MagicCardStrike(void);
void MagicCardSequence(void);
void MagicCardSetOrigin(void);
void MagicCardTrigger(void);

#endif
