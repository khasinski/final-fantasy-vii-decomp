//! PSYQ=3.3 CC1=2.6.3

#include <game.h>
#include <libetc.h>
#include "field/field_private.h"

#define ENTITY_GRAVITY (-16000) // what jumping adds to the vertical speed every frame

static void FieldEntityVectorSub(VECTOR* res, SVECTOR* v1, SVECTOR* v2);
static s32 FieldEntityCalculateZ(VECTOR* edge1, VECTOR* edge2, VECTOR* point, SVECTOR* anchor);
static void FieldEntityMove(s16 modelId);
static s32 FieldEntityWalkmeshCross(u16* triangleId, VECTOR* testPoint, VECTOR* testProbe, VECTOR* blockedEdge);

FieldModelData* g_FieldModelData = FIELD_MODELS;
void* g_FieldMovieBuffer = (void*)0x80110000;
// arcsin(x / 128), 256 to the full turn, for angles up to 45 degrees.
u16 g_DirAngleTable[92] = {
    0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 6, 6, 6, 7, 7, 7, 8, 8, 8, 9, 9, 9, 10, 10, 10, 11, 11, 11,
    12, 12, 12, 13, 13, 13, 14, 14, 14, 15, 15, 15, 16, 16, 16, 17, 17, 17, 18, 18, 18, 19, 19, 20, 20, 20, 21, 21,
    21, 22, 22, 22, 23, 23, 24, 24, 24, 25, 25, 26, 26, 26, 27, 27, 28, 28, 28, 29, 29, 30, 30, 30, 31, 31, 32, 32,
};
// Only g_KawaiState points to them; no code calls them.
KawaiFunc g_KawaiFuncs[NUM_KAWAI_FUNCS] = {
    KawaiAddColorWrapToModel,    KawaiAddColorToModel,      KawaiScaleColorToModel,
    KawaiColorBelowLevelToModel, KawaiLightingApplyToModel,
};
// Not used: the environments of two frame buffers, with only dtd and isbg set
DRAWENV g_FieldUnusedDrawEnvs[2] = {
    {{0}, {0}, {0}, 0, 1, 0, 1},
    {{0}, {0}, {0}, 0, 1, 0, 1},
};
DISPENV g_FieldUnusedDispEnvs[2] = {{{0}}};
u32 g_FieldKeyState;
FieldWalkmeshAccess* g_WalkmeshAccesses;

void FieldEntityInitPos(void) {
    VECTOR edge1;
    VECTOR edge2;
    VECTOR point;
    s16 i;

    g_WalkmeshTriangles = FIELD_WALKMESH->triangles;
    g_PlayerModelId = g_FieldState.pcModelId;
    g_FieldEntity[g_PlayerModelId].PosX = TO_FIXED(g_FieldState.pcPosX);
    g_WalkmeshAccesses = (FieldWalkmeshAccess*)(g_WalkmeshTriangles + FIELD_WALKMESH->triangleCount * 3);
    g_FieldEntity[g_PlayerModelId].PosY = TO_FIXED(g_FieldState.pcPosY);
    g_FieldEntity[g_PlayerModelId].PosI = g_FieldState.pcPosI;
    FieldEntityVectorSub(&edge1, &g_WalkmeshTriangles[g_FieldEntity[g_PlayerModelId].PosI * 3 + 1],
                         &g_WalkmeshTriangles[g_FieldEntity[g_PlayerModelId].PosI * 3]);
    FieldEntityVectorSub(&edge2, &g_WalkmeshTriangles[g_FieldEntity[g_PlayerModelId].PosI * 3 + 2],
                         &g_WalkmeshTriangles[g_FieldEntity[g_PlayerModelId].PosI * 3 + 1]);
    point.vx = g_FieldState.pcPosX;
    point.vy = g_FieldState.pcPosY;
    g_FieldEntity[g_PlayerModelId].PosZ =
        TO_FIXED(FieldEntityCalculateZ(&edge1, &edge2, &point,
                                       &g_WalkmeshTriangles[g_FieldEntity[g_PlayerModelId].PosI * 3]));
    g_FieldEntity[g_PlayerModelId].scriptedMoveMode = SMODE_NONE;
    g_FieldEntity[g_PlayerModelId].ActionArg = 0;
    g_FieldEntity[g_PlayerModelId].ActionState = ACTION_START;
    g_FieldEntity[g_PlayerModelId].MoveDirAdd = g_FieldMapInfo[g_FieldCurrentMap].controlDirection;
    g_FieldEntity[g_PlayerModelId].SolidRange = 48;
    g_FieldEntity[g_PlayerModelId].MoveSpeed = 1024;
    g_FieldEntity[g_PlayerModelId].animSpeed = 1;
    for (i = 1; i < g_FieldModelData->modelCount; i++) {
        g_FieldEntity[i].MoveDirAdd = g_FieldMapInfo[g_FieldCurrentMap].controlDirection;
    }
}

