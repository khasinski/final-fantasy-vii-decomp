//! PSYQ=3.3 CC1=2.7.2
#include "garyu.h"
#include "weapon_model.h"

#define PAGE_SIZE 0xE000
#define FLAG_LOADED 0x40
#ifdef RETAIL_JP
#define IS_TARGET(i, mask) ((1 << (i)) & g_MagicTargets)
#else
#define IS_TARGET(i, mask) (mask = 1 << (i), g_MagicTargets & mask)
#endif
#define FLAG_LOADED_ALTERNATE 0x80
#define FIRST_BONE(slot) g_BattleModels[slot].boneIndices[0]
#define WEAPON_MATRIX(slot) (&g_BattleWeaponModels[slot].bones[0].m)

extern u8* g_MagicPages;
extern s32* g_MagicPageTask;
extern u16 g_BattleKilledTargetMask;
extern s32 g_dbIndex;
extern u_long g_MagicTexture[];

void MagicUpdate(void) {
    MagicTornadoEffect* effect;
    MagicTornadoEffect* child;
    MagicTornadoEffect* tornado;
    SVECTOR point;
    s32 same[TARGET_COUNT];
    s32 count;
    s32 value;
    s32 mask;
    s32 i;
    s32 j;
    s32 k;

    if (g_MagicTornadoFlags & TORNADO_IMPACT) {
        return;
    }
    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_DETACHED;
    if (effect->frame == 24) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCharge)];
        child->pos = g_MagicCasterPos;
        ((MagicFlashEffect*)child)->spin = 300;
        ((MagicFlashEffect*)child)->size = ((MagicFlashEffect*)child)->growth = 0x3D7;
        ((MagicFlashEffect*)child)->angle = 0;
        ((MagicFlashEffect*)child)->shrink = 0x333;
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x130);
    }
    if (effect->frame == 30) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
        point.vx = 0;
        point.vy = 0;
        point.vz = -555;
        MagicGetBonePoint(WEAPON_MATRIX(g_MagicCaster), &point, &child->pos);
        ((MagicFlashEffect*)child)->size = 0x1CCC;
    }
    if (effect->frame == 37) {
        tornado = &g_BattleDetachedSlots[BattleDetachedRegister(MagicUpdateTornado)];
        point.vx = 0;
        point.vy = 0;
        point.vz = 0;
        MagicGetBonePoint(WEAPON_MATRIX(g_MagicCaster), &point, &g_MagicCasterPos);
        tornado->pos = g_MagicCasterPos;
        tornado->velocity.vx = (effect->pos.vx - g_MagicCasterPos.vx) / 10 * 2;
        tornado->velocity.vz = (effect->pos.vz - g_MagicCasterPos.vz) / 10 * 2;
    }
    if (effect->frame == 53) {
        BattleAkaoCommand(0x20, 0x40, 0x182);
    } else if (effect->frame == 105 || (g_MagicTornadoFlags & TORNADO_ALTERNATE)) {
        BattleAkaoCommand(0x20, 0x40, 0);
    }
    if (effect->frame == 37) {
        BattleDetachedRegister(MagicDrawSmoke);
        g_MagicTornadoPos = g_MagicCasterPos;
        g_MagicTornadoPos.pad = 600;
    }
    if (effect->frame == 60) {
        for (i = 0; i < TARGET_COUNT; i++) {
            mask = g_MagicTargets & (1 << i);
            if (mask) {
                count = 0;
                for (j = 0; j < TARGET_COUNT; j++) {
                    if (i != j && g_BattleModels[i].rootTrans.vx == g_BattleModels[j].rootTrans.vx &&
                        g_BattleModels[i].rootTrans.vz == g_BattleModels[j].rootTrans.vz) {
                        same[count++] = j;
                    }
                }
                child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicLiftTarget)];
                ((MagicLiftEffect*)child)->slot = i;
                ((MagicLiftEffect*)child)->killed = g_BattleKilledTargetMask & (1 << i);
                for (j = 0; j < count; j++) {
                    k = same[j];
                    if (g_MagicLiftGroups[k].delay >= 0) {
                        ((MagicLiftEffect*)child)->delay = g_MagicLiftGroups[k].delay;
                        break;
                    }
                }
                if (j >= count) {
                    ((MagicLiftEffect*)child)->speed = -(rand() % 30 + 40);
                    ((MagicLiftEffect*)child)->spin = 0;
                    value = rand() % 34 + 28;
                    ((MagicLiftEffect*)child)->spinChange = value;
                    if (((MagicLiftEffect*)child)->speed & 1) {
                        ((MagicLiftEffect*)child)->spinChange = -value;
                    }
                    ((MagicLiftEffect*)child)->delay = rand() % 7 + 1;
                    ((MagicLiftEffect*)child)->wait = 0;
                    BattleGetPartPosition(i, g_BattleModels[i].boneIndices[10], &point);
                    ((MagicLiftEffect*)child)->ground = point.vy;
                    g_MagicLiftGroups[i].delay = ((MagicLiftEffect*)child)->delay;
                    g_MagicLiftGroups[i].count = count;
                    for (k = 0; k < count; k++) {
                        g_MagicLiftGroups[i].slots[k] = same[k];
                    }
                }
            }
        }
    }
    if (effect->frame == 95) {
        for (i = 0; i < TARGET_COUNT; i++) {
            if (IS_TARGET(i, mask)) {
                BattleQueueTargetImpact(i);
            }
        }
        g_MagicTornadoFlags = TORNADO_IMPACT | FLAG_LOADED;
    }
    if (effect->frame == 110 && !(g_MagicTornadoFlags & TORNADO_ALTERNATE)) {
        for (i = 0; i < TARGET_COUNT; i++) {
            if (IS_TARGET(i, mask)) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 120 || (g_MagicTornadoFlags & TORNADO_ALTERNATE)) {
        effect->startFrame = EFFECT_DONE;
        g_MagicTornadoFlags |= 0x80000000 | FLAG_LOADED_ALTERNATE | FLAG_LOADED;
    }
    effect->frame++;
}

