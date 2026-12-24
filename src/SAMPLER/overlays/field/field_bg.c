//! PSYQ=3.3 CC1=2.6.3

#include <game.h>
#include <libetc.h>
#include <libgte.h>
#include "field/field_private.h"

typedef struct {
    s16 x;
    s16 y;
    u8 u;
    u8 v;
    u16 clut;
} FieldBgTile16;

typedef struct {
    FieldBgTile16 tile;
    u16 tpage;
    u16 depth;
    u8 parameter;
    u8 state;
} FieldBgAnimatedTile16;

// FieldTilemap.data is a list of records (y, first sprite, number of sprites) for each layer.
#define BG_RECORD_END 0x7FFF       // instead of y, ends the layer
#define BG_RECORD_DRAW_MODE 0x7FFE // instead of y: a draw mode change, only the number of the mode follows

#define SCREEN_W 320
#define SCREEN_H 240
#define HALF_W (SCREEN_W / 2)
#define HALF_H (SCREEN_H / 2)
#define VISIBLE_W (SCREEN_W + 16) // with a tile that is only partly on the screen
#define VIEW_H 232        // the picture of the map ends above this line of the screen
#define BUFFER_1_Y VIEW_H // where the second frame buffer starts, right below the first

// The colour of a sprite without shading has no use: on layer 2 it holds the place in the ordering table.
#define SPRITE_DEPTH(sprite) ((sprite).r0 + ((sprite).g0 << 8))

// Tile parameter
#define BG_GROUP (NUM_BG_GROUPS - 1) // index into FieldState.backgroundLayerVisibility, 0 is always visible
#define BG_SEMI_TRANS 0x80

// field_entity.c returns s16; the result is used as s32 here.
s32 FieldEntityGetDirVectorY(u8 angle);

s32 g_PlayerScreenDepth;
s32 g_FieldBgWork; // not used
FieldRenderData g_FieldRenderData[2];

s32 FieldCalcLinearStep(s32 start, s32 target, s32 duration, s32 step) {
    return start + (target - start) * step / duration;
}

s32 FieldCalcEaseInOut(s32 start, s32 target, s32 duration, s32 step) {
    u8 angle;
    s32 delta;

    // from half a turn to a full one, 256 to the turn
    angle = (step << 12) / duration / 32 + 128;
    delta = target - start;
    start += (FieldEntityGetDirVectorY(angle) + 4096) * delta / 8192;
    return start;
}

void FieldBGScrollInit(void) {
    if (g_FieldState.cameraScrollState == SCRLST_INIT) {
        switch (g_FieldState.cameraScrollMode) {
        case SCRL_OFF:
            g_CameraScrollEnabled = 0;
            g_CameraScrollX = 0;
            g_CameraScrollY = 0;
            g_FieldState.cameraScrollState = SCRLST_DONE;
            break;
        case SCRL_TO_COORDS_INSTANT:
            g_CameraScrollEnabled = 1;
            g_CameraScrollX = g_FieldState.cameraScrollTargetX;
            g_CameraScrollY = g_FieldState.cameraScrollTargetY;
            g_FieldState.cameraScrollState = SCRLST_DONE;
            break;
        case SCRL_TO_COORDS_LINEAR:
        case SCRL_TO_COORDS_SMOOTH:
            g_CameraScrollEnabled = 1;
            g_CameraScrollNumSteps = g_FieldState.cameraScrollNumSteps;
            g_CameraScrollCurrentStep = 0;
            g_CameraScrollStartX = g_CameraScrollX;
            g_CameraScrollStartY = g_CameraScrollY;
            g_CameraScrollTargetX = g_FieldState.cameraScrollTargetX;
            g_CameraScrollTargetY = g_FieldState.cameraScrollTargetY;
            g_FieldState.cameraScrollState = SCRLST_ACTIVE;
            break;
        case SCRL_TO_ENTITY_INSTANT:
        case SCRL_TO_ENTITY_LINEAR:
        case SCRL_TO_ENTITY_SMOOTH:
        case 7: // no such modes; the empty cases only lengthen the jump table
        case 8:
        case 9:
            break;
        }
    }
}

