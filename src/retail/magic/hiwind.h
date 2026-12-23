#ifndef MAGIC_HIWIND_H
#define MAGIC_HIWIND_H

#include "effect.h"

// The airship drops bombs over the targets, then a last charge goes off in a white flash.
typedef struct {
    s16 slot;
    s16 pad2[7];
    s16 hit;
} MagicHitEvent;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of a flame: its rotation
    s16 pad14[6];
} MagicBombEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define FLASH_FRAMES 16
#define BOMB_FRAMES 10
#define BLAST_FRAMES 20
#define RAID_FRAMES 170
#define PLAY_SOUND(op, sound)                                                                                          \
    g_AkaoCmd.opcode = op;                                                                                             \
    g_AkaoCmd.params[0] = 0x40;                                                                                        \
    g_AkaoCmd.params[1] = sound;                                                                                       \
    AkaoExec();

extern MagicBombEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicTargetPos;
extern s16 g_MagicTargets;
extern s8 g_BattleMenuLocked;

void MagicDrawFlash(void);
void MagicSpawnFlames(void);
void MagicDrawBomb(void);
void MagicDrawBlast(void);
void MagicUpdateRaid(void);

#endif