static s16 FieldEntityGetDirVectorX(u8 angle) { return g_FieldSinCosTable[angle][0]; }

s16 FieldEntityGetDirVectorY(u8 angle) { return g_FieldSinCosTable[angle][1]; }

static s32 FieldEntityAutoMove(FieldEntity* entity, s16 range) {
    s32 angle;
    s32 dy;
    s32 dx;
    s32 distance;

    dx = (entity->MoveEndX - entity->PosX) / 4096;
    dy = (entity->MoveEndY - entity->PosY) / 4096;
    if (dx * dx + dy * dy < range * range) {
        return 0;
    }
    distance = SquareRoot0(dx * dx + dy * dy);
    dx = (dx << 12) / distance / 32;
    dy = (dy << 12) / distance / 32;
    if (dx * dx > dy * dy) {
        if (dx > 0) {
            if (dy > 0) {
                angle = (u8)g_DirAngleTable[dy];
            } else {
                angle = -(u8)g_DirAngleTable[-dy];
            }
        } else {
            if (dy > 0) {
                angle = -128 - (u8)g_DirAngleTable[dy];
            } else {
                angle = (u8)g_DirAngleTable[-dy] - 128;
            }
        }
    } else {
        if (dy > 0) {
            if (dx > 0) {
                angle = 64 - (u8)g_DirAngleTable[dx];
            } else {
                angle = (u8)g_DirAngleTable[-dx] + 64;
            }
        } else {
            if (dx > 0) {
                angle = (u8)g_DirAngleTable[dx] - 64;
            } else {
                angle = -64 - (u8)g_DirAngleTable[-dx];
            }
        }
    }
    entity->MoveDir = angle - (u8)(entity->MoveDirAdd + 192);
    return 1;
}

static void FieldEntityAddRotate(u32 activeKeys, s16 modelId) {
    if (activeKeys & PAD_R1) {
        g_FieldEntity[modelId].MoveDirAdd -= 4;
    }
    if (activeKeys & PAD_L1) {
        g_FieldEntity[modelId].MoveDirAdd += 4;
    }
    if (!(activeKeys & (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT))) {
        g_FieldEntity[modelId].MoveDirAdd = g_FieldMapInfo[g_FieldCurrentMap].controlDirection;
    }
}

static void FieldEntityAnimationUpdate(s32 modelId) {
    g_FieldEntity[modelId].animLastFrame =
        g_FieldModelData->models[modelId].animations[g_FieldEntity[modelId].activeAnimId].frameCount - 1;
    if (g_FieldState.suspendWalkAndAnim == 0) {
        g_FieldEntity[modelId].animCurrentFrame += g_FieldEntity[modelId].animSpeed;
        if (modelId == g_PlayerModelId && g_FieldState.characterLock == 0) {
            if (g_FieldEntity[modelId].animCurrentFrame > g_FieldEntity[modelId].animLastFrame) {
                g_FieldEntity[modelId].animCurrentFrame = 0;
            }
        } else if (g_FieldEntity[modelId].animCurrentFrame > g_FieldEntity[modelId].animLastFrame) {
            g_FieldEntity[modelId].animCurrentFrame = g_FieldEntity[modelId].animLastFrame;
        }
    }
}