void FieldBGScrollUpdate(void) {
    switch (g_FieldState.cameraScrollMode) {
    case SCRL_OFF:
    case SCRL_TO_ENTITY_INSTANT:
    case SCRL_TO_ENTITY_LINEAR:
    case SCRL_TO_ENTITY_SMOOTH:
    case SCRL_TO_COORDS_INSTANT:
    case 7:
    case 8:
    case 9:
        break;
    case SCRL_TO_COORDS_LINEAR:
        g_CameraScrollX = FieldCalcLinearStep(g_CameraScrollStartX, g_CameraScrollTargetX, g_CameraScrollNumSteps,
                                              g_CameraScrollCurrentStep);
        g_CameraScrollY = FieldCalcLinearStep(g_CameraScrollStartY, g_CameraScrollTargetY, g_CameraScrollNumSteps,
                                              g_CameraScrollCurrentStep);
        if (g_CameraScrollNumSteps == g_CameraScrollCurrentStep) {
            g_FieldState.cameraScrollState = SCRLST_DONE;
        } else {
            g_CameraScrollCurrentStep++;
        }
        break;
    case SCRL_TO_COORDS_SMOOTH:
        g_CameraScrollX = FieldCalcEaseInOut(g_CameraScrollStartX, g_CameraScrollTargetX, g_CameraScrollNumSteps,
                                             g_CameraScrollCurrentStep);
        g_CameraScrollY = FieldCalcEaseInOut(g_CameraScrollStartY, g_CameraScrollTargetY, g_CameraScrollNumSteps,
                                             g_CameraScrollCurrentStep);
        if (g_CameraScrollNumSteps == g_CameraScrollCurrentStep) {
            g_FieldState.cameraScrollState = SCRLST_DONE;
        } else {
            g_CameraScrollCurrentStep++;
        }
        break;
    }
}

s32 FieldCalcWorldToScreenPos(SVECTOR* worldPos, SVECTOR* screenPos) {
    int p;
    int flag;
    s32 ret;

    PushMatrix();
    SetRotMatrix(&g_FieldCamera->lookAt);
    SetTransMatrix(&g_FieldCamera->lookAt);
    SetGeomOffset(0, 0);
    ret = RotTransPers(worldPos, (int*)screenPos, &p, &flag);
    PopMatrix();
    return ret;
}

