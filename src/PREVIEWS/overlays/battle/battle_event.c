//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_private.h"
#include <libetc.h>

#define LONG_AT(shorts) (*(s32*)(shorts))

s32 g_BattleEventWriteIndex = 0;
s32 g_BattleEventReadIndex = 0;
BattleScreenRampSlot* g_BattleScreenRamp = 0;
BattleStageRampSlot* g_BattleStageRamp = 0;
s32 g_BattleTrailHistoryIndex = 0;
s32 g_BattleEventTypes[16];
BattleEvent g_BattleEventArgs[16];
BattleTrailEdge g_BattleTrailHistory[2];

// Adds an event and returns its arguments to fill in.
BattleEvent* BattleEventQueuePush(s32 type) {
    s32 index = g_BattleEventWriteIndex;
    s32 next = (index + 1) & 0xF;

    g_BattleEventTypes[index] = type;
    g_BattleEventWriteIndex = next;
    return &g_BattleEventArgs[index];
}

// Returns the type of the next event, 0 when there is none.
s32 BattleEventQueuePop(BattleEvent** args) {
    s32 type;

    if (g_BattleEventWriteIndex == g_BattleEventReadIndex) {
        *args = &g_BattleEventArgs[(g_BattleEventWriteIndex - 1) & 0xF];
        return 0;
    }
    type = g_BattleEventTypes[g_BattleEventReadIndex];
    *args = &g_BattleEventArgs[g_BattleEventReadIndex];
    g_BattleEventReadIndex = (g_BattleEventReadIndex + 1) & 0xF;
    return type;
}

void BattleFixedPointRampTick(void) {
    BattleScreenRampSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor].screenRamp;
    s32 level;
    u8 grey;

    if (g_BattlePaused == 0) {
        if (slot->step != 0) {
            level = slot->level + slot->step;
            slot->level = level;
            if (level <= 0) {
                slot->id = -1;
                g_BattleScreenRamp = NULL;
                return;
            }
            if (level > 0xFFFF) {
                slot->level = 0xFFFF;
                slot->step = 0;
            }
        }
    }
    grey = ((u8*)&slot->level)[1];
    g_BattlePrim = BattleAddScreenFlash(grey, grey, grey);
}

// Darkens or brightens the screen over `frames` frames.
void BattleFixedPointRampInit(s32 frames) {
    if (g_BattleScreenRamp == NULL) {
        g_BattleScreenRamp = &g_BattleEffectSlots[BattleEffectRegister(BattleFixedPointRampTick)].screenRamp;
    }
    g_BattleScreenRamp->level = 0;
    g_BattleScreenRamp->step = 0x10000 / frames;
}

// Brings the screen back to normal over `frames` frames.
void BattleFixedPointRampReconfigure(s32 frames) {
    if (g_BattleScreenRamp != NULL) {
        g_BattleScreenRamp->step = -g_BattleScreenRamp->level / frames;
    }
}

static void BattleFixedPointRampUpdate(void) {
    BattleStageRampSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor].stageRamp;
    s32 level;
    s32 framesLeft;

    if (g_BattlePaused == 0) {
        level = LONG_AT(slot->level) + LONG_AT(slot->step);
        LONG_AT(slot->level) = level;
        g_BattleStageFade = level >> 16;
        framesLeft = LONG_AT(slot->framesLeft) - 1;
        LONG_AT(slot->framesLeft) = framesLeft;
        if (framesLeft == 0) {
            g_BattleStageRamp = NULL;
            slot->id = -1;
        }
    }
}

// Fades the stage to `target` over `frames` frames.
void BattleFixedPointRampUpdateInit(s32 target, s32 frames) {
    BattleStageRampSlot* slot;
    s32 level;

    if (g_BattleStageRamp == NULL) {
        slot = &g_BattleEffectSlots[BattleEffectRegister(BattleFixedPointRampUpdate)].stageRamp;
        level = g_BattleStageFade << 16;
        g_BattleStageRamp = slot;
        LONG_AT(slot->framesLeft) = frames;
        LONG_AT(slot->level) = level;
        LONG_AT(slot->step) = ((target << 16) - level) / frames;
    }
}