void FieldEntityMovementUpdate(u32 activeKeys, s32 id) {
    s16 modelId = id;
    VECTOR edge1;
    VECTOR edge2;
    VECTOR point;

    if (g_FieldEntity[modelId].visible == 1) {
        g_FieldModelData->models[modelId].visible = 1;
    } else {
        g_FieldModelData->models[modelId].visible = 0;
    }
    switch (g_FieldEntity[modelId].scriptedMoveMode) {
    case SMODE_NONE:
        if (modelId == g_PlayerModelId) {
            if (g_FieldState.characterLock == 1) {
                FieldEntityAnimationUpdate(modelId);
                break;
            }
            g_FieldEntity[modelId].activeAnimId = ANIM_STAND;
            FieldEntityAddRotate(activeKeys, g_PlayerModelId);
            if (activeKeys & PAD_CROSS) {
                g_FieldEntity[g_PlayerModelId].MoveSpeed = 4096;
            } else {
                g_FieldEntity[g_PlayerModelId].MoveSpeed = 1024;
            }
            if (activeKeys & (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT)) {
                if (activeKeys & PAD_UP) {
                    g_FieldEntity[modelId].MoveDir = 0;
                    if (activeKeys & PAD_LEFT) {
                        g_FieldEntity[modelId].MoveDir = 32;
                    }
                    if (activeKeys & PAD_RIGHT) {
                        g_FieldEntity[modelId].MoveDir = 224;
                    }
                } else if (activeKeys & PAD_DOWN) {
                    g_FieldEntity[modelId].MoveDir = 128;
                    if (activeKeys & PAD_LEFT) {
                        g_FieldEntity[modelId].MoveDir = 96;
                    }
                    if (activeKeys & PAD_RIGHT) {
                        g_FieldEntity[modelId].MoveDir = 160;
                    }
                } else {
                    if (activeKeys & PAD_RIGHT) {
                        g_FieldEntity[modelId].MoveDir = 192;
                    }
                    if (activeKeys & PAD_LEFT) {
                        g_FieldEntity[modelId].MoveDir = 64;
                    }
                }
                FieldEntityMove(modelId);
                g_FieldEntity[modelId].Dir = g_FieldEntity[modelId].MoveDir;
            }
        }
        FieldEntityAnimationUpdate(modelId);
        break;
    case SMODE_WALK:
        if (g_FieldState.suspendWalkAndAnim != 1) {
            if (!FieldEntityAutoMove(&g_FieldEntity[modelId], g_FieldEntity[modelId].ActionArg)) {
                g_FieldEntity[modelId].ActionState = ACTION_DONE;
            } else {
                g_FieldEntity[modelId].ActionState = ACTION_RUNNING;
                FieldEntityMove(modelId);
                g_FieldEntity[modelId].Dir = g_FieldEntity[modelId].MoveDir;
            }
            FieldEntityAnimationUpdate(modelId);
        }
        break;
    case SMODE_JUMP:
        if (g_FieldEntity[modelId].ActionState == ACTION_START) {
            g_FieldEntity[modelId].MoveStartX = g_FieldEntity[modelId].PosX;
            g_FieldEntity[modelId].MoveStartY = g_FieldEntity[modelId].PosY;
            g_FieldEntity[modelId].MoveStartZ = g_FieldEntity[modelId].PosZ;
            FieldEntityVectorSub(&edge1, &g_WalkmeshTriangles[g_FieldEntity[modelId].MoveEndI * 3 + 1],
                                 &g_WalkmeshTriangles[g_FieldEntity[modelId].MoveEndI * 3]);
            FieldEntityVectorSub(&edge2, &g_WalkmeshTriangles[g_FieldEntity[modelId].MoveEndI * 3 + 2],
                                 &g_WalkmeshTriangles[g_FieldEntity[modelId].MoveEndI * 3 + 1]);
            point.vx = g_FieldEntity[modelId].MoveEndX / 4096;
            point.vy = g_FieldEntity[modelId].MoveEndY / 4096;
            g_FieldEntity[modelId].MoveEndZ =
                TO_FIXED(FieldEntityCalculateZ(&edge1, &edge2, &point,
                                               &g_WalkmeshTriangles[g_FieldEntity[modelId].MoveEndI * 3]));
            g_FieldEntity[modelId].jumpSpeed = (g_FieldEntity[modelId].MoveEndZ - g_FieldEntity[modelId].MoveStartZ) /
                                               g_FieldEntity[modelId].MoveSteps -
                                           ENTITY_GRAVITY * g_FieldEntity[modelId].MoveSteps / 2;
            g_FieldEntity[modelId].MoveStep = 0;
            g_FieldEntity[modelId].ActionState = ACTION_RUNNING;
        } else if (g_FieldEntity[modelId].MoveSteps == g_FieldEntity[modelId].MoveStep) {
            g_FieldEntity[modelId].PosI = g_FieldEntity[modelId].MoveEndI;
            g_FieldEntity[modelId].ActionState = ACTION_DONE;
        } else {
            g_FieldEntity[modelId].MoveStep++;
            g_FieldEntity[modelId].PosX =
                FieldCalcLinearStep(g_FieldEntity[modelId].MoveStartX, g_FieldEntity[modelId].MoveEndX,
                                    g_FieldEntity[modelId].MoveSteps, g_FieldEntity[modelId].MoveStep);
            g_FieldEntity[modelId].PosY =
                FieldCalcLinearStep(g_FieldEntity[modelId].MoveStartY, g_FieldEntity[modelId].MoveEndY,
                                    g_FieldEntity[modelId].MoveSteps, g_FieldEntity[modelId].MoveStep);
            g_FieldEntity[modelId].PosZ =
                g_FieldEntity[modelId].MoveStep * g_FieldEntity[modelId].jumpSpeed +
                g_FieldEntity[modelId].MoveStep * ENTITY_GRAVITY * g_FieldEntity[modelId].MoveStep / 2 +
                g_FieldEntity[modelId].MoveStartZ;
        }
        FieldEntityAnimationUpdate(modelId);
        break;
    case SMODE_LADDER_V:
        if (g_FieldEntity[modelId].ActionState == ACTION_START) {
            g_FieldEntity[modelId].MoveStartX = g_FieldEntity[modelId].PosX;
            g_FieldEntity[modelId].MoveStartY = g_FieldEntity[modelId].PosY;
            g_FieldEntity[modelId].MoveStartZ = g_FieldEntity[modelId].PosZ;
            edge1.vx = (g_FieldEntity[modelId].MoveEndX - g_FieldEntity[modelId].MoveStartX) / 4096;
            edge1.vy = (g_FieldEntity[modelId].MoveEndY - g_FieldEntity[modelId].MoveStartY) / 4096;
            edge1.vz = (g_FieldEntity[modelId].MoveEndZ - g_FieldEntity[modelId].MoveStartZ) / 4096;
            g_FieldEntity[modelId].MoveSteps =
                SquareRoot0(edge1.vx * edge1.vx + edge1.vy * edge1.vy + edge1.vz * edge1.vz) / 4;
            g_FieldEntity[modelId].MoveStep = 0;
            g_FieldEntity[modelId].ActionState = ACTION_RUNNING;
            g_FieldEntity[modelId].animLastFrame =
                g_FieldModelData->models[modelId].animations[g_FieldEntity[modelId].activeAnimId].frameCount - 1;
        } else {
            if (modelId == g_PlayerModelId && g_FieldState.characterLock == 0) {
                if (g_FieldEntity[modelId].ActionArg == 0) {
                    if (activeKeys & PAD_UP) {
                        if (g_FieldEntity[modelId].MoveStep == 0) {
                            g_FieldEntity[modelId].ActionState = ACTION_DONE;
                        } else {
                            g_FieldEntity[modelId].MoveStep--;
                            g_FieldEntity[modelId].animCurrentFrame -= g_FieldEntity[modelId].animSpeed;
                            if (g_FieldEntity[modelId].animCurrentFrame < 0) {
                                g_FieldEntity[modelId].animCurrentFrame = g_FieldEntity[modelId].animLastFrame;
                            }
                        }
                    }
                    if (activeKeys & PAD_DOWN) {
                        if (g_FieldEntity[modelId].MoveStep == g_FieldEntity[modelId].MoveSteps) {
                            g_FieldEntity[modelId].ActionState = ACTION_DONE;
                            g_FieldEntity[modelId].PosI = g_FieldEntity[modelId].MoveEndI;
                        } else {
                            g_FieldEntity[modelId].MoveStep++;
                            g_FieldEntity[modelId].animCurrentFrame += g_FieldEntity[modelId].animSpeed;
                            if (g_FieldEntity[modelId].animCurrentFrame > g_FieldEntity[modelId].animLastFrame) {
                                g_FieldEntity[modelId].animCurrentFrame = 0;
                            }
                        }
                    }
                } else {
                    if (activeKeys & PAD_DOWN) {
                        if (g_FieldEntity[modelId].MoveStep == 0) {
                            g_FieldEntity[modelId].ActionState = ACTION_DONE;
                        } else {
                            g_FieldEntity[modelId].MoveStep--;
                            g_FieldEntity[modelId].animCurrentFrame -= g_FieldEntity[modelId].animSpeed;
                            if (g_FieldEntity[modelId].animCurrentFrame < 0) {
                                g_FieldEntity[modelId].animCurrentFrame = g_FieldEntity[modelId].animLastFrame;
                            }
                        }
                    }
                    if (activeKeys & PAD_UP) {
                        if (g_FieldEntity[modelId].MoveStep == g_FieldEntity[modelId].MoveSteps) {
                            g_FieldEntity[modelId].ActionState = ACTION_DONE;
                            g_FieldEntity[modelId].PosI = g_FieldEntity[modelId].MoveEndI;
                        } else {
                            g_FieldEntity[modelId].MoveStep++;
                            g_FieldEntity[modelId].animCurrentFrame += g_FieldEntity[modelId].animSpeed;
                            if (g_FieldEntity[modelId].animCurrentFrame > g_FieldEntity[modelId].animLastFrame) {
                                g_FieldEntity[modelId].animCurrentFrame = 0;
                            }
                        }
                    }
                }
            } else {
                if (g_FieldEntity[modelId].MoveStep == g_FieldEntity[modelId].MoveSteps) {
                    g_FieldEntity[modelId].ActionState = ACTION_DONE;
                    g_FieldEntity[modelId].PosI = g_FieldEntity[modelId].MoveEndI;
                } else {
                    g_FieldEntity[modelId].MoveStep++;
                    g_FieldEntity[modelId].animCurrentFrame += g_FieldEntity[modelId].animSpeed;
                    if (g_FieldEntity[modelId].animCurrentFrame > g_FieldEntity[modelId].animLastFrame) {
                        g_FieldEntity[modelId].animCurrentFrame = 0;
                    }
                }
            }
            g_FieldEntity[modelId].PosX =
                FieldCalcLinearStep(g_FieldEntity[modelId].MoveStartX, g_FieldEntity[modelId].MoveEndX,
                                    g_FieldEntity[modelId].MoveSteps, g_FieldEntity[modelId].MoveStep);
            g_FieldEntity[modelId].PosY =
                FieldCalcLinearStep(g_FieldEntity[modelId].MoveStartY, g_FieldEntity[modelId].MoveEndY,
                                    g_FieldEntity[modelId].MoveSteps, g_FieldEntity[modelId].MoveStep);
            g_FieldEntity[modelId].PosZ =
                FieldCalcLinearStep(g_FieldEntity[modelId].MoveStartZ, g_FieldEntity[modelId].MoveEndZ,
                                    g_FieldEntity[modelId].MoveSteps, g_FieldEntity[modelId].MoveStep);
        }
        break;
    }
}

