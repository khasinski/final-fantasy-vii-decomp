//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// Two ribbons of light wind out from under the target and close up again, sparkling.
#define RIBBON_LENGTH 21

// The ribbon's latest points; next is where the coming one goes.
typedef struct {
    s16 next;
    s16 count;
    SVECTOR points[RIBBON_LENGTH];
} MagicRibbon;

typedef struct {
    s16 startFrame; // of the attack: its target
    s16 frame;
    MagicRibbon* ribbon;
    SVECTOR pos;
    s16 radius;
    s16 speed;
    s16 angle;
    s16 pad16[5];
} MagicRibbonEffect;

// The start of the sparkle's animation.
typedef struct {
    s32 partCount;
    u8 frameCount;
} MagicSparkleAnim;

// The renderer's variables, in the scratchpad.
typedef struct {
    SVECTOR vertices[4];
    s32 otz;
    long p;
    long flag;
    s32 color;
} MagicRibbonWork;

extern MagicRibbonEffect g_BattleEffectSlots[];
extern MagicSparkleAnim g_MagicSparkles;
extern s32 g_MagicRibbonCount;
extern SpriteRenderDesc g_MagicSparkle;
extern MagicRibbonWork* g_MagicRibbonWork;
extern SVECTOR* g_MagicRibbonPoint;
extern s32 g_MagicRibbonAngle;
extern MagicRibbon g_MagicRibbons[];

void MagicDrawSparkle(void) {
    MagicRibbonEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x1000, 0);
    g_MagicSparkle.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSparkle, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= g_MagicSparkles.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawRibbon(MagicRibbon* ribbon, s32 level) {
    POLY_FT4* poly;
    s32 shade;
    s32 missing;
    s32 index;
    s32 next;
    s32 i;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    shade = (level * 0x80) >> 12;
    g_MagicRibbonWork->color = 0x2E000000 | (shade << 16) | (shade << 8) | shade;
    missing = ribbon->count - RIBBON_LENGTH;
    index = (ribbon->next - missing - 1) % RIBBON_LENGTH;
    poly = g_MagicPrimBuffer;
    for (i = 0; i < ribbon->count; i++) {
        g_MagicRibbonWork->vertices[0].vx = ribbon->points[index].vx;
        g_MagicRibbonWork->vertices[0].vy = ribbon->points[index].vy - 100;
        g_MagicRibbonWork->vertices[0].vz = ribbon->points[index].vz;
        g_MagicRibbonWork->vertices[1].vx = ribbon->points[index].vx;
        g_MagicRibbonWork->vertices[1].vy = ribbon->points[index].vy + 100;
        g_MagicRibbonWork->vertices[1].vz = ribbon->points[index].vz;
        next = (index + 1) % RIBBON_LENGTH;
        g_MagicRibbonWork->vertices[2].vx = ribbon->points[next].vx;
        g_MagicRibbonWork->vertices[2].vy = ribbon->points[next].vy - 100;
        g_MagicRibbonWork->vertices[2].vz = ribbon->points[next].vz;
        g_MagicRibbonWork->vertices[3].vx = ribbon->points[next].vx;
        g_MagicRibbonWork->vertices[3].vy = ribbon->points[next].vy + 100;
        g_MagicRibbonWork->vertices[3].vz = ribbon->points[next].vz;
        g_MagicRibbonWork->otz =
            RotAverage4(&g_MagicRibbonWork->vertices[0], &g_MagicRibbonWork->vertices[1],
                        &g_MagicRibbonWork->vertices[2], &g_MagicRibbonWork->vertices[3], (long*)&poly->x0,
                        (long*)&poly->x1, (long*)&poly->x2, (long*)&poly->x3, &g_MagicRibbonWork->p,
                        &g_MagicRibbonWork->flag);
        if (!(g_MagicRibbonWork->flag & GTE_CLIP_FLAGS)) {
            poly->tag = 0x09000000;
            *(s32*)&poly->r0 = g_MagicRibbonWork->color;
            if (i == 0) {
                *(u16*)&poly->u0 = 0x3F40;
                *(u16*)&poly->u1 = 0x3F7F;
                *(u16*)&poly->u2 = 0x40;
                *(u16*)&poly->u3 = 0x7F;
            } else if (i == ribbon->count - 1) {
                *(u16*)&poly->u0 = 0x40;
                *(u16*)&poly->u1 = 0x7F;
                *(u16*)&poly->u2 = 0x3F40;
                *(u16*)&poly->u3 = 0x3F7F;
            } else {
                *(u16*)&poly->u0 = 0;
                *(u16*)&poly->u1 = 0x3F;
                *(u16*)&poly->u2 = 0x3F00;
                *(u16*)&poly->u3 = 0x3F3F;
            }
            poly->clut = 0x7848;
            poly->tpage = 0x2D;
            AddPrim(&g_cDb->ot[g_MagicRibbonWork->otz >> 2], poly);
            poly++;
        }
        index = next;
    }
    g_MagicPrimBuffer = poly;
}

