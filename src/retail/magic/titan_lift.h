#ifndef MAGIC_TITAN_LIFT_H
#define MAGIC_TITAN_LIFT_H

#include "effect.h"

extern MATRIX g_MagicView;
extern s32 g_MagicTargets;
extern SVECTOR g_MagicTargetPos[];

void MagicLiftTargets(SVECTOR* rotation, s32 frame);

#endif
