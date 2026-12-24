//! PSYQ=3.3 CC1=2.6.3
#include "matra.h"
#include "effect_prims.h"
#include "gte_far_color.h"

void MagicUpdateMatra(void) {
    MagicMatraEffect* effect = CURRENT_EFFECT;
    MagicMatraEffect* child;
    VECTOR direction;
    VECTOR side;
    MATRIX matrix;
    MagicMissile* missile;
    s32 target;
    s32 slot;
    s32 n; // targets left to order, then the radius of the target, then targets served
    s32 i;
    s32 j;
    s32 k;

    if (g_BattlePaused) {
        return;
    }
    if (g_MagicPhase == MATRA_NEW_ORDER) {
        // Visit the targets in a new order.
        switch (g_MagicTargetCount) {
        case 0:
            break;
        case 1:
            g_MagicOrder[0] = 0;
            break;
        case 2:
            i = rand() % 2;
            g_MagicOrder[0] = i;
            g_MagicOrder[1] = (i + 1) & 1;
            break;
        default:
            for (i = 0; i < g_MagicTargetCount; i++) {
                g_MagicOrder[i] = i;
            }
            for (i = 0; i < g_MagicTargetCount; i++) {
                n = g_MagicTargetCount - i;
                if (n < 2) {
                    break;
                }
                k = rand() % n + i;
                slot = g_MagicOrder[i];
                g_MagicOrder[i] = g_MagicOrder[k];
                g_MagicOrder[k] = slot;
            }
            break;
        }
        g_MagicPhase = MATRA_LAUNCH;
        g_MagicOrderIndex = 0;
    }
    if (g_MagicPhase == MATRA_LAUNCH) {
        if (g_MagicMissiles[effect->next].state == MISSILE_FREE) {
            slot = effect->next++;
            if (effect->next >= MISSILE_COUNT) {
                effect->next = 0;
            }
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateMissile)];
            child->pos.vx = slot;
            target = g_MagicOrder[g_MagicOrderIndex];
            n = g_MagicMatraTargets[target].pos.pad;
            j = n >> 1;
            j *= j;
            k = n * 2;
            g_MagicMatraTargets[target].launched++;
            if (g_MagicMatraTargets[target].launched == 1 || g_MagicMatraTargets[target].launched == 4) {
                child->pos.vy = 1;
            } else {
                child->pos.vy = 0;
            }
            g_MagicMissiles[slot].state = MISSILE_LAUNCH;
            g_MagicMissiles[slot].pos = g_MagicOrigin;
            missile = &g_MagicMissiles[slot];
            missile->hit = g_MagicMatraTargets[target].pos;
            g_MagicMissiles[slot].goal = missile->hit;
            g_MagicMissiles[slot].goal.vx += rand() % k - n;
            g_MagicMissiles[slot].goal.vy += rand() % k - n;
            g_MagicMissiles[slot].goal.vz += rand() % k - n;
            g_MagicMissiles[slot].goal.pad = n;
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
            g_MagicOrderIndex++;
            if (g_MagicOrderIndex >= g_MagicTargetCount) {
                n = 0;
                for (i = 0; i < g_MagicTargetCount; i++) {
                    if (g_MagicMatraTargets[i].launched >= MISSILES_PER_TARGET) {
                        n++;
                    }
                }
                if (n < g_MagicTargetCount) {
                    g_MagicPhase = MATRA_NEW_ORDER;
                } else {
                    g_MagicPhase = MATRA_END;
                }
            }
        }
    }
    if (g_MagicPhase == MATRA_END) {
        if (g_MagicEndFrame == 15) {
            for (i = 0; i < g_MagicTargetCount; i++) {
                BattleQueueTargetImpact(g_MagicMatraTargets[i].target);
            }
        }
        g_MagicEndFrame++;
    }
    if (g_MagicEndFrame >= 20) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicStartMatra(void) {
    s32 radius;
    s32 target;
    s32 i;

    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    for (i = 0; i < g_MagicTargetCount; i++) {
        target = g_MagicMatraTargets[i].target;
        BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &g_MagicMatraTargets[i].pos);
        radius = g_BattleModels[target].collisionRadius + 0x8C;
        if (radius > TARGET_MAX_RADIUS) {
            radius = TARGET_MAX_RADIUS;
        }
        g_MagicMatraTargets[i].pos.pad = radius;
        g_MagicMatraTargets[i].launched = 0;
    }
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateMatra)].next = 0;
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &g_MagicOrigin);
    g_MagicOrigin.pad = g_BattleModels[g_MagicCaster].collisionRadius;
    g_MagicOriginSize = g_MagicOrigin.pad + 0x1F4;
    if (g_MagicOriginSize > CASTER_MAX_RADIUS) {
        g_MagicOriginSize = CASTER_MAX_RADIUS;
    }
}

void MagicStart(s32 targets, s32 caster) {
    SVECTOR rotation;
    MATRIX matrix;
    s32 count;
    s32 i;

    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    for (i = 0; i < MISSILE_COUNT; i++) {
        g_MagicMissiles[i].state = MISSILE_FREE;
    }
    for (i = 0, count = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((targets >> i) & 1) {
            g_MagicMatraTargets[count].target = i;
            count++;
        }
    }
    g_MagicTargetCount = count;
    g_MagicCaster = caster;
    g_MagicEndFrame = 0;
    g_MagicMissileSize = 0x400;
    g_MagicHitCount = 0;
    g_MagicHeldCount = 0;
    g_MagicPhase = MATRA_NEW_ORDER;
    rotation.vx = 0;
    rotation.vy = g_BattleModels[caster].rootRot.vy;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    ApplyMatrixLV(&matrix, &g_MagicCasterForward, &g_MagicCasterForward);
    BattleEffectRegister(MagicStartMatra);
    BattleAkaoCommand(AKAO_PLAY_SLOT2, BattleEntityGetStereoPan(targets), 0x82);
}