// Runs the callback of a magic animation for its next target, every FrameStep frames.
void BattleAnimationUpdate(void) {
    MagicAnimationData* slot = &g_BattleEffectSlots[g_BattleEffectCursor].magicAnimation;
    s16 target;

    if (g_BattlePaused != 0) {
        return;
    }
    if (slot->FrameCounter == 0) {
        do {
            target = slot->TargetCursor;
            while (((slot->TargetMask >> target) & 1) == 0) {
                target = target + 1;
                slot->TargetCursor = target;
            }
            slot->Callback(slot->TargetCursor, slot->CallbackArg);
            slot->TargetCursor = (u16)slot->TargetCursor + 1;
            if (slot->TargetMask < (1 << slot->TargetCursor)) {
                slot->TargetCursor = -1;
                return;
            }
        } while (slot->FrameStep == 0); // 0 fans out to every target at once
    }
    slot->FrameCounter = (u16)slot->FrameCounter + 1;
    if (slot->FrameCounter >= slot->FrameStep) {
        slot->FrameCounter = 0;
    }
}

void MagicAnimationRegister(s32 targetMask, s32 callbackArg, s32 frameStep, void (*func)(s32, s32)) {
    MagicAnimationData* slot = &g_BattleEffectSlots[BattleEffectRegister(BattleAnimationUpdate)].magicAnimation;
    slot->TargetCursor = 0;
    slot->TargetMask = targetMask;
    slot->CallbackArg = callbackArg;
    slot->FrameStep = frameStep;
    slot->Callback = func;
}

static s32 BattleCountSetBits(s32 mask) {
    s32 count;
    s32 i;

    count = 0;
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((mask >> i) & 1) {
            count++;
        }
    }
    return count;
}

SVECTOR* BattleEntityGetCenter(s32 targetMask, SVECTOR* center) {
    s32 minX = 32767;
    s32 minZ = 32767;
    s32 maxX = -32768;
    s32 maxZ = -32768;
    s32 i;
    BattleModelSub* root;

    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        root = (BattleModelSub*)&g_BattleModels[i].stageMatrix;
        if ((targetMask >> i) & 1) {
            if (root->trans.vx < minX) {
                minX = root->trans.vx;
            }
            if (root->trans.vx > maxX) {
                maxX = root->trans.vx;
            }
            if (root->trans.vz < minZ) {
                minZ = root->trans.vz;
            }
            if (root->trans.vz > maxZ) {
                maxZ = root->trans.vz;
            }
        }
    }
    center->vx = (minX + maxX) / 2;
    center->vz = (minZ + maxZ) / 2;
    center->vy = 0;
    return center;
}

s32 BattleGetTargetRadius(s32 target) {
    return (g_BattleModels[target].collisionRadius * 0x10) * g_BattleModels[target].scale >> 0xC;
}

// Sends a sound command with up to five parameters; the command decides how many are copied.
void BattleAkaoCommand(s32 cmdId, ...) {
    void** args = (void**)&cmdId;
    u32* dst = (u32*)cmdId;
    u32* src;
    s32 cmd = *(u16*)args;
    s32 count;
    s32 nExtra;

    g_AkaoCmd.opcode = cmd;
    switch (cmd & 0xFFFF) {
    case AKAO_PLAY_TWO_SOUNDS:
        nExtra = 3;
        break;
    case AKAO_PLAY_THREE_SOUNDS:
        nExtra = 4;
        break;
    case AKAO_PLAY_FOUR_SOUNDS:
        nExtra = 5;
        break;
    default:
        nExtra = 2;
        break;
    }
    count = 1;
    if (count <= nExtra) {
        dst = (u32*)g_AkaoCmd.params;
        src = (u32*)args + 1;
        for (; count <= nExtra; count++) {
            *dst++ = *src++;
        }
    }
    AkaoExec();
}

// Stereo position, 0 to 127, of a point on the screen.
s32 BattlePositionToStereoPan(SVECTOR* pos) {
    s16 sxy[2];
    s32 depth;
    s32 flag;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTransPers(pos, (int*)sxy, &depth, &flag);
    if (sxy[0] < 0) {
        sxy[0] = 0;
    } else if (sxy[0] >= BATTLE_SCREEN_WIDTH) {
        sxy[0] = BATTLE_SCREEN_WIDTH - 1;
    }
    return (sxy[0] * 128) / BATTLE_SCREEN_WIDTH;
}

s32 BattleEntityGetStereoPan(s32 targetMask) {
    SVECTOR center;

    BattleEntityGetCenter(targetMask, &center);
    return BattlePositionToStereoPan(&center);
}

void BattleQueueTargetImpact(u32 target) {
    s32 isReflected;
    BattleEvent* event;

    isReflected = (g_BattleReflectTargetMask >> target) & 1;
    if (isReflected) {
        event = BattleEventQueuePush(BATTLE_EVENT_TARGET_REFLECT);
    } else {
        event = BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT);
    }
    event->target = target;
}

