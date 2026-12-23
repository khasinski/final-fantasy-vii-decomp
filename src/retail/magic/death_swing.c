//! PSYQ=3.3 CC1=2.6.3
#include "death.h"

extern SVECTOR g_MagicDeathTip;

void MagicUpdateDeathTrail(s32 swinging) {
    MagicDeathTrail* trail = DEATH_TRAIL;
    SVECTOR grip;
    SVECTOR tip;
    s32 write; // also the older of two blades
    s32 read;  // also the newer one
    s32 count; // also the first blade
    s32 step;
    s32 total;

    MagicGetBonePoint(&g_BattleModels[EFFECT_MODEL_SLOT].boneTransforms[DEATH_BLADE_BONE].m, &g_MagicDeathGrip, &grip);
    MagicGetBonePoint(&g_BattleModels[EFFECT_MODEL_SLOT].boneTransforms[DEATH_BLADE_BONE].m, &g_MagicDeathTip, &tip);
    if (swinging) {
        write = g_MagicDeathBladeWrite;
        read = g_MagicDeathBladeRead;
        count = g_MagicDeathBladeCount;
        g_MagicDeathBlades[write].grip = grip;
        g_MagicDeathBlades[write].tip = tip;
        g_MagicDeathBlades[write].tip.pad = 1;
        write++;
        count++;
        if (count >= DEATH_SLASHES) {
            count = DEATH_SLASHES;
        }
        if (write >= DEATH_SLASHES) {
            write = 0;
        }
        if (write == read) {
            g_MagicDeathBlades[write].tip.pad = 0;
            count--;
            read = write + 1;
            if (count < 0) {
                count = 0;
            }
            if (read >= DEATH_SLASHES) {
                read = 0;
            }
        }
        g_MagicDeathBladeWrite = write;
        g_MagicDeathBladeRead = read;
        g_MagicDeathBladeCount = count;
    } else {
        if (g_MagicDeathBladeRead != g_MagicDeathBladeWrite) {
            read = g_MagicDeathBladeRead;
            g_MagicDeathBlades[read].tip.pad = 0;
            read++;
            if (read >= DEATH_SLASHES) {
                read = 0;
            }
            g_MagicDeathBladeRead = read;
        }
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    SetFarColor(0x68, 0x28, 0x28);
    count = g_MagicDeathBladeRead;
    total = g_MagicDeathBladeCount;
    trail->colors[TRAIL_FADED] = 16;
    trail->colors[TRAIL_COLOR] = 16;
    MagicProjectDeathBlade(trail, &g_MagicDeathBlades[count].grip, &g_MagicDeathBlades[count].tip);
    for (step = 1, write = count;; step++, write++) {
        if (write >= DEATH_SLASHES) {
            write = 0;
        }
        read = write + 1;
        if (read >= DEATH_SLASHES) {
            read = 0;
        }
        if (g_MagicDeathBlades[read].tip.pad == 0) {
            break;
        }
        trail->lastPoints[0] = trail->points[0];
        trail->lastPoints[1] = trail->points[1];
        trail->lastDepth = trail->depth;
        trail->colors[TRAIL_LAST_FADED] = trail->colors[TRAIL_FADED];
        MagicProjectDeathBlade(trail, &g_MagicDeathBlades[read].grip, &g_MagicDeathBlades[read].tip);
        MagicDrawDeathTrail(trail, step, total);
    }
}
