//! PSYQ=3.3 CC1=2.6.3
#include "reazer.h"

extern u16 g_BattleSennkokuTargetMask;
extern u16 g_BattleSennkokuCandidateMask;
extern void (*g_BattleEffectCallbacks[100])(void);
extern u8 g_MagicPages[2][0xC000];

// Sends the bolts off one by one, each to a random point about the target.
void MagicUpdateReazer(void) {
    MagicMatraEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    VECTOR direction;
    VECTOR side;
    MATRIX unused; // the original reserves this space
    s16 launchFrames[MISSILE_COUNT] = {1, 1, 1, 2, 3, 3, 5, 6, 8, 9, 10, 11};
    MATRIX matrix;
    MagicMissile* missile;
    s32 slot;
    s32 radius;
    s32 i;
    s32 j;
    s32 k;

    if (g_BattlePaused) {
        return;
    }
    if (effect->next < MISSILE_COUNT) {
        radius = effect->size;
        for (i = 0; i < MISSILE_COUNT; i++) {
            if (effect->frame == launchFrames[i]) {
                j = radius >> 1;
                j *= j;
                k = radius * 2;
                slot = effect->next;
                effect->next++;
                g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBolt)].pos.vx = slot;
                g_MagicMissiles[slot].state = MISSILE_LAUNCH;
                g_MagicMissiles[slot].pos = g_MagicOrigin;
                missile = &g_MagicMissiles[slot];
                missile->hit = effect->pos;
                g_MagicMissiles[slot].goal = missile->hit;
                g_MagicMissiles[slot].goal.vx += rand() % k - radius;
                g_MagicMissiles[slot].goal.vy += rand() % k - radius;
                g_MagicMissiles[slot].goal.vz += rand() % k - radius;
                g_MagicMissiles[slot].goal.pad = radius;
                g_MagicMissiles[slot].reach = j;
                g_MagicMissiles[slot].write = 0;
                g_MagicMissiles[slot].read = 0;
                j = rand() % 0x1000;
                direction.vx = g_MagicMissiles[slot].goal.vx - g_MagicOrigin.vx;
                direction.vy = g_MagicMissiles[slot].goal.vy - g_MagicOrigin.vy;
                direction.vz = g_MagicMissiles[slot].goal.vz - g_MagicOrigin.vz;
                side.vx = -direction.vy - direction.vz;
                side.vy = direction.vx - direction.vz;
                side.vz = direction.vx + direction.vy;
                VectorNormal(&direction, &direction);
                VectorNormal(&side, &side);
                MagicRotateAboutAxis(j, &matrix, &direction);
                ApplyMatrixLV(&matrix, &side, &side);
                g_MagicMissiles[slot].direction = direction;
                g_MagicMissiles[slot].side = side;
                for (j = MISSILE_TRAIL - 1; j >= 0; j--) {
                    g_MagicMissiles[slot].trail[j].pad = 0;
                }
            }
        }
    }
    if (g_MagicHitCount >= 8) {
        if (g_MagicEndFrame == 15) {
            BattleQueueTargetImpact(g_MagicTarget);
        }
        g_MagicEndFrame++;
    }
    if (g_MagicEndFrame >= 20) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicStartReazer(void) {
    MagicMatraEffect* slots = g_BattleEffectSlots;
    MagicMatraEffect* effect;
    s32 radius;

    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    effect = &slots[BattleEffectRegister(MagicUpdateReazer)];
    BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &effect->pos);
    radius = g_BattleModels[g_MagicTarget].collisionRadius + 170;
    if (radius > 0x4F2) {
        radius = 0x4F2;
    }
    effect->size = radius;
    effect->next = 0;
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &g_MagicOrigin);
    g_MagicOriginSize = g_BattleModels[g_MagicCaster].collisionRadius + 300;
    if (g_MagicOriginSize > 0x76C) {
        g_MagicOriginSize = 0x76C;
    }
}

// MagicSelectPage with what looks like leftover debugging: two unrelated words of the
// battle module receive the number of effects and the slots in use.
void MagicSelectReazerPage(void) {
    s32 i;

    g_MagicPrimBuffer = g_dbIndex == 0 ? g_MagicPages[0] : g_MagicPages[1];
    if (g_BattleEffectCount < 2) {
        *(s32*)g_MagicPageTask = EFFECT_DONE;
    }
    g_BattleSennkokuTargetMask = g_BattleEffectCount;
    for (i = 0; i < 100; i++) {
        if (g_BattleEffectCallbacks[i] != NULL) {
            g_BattleSennkokuCandidateMask = (g_BattleSennkokuCandidateMask << 8) | i;
        }
    }
}

void MagicStart(s32 targets, s32 caster) {
    s32 i;
    s32 count;

    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectReazerPage)].startFrame;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    for (i = 0, count = 0; i < 10; i++) {
        if ((targets >> i) & 1) {
            count++;
            if (count == 1) {
                g_MagicTarget = i;
            }
        }
    }
    g_MagicCaster = caster;
    g_MagicEndFrame = 0;
    g_MagicHitCount = 0;
    g_MagicHeldCount = 0;
    BattleEffectRegister(MagicStartReazer);
    BattleAkaoCommand(0x28, BattleEntityGetStereoPan(targets), 0x62);
}