void BattleTargetImpactTick(void) {
    BattleTargetEventSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor].targetEvent;

    if (g_BattlePaused == 0) {
        if (slot->frame >= slot->delay && (slot->frame - slot->delay) % slot->interval == 0) {
            while (!((slot->targetMask >> slot->cursor) & 1)) {
                slot->cursor++;
            }
            BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT)->target = slot->cursor;
            slot->targetMask &= ~(1 << slot->cursor);
            if (slot->targetMask == 0) {
                slot->cursor = -1;
            }
        }
        slot->frame++;
    }
}

void BattleSpawnActorRampEffect(targetMask, delay, interval)
s32 targetMask;
s16 delay;
s16 interval;
{
    BattleTargetEventSlot* slot = &g_BattleEffectSlots[BattleEffectRegister(BattleTargetImpactTick)].targetEvent;
    slot->cursor = 0;
    slot->targetMask = targetMask;
    slot->interval = interval;
    slot->delay = delay;
}

void BattleTargetSequenceTick(void) {
    BattleEvent* event;
    s32 target;
    BattleTargetEventSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor].targetEvent;

    if (g_BattlePaused == 0) {
        if (slot->frame >= slot->delay && (slot->frame - slot->delay) % slot->interval == 0) {
            target = g_BattleTargetSlots[slot->cursor];
            if (target == 0xFF) {
                slot->cursor = -1;
            } else {
                event = BattleEventQueuePush(BATTLE_EVENT_TARGET_SEQUENCE);
                event->target = target;
                event->u.hit = slot->cursor;
                slot->cursor++;
                if (g_BattleTargetSlots[slot->cursor] == 0xFF) {
                    slot->cursor = -1;
                }
            }
        }
        slot->frame++;
    }
}

void BattleSpawnGlobalRampEffect(delay, interval)
s16 delay;
s16 interval;
{
    BattleTargetEventSlot* slot;

    slot = &g_BattleEffectSlots[BattleEffectRegister(BattleTargetSequenceTick)].targetEvent;
    slot->cursor = 0;
    slot->interval = interval;
    slot->delay = delay;
}

// Divides red, green and blue of a packed colour separately.
static s32 BattleDivideColorChannels(s32 color, s32 divisor) {
    return (((color & 0xFF0000) / divisor) & 0xFF0000) | (((color & 0xFF00) / divisor) & 0xFF00) |
           (((color & 0xFF) / divisor) & 0xFF);
}

// Draws one piece of a trail, then fades it out and shrinks it towards the tip.
void BattleTrailTick(void) {
    s32 depth;
    s32 flag;
    BattleTrailSlot* slot;
    BattleTrailSlot* next;
    POLY_G4* quad;
    s32 otz;
    s32 color;

    slot = &g_BattleDetachedSlots[g_BattleDetachedCursor].trail;
    next = slot->next;
    if (next != NULL) {
        quad = g_BattlePrim;
        SetRotMatrix(&g_BattleWorldView.m);
        SetTransMatrix(&g_BattleWorldView.m);
        otz = RotAverage4(&slot->base, &slot->tip, &next->base, &next->tip, (long*)&quad->x0, (long*)&quad->x1,
                          (long*)&quad->x2, (long*)&quad->x3, &depth, &flag);
        if (!(flag & 0x60000)) {
            quad->tag = 0x08000000;
            *(s32*)&quad->r0 = *(s32*)&quad->r1 = slot->color;
            *(s32*)&quad->r2 = *(s32*)&quad->r3 = next->color;
            AddPrim(&g_cDb->ot[otz >> 2], quad);
            g_BattlePrim = quad + 1;
        }
    }
    if (g_BattlePaused == 0) {
        if (!(slot->color & 0xFFFFFF)) {
            slot->id = -1;
        }
        color = slot->color & 0xFFFFFF;
        color -= slot->colorStep;
        if (color < 0) {
            color = 0;
        }
        slot->color = color | (TRAIL_PRIM_CODE << 24);
        slot->base.vx += (slot->tip.vx - slot->base.vx) >> 3;
        slot->base.vy += (slot->tip.vy - slot->base.vy) >> 3;
        slot->base.vz += (slot->tip.vz - slot->base.vz) >> 3;
    }
}

