//! PSYQ=3.3 CC1=2.7.2 UNROLL=true

#include <game.h>
#include <libetc.h>
#include <libgte.h>
#include <psxsdk/inline_c.h>
#include "track_range.h"

#define SetSpadStack(addr)                                                                                             \
    {                                                                                                                  \
        __asm__ volatile("move $8,%0" ::"r"(addr) : "$8", "memory");                                                   \
        __asm__ volatile("sw $sp,0($8)" ::: "$8", "memory");                                                           \
        __asm__ volatile("addiu $8,$8,-4" ::: "$8", "memory");                                                         \
        __asm__ volatile("move $sp,$8" ::: "$8", "$sp", "memory");                                                     \
    }
#define ResetSpadStack()                                                                                               \
    {                                                                                                                  \
        __asm__ volatile("addiu $sp,$sp,4" ::: "$sp", "memory");                                                       \
        __asm__ volatile("lw $sp,0($sp)" ::: "$sp", "memory");                                                         \
    }

const SVECTOR g_ChocoboZeroRot = {0, 0, 0, 0};
const VECTOR g_ChocoboInitPos = {0, 0x190, 0x1E8, 0};

void MINI_Chocobo(void) {
    SVECTOR rot1 = g_ChocoboZeroRot;
    SVECTOR rot2 = g_ChocoboZeroRot;
    VECTOR pos = g_ChocoboInitPos;
    s32 ids[NUM_CHOCOBO];
    s32 keys[NUM_CHOCOBO];
    ChocoboTrackSegment* segment;
    s32 maxVSync1;
    s32 maxVSync2;
    s32 paused = 0;
    s32 frames;
    ChocoboGpuBuffer* gfx;
    Chocobo* chocobos;
    ChocoboModelTable* modelTable;
    s32* flags;
    Chocobo* model;
    POLY_F4* tile;
    FieldModelData* models;
    s32 i;
    s32 j;
    s32 k;
    s32 n;
    s32 next;
    s32 count;
    s32 tmp;
    s32 rank;
    s32 pos2;
    s16 dir;
    s32 mode;
    s32 limit;

    chocobos = g_ChocoboRacers;
    ChocoboInit();
    g_ChocoboCurBuf = &g_ChocoboBuffers[0];
    DrawSync(0);
    ChocoboRaceInit();
    ChocoboSetupRacers();
    ChocoboSelectRacerAtSegment(0, 0, 0);
    ChocoboInitMusic();
    g_AkaoCmd.opcode = AKAO_VOLUME_SET;
    g_AkaoCmd.params[0] = AKAO_VOL_MAX;
    AkaoExec();
    frames = 0;
    if (!Savemap.memory_bank_3[8]) {
        ChocoboBetMenu();
    }
    ChocoboResetRacerColors();
    g_ChocoboFadeAlpha = 0xFF;
    g_ChocoboPadState.unkC = 0;
    g_ChocoboEventState.fadeSpeed = -0x10;
    for (k = 0; k < NUM_CHOCOBO; k++) {
        if (!g_ChocoboModeFlags.playerRacing || chocobos[k].unk92) {
            chocobos[k].unk68 *= 2;
            chocobos[k].unk6C *= 2;
        }
    }
    g_AkaoCmd.opcode = AKAO_PLAY_MUSIC;
    g_AkaoCmd.params[0] = (u_long)&g_ChocoboTexBuf[0][0x2000];
    AkaoExec();
    maxVSync2 = 0;
    maxVSync1 = 0;
    g_ChocoboPadState.unk8 = 0;
    VSync(2);
    while (1) {
        if (g_ChocoboEventState.unk8 > 3000) {
            g_ChocoboEventState.fadeSpeed = 0x10;
            g_AkaoCmd.opcode = AKAO_VOL_SLIDE_FROM_CURR;
            g_AkaoCmd.params[0] = 0x3C;
            g_AkaoCmd.params[1] = 0;
            AkaoExec();
        }
        g_ChocoboTrackHolder.count = 0;
        g_ChocoboGpuPtr.index ^= 1;
        gfx = &g_ChocoboBuffers[0];
        if (g_ChocoboCurBuf == &g_ChocoboBuffers[0]) {
            gfx++;
        }
        g_ChocoboCurBuf = gfx;
        ClearOTagR(gfx->ot, LEN(gfx->ot));
        g_ChocoboGpuPtr.cur = g_ChocoboCurBuf;
        SetSpadStack(getScratchAddr(0xFF));
        ChocoboUpdateCameraAndEvents();
        ResetSpadStack();
        segment = &g_ChocoboSegments[chocobos[g_ChocoboPadState.unkC].unk0];
        if (segment->flags & 1) {
            ClearOTag(g_ChocoboCurBuf->ot2, LEN(g_ChocoboCurBuf->ot2));
            SetSpadStack(getScratchAddr(0xFF));
            ChocoboDrawTrackTris();
            ResetSpadStack();
        }
        if (segment->flags & 2) {
            g_ChocoboCurBuf->bg.r0 = segment->r;
            g_ChocoboCurBuf->bg.g0 = segment->g;
            g_ChocoboCurBuf->bg.b0 = segment->b;
            tile = &g_ChocoboCurBuf->bg;
            addPrim(&g_ChocoboCurBuf->ot[10], tile);
        }
        SetSpadStack(getScratchAddr(0xFF));
        ChocoboUpdateRanking();
        ChocoboDrawTrackSegments();
        ResetSpadStack();
        ChocoboDrawTrackProps();
        for (i = 0, mode = 3, modelTable = &g_ChocoboModelTable, flags = g_ChocoboRacerVisible; i < NUM_CHOCOBO; i++) {
            if (!flags[i]) {
                continue;
            }
            model = &chocobos[i];
            pos2 = model->unk80;
            dir = model->unk72;
            *(u_long*)getScratchAddr(0) = mode;
            ChocoboModelTransform(&modelTable->unk0->models[model->unk90], &g_ChocoboWorldMatrix, pos2, dir >> 8);
            *(u_long*)getScratchAddr(0) = mode;
            ChocoboModelTransform(&modelTable->unk0->models[model->unk92], &g_ChocoboWorldMatrix, pos2, dir >> 8);
        }
        for (i = 0; i < NUM_CHOCOBO; i++) {
            if (!g_ChocoboRacerVisible[i]) {
                continue;
            }
            model = &chocobos[i];
            count = g_ChocoboTrackHolder.count;
            next = count + 1;
            g_ChocoboTrackHolder.count = next;
            g_ChocoboDrawQueue[count] = &(models = g_ChocoboModelTable.unk0)->models[model->unk90];
            g_ChocoboTrackHolder.count = count + 2;
            g_ChocoboDrawQueue[next] = &models->models[model->unk92];
        }
        for (i = 0; i < g_ChocoboTrackHolder.count; i++) {
            ChocoboModelQueueDraw(g_ChocoboDrawQueue[i]);
        }
        if (++g_ChocoboEventState.unk0 == 60) {
            g_ChocoboModeFlags.raceStarted = -1;
            for (k = 0; k < NUM_CHOCOBO; k++) {
                if (chocobos[k].unkA0) {
                    chocobos[k].unk48 = 60;
                } else {
                    chocobos[k].unk48 = 10;
                }
            }
        }
        g_ChocoboTrackHolder.previousButtons = g_ChocoboPadState.pressed;
        if ((g_ChocoboPadState.pressed & 0x800) && g_ChocoboUnk7478) {
            g_ChocoboEventState.fadeSpeed = 0x10;
            g_AkaoCmd.opcode = AKAO_VOL_SLIDE_FROM_CURR;
            g_AkaoCmd.params[0] = 0x3C;
            g_AkaoCmd.params[1] = 0;
            AkaoExec();
        }
        g_ChocoboPadState.pressed = InputReadPadsRaw();
        if (g_ChocoboTrackHolder.previousButtons != g_ChocoboPadState.pressed && g_ChocoboModeFlags.playerRacing &&
            (g_ChocoboPadState.pressed & PAD_SELECT)) {
            chocobos->unk60 = !chocobos->unk60;
        }
        g_ChocoboTrackHolder.unk18 = VSync(1);
        DrawSync(0);
        g_ChocoboTrackHolder.unk1C = VSync(1);
        if (maxVSync1 < g_ChocoboTrackHolder.unk18) {
            maxVSync1 = g_ChocoboTrackHolder.unk18;
        }
        if (maxVSync2 < g_ChocoboTrackHolder.unk1C) {
            maxVSync2 = g_ChocoboTrackHolder.unk1C;
        }
        if (paused) {
            if (g_ChocoboPadState.pressed & PAD_R1) {
                paused = !paused;
                frames++;
            }
        } else if (g_ChocoboPadState.pressed & PAD_R2) {
            paused = !paused;
            frames++;
        }
        if (g_ChocoboModeFlags.playerRacing && frames > 10) {
            limit = chocobos->unk6C;
            chocobos->unk68 += limit / 150;
            if (limit < chocobos->unk68) {
                chocobos->unk68 = limit;
            }
            frames = 0;
        }
        if (g_ChocoboFadeAlpha >= 0x100 && g_ChocoboEventState.fadeSpeed > 0) {
            g_ChocoboEventState.fadeSpeed = 0;
            break;
        }
        chocobos->unk94--;
        VSync(2);
        g_ChocoboPadState.unk8++;
        g_ChocoboEventState.unk28 = VSync(1);
        PutDrawEnv(&g_ChocoboCurBuf->draw);
        PutDispEnv(&g_ChocoboCurBuf->disp);
        ClearImage(&g_ChocoboCurBuf->draw.clip, segment->r, segment->g, segment->b);
        if (segment->flags & 1) {
            DrawOTag(g_ChocoboCurBuf->ot2);
        }
        SetSpadStack(getScratchAddr(0xFF));
        ChocoboDrawHud();
        ResetSpadStack();
        DrawOTag(&g_ChocoboCurBuf->ot[LEN(g_ChocoboCurBuf->ot) - 1]);
        ChocoboDrawFade();
    }

    n = 0;
    rank = 0;
    for (k = 0; k < NUM_CHOCOBO; k++) {
        if (rank < g_ChocoboRacers[k].unk70) {
            rank = g_ChocoboRacers[k].unk70;
        }
    }
    rank++;
    for (k = 0; k < NUM_CHOCOBO; k++) {
        if (!chocobos[k].unk70) {
            ids[n] = k;
            keys[n] = chocobos[k].unk0;
            n++;
        }
    }
    for (k = 0; k < n; k++) {
        for (j = 0; j < n - 1; j++) {
            if (keys[j] < keys[k]) {
                tmp = keys[j];
                keys[j] = keys[k];
                keys[k] = tmp;
                tmp = ids[j];
                ids[j] = ids[k];
                ids[k] = tmp;
            }
        }
    }
    for (k = 0; k < n; k++) {
        (&g_ChocoboRacers[ids[k]])->unk70 = rank++;
    }
    g_AkaoCmd.opcode = AKAO_SET_REVERB_MUL;
    g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
    AkaoExec();
    if (!Savemap.memory_bank_3[8]) {
        ChocoboBetResult();
    }
    Savemap.memory_bank_3[25] = g_ChocoboRacers[0].unk70 - 1;
}

