#include <game.h>
#include <libetc.h>
#include <libgte.h>
#include <psxsdk/inline_c.h>
#include "chocobo_retail.h"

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
    g_ChocoboPadState.focusRacer = 0;
    g_ChocoboEventState.fadeSpeed = -0x10;
    for (k = 0; k < NUM_CHOCOBO; k++) {
        if (!g_ChocoboModeFlags.playerRacing || chocobos[k].mountModel) {
            chocobos[k].stamina *= 2;
            chocobos[k].maxStamina *= 2;
        }
    }
    g_AkaoCmd.opcode = AKAO_PLAY_MUSIC;
    g_AkaoCmd.params[0] = (u_long)&g_ChocoboMusic[0][0x2000];
    AkaoExec();
    maxVSync2 = 0;
    maxVSync1 = 0;
    g_ChocoboPadState.frame = 0;
    VSync(2);
    while (1) {
        if (g_ChocoboEventState.finishFrames > 3000) {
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
        segment = &g_ChocoboSegments[chocobos[g_ChocoboPadState.focusRacer].segment];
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
            pos2 = model->animation;
            dir = model->animationTime;
            *(u_long*)getScratchAddr(0) = mode;
            KawaiBuildBoneMatrices(&modelTable->data->models[model->riderModel], &g_ChocoboWorldMatrix, pos2, dir >> 8);
            *(u_long*)getScratchAddr(0) = mode;
            KawaiBuildBoneMatrices(&modelTable->data->models[model->mountModel], &g_ChocoboWorldMatrix, pos2, dir >> 8);
        }
        for (i = 0; i < NUM_CHOCOBO; i++) {
            if (!g_ChocoboRacerVisible[i]) {
                continue;
            }
            model = &chocobos[i];
            count = g_ChocoboTrackHolder.count;
            next = count + 1;
            g_ChocoboTrackHolder.count = next;
            g_ChocoboDrawQueue[count] = &(models = g_ChocoboModelTable.data)->models[model->riderModel];
            g_ChocoboTrackHolder.count = count + 2;
            g_ChocoboDrawQueue[next] = &models->models[model->mountModel];
        }
        for (i = 0; i < g_ChocoboTrackHolder.count; i++) {
            KawaiDrawModel(g_ChocoboDrawQueue[i]);
        }
        if (++g_ChocoboEventState.startFrame == 60) {
            g_ChocoboModeFlags.raceStarted = -1;
            for (k = 0; k < NUM_CHOCOBO; k++) {
                if (chocobos[k].slowStart) {
                    chocobos[k].startDelay = 60;
                } else {
                    chocobos[k].startDelay = 10;
                }
            }
        }
        g_ChocoboTrackHolder.previousButtons = g_ChocoboPadState.pressed;
        if ((g_ChocoboPadState.pressed & 0x800) && g_ChocoboCanSkip) {
            g_ChocoboEventState.fadeSpeed = 0x10;
            g_AkaoCmd.opcode = AKAO_VOL_SLIDE_FROM_CURR;
            g_AkaoCmd.params[0] = 0x3C;
            g_AkaoCmd.params[1] = 0;
            AkaoExec();
        }
        g_ChocoboPadState.pressed = InputReadPadsRaw();
        if (g_ChocoboTrackHolder.previousButtons != g_ChocoboPadState.pressed && g_ChocoboModeFlags.playerRacing &&
            (g_ChocoboPadState.pressed & PAD_SELECT)) {
            chocobos->manualControl = !chocobos->manualControl;
        }
        g_ChocoboTrackHolder.drawStart = VSync(1);
        DrawSync(0);
        g_ChocoboTrackHolder.drawEnd = VSync(1);
        if (maxVSync1 < g_ChocoboTrackHolder.drawStart) {
            maxVSync1 = g_ChocoboTrackHolder.drawStart;
        }
        if (maxVSync2 < g_ChocoboTrackHolder.drawEnd) {
            maxVSync2 = g_ChocoboTrackHolder.drawEnd;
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
            limit = chocobos->maxStamina;
            chocobos->stamina += limit / 150;
            if (limit < chocobos->stamina) {
                chocobos->stamina = limit;
            }
            frames = 0;
        }
        if (g_ChocoboFadeAlpha >= 0x100 && g_ChocoboEventState.fadeSpeed > 0) {
            g_ChocoboEventState.fadeSpeed = 0;
            break;
        }
        chocobos->countdown--;
        VSync(2);
        g_ChocoboPadState.frame++;
        g_ChocoboEventState.vblank = VSync(1);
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
        if (rank < g_ChocoboRacers[k].finishPlace) {
            rank = g_ChocoboRacers[k].finishPlace;
        }
    }
    rank++;
    for (k = 0; k < NUM_CHOCOBO; k++) {
        if (!chocobos[k].finishPlace) {
            ids[n] = k;
            keys[n] = chocobos[k].segment;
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
        (&g_ChocoboRacers[ids[k]])->finishPlace = rank++;
    }
    g_AkaoCmd.opcode = AKAO_SET_REVERB_MUL;
    g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
    AkaoExec();
    if (!Savemap.memory_bank_3[8]) {
        ChocoboBetResult();
    }
    Savemap.memory_bank_3[25] = g_ChocoboRacers[0].finishPlace - 1;
}

void ChocoboDrawTrackProps(void) {
    s32 count;
    s32 end;
    s32 start;

    count = g_ChocoboTrackHolder.track->count;
    start = (g_ChocoboFirstVisibleSegment + count) % count;
    end = (g_ChocoboTrackHolder.endSegment + count) % count;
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
        model = &table->data->models[id];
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
        KawaiBuildBoneMatrices(&table->data->models[id], &g_ChocoboWorldMatrix, 0, prop->frame);
        g_ChocoboDrawQueue[g_ChocoboTrackHolder.count++] = &table->data->models[id];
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
        model = &table->data->models[chocobo->mountModel];
        table->data->models[chocobo->riderModel].rotationX = model->rotationX = 0xC0;
        table->data->models[chocobo->riderModel].rotationY = model->rotationY = 0;
        table->data->models[chocobo->riderModel].rotationZ = model->rotationZ = 0x80;
    }
}
