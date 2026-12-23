//! PSYQ=3.3 CC1=2.6.3
#include "s_beam.h"

#define LOCK_FRAMES 65
#define SCREEN_W 320
#define SCREEN_H 166
#define CLIPPED 0x60000 // flag of the GTE: outside of the screen

// The sight that locks on to a target.
typedef struct {
    s16 state; // frame of its start, or the next target
    s16 frame;
    SVECTOR pos;
    SVECTOR to; // or the way the numbers come in from
    s16 pad14[6];
} SBeamLockEffect;

extern SBeamLockEffect g_BattleEffectSlots[];
extern ModelRenderDesc g_MagicCornerModel;
extern MATRIX g_MagicCornerMat;
extern SpriteRenderDesc g_MagicNumberDesc;
extern MATRIX g_MagicNumberMat;
extern SVECTOR g_MagicSightStart; // in front of the camera
extern TILE g_MagicDarkTiles[2];

// Two lines that cross at the target and become shorter.
void MagicDrawCrosshair(void) {
    SBeamLockEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR* pos = (SVECTOR*)0x1F800000;
    long* depth = (long*)0x1F800008;
    long* flag = (long*)0x1F80000C;
    DVECTOR* screen = (DVECTOR*)0x1F800010;
    LINE_F2* line;
    s32 frame = slot->frame;
    s32 step;
    s32 blend;
    s32 size;
    s32 low;
    s32 high;

    if (frame < 5) {
        blend = (frame << 12) / 5;
        size = 320;
        slot->pos.vx = pos->vx = (u32)(slot->to.vx * blend + slot->pos.vx * (0x1000 - blend)) >> 12;
        slot->pos.vy = pos->vy = (u32)(slot->to.vy * blend + slot->pos.vy * (0x1000 - blend)) >> 12;
        slot->pos.vz = pos->vz = (u32)(slot->to.vz * blend + slot->pos.vz * (0x1000 - blend)) >> 12;
    } else {
        step = frame - 5;
        if (step < 5) {
            pos->vx = slot->to.vx;
            pos->vy = slot->to.vy;
            pos->vz = slot->to.vz;
            size = -(step * 304) / 5 + 320;
        } else if (slot->state + frame < LOCK_FRAMES) {
            size = 16;
            pos->vx = slot->to.vx;
            pos->vy = slot->to.vy;
            pos->vz = slot->to.vz;
        } else {
            slot->state = -1;
            return;
        }
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTransPers(pos, (long*)screen, depth, flag);
    if (!(*flag & CLIPPED)) {
        line = g_MagicPrimBuffer;
        *(s32*)line = 0x3000000;
        *(s32*)&line->r0 = 0x40FFFFFF;
        line->x0 = line->x1 = screen->vx;
        low = screen->vy - size;
        if (low < 0) {
            low = 0;
        }
        line->y0 = low;
        high = screen->vy + size;
        if (high > SCREEN_H) {
            high = SCREEN_H;
        }
        line->y1 = high;
        AddPrim(&g_cDb->otFront[1], line);
        line++;
        *(s32*)line = 0x3000000;
        *(s32*)&line->r0 = 0x40FFFFFF;
        line->y0 = line->y1 = screen->vy;
        low = screen->vx - size;
        if (low < 0) {
            low = 0;
        }
        line->x0 = low;
        high = screen->vx + size;
        if (high > SCREEN_W) {
            high = SCREEN_W;
        }
        line->x1 = high;
        AddPrim(&g_cDb->otFront[1], line);
        g_MagicPrimBuffer = line + 1;
    }
    if (!g_BattlePaused) {
        slot->frame++;
    }
}

// Four corners, each the mirrored first one, that close around the target and blink.
void MagicDrawCorners(void) {
    SBeamLockEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    long* depth = (long*)0x1F800000;
    long* flag = (long*)0x1F800004;
    DVECTOR* screen = (DVECTOR*)0x1F800008;
    long* offsetX = (long*)0x1F80000C;
    long* offsetY = (long*)0x1F800010;
    s32 frame = slot->frame;
    s32 step;
    s32 x;
    s32 y;

    if (frame < 5) {
        x = -(frame * 80) / 5 + 80;
        y = -(frame * 60) / 5 + 60;
    } else {
        step = frame - 5;
        if (step < 2) {
            x = 0;
            y = 0;
        } else {
            step = frame - 7;
            if (step < 6) {
                x = 0;
                y = 0;
                if (step & 1) {
                    if (!g_BattlePaused) {
                        slot->frame++;
                    }
                    return;
                }
            } else if (slot->state + frame < LOCK_FRAMES) {
                x = 0;
                y = 0;
            } else {
                slot->state = -1;
                return;
            }
        }
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTransPers(&slot->pos, (long*)screen, depth, flag);
    if (!(*flag & CLIPPED)) {
        ReadGeomOffset(offsetX, offsetY);
        screen->vx -= *offsetX;
        screen->vy -= *offsetY;
        g_MagicCornerMat.t[0] = (screen->vx + x) * 8;
        g_MagicCornerMat.t[1] = (screen->vy - y) * 8;
        g_MagicCornerMat.t[2] = ReadGeomScreen() * 8;
        g_MagicCornerModel.flags = 0xA0;
        SetRotMatrix(&g_MagicCornerMat);
        SetTransMatrix(&g_MagicCornerMat);
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCornerModel, &g_cDb->otFront[1], 0, g_MagicPrimBuffer);
        g_MagicCornerMat.t[0] = (screen->vx - x) * 8;
        g_MagicCornerModel.flags |= MODEL_MIRROR_X;
        SetTransMatrix(&g_MagicCornerMat);
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCornerModel, &g_cDb->otFront[1], 0, g_MagicPrimBuffer);
        g_MagicCornerMat.t[1] = (screen->vy + y) * 8;
        g_MagicCornerModel.flags |= MODEL_MIRROR_Y;
        SetRotMatrix(&g_MagicCornerMat);
        SetTransMatrix(&g_MagicCornerMat);
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCornerModel, &g_cDb->otFront[1], 0, g_MagicPrimBuffer);
        g_MagicCornerMat.t[0] = (screen->vx + x) * 8;
        g_MagicCornerModel.flags &= ~MODEL_MIRROR_X;
        SetRotMatrix(&g_MagicCornerMat);
        SetTransMatrix(&g_MagicCornerMat);
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCornerModel, &g_cDb->otFront[1], 0, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        slot->frame++;
    }
}

