//! PSYQ=3.3 CC1=2.6.3
#include "satan.h"
#include "satan_ground.h"

#define SCENE_FLASHED 0x40000000   // the light of the glows covers everything
#define SCENE_ON_CASTER 0x20000000 // the ground stays as it is
#define SCENE_ENDING 0x10000000

#define MODEL_OFF_GROUND 0x10

// What the ground does, one after the other.
enum { GROUND_SINK, GROUND_GLOW, GROUND_BEND, GROUND_SPIRITS, GROUND_RISE, GROUND_BREAK, GROUND_END };

// The renderer's variables with those of the search for the face under a point behind them.
typedef struct {
    GroundWork ground;
    SVECTOR point;
    SVECTOR corner;
    VECTOR normal;
    VECTOR edge1;
    VECTOR edge2;
    s32 found;
    s32 squares;
} GroundHeightWork;

extern SatanEffect g_BattleEffectSlots[];
extern SatanEffect g_BattleDetachedSlots[];
extern s16 g_BattleSennkokuCandidateMask;
extern s16 g_BattleSennkokuTargetMask;
extern SVECTOR g_MagicModelPos[SATAN_MODELS];
extern u8 g_MagicModelFlags[SATAN_MODELS];
extern SVECTOR g_MagicTerrainRest[309];
extern SVECTOR g_MagicTerrainBent[309];
extern SVECTOR g_MagicTerrainDiff[309];
extern RECT g_MagicGroundRect;
extern s16 g_MagicCameraScript[];

extern s16 MagicVerticalDistance(SVECTOR* point, SVECTOR* origin, VECTOR* normal);
extern void MagicFindGround(GroundHeightWork* work, SVECTOR* pos);
extern void MagicSatanRenderMesh(GroundWork* work);
extern void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);
extern void MagicCopyTerrainVerts(SVECTOR* src);
extern void MagicDiffTerrainVerts(SVECTOR* a, SVECTOR* b, SVECTOR* out);
extern void MagicInitSatanSpirits(void);
extern void MagicInitSatanQueues(void);
extern void gteMIMefunc(SVECTOR* vertices, SVECTOR* diff, s32 count, s32 weight);

// Stands the models on the ground, which is scaled in its height.
void MagicPlaceModels(GroundHeightWork* work, s32 scale) {
    s32 left;
    s32 right;
    s32 back;
    s32 front;
    s32 i;
    s32 depth;
    BattleModelSub* root;
    SVECTOR* pos;

    work->ground.model = (s32*)g_MagicTerrainModel;
    work->ground.flags = g_MagicSceneFlipped;
    if (g_MagicSceneFlipped) {
        left = g_MagicScene.t[0] - 2184;
        right = g_MagicScene.t[0] + 2184;
        back = g_MagicScene.t[2] - 3416;
        front = g_MagicScene.t[2] + 3696;
    } else {
        left = g_MagicScene.t[0] - 2184;
        right = g_MagicScene.t[0] + 2184;
        back = g_MagicScene.t[2] - 3696;
        front = g_MagicScene.t[2] + 3416;
    }
    g_BattleSennkokuCandidateMask = g_BattleSennkokuTargetMask = 0;
    for (i = 0; i < SATAN_MODELS; i++) {
        root = (BattleModelSub*)&g_BattleModels[i].stageMatrix;
        pos = &root->trans;
        if (root->trans.vx >= left && root->trans.vx <= right && root->trans.vz >= back && root->trans.vz <= front) {
            MagicFindGround(work, pos);
            if (work->found) {
                work->point.vy = g_MagicModelPos[i].vy;
                depth = (MagicVerticalDistance(&work->point, &work->corner, &work->normal) * scale) >> 12;
                g_BattleModels[i].rootTrans.vy = g_MagicModelPos[i].vy - depth;
                if (depth) {
                    g_BattleModels[i].specialFlags |= MODEL_OFF_GROUND;
                } else if (!(g_MagicModelFlags[i] & MODEL_OFF_GROUND)) {
                    g_BattleModels[i].specialFlags &= ~MODEL_OFF_GROUND;
                }
            }
        }
    }
}

#define PLAY_SOUND(sound) BattleAkaoCommand(0x20, BattleEntityGetStereoPan(g_MagicTargetMask), sound)

