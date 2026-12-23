//! PSYQ=3.5
#include "antlion.h"

typedef struct {
    s16 target;
    s16 frame;
    SVECTOR savedPos;
    s16 pad0C[4];
    s16 savedFlags;
    s16 pad16[5];
} AntlionSinkEffect;

extern AntlionSinkEffect g_BattleEffectSlots[];

void MagicSinkTarget(void) {
    AntlionSinkEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    BattleModel* model = &g_BattleModels[slot->target];
    s32 frame;

    if (!g_BattlePaused) {
        frame = slot->frame;
        if (frame == 0) {
            slot->savedPos = model->rootTrans;
            slot->savedFlags = model->specialFlags;
            model->specialFlags |= 0x10;
        } else if (frame < 120) {
            MagicUpdateSinkingModel(model, slot);
            if (frame == 119) {
                model->rootTrans.vy = slot->savedPos.vy;
                model->specialFlags = (model->specialFlags & ~0x14) | (slot->savedFlags & 0x14);
            }
        } else {
            slot->target = -1;
            return;
        }
        slot->frame++;
    }
}
