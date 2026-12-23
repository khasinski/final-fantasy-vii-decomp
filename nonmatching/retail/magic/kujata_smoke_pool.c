//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct KujataSmokeSlot {
    s16 state;
    s16 frame;
    s16 pad[14];
} KujataSmokeSlot;

typedef struct KujataSmokeParticle {
    s16 active;
    s16 frame;
    SVECTOR pos;
} KujataSmokeParticle;

typedef struct KujataSmokeSpriteDesc {
    void* data;
    u32 color;
    s16 flags;
    s16 pad;
} KujataSmokeSpriteDesc;

typedef struct KujataSmokeWork {
    MATRIX mat;
    long flag;
    KujataSmokeSpriteDesc desc;
} KujataSmokeWork;

extern KujataSmokeSlot g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern s32 g_MagicKujataSmokeIdx;
extern KujataSmokeParticle g_MagicKujataSmoke[160];
extern KujataSmokeWork* g_MagicKujataSmokeWork;
extern MATRIX g_MagicKujataCameraMat;
extern void* g_MagicKujataSmokeFrames[16];

void MagicKujataSpawnSmoke(SVECTOR* pos) {
    s32 idx = g_MagicKujataSmokeIdx;
    KujataSmokeParticle* p;

    g_MagicKujataSmokeIdx = (idx + 1) % 160;
    p = &g_MagicKujataSmoke[idx];
    p->active = 1;
    p->frame = 0;
    p->pos = *pos;
}

void MagicKujataSmokeTick(void) {
    KujataSmokeSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 i;
    s32 count = 0;

    g_MagicKujataSmokeWork->mat.m[2][2] = 0x2800;
    g_MagicKujataSmokeWork->mat.m[1][1] = 0x2800;
    g_MagicKujataSmokeWork->mat.m[0][0] = 0x2800;
    g_MagicKujataSmokeWork->mat.m[2][1] = 0;
    g_MagicKujataSmokeWork->mat.m[2][0] = 0;
    g_MagicKujataSmokeWork->mat.m[1][2] = 0;
    g_MagicKujataSmokeWork->mat.m[1][0] = 0;
    g_MagicKujataSmokeWork->mat.m[0][2] = 0;
    g_MagicKujataSmokeWork->mat.m[0][1] = 0;
    g_MagicKujataSmokeWork->desc.color = 0x2E808080;
    g_MagicKujataSmokeWork->desc.flags = 0;

    for (i = 0; i < 160; i++) {
        KujataSmokeParticle* p = &g_MagicKujataSmoke[i];
        if (p->active != 0) {
            SetRotMatrix(&g_MagicKujataCameraMat);
            SetTransMatrix(&g_MagicKujataCameraMat);
            RotTrans(&p->pos, (VECTOR*)g_MagicKujataSmokeWork->mat.t, &g_MagicKujataSmokeWork->flag);
            SetRotMatrix(&g_MagicKujataSmokeWork->mat);
            SetTransMatrix(&g_MagicKujataSmokeWork->mat);

            g_MagicKujataSmokeWork->desc.data = g_MagicKujataSmokeFrames[p->frame];
            g_BattlePrim = BattleSpriteAnimAdd(&g_MagicKujataSmokeWork->desc, g_cDb->ot, 12, g_BattlePrim);

            if (g_BattlePaused == 0) {
                p->frame++;
                if (p->frame >= 16) {
                    p->active = 0;
                }
                p->pos.vy -= 50;
            }
            count++;
        }
    }

    if (count == 0) {
        slot->state = -1;
    }
}
