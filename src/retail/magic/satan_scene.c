//! PSYQ=3.3 CC1=2.6.3
#include "satan.h"
#include "satan_grid.h"

#define RISE_FRAMES 16
#define OPEN_FRAMES 16
#define RISE_SPEED 219
#define FULL_HEIGHT 3510  // about RISE_FRAMES * RISE_SPEED
#define GROUND_FRONT 3416 // from the middle, like GRID_LEFT and GRID_BACK

// What the ground does, one after the other. On the caster alone it breaks up right after the glow.
enum { GROUND_RISE, GROUND_GLOW, GROUND_OPEN, GROUND_SPIRITS, GROUND_BREAK, GROUND_GONE, GROUND_END };

extern SatanEffect g_BattleEffectSlots[];
extern SatanEffect g_BattleDetachedSlots[];
extern SVECTOR g_MagicModelPos[NUM_BATTLE_ACTOR];
extern u8 g_MagicModelFlags[NUM_BATTLE_ACTOR];
extern SVECTOR g_MagicTerrainRest[TERRAIN_VERTICES];
extern SVECTOR g_MagicTerrainBent[TERRAIN_VERTICES];
extern SVECTOR g_MagicTerrainDiff[TERRAIN_VERTICES];
extern RECT g_MagicGroundRect;
extern s16 g_MagicCameraScript[];

s16 MagicVerticalDistance(SVECTOR* point, SVECTOR* origin, VECTOR* normal);
void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);
void MagicCopyTerrainVerts(SVECTOR* src);
void MagicDiffTerrainVerts(SVECTOR* a, SVECTOR* b, SVECTOR* out);
void MagicInitSatanSpirits(void);
void MagicInitSatanQueues(void);
void gteMIMefunc(SVECTOR* vertices, SVECTOR* diff, s32 count, s32 weight);

// Stands the models on the face that rises out of the ground; "scale" is the scale of its height.
void MagicPlaceModels(GroundWork* work, s32 scale) {
    s32 left;
    s32 right;
    s32 back;
    s32 front;
    s32 i;
    s32 lift;
    BattleModelSub* root;
    SVECTOR* pos;

    work->model = (s32*)g_MagicTerrainModel;
    work->flags = g_MagicSceneFlipped;
    if (g_MagicSceneFlipped) {
        left = g_MagicGroundMatrix.t[0] - GRID_LEFT;
        right = g_MagicGroundMatrix.t[0] + GRID_LEFT;
        back = g_MagicGroundMatrix.t[2] - GROUND_FRONT;
        front = g_MagicGroundMatrix.t[2] + GRID_BACK;
    } else {
        left = g_MagicGroundMatrix.t[0] - GRID_LEFT;
        right = g_MagicGroundMatrix.t[0] + GRID_LEFT;
        back = g_MagicGroundMatrix.t[2] - GRID_BACK;
        front = g_MagicGroundMatrix.t[2] + GROUND_FRONT;
    }
    g_BattleSennkokuCandidateMask = g_BattleSennkokuTargetMask = 0;
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        // The root has the layout of a BattleModelSub. Reached as rootTrans of the BattleModel, it gives other code.
        root = (BattleModelSub*)&g_BattleModels[i].stageMatrix;
        pos = &root->trans;
        if (root->trans.vx >= left && root->trans.vx <= right && root->trans.vz >= back && root->trans.vz <= front) {
            MagicFindGround(work, pos);
            if (work->found) {
                work->point.vy = g_MagicModelPos[i].vy;
                lift = (MagicVerticalDistance(&work->point, &work->corner, &work->normal) * scale) >> 12;
                g_BattleModels[i].rootTrans.vy = g_MagicModelPos[i].vy - lift;
                if (lift) {
                    g_BattleModels[i].specialFlags |= BATTLE_MODEL_NO_SHADOW;
                } else if (!(g_MagicModelFlags[i] & BATTLE_MODEL_NO_SHADOW)) {
                    g_BattleModels[i].specialFlags &= ~BATTLE_MODEL_NO_SHADOW;
                }
            }
        }
    }
}

#define PLAY_SOUND(sound) BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargetMask), sound)