// Two pictures that meet at the target.
void MagicDrawNumbers(void) {
    SBeamLockEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    DVECTOR* screen = (DVECTOR*)0x1F800000;
    long* depth = (long*)0x1F800004;
    long* flag = (long*)0x1F800008;
    long* offsetX = (long*)0x1F80000C;
    long* offsetY = (long*)0x1F800010;
    s32 frame = slot->frame;
    s32 x;
    s32 y;

    if (frame < 5) {
        x = slot->to.vx + -slot->to.vx * frame / 5;
        y = slot->to.vy + -slot->to.vy * frame / 5;
        x -= (rsin((frame << 11) / 5) * 50) >> 12;
        g_MagicNumberMat.m[0][0] = g_MagicNumberMat.m[1][1] = g_MagicNumberMat.m[2][2] = -(frame << 11) / 5 + 0x1000;
    } else if (slot->state + slot->frame < LOCK_FRAMES) {
        x = 0;
        y = 0;
        g_MagicNumberMat.m[0][0] = g_MagicNumberMat.m[1][1] = g_MagicNumberMat.m[2][2] = 0x800;
    } else {
        slot->state = -1;
        return;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTransPers(&slot->pos, (long*)screen, depth, flag);
    if (!(*flag & CLIPPED)) {
        ReadGeomOffset(offsetX, offsetY);
        screen->vx -= *offsetX;
        screen->vy -= *offsetY;
        g_MagicNumberMat.t[0] = (screen->vx + x) * 8;
        g_MagicNumberMat.t[1] = (screen->vy + y) * 8;
        g_MagicNumberMat.t[2] = ReadGeomScreen() * 8;
        SetRotMatrix(&g_MagicNumberMat);
        SetTransMatrix(&g_MagicNumberMat);
        g_MagicNumberDesc.frameIndex = 0;
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicNumberDesc, &g_cDb->otFront[1], 0, g_MagicPrimBuffer);
        g_MagicNumberMat.t[0] = (screen->vx - x) * 8;
        g_MagicNumberMat.t[1] = (screen->vy - y) * 8;
        SetTransMatrix(&g_MagicNumberMat);
        g_MagicNumberDesc.frameIndex = 1;
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicNumberDesc, &g_cDb->otFront[1], 0, g_MagicPrimBuffer);
    }
    if (!g_BattlePaused) {
        slot->frame++;
    }
}

void MagicUpdateLock(void) {
    SBeamLockEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    SBeamLockEffect* child;
    MATRIX* camera;
    SVECTOR* start;

    if (!g_BattlePaused) {
        camera = (MATRIX*)0x1F800000;
        start = (SVECTOR*)0x1F800020;
        if (slot->frame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCrosshair)];
            child->state = slot->state + slot->frame;
            TransposeMatrix(&g_BattleWorldView.m, camera);
            start->vx = g_MagicSightStart.vx - g_BattleWorldView.m.t[0];
            start->vy = g_MagicSightStart.vy - g_BattleWorldView.m.t[1];
            start->vz = g_MagicSightStart.vz - g_BattleWorldView.m.t[2];
            ApplyMatrixSV(camera, start, &child->pos);
            child->to = slot->pos;
        }
        if (slot->frame == 5) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCorners)];
            child->state = slot->state + slot->frame;
            child->pos = slot->pos;
        }
        if (slot->frame == 5) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawNumbers)];
            child->state = slot->state + slot->frame;
            child->pos = slot->pos;
            child->to.vx = rand() % 40 + 80;
            child->to.vy = rand() % 30 + 60;
            slot->state = -1;
        }
        slot->frame++;
    }
}

// Darkens the picture and locks on to one target after the other.
void MagicUpdateBeamHits(void) {
    SBeamLockEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    SBeamLockEffect* child;

    BattleAddDrawModePrim(&g_cDb->otFront[2], 0x20);
    AddPrim(&g_cDb->otFront[2], &g_MagicDarkTiles[g_dbIndex]);
    BattleAddDrawModePrim(&g_cDb->otFront[2], 0x40);
    if (!g_BattlePaused) {
        if (g_MagicTargetMask >= (1 << slot->state) && (s16)(slot->frame % 5) == 0) {
            while (!((g_MagicTargetMask >> slot->state) & 1)) {
                slot->state++;
            }
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateLock)];
            child->state = slot->frame;
            BattleGetPartPosition(slot->state, g_BattleModels[slot->state].boneIndices[0], &child->pos);
            slot->state++;
        }
        if (slot->frame >= LOCK_FRAMES) {
            slot->state = -1;
        }
        slot->frame++;
    }
}