void FieldBGUpdateDrawenv(FieldRenderData* renderData) {
    SVECTOR pos;
    SVECTOR screenPos;

    SetGeomScreen(g_FieldCamera->zoom);
    if (!g_FieldMoviePlaying) {
        if (!g_CameraScrollEnabled) {
            pos.vx = FROM_FIXED(g_FieldEntity[g_PlayerModelId].PosX);
            pos.vy = FROM_FIXED(g_FieldEntity[g_PlayerModelId].PosY);
            pos.vz = FROM_FIXED(g_FieldEntity[g_PlayerModelId].PosZ) + 90;
            g_PlayerScreenDepth = FieldCalcWorldToScreenPos(&pos, &screenPos);
            if (screenPos.vx > g_FieldMapInfo[g_FieldCurrentMap].cameraRange.right - HALF_W) {
                screenPos.vx = g_FieldMapInfo[g_FieldCurrentMap].cameraRange.right - HALF_W;
            }
            if (screenPos.vx < g_FieldMapInfo[g_FieldCurrentMap].cameraRange.left + HALF_W) {
                screenPos.vx = g_FieldMapInfo[g_FieldCurrentMap].cameraRange.left + HALF_W;
            }
            if (screenPos.vy > g_FieldMapInfo[g_FieldCurrentMap].cameraRange.bottom - HALF_H) {
                screenPos.vy = g_FieldMapInfo[g_FieldCurrentMap].cameraRange.bottom - HALF_H;
            }
            if (screenPos.vy < g_FieldMapInfo[g_FieldCurrentMap].cameraRange.top + HALF_H) {
                screenPos.vy = g_FieldMapInfo[g_FieldCurrentMap].cameraRange.top + HALF_H;
            }
            if (renderData == g_FieldRenderData) {
                g_DrawEnvs[0].ofs[0] = g_CameraCenterX - screenPos.vx;
                g_DrawEnvs[0].ofs[1] = g_CameraCenterY - screenPos.vy;
            } else {
                g_DrawEnvs[1].ofs[0] = g_CameraCenterX - screenPos.vx;
                g_DrawEnvs[1].ofs[1] = g_CameraCenterY - screenPos.vy + BUFFER_1_Y;
            }
            g_CameraScrollX = -screenPos.vx;
            g_CameraScrollY = -screenPos.vy;
            g_FieldBgSourceOffsetX = screenPos.vx - (g_CameraCenterX - SCREEN_W);
            g_FieldBgSourceOffsetY = screenPos.vy - (g_CameraCenterY - VIEW_H);
        } else {
            if (renderData == g_FieldRenderData) {
                g_DrawEnvs[0].ofs[0] = g_CameraCenterX - g_FieldCamera->offset.vx + g_CameraScrollX;
                g_DrawEnvs[0].ofs[1] = g_CameraCenterY + g_FieldCamera->offset.vy + g_CameraScrollY;
            } else {
                g_DrawEnvs[1].ofs[0] = g_CameraCenterX - g_FieldCamera->offset.vx + g_CameraScrollX;
                g_DrawEnvs[1].ofs[1] = g_CameraCenterY + g_FieldCamera->offset.vy + g_CameraScrollY + BUFFER_1_Y;
            }
            g_FieldBgSourceOffsetX = SCREEN_W - g_CameraCenterX - g_CameraScrollX;
            g_FieldBgSourceOffsetY = VIEW_H - g_CameraCenterY - g_CameraScrollY;
        }
    } else if (renderData == g_FieldRenderData) {
        g_DrawEnvs[0].ofs[0] = g_CameraCenterX + g_CameraScrollX;
        g_DrawEnvs[0].ofs[1] = g_CameraCenterY + g_CameraScrollY;
    } else {
        //! @bug moves the first environment, should be g_DrawEnvs[1]
        g_DrawEnvs[0].ofs[0] = g_CameraCenterX + g_CameraScrollX;
        g_DrawEnvs[0].ofs[1] = g_CameraCenterY + g_CameraScrollY + BUFFER_1_Y;
    }
}

