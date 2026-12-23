//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[8];
    s16 target;
    s16 variant;
    s16 trail;
    s16 pad1A[3];
} TifaStartEffect;

extern TifaStartEffect g_BattleEffectSlots[];
extern RECT g_MagicClutRect;
extern u_long g_MagicClutData[];

void BattleEnqueueLoadImage(RECT* rect, u_long* data);
void MagicTifaFlipPage(void);
void MagicUpdateBeatRush(void);
void MagicUpdateSomersault(void);
void MagicTifaWaterkick(void);
void MagicTifaMeteodrive(void);
void MagicTifaDolphinBlow(void);
void MagicTifaMeteorStrike(void);
void MagicTifaFinalHeaven(void);

// Reads the textures of the effect again, some frames after the start. Nothing starts it.
void MagicQueueVramReload(void) {
    TifaStartEffect* effect = CURRENT_EFFECT;
    LoadFileEvent* event;

    if (effect->frame >= 5) {
        event = (LoadFileEvent*)BattleEventQueuePush(BATTLE_EVENT_LOAD_FILE);
        event->file = TIFA_FILE;
        event->buffer = g_MagicTexture;
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// These attacks hit one target only.
s32 MagicTifaFirstTarget(s32 mask) {
    s32 i;
    s32 count;
    s32 result;

    for (i = 0, count = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((mask >> i) & 1) {
            count++;
            if (count == 1) {
                result = i;
            }
        }
    }
    return result;
}

// Loads the textures and builds the circles of the discs and rings.
void MagicStart(void) {
    u_long* tex = g_MagicTexture;

    g_MagicPrimBase = (u8*)tex;
    g_MagicTexEnd = tex + TEXTURE_SIZE / 4;
    BattleSetLoadTimToVram(tex, 0, 0, 0);
    BattleEnqueueLoadImage(&g_MagicClutRect, g_MagicClutData);
    MagicBuildCircle(SPARK_POINTS, 0x100);
    MagicBuildCircleTo(CIRCLE_POINTS, 0x200, g_MagicOuterRing);
    MagicBuildCircleTo(CIRCLE_POINTS, 0x180, g_MagicInnerRing);
}

// Starts one of the seven limit breaks.
void MagicStartVariant(s32 targetMask, s32 caster, s32 variant) {
    TifaStartEffect* effect;

    g_MagicFlipSlot = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicTifaFlipPage)];
    switch (variant) {
    case 0:
        break;
    case 1:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBeatRush)];
        break;
    case 2:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSomersault)];
        break;
    case 3:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicTifaWaterkick)];
        break;
    case 4:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicTifaMeteodrive)];
        break;
    case 5:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicTifaDolphinBlow)];
        break;
    case 6:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicTifaMeteorStrike)];
        break;
    case 7:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicTifaFinalHeaven)];
        g_BattleMenuLocked = 1;
        break;
    }
    effect->target = MagicTifaFirstTarget(targetMask);
    effect->variant = variant;
    effect->trail = 0;
    g_MagicTargetMask = targetMask;
    g_MagicCaster = caster;
    g_MagicNextTrail = 0;
}
