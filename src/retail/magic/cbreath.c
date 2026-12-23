//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// A cone of cold: motes whirl along the way to the target, a tube of mist follows them and a
// ring bursts where they hit.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: the target's place; of the tube: its rotation
    s16 angle;
    s16 pad16;
    s16 length;
    s16 turn;
    s16 target;
    s16 pad1E;
} MagicBreathEffect;

typedef struct {
    s16 used;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicMote;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define MOTE_COUNT 200
#define MOTE_FRAMES 25

extern MagicBreathEffect g_BattleEffectSlots[];
extern u16 g_MagicTubeShade;
extern VECTOR g_MagicTubeScale;
extern ModelRenderDesc g_MagicTube;
extern s16 g_MagicRingShade;
extern ModelRenderDesc g_MagicRing;
extern u16 g_MagicBreathAngle;
extern MagicMote g_MagicMotes[MOTE_COUNT];

MagicMote* MagicAddMote(void) {
    s16 i;

    for (i = 0; i < MOTE_COUNT; i++) {
        if (g_MagicMotes[i].used == 0) {
            g_MagicMotes[i].used = 1;
            g_MagicMotes[i].frame = 0;
            return &g_MagicMotes[i];
        }
    }
    return NULL;
}

void MagicDrawMotes(MagicBreathEffect* effect) {
    SVECTOR rotation;
    SVECTOR pos;
    MATRIX matrix;
    long p;
    long flag;
    TILE_1* tile;
    s32 depth;
    s16 level;
    s16 i;

    rotation.vx = rotation.vz = 0;
    rotation.vy = effect->angle;
    RotMatrixYXZ(&rotation, &matrix);
    for (i = 0; i < MOTE_COUNT; i++) {
        if (g_MagicMotes[i].used != 0) {
            pos.vx = (rcos(g_MagicMotes[i].angle) * g_MagicMotes[i].radius * g_MagicMotes[i].frame / 20 << 8) >> 20;
            pos.vy = (rsin(g_MagicMotes[i].angle) * g_MagicMotes[i].radius * g_MagicMotes[i].frame / 20 << 8) >> 20;
            pos.vz = 0;
            ApplyMatrixSV(&matrix, &pos, &pos);
            pos.vx += effect->pos.vx + effect->velocity.vx * g_MagicMotes[i].frame;
            pos.vy += effect->pos.vy + effect->velocity.vy * g_MagicMotes[i].frame;
            pos.vz += effect->pos.vz + effect->velocity.vz * g_MagicMotes[i].frame;
            SetRotMatrix(&g_BattleWorldView.m);
            SetTransMatrix(&g_BattleWorldView.m);
            tile = g_MagicPrimBuffer;
            SetTile1(tile);
            setcode(tile, 0x6A);
            depth = RotTransPers(&pos, (long*)&tile->x0, &p, &flag);
            if (g_MagicMotes[i].frame >= 17) {
                level = MOTE_FRAMES - g_MagicMotes[i].frame;
            } else {
                level = 8;
            }
            tile->r0 = level * 16;
            tile->g0 = level * 16;
            tile->b0 = level * 16;
            AddPrim(&g_cDb->ot[depth >> 2], tile);
            g_MagicPrimBuffer = tile + 1;
        }
    }
}

void MagicUpdateMotes(void) {
    MagicBreathEffect* effect = CURRENT_EFFECT;
    MagicMote* mote;
    s16 count;
    s16 i;

    MagicDrawMotes(effect);
    if (!g_BattlePaused) {
        if (effect->turn != 0) {
            effect->turn += 8;
        }
        if (effect->frame >= 1 && effect->frame < 20) {
            for (i = 0; i < 8; i++) {
                mote = MagicAddMote();
                if (mote != NULL) {
                    mote->radius = rand() % 512;
                    mote->angle = rand() & 0xFFF;
                }
            }
        }
        for (count = i = 0; i < MOTE_COUNT; i++) {
            if (g_MagicMotes[i].used != 0) {
                g_MagicMotes[i].angle -= 0x80;
                count++;
                if (++g_MagicMotes[i].frame == MOTE_FRAMES) {
                    g_MagicMotes[i].used = 0;
                }
            }
        }
        if (++effect->frame > 20 && count == 0) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawTube(void) {
    MagicBreathEffect* effect = CURRENT_EFFECT;
    MATRIX matrix;
    MATRIX view;

    effect->velocity.vx = -effect->frame << 7;
    RotMatrixYXZ(&effect->velocity, &matrix);
    g_MagicTubeScale.vy = effect->length;
    g_MagicTubeScale.vx = g_MagicTubeScale.vz = 0x1A00;
    ScaleMatrix(&matrix, &g_MagicTubeScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicTube.color = g_MagicTubeShade * 16;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicTube, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < 8) {
            g_MagicTubeShade++;
        }
        if (effect->frame >= 26) {
            g_MagicTubeShade--;
        }
        if (++effect->frame == 33) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawRing(void) {
    MATRIX view;
    VECTOR scale;
    MATRIX matrix = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
    MagicBreathEffect* effect = CURRENT_EFFECT;

    scale.vx = scale.vy = scale.vz = effect->frame * 480;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicRing.color = g_MagicRingShade * 0x200;
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy += 40;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vz += effect->velocity.vz;
        if (effect->frame >= 13) {
            g_MagicRingShade++;
        }
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdatePath(void) {
    MagicBreathEffect* effect = CURRENT_EFFECT;
    MagicBreathEffect* child;
    SVECTOR delta;
    s16 distance;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        g_MagicBreathAngle = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateMotes)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->velocity.vx = (effect->velocity.vx - effect->pos.vx) / 20;
        child->velocity.vy = 0;
        child->velocity.vz = (effect->velocity.vz - effect->pos.vz) / 20;
        child->angle = g_MagicBreathAngle;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawTube)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->velocity.vz = 0x400;
        child->velocity.vy = g_MagicBreathAngle - 0x400;
        delta.vx = effect->velocity.vx - effect->pos.vx;
        delta.vz = effect->velocity.vz - effect->pos.vz;
        distance = SquareRoot0(delta.vx * delta.vx + delta.vz * delta.vz);
        child->turn = child->length = distance * 0x1500 / 2800;
    }
    if (effect->frame == 20) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->velocity.vx = (u32)(rsin((s16)g_MagicBreathAngle + 0x800) * 15) >> 11;
        child->velocity.vz = (u32)(rcos((s16)g_MagicBreathAngle + 0x800) * 15) >> 11;
        child->pos.vx = effect->velocity.vx - child->velocity.vx * 10;
        child->pos.vy = effect->velocity.vy + 400;
        child->pos.vz = effect->velocity.vz - child->velocity.vz * 10;
    }
    if (effect->frame == 40) {
        BattleQueueTargetImpact(effect->target);
        BattlePlaySoundAtActor(0x95, effect->target, 0x40);
    }
    if (effect->frame >= 37 && effect->frame < 44) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            child->pos.vx += rand() % 1000 - 500;
            child->pos.vy += rand() % 1000 - 500;
            child->pos.vz += rand() % 1000 - 500;
        }
    }
    if (++effect->frame == 50) {
        effect->startFrame = EFFECT_DONE;
    }
}