static void FieldEntityMove(s16 modelId) {
    VECTOR edge1;
    VECTOR edge2;
    VECTOR headEdge;
    VECTOR leftEdge;
    VECTOR rightEdge;
    VECTOR normal;
    VECTOR pos;
    VECTOR point;
    VECTOR probe;
    VECTOR step;
    u16 tri;
    s32 head, left, right;
    s32 absNx, absNy;
    s32 length;
    u32 i;

    tri = g_FieldEntity[modelId].PosI;
    edge1.vx = g_WalkmeshTriangles[tri * 3 + 1].vx - g_WalkmeshTriangles[tri * 3].vx;
    edge1.vy = g_WalkmeshTriangles[tri * 3 + 1].vy - g_WalkmeshTriangles[tri * 3].vy;
    edge1.vz = g_WalkmeshTriangles[tri * 3 + 1].vz - g_WalkmeshTriangles[tri * 3].vz;
    edge2.vx = g_WalkmeshTriangles[tri * 3 + 2].vx - g_WalkmeshTriangles[tri * 3 + 1].vx;
    edge2.vy = g_WalkmeshTriangles[tri * 3 + 2].vy - g_WalkmeshTriangles[tri * 3 + 1].vy;
    edge2.vz = g_WalkmeshTriangles[tri * 3 + 2].vz - g_WalkmeshTriangles[tri * 3 + 1].vz;
    OuterProduct0(&edge1, &edge2, &normal);
    normal.vx /= 256;
    normal.vy /= 256;
    normal.vz /= 256;
    VectorNormal(&normal, &normal);
    normal.vx = (normal.vz << 12) / SquareRoot12(normal.vx * normal.vx / 4096 + normal.vz * normal.vz / 4096);
    normal.vy = (normal.vz << 12) / SquareRoot12(normal.vy * normal.vy / 4096 + normal.vz * normal.vz / 4096);
    if (normal.vx > 4096) {
        normal.vx = 4096;
    }
    if (normal.vx < -4096) {
        normal.vx = -4096;
    }
    if (normal.vy > 4096) {
        normal.vy = 4096;
    }
    if (normal.vy < -4096) {
        normal.vy = -4096;
    }
    if (normal.vz > 4096) {
        normal.vz = 4096;
    }
    if (normal.vz < -4096) {
        normal.vz = -4096;
    }
    absNx = normal.vx;
    if (normal.vx < 0) {
        absNx = -normal.vx;
    }
    absNy = normal.vy;
    if (normal.vy < 0) {
        absNy = -normal.vy;
    }
    i = 0;
    while (1) {
        i++;
        if (i > 16) {
            break;
        }
        step.vx =
            FieldEntityGetDirVectorX(g_FieldEntity[modelId].MoveDir + g_FieldEntity[modelId].MoveDirAdd) * absNx / 4096;
        step.vy =
            -(FieldEntityGetDirVectorY(g_FieldEntity[modelId].MoveDir + g_FieldEntity[modelId].MoveDirAdd) * absNy) /
            4096;
        step.vx = g_FieldEntity[modelId].MoveSpeed * step.vx / 256;
        step.vy = g_FieldEntity[modelId].MoveSpeed * step.vy / 256;
        pos.vx = g_FieldEntity[modelId].PosX + step.vx;
        pos.vy = g_FieldEntity[modelId].PosY + step.vy;

        probe.vx = FieldEntityGetDirVectorX(g_FieldEntity[modelId].MoveDir + g_FieldEntity[modelId].MoveDirAdd + 32) *
                   g_FieldEntity[modelId].SolidRange;
        probe.vy = -FieldEntityGetDirVectorY(g_FieldEntity[modelId].MoveDir + g_FieldEntity[modelId].MoveDirAdd + 32) *
                   g_FieldEntity[modelId].SolidRange;
        point.vx = pos.vx + probe.vx;
        point.vy = pos.vy + probe.vy;
        point.vz = 0;
        left = FieldEntityWalkmeshCross(&tri, &point, &probe, &leftEdge);
        tri = g_FieldEntity[modelId].PosI;

        probe.vx = FieldEntityGetDirVectorX(g_FieldEntity[modelId].MoveDir + g_FieldEntity[modelId].MoveDirAdd - 32) *
                   g_FieldEntity[modelId].SolidRange;
        probe.vy = -FieldEntityGetDirVectorY(g_FieldEntity[modelId].MoveDir + g_FieldEntity[modelId].MoveDirAdd - 32) *
                   g_FieldEntity[modelId].SolidRange;
        point.vx = pos.vx + probe.vx;
        point.vy = pos.vy + probe.vy;
        point.vz = 0;
        right = FieldEntityWalkmeshCross(&tri, &point, &probe, &rightEdge);
        tri = g_FieldEntity[modelId].PosI;

        probe.vx = FieldEntityGetDirVectorX(g_FieldEntity[modelId].MoveDir + g_FieldEntity[modelId].MoveDirAdd) *
                   g_FieldEntity[modelId].SolidRange;
        probe.vy = -FieldEntityGetDirVectorY(g_FieldEntity[modelId].MoveDir + g_FieldEntity[modelId].MoveDirAdd) *
                   g_FieldEntity[modelId].SolidRange;
        point.vx = pos.vx + probe.vx;
        point.vy = pos.vy + probe.vy;
        point.vz = 0;
        head = FieldEntityWalkmeshCross(&tri, &point, &probe, &headEdge);
        if (!head && !left && !right) {
            break;
        }
        if (head && !left && !right) {
            g_FieldEntity[modelId].MoveDir -= head;
        }
        if (left && right) {
            break;
        }
        if (left) {
            g_FieldEntity[modelId].MoveDir += 248;
        } else if (right) {
            // Nothing uses the normalized edge
            length = SquareRoot0(rightEdge.vx * rightEdge.vx + rightEdge.vy * rightEdge.vy);
            rightEdge.vx = (rightEdge.vx << 12) / length;
            rightEdge.vy = (rightEdge.vy << 12) / length;
            g_FieldEntity[modelId].MoveDir += 8;
        }
    }
    if (!head && !left && !right && !FieldEntityWalkmeshCross(&g_FieldEntity[modelId].PosI, &pos, &probe, &headEdge)) {
        g_FieldEntity[modelId].PosX = pos.vx;
        g_FieldEntity[modelId].PosY = pos.vy;
        g_FieldEntity[modelId].PosZ = TO_FIXED(pos.vz);
        if (g_FieldEntity[modelId].scriptedMoveMode == SMODE_NONE && modelId == g_PlayerModelId) {
            u8 animId;
            if (g_FieldKeyState & PAD_CROSS) {
                animId = ANIM_STAND;
                if (g_FieldModelData->models[modelId].animationCount > ANIM_RUN) {
                    animId = ANIM_RUN;
                }
                g_FieldEntity[modelId].activeAnimId = animId;
            } else {
                animId = ANIM_STAND;
                if (g_FieldModelData->models[modelId].animationCount > ANIM_WALK) {
                    animId = ANIM_WALK;
                }
                g_FieldEntity[modelId].activeAnimId = animId;
            }
        }
    }
}