void ChocoboDrawTrackProps(void) {
    s32 count = g_ChocoboTrackHolder.track->count;
    s32 start = (g_ChocoboFirstSegment + count) % count;
    s32 end = (g_ChocoboTrackHolder.unk4 + count) % count;

    PushMatrix();
    if (end < start) {
        ChocoboDrawTrackPropRange(0, end);
        ChocoboDrawTrackPropRange(start, count);
    } else {
        ChocoboDrawTrackPropRange(start, end);
    }
    PopMatrix();
}

void ChocoboDrawTrackPropRange(s32 start, s32 end) {
    ChocoboTrackNode* prop;
    FieldModel* model;
    u16* anim;
    s32 flag;
    s32 i;
    u8 n;
    ChocoboModelTable* table;
    s32 id;

    for (i = start; i < end; i++) {
        table = &g_ChocoboModelTable;
        n = g_ChocoboSegments[i].prop;
        if (n == 0) {
            continue;
        }
        prop = &g_ChocoboTrackHolder.track->nodes[n - 1];
        id = prop->model;
        gte_ldv0(prop);
        gte_rtps();
        model = &table->unk0->models[id];
        anim = (u16*)(model->animationOffset + model->modelData);
        gte_stflg(&flag);
        if (flag < 0) {
            continue;
        }
        model->translationX = prop->x;
        model->translationY = prop->y;
        model->translationZ = prop->z;
        model->rotationX = prop->r;
        model->rotationY = prop->g;
        model->rotationZ = prop->b;
        PushMatrix();
        *(u_long*)getScratchAddr(0) = 3;
        ChocoboModelTransform(&table->unk0->models[id], &g_ChocoboWorldMatrix, 0, prop->frame);
        g_ChocoboDrawQueue[g_ChocoboTrackHolder.count++] = &table->unk0->models[id];
        PopMatrix();
        prop->frame += prop->step;
        if (prop->frame >= *anim) {
            if (prop->flags & 2) {
                prop->frame = 0;
            } else {
                prop->frame = *anim - 1;
            }
        }
        if (prop->frame < 0) {
            prop->frame = 0;
        }
    }
}

void ChocoboResetRacerColors(void) {
    ChocoboModelTable* table;
    FieldModel* model;
    Chocobo* chocobo;
    s32 i;

    for (i = 0, table = &g_ChocoboModelTable; i < NUM_CHOCOBO; i++) {
        chocobo = &g_ChocoboRacers[i];
        model = &table->unk0->models[chocobo->unk92];
        table->unk0->models[chocobo->unk90].rotationX = model->rotationX = 0xC0;
        table->unk0->models[chocobo->unk90].rotationY = model->rotationY = 0;
        table->unk0->models[chocobo->unk90].rotationZ = model->rotationZ = 0x80;
    }
}
