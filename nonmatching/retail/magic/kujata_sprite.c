//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct KujataSpriteSlot {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 padC[4];
    s16 scale;
    s16 pad16[5];
} KujataSpriteSlot;

typedef struct KujataSpriteDesc {
    void* data;
    CVECTOR color;
    u16 frame;
} KujataSpriteDesc;

extern KujataSpriteSlot g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern KujataSpriteDesc g_MagicKujataSprite;
extern u8 g_MagicKujataSpriteCount;

extern void MagicKujataSetBillboard(SVECTOR* pos, s32 scale, s32 zOff);

void MagicKujataSpriteTick(void) {
    KujataSpriteSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    MagicKujataSetBillboard(&slot->pos, slot->scale, -1000);
    g_MagicKujataSprite.frame = slot->frame | 0x8000;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicKujataSprite, g_cDb->ot, 12, g_BattlePrim);

    if (g_BattlePaused == 0) {
        slot->frame++;
        if (slot->frame >= g_MagicKujataSpriteCount) {
            slot->state = -1;
        }
    }
}