void MagicBegin(void) {
    s32 i;

    CURRENT_EFFECT->startFrame = EFFECT_DONE;
    BattleGetPartPosition(g_MagicCaster, FIRST_BONE(g_MagicCaster), &g_MagicCasterPos);
    g_MagicCasterPos.pad = g_BattleModels[g_MagicCaster].collisionRadius;
    BattleEntityGetCenter(g_MagicTargets, &g_BattleDetachedSlots[BattleDetachedRegister(MagicUpdate)].pos);
    for (i = 0; i < TARGET_COUNT; i++) {
        g_MagicSavedTrans[i] = g_BattleModels[i].rootTrans;
        g_MagicSavedRot[i] = g_BattleModels[i].rootRot;
        g_MagicSavedFlags[i] = g_BattleModels[i].specialFlags;
        g_MagicLiftGroups[i].delay = -1;
        g_MagicLiftGroups[i].count = 0;
    }
}

// Stays for a few frames after the part of the effect that it stands for.
void MagicWaitForFlag(void) {
    MagicTornadoEffect* effect = CURRENT_EFFECT;

    if (g_MagicTornadoFlags & effect->index) {
        if (++effect->frame >= 6) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicFlipPage(void) {
    g_MagicPrimBuffer = !g_dbIndex ? g_MagicPages : g_MagicPages + PAGE_SIZE;
    if (g_MagicTornadoFlags < 0) {
        *g_MagicPageTask = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPages = (u8*)g_MagicTexture;
    g_MagicPageTask = (s32*)&g_BattleDetachedSlots[BattleDetachedRegister(MagicFlipPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_BattleEffectSlots[BattleEffectRegister(MagicWaitForFlag)].index = FLAG_LOADED;
    BattleEffectRegister(MagicBegin);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
    g_MagicTornadoFlags = 0;
}

// The second mask. An attack at the caster itself ends the tornado.
void MagicStartAlternate(s32 targets, s32 caster) {
    g_BattleEffectSlots[BattleEffectRegister(MagicWaitForFlag)].index = FLAG_LOADED_ALTERNATE;
    g_MagicTornadoFlags &= ~TORNADO_IMPACT;
    if (targets == (1 << caster)) {
        g_MagicTornadoFlags |= TORNADO_ALTERNATE;
    }
    g_MagicTargets = targets;
    g_MagicCaster = caster;
}
