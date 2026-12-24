#ifndef MAGIC_PRIVATE_H
#define MAGIC_PRIVATE_H

#include <libetc.h>
#include "battle/battle.h"

// Shared by the magic overlays only; battle.h stays the public interface.

// Every effect lays out its own 0x20-byte g_BattleEffectSlots entry; only the
// first two fields are common. StartFrame is free for the effect to use (a
// delay, a sprite index) until it becomes EFFECT_DONE, which frees the slot.
// AnimationFrame counts the frames the effect has run.
#define EFFECT_DONE -1

// What BattleEventQueuePush returns for BATTLE_EVENT_EFFECT_MODEL_START: where
// to put the effect's own model.
typedef struct {
    s16 pad0[2];
    SVECTOR Pos;
} EffectModelStartEvent;

// A model whose faces are drawn apart from each other.
typedef struct {
    ModelRenderDesc base; // color is always a grey level
    SVECTOR* faceOffsets; // added to the vertices, one per face
} MovedModelRenderDesc;

void BattlePlaySoundCentered(u16 soundId);
// Draws one part of a battle model. fade is the depth cue factor (0: none),
// clut is added to the CLUT of every textured face. Without a flag the fade
// acts on the shaded faces only; MODEL_NO_DEPTH_CUE, contrary to its name, makes
// it act on the textured ones too. The numbers of triangles read and drawn (two
// for a quad) are added to *faceCount and *drawnCount unless faceCount is NULL.
void* BattleModelAddPrims(void* model, u_long** ot, s32 otLen, void* prim, s32 flags, s32 fade, s32 clut,
                          s32* faceCount, s32* drawnCount);
void* BattleModelAddPrimsMoved(MovedModelRenderDesc* desc, u_long** ot, s32 otLen, void* prim);
// Types 0 to 5 play a sprite animation on the root bone of a model, 6 a burst
// of sprites on random bones that ignores the scale.
void BattleSpawnHitSprite(s32 actor, s32 type, s32 scale);
// Takes a matrix out of view space: out = inverse of view * m.
void BattleComputeRelativeMatrix(MATRIX* view, MATRIX* m, MATRIX* out);
MATRIX* BattleSetMatrixPosition(SVECTOR* pos, s32 depthBias, MATRIX* m);
void BattleAddDrawModePrim(u_long* ot, u16 tpage);
void BattleFixedPointRampReconfigure(s32 frames);
void BattleFixedPointRampInit(s32 frames);

// Number of frames of a SpriteAnim that is kept as an array of words. With
// ((SpriteAnim*)(anim))->frameCount the code does not match.
#define FRAME_COUNT(anim) (*(s32*)&(anim)[1])

// A model is an array of words: the size of its vertices in bytes, the vertices, then the faces
#define MODEL_VERTICES(model) ((SVECTOR*)((model) + 1))

// Palettes that the overlays load, one per line
#define MAGIC_CLUT(n) getClut(128, 480 + (n))

#endif