// The ground under the targets rises as a huge face: its eyes flash, its mouth opens and lets out the spirits, and
// it breaks into shards while the models on it come down again.
void MagicUpdateGround(void) {
    SVECTOR rotation; // unused: left over, MagicRenderGround in satan_spirits.c turns the ground by it
    MATRIX m;
    VECTOR scale;
    SatanEffect* effect = &g_BattleDetachedSlots[g_BattleDetachedCursor];
    GroundWork* work = (GroundWork*)0x1F800000;
    SatanEffect* added;
    s32 height;
    s32 modelHeight;
    s32 depth;
    s32 weight;

    switch (effect->phase) {
    case GROUND_RISE:
        height = effect->timer * RISE_SPEED;
        modelHeight = (effect->timer + 1) * RISE_SPEED;
        depth = effect->timer << 8;
        if (!g_BattlePaused) {
            if (effect->timer == 0) {
                PLAY_SOUND(332);
            }
            if (effect->timer < RISE_FRAMES) {
                break;
            }
            effect->phase = GROUND_GLOW;
            effect->timer = 0;
        } else {
            break;
        }
        // fallthrough
    case GROUND_GLOW:
        height = modelHeight = FULL_HEIGHT;
        depth = 0x1000;
        if (!g_BattlePaused) {
            if (effect->timer == 4) {
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlows)];
                added->scale = 0;
                added->path = 3657;
                PLAY_SOUND(393);
            }
            if (effect->timer == 21) {
                g_MagicFlags |= SCENE_FLASHED | SCENE_FIRST_PART;
                effect->timer += 1;
            }
            if (effect->timer >= 32) {
                if (g_MagicFlags & SCENE_ON_CASTER) {
                    effect->phase = GROUND_BREAK;
                } else {
                    effect->phase = GROUND_OPEN;
                }
                effect->timer = 0;
            }
        }
        break;
    case GROUND_OPEN:
        height = modelHeight = FULL_HEIGHT;
        depth = 0x1000;
        if (!g_BattlePaused) {
            if (effect->timer == 1) {
                PLAY_SOUND(331);
            }
            weight = effect->timer << 8;
            MagicCopyTerrainVerts(g_MagicTerrainRest);
            gteMIMefunc(g_MagicTerrainVerts, g_MagicTerrainDiff, TERRAIN_VERTICES, weight);
            if (effect->timer < OPEN_FRAMES) {
                break;
            }
            effect->phase = GROUND_SPIRITS;
            effect->timer = 0;
        } else {
            break;
        }
        // fallthrough
    case GROUND_SPIRITS:
        height = modelHeight = FULL_HEIGHT;
        depth = 0x1000;
        if (!g_BattlePaused) {
            if (effect->timer == 0) {
                PLAY_SOUND(421);
            }
            if (effect->timer == 6) {
                BattleEffectRegister(MagicThrowSpirits);
            }
            if (effect->timer >= 70) {
                effect->phase = GROUND_BREAK;
                effect->timer = 0;
            }
        }
        break;
    case GROUND_BREAK:
        height = FULL_HEIGHT;
        modelHeight = height - (effect->timer + 1) * 109;
        if (modelHeight < 0) {
            modelHeight = 0;
        }
        if (!g_BattlePaused) {
            if (effect->timer == 1) {
                PLAY_SOUND(338);
            }
            if (effect->timer >= 33) {
                effect->phase = GROUND_GONE;
                effect->timer = 0;
            }
        }
        break;
    case GROUND_GONE:
        height = modelHeight = depth = 0;
        if (g_BattlePaused) {
            break;
        }
        if (effect->timer < 2) {
            break;
        }
        effect->phase = GROUND_END;
        effect->timer = 0;
        // fallthrough
    case GROUND_END:
        height = modelHeight = depth = 0;
        effect->state = EFFECT_DONE;
        g_MagicFlags |= SCENE_ENDING;
        break;
    }
    m = g_MagicGroundMatrix;
    scale.vx = scale.vz = 0x1000;
    scale.vy = height;
    ScaleMatrix(&m, &scale);
    work->model = (s32*)g_MagicTerrainModel;
    work->otLen = 12;
    work->ot = (u_long*)g_cDb->ot;
    work->prim = g_MagicPrim;
    if (effect->phase < GROUND_BREAK) {
        CompMatrix(&g_BattleWorldView.m, &m, &m);
        SetRotMatrix(&m);
        SetTransMatrix(&m);
        work->flags = GROUND_FADE_TO_GREY;
        work->grey = 0x80808080;
        g_MagicPrim = MagicAddGround(work, depth);
    } else {
        CompMatrix(&g_BattleWorldView.m, &m, &work->view);
        SetFarColor(0, 0, 0);
        g_MagicPrim = MagicAddShards(work, effect->timer + 4);
    }
    MagicPlaceModels(work, modelHeight);
    if (!(g_MagicFlags & SCENE_FLASHED) && !g_BattlePaused) {
        effect->frame++;
        effect->timer++;
    }
}