// The ground under the targets: sinks, bends, throws out the spirits, and rises until it breaks.
void MagicUpdateGround(void) {
    SVECTOR unusedRotation;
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
    case GROUND_SINK:
        height = effect->timer * 219;
        modelHeight = (effect->timer + 1) * 219;
        depth = effect->timer << 8;
        if (!g_BattlePaused) {
            if (effect->timer == 0) {
                PLAY_SOUND(332);
            }
            if (effect->timer < 16) {
                break;
            }
            effect->phase = GROUND_GLOW;
            effect->timer = 0;
        } else {
            break;
        }
        // fallthrough
    case GROUND_GLOW:
        height = modelHeight = 3510;
        depth = 0x1000;
        if (!g_BattlePaused) {
            if (effect->timer == 4) {
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlows)];
                added->scale = 0;
                added->path = 3657;
                PLAY_SOUND(393);
            }
            if (effect->timer == 21) {
                g_MagicFlags |= SCENE_FLASHED | 0x40;
                effect->timer += 1;
            }
            if (effect->timer >= 32) {
                if (g_MagicFlags & SCENE_ON_CASTER) {
                    effect->phase = GROUND_RISE;
                } else {
                    effect->phase = GROUND_BEND;
                }
                effect->timer = 0;
            }
        }
        break;
    case GROUND_BEND:
        height = modelHeight = 3510;
        depth = 0x1000;
        if (!g_BattlePaused) {
            if (effect->timer == 1) {
                PLAY_SOUND(331);
            }
            weight = effect->timer << 8;
            MagicCopyTerrainVerts(g_MagicTerrainRest);
            gteMIMefunc(g_MagicTerrainVerts, g_MagicTerrainDiff, 309, weight);
            if (effect->timer < 16) {
                break;
            }
            effect->phase = GROUND_SPIRITS;
            effect->timer = 0;
        } else {
            break;
        }
        // fallthrough
    case GROUND_SPIRITS:
        height = modelHeight = 3510;
        depth = 0x1000;
        if (!g_BattlePaused) {
            if (effect->timer == 0) {
                PLAY_SOUND(421);
            }
            if (effect->timer == 6) {
                BattleEffectRegister(MagicThrowSpirits);
            }
            if (effect->timer >= 70) {
                effect->phase = GROUND_RISE;
                effect->timer = 0;
            }
        }
        break;
    case GROUND_RISE:
        height = 3510;
        modelHeight = height - (effect->timer + 1) * 109;
        if (modelHeight < 0) {
            modelHeight = 0;
        }
        if (!g_BattlePaused) {
            if (effect->timer == 1) {
                PLAY_SOUND(338);
            }
            if (effect->timer >= 33) {
                effect->phase = GROUND_BREAK;
                effect->timer = 0;
            }
        }
        break;
    case GROUND_BREAK:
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
        effect->state = -1;
        g_MagicFlags |= SCENE_ENDING;
        break;
    }
    m = g_MagicScene;
    scale.vx = scale.vz = 0x1000;
    scale.vy = height;
    ScaleMatrix(&m, &scale);
    work->model = (s32*)g_MagicTerrainModel;
    work->otLen = 12;
    work->ot = (u_long*)g_cDb->ot;
    work->prim = g_MagicPrim;
    if (effect->phase < GROUND_RISE) {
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
    MagicPlaceModels((GroundHeightWork*)work, modelHeight);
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
        for (i = 0; i < SATAN_MODELS; i++) {
            if ((1 << i) & g_MagicTargetMask) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame == 97 && !(g_MagicFlags & SCENE_ON_CASTER)) {
        for (i = 0; i < SATAN_MODELS; i++) {
            if ((1 << i) & g_MagicTargetMask) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= effect->timer + 8) {
        if (!(g_MagicFlags & SCENE_ON_CASTER)) {
            for (i = 0; i < SATAN_MODELS; i++) {
                g_BattleModels[i].rootTrans.vy = g_MagicModelPos[i].vy;
                if (!(g_MagicModelFlags[i] & MODEL_OFF_GROUND)) {
                    g_BattleModels[i].specialFlags &= ~MODEL_OFF_GROUND;
                }
            }
        }
        fade = 0;
        effect->state = -1;
        g_BattleMenuLocked = 0;
        g_MagicFlags |= 0x800000C0;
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

    g_BattleEffectSlots[g_BattleEffectCursor].state = -1;
    effect = &g_BattleDetachedSlots[BattleDetachedRegister(MagicUpdateSatan)];
    BattleEntityGetCenter(g_MagicTargetMask, &effect->center);
    effect->center.vy = 0;
    effect->phase = 0;
    effect->timer = 362;
    i = g_BattleModels[g_MagicCasterIndex].rootRot.vy;
    if (i >= 0x400 && i < 0xC00) {
        g_MagicSceneFlipped = 0;
    } else {
        g_MagicSceneFlipped = 1;
    }
    angle = g_MagicSceneFlipped << 11;
    rotation.vx = 0;
    rotation.vy = angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &g_MagicScene);
    g_MagicScene.t[0] = effect->center.vx;
    g_MagicScene.t[1] = 0;
    g_MagicScene.t[2] = effect->center.vz;
    MagicRenderGround(&g_MagicGroundRect);
    for (i = 0; i < SATAN_MODELS; i++) {
        g_MagicModelPos[i] = g_BattleModels[i].rootTrans;
        g_MagicModelFlags[i] = g_BattleModels[i].specialFlags;
    }
    work = (GroundWork*)0x1F800000;
    work->model = (s32*)g_MagicTerrainModel;
    MagicSatanRenderMesh(work);
    MagicDiffTerrainVerts((SVECTOR*)(g_MagicTerrainModel + 4), g_MagicTerrainBent, g_MagicTerrainDiff);
    MagicInitSatanSpirits();
    MagicInitSatanQueues();
    work->ot = (u_long*)g_MagicTerrainBent;
    MagicBreakGround(work);
    MagicSpawnCamera(g_MagicCameraScript, &g_MagicScene, g_MagicCasterIndex);
}