// Adds the new edge of a trail each frame, and a piece in between that rounds the curve off.
void BattleBlinkEffectTick(void) {
    s32 flag;
    VECTOR* view = (VECTOR*)getScratchAddr(8);
    SVECTOR* edge = (SVECTOR*)getScratchAddr(12); // base and tip
    BattleBlinkSlot* slot = &g_BattleDetachedSlots[g_BattleDetachedCursor].blink;
    BattleTrailSlot* trail;

    if (g_BattlePaused == 0) {
        BattleComputeRelativeMatrix(&g_BattleWorldView.m, slot->matrix, (MATRIX*)getScratchAddr(0));
        SetRotMatrix((MATRIX*)getScratchAddr(0));
        SetTransMatrix((MATRIX*)getScratchAddr(0));
        edge[1].vx = 0;
        edge[1].vy = 0;
        edge[0].vx = ((MATRIX*)getScratchAddr(0))->t[0];
        edge[0].vy = ((MATRIX*)getScratchAddr(0))->t[1];
        edge[0].vz = ((MATRIX*)getScratchAddr(0))->t[2];
        edge[1].vz = slot->length;
        RotTrans(&edge[1], view, &flag);
        edge[1].vx = view->vx;
        edge[1].vy = view->vy;
        edge[1].vz = view->vz;
        if (slot->id == 0 && slot->frame >= 2) {
            trail = &g_BattleDetachedSlots[BattleDetachedRegister(BattleTrailTick)].trail;
            trail->base.vx = (edge[0].vx - g_BattleTrailHistory[g_BattleTrailHistoryIndex].base.vx) / 4 +
                             g_BattleTrailHistory[g_BattleTrailHistoryIndex ^ 1].base.vx;
            trail->base.vy = (edge[0].vy - g_BattleTrailHistory[g_BattleTrailHistoryIndex].base.vy) / 4 +
                             g_BattleTrailHistory[g_BattleTrailHistoryIndex ^ 1].base.vy;
            trail->base.vz = (edge[0].vz - g_BattleTrailHistory[g_BattleTrailHistoryIndex].base.vz) / 4 +
                             g_BattleTrailHistory[g_BattleTrailHistoryIndex ^ 1].base.vz;
            trail->tip.vx = (edge[1].vx - g_BattleTrailHistory[g_BattleTrailHistoryIndex].tip.vx) / 4 +
                            g_BattleTrailHistory[g_BattleTrailHistoryIndex ^ 1].tip.vx;
            trail->tip.vy = (edge[1].vy - g_BattleTrailHistory[g_BattleTrailHistoryIndex].tip.vy) / 4 +
                            g_BattleTrailHistory[g_BattleTrailHistoryIndex ^ 1].tip.vy;
            trail->tip.vz = (edge[1].vz - g_BattleTrailHistory[g_BattleTrailHistoryIndex].tip.vz) / 4 +
                            g_BattleTrailHistory[g_BattleTrailHistoryIndex ^ 1].tip.vz;
            trail->color = slot->color;
            trail->colorStep = slot->colorStep;
            trail->next = NULL;
            if (slot->last != NULL) {
                slot->last->next = trail;
            }
            slot->last = trail;
        }
        trail = &g_BattleDetachedSlots[BattleDetachedRegister(BattleTrailTick)].trail;
        trail->base = edge[0];
        trail->tip = edge[1];
        g_BattleTrailHistory[g_BattleTrailHistoryIndex].base = edge[0];
        g_BattleTrailHistory[g_BattleTrailHistoryIndex].tip = edge[1];
        trail->color = slot->color;
        trail->colorStep = slot->colorStep;
        trail->next = NULL;
        g_BattleTrailHistoryIndex ^= 1;
        if (slot->last != NULL) {
            slot->last->next = trail;
        }
        slot->last = trail;
        slot->frame++;
        if (slot->frame >= slot->duration) {
            slot->id = -1;
        }
    }
}

// The top byte of `color` turns the rounding off.
void BattleSpawnBlinkEffect(bone, length, color, fadeFrames, duration)
BattleModelSub* bone;
s16 length;
u32 color;
s32 fadeFrames;
s32 duration;
{
    BattleBlinkSlot* slot = &g_BattleDetachedSlots[BattleDetachedRegister(BattleBlinkEffectTick)].blink;

    slot->id = color >> 24;
    slot->matrix = &bone->m;
    slot->length = -length;
    slot->last = NULL;
    slot->color = (color & 0xFFFFFF) | (TRAIL_PRIM_CODE << 24);
    slot->colorStep = BattleDivideColorChannels(color, fadeFrames);
    slot->duration = duration;
}