// Runs the scene from the darkening of the stage to its end.
void MagicUpdateSatan(void) {
    SatanEffect* effect;
    SatanEffect* ground;
    s32 fade;
    s32 i;

    if (g_MagicFlags & SCENE_FLASHED) {
        return;
    }
    if (g_BattlePaused) {
        return;
    }
    effect = &g_BattleDetachedSlots[g_BattleDetachedCursor];
    switch (effect->phase) {
    case 0:
        if (effect->frame < 15) {
            break;
        }
        effect->phase = 1;
        // fallthrough
    case 1:
        ground = &g_BattleDetachedSlots[BattleDetachedRegister(MagicUpdateGround)];
        ground->center = effect->center;
        ground->phase = ground->timer = 0;
        effect->phase = 2;
        break;
    case 2:
        break;
    }
    if (g_MagicFlags & SCENE_ENDING) {
        g_MagicFlags &= ~SCENE_ENDING;
        effect->timer = effect->frame;
    }
    if (effect->frame < 16) {
        fade = 0;
    } else if (effect->frame >= 16 && effect->frame < 32) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        fade = (effect->frame - 16) << 7;
    } else {
        if (effect->frame < effect->timer) {
            fade = 0x800;
        } else {
            fade = 0x800 - ((effect->frame - effect->timer) << 8);
        }
    }
    if (effect->frame == 41) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargetMask) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame == 97 && !(g_MagicFlags & SCENE_ON_CASTER)) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargetMask) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= effect->timer + 8) {
        if (!(g_MagicFlags & SCENE_ON_CASTER)) {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                g_BattleModels[i].rootTrans.vy = g_MagicModelPos[i].vy;
                if (!(g_MagicModelFlags[i] & BATTLE_MODEL_NO_SHADOW)) {
                    g_BattleModels[i].specialFlags &= ~BATTLE_MODEL_NO_SHADOW;
                }
            }
        }
        fade = 0;
        effect->state = EFFECT_DONE;
        g_BattleMenuLocked = 0;
        g_MagicFlags |= SCENE_DONE | SCENE_SECOND_PART | SCENE_FIRST_PART;
    }
    SET_STAGE_FADE(fade);
    effect->frame++;
}

void MagicInitSatanScene(void) {
    SVECTOR rotation;
    SatanEffect* effect;
    GroundWork* work;
    s32 angle;
    s32 i;

    g_BattleEffectSlots[g_BattleEffectCursor].state = EFFECT_DONE;
    effect = &g_BattleDetachedSlots[BattleDetachedRegister(MagicUpdateSatan)];
    BattleEntityGetCenter(g_MagicTargetMask, &effect->center);
    effect->center.vy = 0;
    effect->phase = 0;
    effect->timer = 362;
    i = g_BattleModels[g_MagicCasterIndex].rootRot.vy; // not a counter here; gives the register of the original
    if (i >= 0x400 && i < 0xC00) {
        g_MagicSceneFlipped = 0;
    } else {
        g_MagicSceneFlipped = 1;
    }
    angle = g_MagicSceneFlipped << 11;
    rotation.vx = 0;
    rotation.vy = angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &g_MagicGroundMatrix);
    g_MagicGroundMatrix.t[0] = effect->center.vx;
    g_MagicGroundMatrix.t[1] = 0;
    g_MagicGroundMatrix.t[2] = effect->center.vz;
    MagicRenderGround(&g_MagicGroundRect);
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        g_MagicModelPos[i] = g_BattleModels[i].rootTrans;
        g_MagicModelFlags[i] = g_BattleModels[i].specialFlags;
    }
    work = (GroundWork*)0x1F800000;
    work->model = (s32*)g_MagicTerrainModel;
    MagicSortGround(work);
    MagicDiffTerrainVerts((SVECTOR*)(g_MagicTerrainModel + 4), g_MagicTerrainBent, g_MagicTerrainDiff);
    MagicInitSatanSpirits();
    MagicInitSatanQueues();
    work->ot = (u_long*)g_MagicTerrainBent;
    MagicBreakGround(work);
    MagicSpawnCamera(g_MagicCameraScript, &g_MagicGroundMatrix, g_MagicCasterIndex);
}