void MagicUpdateRibbon(void) {
    MagicRibbonEffect* effect = CURRENT_EFFECT;
    MagicRibbonEffect* sparkle;
    s32 level;
    s32 ratio;
    s32 height;
    s32 frame;
    s32 i;

    if (effect->frame == 0) {
        effect->ribbon->points[0].vx = (effect->radius * rcos(effect->angle)) >> 12;
        effect->ribbon->points[0].vy = 0;
        effect->ribbon->points[0].vz = (-effect->radius * rsin(effect->angle)) >> 12;
        effect->ribbon->count = 0;
        effect->ribbon->next = 1;
    }
    if (!g_BattlePaused) {
        for (i = 0; i < 2; i++) {
            effect->angle += 128000 / effect->radius;
            frame = effect->frame;
            if (frame < 30) {
                effect->radius += effect->speed;
                ratio = (frame << 12) / 30;
                if (effect->ribbon->count < 20) {
                    effect->ribbon->count++;
                }
                height = 0;
                level = ratio;
            } else if ((frame -= 30) < 60) {
                ratio = (frame << 12) / 60;
                height = -(ratio * 2000) >> 12;
                if (frame > 40) {
                    if (effect->ribbon->count > 0) {
                        effect->ribbon->count--;
                    }
                }
                level = (effect->ribbon->count << 12) / 20;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
            effect->ribbon->points[effect->ribbon->next].vx = g_MagicRibbonPoint->vx =
                effect->pos.vx + ((effect->radius * rcos(effect->angle)) >> 12);
            effect->ribbon->points[effect->ribbon->next].vy = g_MagicRibbonPoint->vy = height;
            effect->ribbon->points[effect->ribbon->next].vz = g_MagicRibbonPoint->vz =
                effect->pos.vz - ((effect->radius * rsin(effect->angle)) >> 12);
            effect->ribbon->next = (effect->ribbon->next + 1) % RIBBON_LENGTH;
            effect->frame++;
        }
        for (i = 0; i < 1; i++) {
            sparkle = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparkle)];
            sparkle->pos.vx = g_MagicRibbonPoint->vx + (rand() % 600 - 300);
            sparkle->pos.vy = g_MagicRibbonPoint->vy + (rand() % 600 - 300);
            sparkle->pos.vz = g_MagicRibbonPoint->vz + (rand() % 600 - 300);
        }
    }
    // While the battle is paused the level is not set, a mistake of the original.
    MagicDrawRibbon(effect->ribbon, level);
}

void MagicUpdateLight(void) {
    MagicRibbonEffect* effect = CURRENT_EFFECT;
    MagicRibbonEffect* ribbon;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        ribbon = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRibbon)];
        ribbon->pos = effect->pos;
        ribbon->radius = 3000;
        ribbon->speed = -83;
        ribbon->ribbon = &g_MagicRibbons[g_MagicRibbonCount++];
        ribbon->angle = g_MagicRibbonAngle;
    }
    if (effect->frame == 0) {
        ribbon = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRibbon)];
        ribbon->pos = effect->pos;
        ribbon->radius = -3000;
        ribbon->speed = 83;
        ribbon->ribbon = &g_MagicRibbons[g_MagicRibbonCount++];
        ribbon->angle = g_MagicRibbonAngle;
        g_MagicRibbonAngle ^= 0x800;
    }
    if (effect->frame == 15) {
        BattleQueueTargetImpact(effect->startFrame);
    }
    if (effect->frame == 15) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnLight(s32 target, s32 caster) {
    MagicRibbonEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateLight)];

    effect->startFrame = target;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
}
