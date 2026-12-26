//! PSYQ=3.3 CC1=2.6.3

#include <game.h>
#include <libetc.h>
#include "field/field_private.h"
#include "main/cd.h"

#define MAX_MODEL_DEPTH 3840 // models farther away are not drawn

KawaiState g_KawaiState = {
    1,
    {0},
    0,
    {
        {
            {0},
        },
        {0},
    },
    {
        {
            {4096, 4096, 4096},
            {4096, 4096, 4096},
            {4096, 4096, 4096},
        },
        {0},
    },
    {0},
    0,
    0,
    g_KawaiFuncs,
    NUM_KAWAI_FUNCS,
    0,
    0,
    0,
    0,
};

s16 g_FieldBgSpriteToDrawModeOffset;
s32 g_FieldCameraWork; // not used

void FieldModelLoadAndInit(void) {
    u8* packets = FIELD_PACKETS;
    FieldModel* model;
    u32 i;

    g_FieldModelData = FIELD_MODELS;
    g_FieldFaceTextureData = FIELD_FACE_TEXTURES;
    for (i = 0; i < g_FieldModelData->modelCount; i++) {
        model = &g_FieldModelData->models[i];
        packets = FieldModelCreatePktsAndMtrxs(model, packets);
        FieldModelLoadBsxTexToVram(model->textures, model->textureCount);
        KawaiLoadEyesMouthTexToVram(i, 0);
    }
    for (i = 1; i < g_FieldModelData->modelCount; i++) {
        g_FieldModelData->models[i].visible = 0;
    }
}

void FieldModelUpdateAndRender(FieldRenderData* renderData) {
    SVECTOR pos;
    SVECTOR screenPos;
    s32 i;

    g_KawaiState.renderData = renderData;
    g_KawaiState.bufferIndex = g_RenderBufferIndex;
    for (i = 0; i < g_FieldModelData->modelCount; i++) {
        g_FieldModelData->models[i].translationX = FROM_FIXED(g_FieldEntity[i].posX);
        g_FieldModelData->models[i].translationY = FROM_FIXED(g_FieldEntity[i].posY);
        g_FieldModelData->models[i].translationZ = FROM_FIXED(g_FieldEntity[i].posZ) - 10;
        pos.vx = FROM_FIXED(g_FieldEntity[i].posX);
        pos.vy = FROM_FIXED(g_FieldEntity[i].posY);
        pos.vz = FROM_FIXED(g_FieldEntity[i].posZ) - 10;
        if (FieldCalcWorldToScreenPos(&pos, &screenPos) < MAX_MODEL_DEPTH) {
            g_FieldModelData->models[i].rotationZ = g_FieldEntity[i].dir + g_FieldEntity[i].moveDirAdd;
            FieldModelAnimCalcMtrxs(&g_FieldModelData->models[i], &g_FieldCamera->lookAt, g_FieldEntity[i].activeAnimId,
                                    g_FieldEntity[i].animCurrentFrame);
        }
    }
    for (i = 0; i < g_FieldModelData->modelCount; i++) {
        pos.vx = FROM_FIXED(g_FieldEntity[i].posX);
        pos.vy = FROM_FIXED(g_FieldEntity[i].posY);
        pos.vz = FROM_FIXED(g_FieldEntity[i].posZ) - 10;
        if (FieldCalcWorldToScreenPos(&pos, &screenPos) < MAX_MODEL_DEPTH) {
            FieldModelPrepareRender(&g_FieldModelData->models[i]);
        }
    }
}

void FieldCameraAssign(void) {
    if (g_FieldMoviePlaying == 0 || g_FieldState.movieCamDisabled == 1) {
        g_FieldCamera = FIELD_CAMERA;
    } else {
        g_FieldCamera = g_MovieCamera;
    }
}

void FieldUpdateMovieStream(void) {
    switch (SystemCdromReadChain()) {
    case CDOP_IDLE:
        if (g_FieldState.eventCmd == EVTCMD_LOAD_MOVIE) {
            SysMoviePlay(g_FieldMovieBuffer, g_FieldState.eventCmdParam);
            g_FieldState.eventCmdState = EVTCMDST_ACTIVE;
        }
        if (g_FieldMoviePlaying == 1) {
            g_FieldMoviePlaying = 0;
            g_FieldState.eventCmdState = EVTCMDST_DONE;
        }
        break;
    case CDOP_MOVIE_READY: // the stream is ready
        if (g_FieldState.eventCmd == EVTCMD_LOAD_MOVIE) {
            g_FieldState.eventCmdState = EVTCMDST_DONE;
        }
        if (g_FieldState.eventCmd == EVTCMD_PLAY_MOVIE) {
            g_FieldState.eventCmdState = EVTCMDST_ACTIVE;
            SysMovieStartPlay();
            g_FieldMoviePlaying = 1;
        }
        break;
    }
}

void FieldLoadMimToVram(s32 unused1, u_long* data) {
    u8 unused[8]; // room in the stack frame, like unused2
    FieldMim mim;
    RECT rect;
    u8 unused2[40];

    mim.palette.size = data[0];
    mim.palette.x = data[1];
    mim.palette.y = data[1] >> 16;
    mim.palette.width = data[2];
    mim.palette.height = data[2] >> 16;
    data += 3;
    mim.palette.data = data;
    data += mim.palette.size / 4 - 3;

    mim.image1.size = *data++;
    mim.image1.x = *data;
    mim.image1.y = *data++ >> 16;
    mim.image1.width = (u16)*data * 2;
    mim.image1.height = *data++ >> 16;
    mim.image1.data = data;
    data += mim.image1.size / 4 - 3;

    mim.image2.size = *data++;
    mim.image2.x = *data;
    mim.image2.y = *data++ >> 16;
    mim.image2.width = (u16)*data * 2;
    mim.image2.height = *data++ >> 16;
    mim.image2.data = data;

    setRECT(&rect, 0, PALETTE_VRAM_Y, 256, 16);
    DrawSync(0);
    LoadImage(&rect, mim.palette.data);
    DrawSync(0);
    mim.image1.tpage =
        LoadTPage(mim.image1.data, 1, 0, mim.image1.x, mim.image1.y, mim.image1.width, mim.image1.height);
    if (mim.image2.size) {
        DrawSync(0);
        mim.image2.tpage =
            LoadTPage(mim.image2.data, 1, 0, mim.image2.x, mim.image2.y, mim.image2.width, mim.image2.height);
    }
    DrawSync(0);
}

// Does not use its parameters.
u32 FieldButtonsUpdate(s32* centerX, s32* centerY) {
    FieldState* state = &g_FieldState;
    u32 keys = PadRead(1);

    state->activeKeysPrev = state->activeKeys;
    state->activeKeys = keys;
    state->pressedKeys = (keys ^ state->activeKeysPrev) & keys;
    state->releasedKeys = (keys ^ state->activeKeysPrev) & ~keys;
    return keys;
}
