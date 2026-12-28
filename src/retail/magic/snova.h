#ifndef RETAIL_MAGIC_SNOVA_H
#define RETAIL_MAGIC_SNOVA_H

#include "effect.h"

#define SKY_STARS 200

extern SVECTOR g_SuperNovaSky[SKY_STARS];
extern s16 g_SuperNovaStarStyle[SKY_STARS];
extern s16 g_SuperNovaFrame;
extern BattleModelSub g_BattleStageBones[10];
extern s16 g_SuperNovaFaceCount;
extern s16* g_SuperNovaFaceOrder;
extern s16* g_SuperNovaFaceAge;
extern SVECTOR* g_SuperNovaFaceOffset;
extern SVECTOR* g_SuperNovaFaceVelocity;

void MagicWaitForSuperNova(void);
void MagicRunSuperNova(void);
void MagicStartSuperNovaSort(s32* model, SVECTOR* origin);
void MagicBreakSuperNovaRings(void);
void MagicSeedSuperNovaSky(void);
void MagicDrawSuperNovaSky(void);
void MagicDrawSuperNovaBackdrop(void);
void* MagicAddRingFaces(ModelRenderDesc* desc, u_long* ot, s32 shift, void* prim, SVECTOR* offsets, s16* age,
                        BattleModelSub* bone);

#endif