static s32 FieldEntityWalkmeshCross(u16* triangleId, VECTOR* testPoint, VECTOR* testProbe, VECTOR* blockedEdge) {
    VECTOR vectors[4];
    s32 cross1, cross2, cross3;
    s32 result = 0;

    vectors[3].vx = testPoint->vx / 4096;
    vectors[3].vy = testPoint->vy / 4096;
    vectors[3].vz = 0;
    while (1) {
        FieldEntityVectorSub(&vectors[0], &g_WalkmeshTriangles[*triangleId * 3 + 1],
                             &g_WalkmeshTriangles[*triangleId * 3]);
        FieldEntityVectorSub(&vectors[1], &g_WalkmeshTriangles[*triangleId * 3 + 2],
                             &g_WalkmeshTriangles[*triangleId * 3 + 1]);
        FieldEntityVectorSub(&vectors[2], &g_WalkmeshTriangles[*triangleId * 3],
                             &g_WalkmeshTriangles[*triangleId * 3 + 2]);

        cross1 = (vectors[3].vx - g_WalkmeshTriangles[*triangleId * 3].vx) * vectors[0].vy -
                 (vectors[3].vy - g_WalkmeshTriangles[*triangleId * 3].vy) * vectors[0].vx;
        cross2 = (vectors[3].vx - g_WalkmeshTriangles[*triangleId * 3 + 1].vx) * vectors[1].vy -
                 (vectors[3].vy - g_WalkmeshTriangles[*triangleId * 3 + 1].vy) * vectors[1].vx;
        cross3 = (vectors[3].vx - g_WalkmeshTriangles[*triangleId * 3 + 2].vx) * vectors[2].vy -
                 (vectors[3].vy - g_WalkmeshTriangles[*triangleId * 3 + 2].vy) * vectors[2].vx;

        if (cross1 >= 0 && cross2 >= 0 && cross3 >= 0) {
            break;
        }
        if (cross1 < 0) {
            if (g_WalkmeshAccesses[*triangleId].access1 >= 0) {
                *triangleId = g_WalkmeshAccesses[*triangleId].access1;
            } else {
                blockedEdge->vx = vectors[0].vx;
                blockedEdge->vy = vectors[0].vy;
                blockedEdge->vz = vectors[0].vz;
                if (vectors[0].vx * testProbe->vx + vectors[0].vy * testProbe->vy >= 0) {
                    result = 8;
                } else {
                    result = -8;
                }
                break;
            }
        } else if (cross2 < 0) {
            if (g_WalkmeshAccesses[*triangleId].access2 >= 0) {
                *triangleId = g_WalkmeshAccesses[*triangleId].access2;
            } else {
                blockedEdge->vx = vectors[1].vx;
                blockedEdge->vy = vectors[1].vy;
                blockedEdge->vz = vectors[1].vz;
                if (vectors[1].vx * testProbe->vx + vectors[1].vy * testProbe->vy >= 0) {
                    result = 8;
                } else {
                    result = -8;
                }
                break;
            }
        } else if (cross3 < 0) {
            if (g_WalkmeshAccesses[*triangleId].access3 >= 0) {
                *triangleId = g_WalkmeshAccesses[*triangleId].access3;
            } else {
                blockedEdge->vx = vectors[2].vx;
                blockedEdge->vy = vectors[2].vy;
                blockedEdge->vz = vectors[2].vz;
                if (vectors[2].vx * testProbe->vx + vectors[2].vy * testProbe->vy >= 0) {
                    result = 8;
                } else {
                    result = -8;
                }
                break;
            }
        }
    }
    testPoint->vz = FieldEntityCalculateZ(&vectors[0], &vectors[1], &vectors[3], &g_WalkmeshTriangles[*triangleId * 3]);
    return result;
}

static void FieldEntityVectorSub(VECTOR* res, SVECTOR* v1, SVECTOR* v2) {
    res->vx = v1->vx - v2->vx;
    res->vy = v1->vy - v2->vy;
    res->vz = v1->vz - v2->vz;
}

static s32 FieldEntityCalculateZ(VECTOR* edge1, VECTOR* edge2, VECTOR* point, SVECTOR* anchor) {
    VECTOR normal;

    normal.vx = -edge1->vy * edge2->vz + edge2->vy * edge1->vz;
    normal.vy = -edge1->vz * edge2->vx + edge1->vx * edge2->vz;
    normal.vz = -edge1->vx * edge2->vy + edge2->vx * edge1->vy;
    edge1->vx = anchor->vx;
    edge1->vy = anchor->vy;
    edge1->vz = anchor->vz;

    return (normal.vx * edge1->vx + normal.vy * edge1->vy + normal.vz * edge1->vz - normal.vx * point->vx -
            normal.vy * point->vy) /
           normal.vz;
}
