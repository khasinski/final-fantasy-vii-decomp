#ifndef MAGIC_HO_DEN_H
#define MAGIC_HO_DEN_H

#include "energy.h"

extern u_long* g_MagicBoltModels[10]; // the last three are not used

void MagicDrawBall(void);
void MagicDrawBolt(void);
void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);

#endif