void FieldBackgroundInitPackets(SPRT_16* sprite16, FieldBgAnimEntry* anim, DR_MODE* mode) {
    s16* record;
    FieldBgTile16* layer1;
    FieldBgAnimatedTile16* layer2;
    u16* texturePages;
    u16 spriteCount = 0;
    s16 count;
    s32* offset;

    g_FieldBgSpriteToDrawModeOffset = 0;
    // The offsets are read through a pointer, the fields do not match
    offset = &FIELD_TILEMAP->layer1Offset;
    layer1 = (FieldBgTile16*)((u8*)FIELD_TILEMAP + *offset++);
    texturePages = (u16*)((u8*)FIELD_TILEMAP + *offset);
    record = FIELD_TILEMAP->data;
    for (;; record += 3) {
        s32 type = record[0];
        if (type == BG_RECORD_END) {
            record++;
            break;
        }
        if (type == BG_RECORD_DRAW_MODE) {
            SetDrawMode(mode, 0, 1, *texturePages++, NULL);
            g_FieldBgSpriteToDrawModeOffset++;
            mode++;
        } else {
            for (count = record[2]; count; layer1++, sprite16++, anim++, --count, spriteCount++) {
                SetSprt16(sprite16);
                SetShadeTex(sprite16, 1);
                SetSemiTrans(sprite16, 0);
                setRGB0(sprite16, 128, 128, 128);
                setXY0(sprite16, layer1->x, layer1->y);
                setUV0(sprite16, layer1->u, layer1->v);
                sprite16->clut = layer1->clut;
            }
        }
    }
    g_FieldBgSpriteToDrawModeOffset = g_FieldBgSpriteToDrawModeOffset - spriteCount;

    offset = &FIELD_TILEMAP->layer2Offset;
    layer2 = (FieldBgAnimatedTile16*)((u8*)FIELD_TILEMAP + *offset);
    for (;; record += 3) {
        s32 type = record[0];
        if (type == BG_RECORD_END) {
            break;
        }
        for (count = record[2]; count; --count, layer2++, sprite16++, anim++) {
            SetDrawMode(mode, 0, 1, layer2->tpage, NULL);
            SetSprt16(sprite16);
            SetShadeTex(sprite16, 1);
            mode++;
            if (!(layer2->parameter & BG_SEMI_TRANS)) {
                SetSemiTrans(sprite16, 0);
            } else {
                SetSemiTrans(sprite16, 1);
            }
            setRGB0(sprite16, layer2->depth, layer2->depth >> 8, 128);
            setXY0(sprite16, layer2->tile.x, layer2->tile.y);
            setUV0(sprite16, layer2->tile.u, layer2->tile.v);
            sprite16->clut = layer2->tile.clut;
            anim->parameter = layer2->parameter;
            anim->state = layer2->state;
        }
    }
}

void AddBackgroundToRender(OT_TYPE* ot, SPRT_16* bg1, FieldBgAnimEntry* bgAnim, DR_MODE* bgDm) {
    s16 index;
    s16 count;
    s32 group;
    s32 depth;
    s16* data;

    data = FIELD_TILEMAP->data;

    while (1) {
        s32 type = data[0];
        if (type == BG_RECORD_END) {
            data++;
            break;
        }
        if (type == BG_RECORD_DRAW_MODE) {
            addPrim(&ot[LEN(g_FieldRenderData[0].ot) - 1], &bgDm[data[1]]);
        } else if (g_FieldBgSourceOffsetY - 256 < type && type < g_FieldBgSourceOffsetY) {
            for (index = data[1], count = data[2]; count != 0; index++, count--) {
                if (g_FieldBgSourceOffsetX - VISIBLE_W < bg1[index].x0 && bg1[index].x0 < g_FieldBgSourceOffsetX) {
                    addPrim(&ot[LEN(g_FieldRenderData[0].ot) - 1], &bg1[index]);
                }
            }
        }
        data += 3;
    }

    while (1) {
        s32 type = data[0];
        if (type == BG_RECORD_END) {
            break;
        }
        if (g_FieldBgSourceOffsetY - 256 < type && type < g_FieldBgSourceOffsetY) {
            for (index = data[1], count = data[2]; count != 0; index++, count--) {
                if (bg1[index].x0 > g_FieldBgSourceOffsetX - VISIBLE_W && bg1[index].x0 < g_FieldBgSourceOffsetX) {
                    group = bgAnim[index].parameter & BG_GROUP;
                    if (!group) {
                        depth = SPRITE_DEPTH(bg1[index]);
                        addPrim(&ot[depth], &bg1[index]);
                        addPrim(&ot[depth], &bgDm[index + g_FieldBgSpriteToDrawModeOffset]);
                    } else if (g_FieldState.backgroundLayerVisibility[group] & bgAnim[index].state) {
                        depth = SPRITE_DEPTH(bg1[index]);
                        addPrim(&ot[depth], &bg1[index]);
                        addPrim(&ot[depth], &bgDm[index + g_FieldBgSpriteToDrawModeOffset]);
                    }
                }
            }
        }
        data += 3;
    }
}
