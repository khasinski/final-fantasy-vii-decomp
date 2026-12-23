//! PSYQ=4.0 CC1=2.7.2 UNROLL=true FORCE_ADDR=true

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

// Runs a whole race: the bet menu, the race itself and the result.
void MINI_Chocobo(void) {
    // The original prepares these three and never uses them.
    SVECTOR rot1 = g_ChocoboZeroRot;
    SVECTOR rot2 = g_ChocoboZeroRot;
    VECTOR pos = g_ChocoboInitPos;
    s32 ids[NUM_CHOCOBO];
    s32 keys[NUM_CHOCOBO];
    ChocoboTrackSegment* segment;
    // The longest times of a frame before and after the wait for the GPU; no code reads them.
    s32 maxDrawStart;
    s32 maxDrawEnd;
    s32 waitForR1 = 0;
    s32 shoulderPresses;
    ChocoboGpuBuffer* gfx;
    Chocobo* racer;
    s32 i;
    s32 j;
    s32 k;
    s32 n;
    s32 tmp;
    s32 place;
    s32 animation;
    s16 animationTime;
    s32 limit;

    ChocoboInit();
    g_ChocoboCurBuf = &g_ChocoboBuffers[0];
    DrawSync(0);
    ChocoboRaceInit();
    ChocoboSetupRacers();
    ChocoboFollowRacerFrom(0, 0, 0);
    ChocoboInitMusic();
    g_AkaoCmd.opcode = AKAO_VOLUME_SET;
    g_AkaoCmd.params[0] = AKAO_VOL_MAX;
    AkaoExec();
    shoulderPresses = 0;
    if (!Savemap.memory_bank_3[CHOCOBO_VAR_NO_BETTING]) {
        ChocoboBetMenu();
    }
    ChocoboResetRacerRotations();
    g_ChocoboFadeAlpha = CHOCOBO_FADE_BLACK - 1;
    g_ChocoboFocusRacer = 0;
    g_ChocoboFadeSpeed = -CHOCOBO_FADE_STEP;
    for (k = 0; k < NUM_CHOCOBO; k++) {
        if (!g_ChocoboPlayerRacing || g_ChocoboRacers[k].mountModel) {
            g_ChocoboRacers[k].stamina *= 2;
            g_ChocoboRacers[k].maxStamina *= 2;
        }
    }
    g_AkaoCmd.opcode = AKAO_PLAY_MUSIC;
    g_AkaoCmd.params[0] = (u_long)&g_ChocoboMusic[0][0x2000];
    AkaoExec();
    maxDrawEnd = 0;
    maxDrawStart = 0;
    g_ChocoboFrame = 0;
    VSync(2);
    while (1) {
        if (g_ChocoboFinishTime > 3000) {
            g_ChocoboFadeSpeed = CHOCOBO_FADE_STEP;
            g_AkaoCmd.opcode = AKAO_VOL_SLIDE_FROM_CURR;
            g_AkaoCmd.params[0] = 60;
            g_AkaoCmd.params[1] = 0;
            AkaoExec();
        }
        g_ChocoboDrawCount = 0;
        g_ChocoboDrawState.index ^= 1;
        gfx = &g_ChocoboBuffers[0];
        if (g_ChocoboCurBuf == &g_ChocoboBuffers[0]) {
            gfx++;
        }
        g_ChocoboCurBuf = gfx;
        ClearOTagR(gfx->ot, LEN(gfx->ot));
        g_ChocoboDrawState.cur = g_ChocoboCurBuf;
        SetSpadStack(getScratchAddr(0xFF));
        ChocoboUpdateCameraAndEvents();
        ResetSpadStack();
        segment = &g_ChocoboSegments[g_ChocoboRacers[g_ChocoboFocusRacer].segment];
        if (segment->flags & SEGMENT_BACKDROP) {
            ClearOTag(g_ChocoboCurBuf->backdropOt, LEN(g_ChocoboCurBuf->backdropOt));
            SetSpadStack(getScratchAddr(0xFF));
            ChocoboDrawBackdrop();
            ResetSpadStack();
        }
        if (segment->flags & SEGMENT_TINT) {
            g_ChocoboCurBuf->tint.r0 = segment->r;
            g_ChocoboCurBuf->tint.g0 = segment->g;
            g_ChocoboCurBuf->tint.b0 = segment->b;
            addPrim(&g_ChocoboCurBuf->ot[10], &g_ChocoboCurBuf->tint);
        }
        SetSpadStack(getScratchAddr(0xFF));
        ChocoboUpdateRacers();
        ChocoboDrawTrackSegments();
        ResetSpadStack();
        ChocoboDrawTrackProps();
        for (i = 0; i < NUM_CHOCOBO; i++) {
            if (!g_ChocoboRacerVisible[i]) {
                continue;
            }
            racer = &g_ChocoboRacers[i];
            animation = racer->animation;
            animationTime = racer->animationTime;
            *getScratchAddr(0) = KAWAI_MOVE_BONES | KAWAI_PLACE_MODEL;
            KawaiBuildBoneMatrices(&g_ChocoboModelData->models[racer->riderModel], &g_ChocoboWorldMatrix, animation,
                                   animationTime >> 8);
            *getScratchAddr(0) = KAWAI_MOVE_BONES | KAWAI_PLACE_MODEL;
            KawaiBuildBoneMatrices(&g_ChocoboModelData->models[racer->mountModel], &g_ChocoboWorldMatrix, animation,
                                   animationTime >> 8);
        }
        for (i = 0; i < NUM_CHOCOBO; i++) {
            if (!g_ChocoboRacerVisible[i]) {
                continue;
            }
            racer = &g_ChocoboRacers[i];
            g_ChocoboDrawQueue[g_ChocoboDrawCount++] = &g_ChocoboModelData->models[racer->riderModel];
            g_ChocoboDrawQueue[g_ChocoboDrawCount++] = &g_ChocoboModelData->models[racer->mountModel];
        }
        for (i = 0; i < g_ChocoboDrawCount; i++) {
            KawaiDrawModel(g_ChocoboDrawQueue[i]);
        }
        if (++g_ChocoboRaceTime == 60) {
            g_ChocoboRaceStarted = -1;
            for (k = 0; k < NUM_CHOCOBO; k++) {
                if (g_ChocoboRacers[k].fastStart) {
                    g_ChocoboRacers[k].dashTime = 60;
                } else {
                    g_ChocoboRacers[k].dashTime = 10;
                }
            }
        }
        g_ChocoboPreviousButtons = g_ChocoboButtons;
        if ((g_ChocoboButtons & PAD_START) && g_ChocoboCanSkip) {
            g_ChocoboFadeSpeed = CHOCOBO_FADE_STEP;
            g_AkaoCmd.opcode = AKAO_VOL_SLIDE_FROM_CURR;
            g_AkaoCmd.params[0] = 60;
            g_AkaoCmd.params[1] = 0;
            AkaoExec();
        }
        g_ChocoboButtons = InputReadPadsRaw();
        if (g_ChocoboPreviousButtons != g_ChocoboButtons && g_ChocoboPlayerRacing &&
            (g_ChocoboButtons & PAD_SELECT)) {
            g_ChocoboRacers[0].manualControl = !g_ChocoboRacers[0].manualControl;
        }
        g_ChocoboDrawStart = VSync(1);
        DrawSync(0);
        g_ChocoboDrawEnd = VSync(1);
        if (maxDrawStart < g_ChocoboDrawStart) {
            maxDrawStart = g_ChocoboDrawStart;
        }
        if (maxDrawEnd < g_ChocoboDrawEnd) {
            maxDrawEnd = g_ChocoboDrawEnd;
        }
        // R2 and R1 by turns give the bird of the player stamina. To hold both of them counts in each frame.
        if (waitForR1) {
            if (g_ChocoboButtons & PAD_R1) {
                waitForR1 = !waitForR1;
                shoulderPresses++;
            }
        } else if (g_ChocoboButtons & PAD_R2) {
            waitForR1 = !waitForR1;
            shoulderPresses++;
        }
        if (g_ChocoboPlayerRacing && shoulderPresses > 10) {
            limit = g_ChocoboRacers[0].maxStamina;
            g_ChocoboRacers[0].stamina += limit / 150;
            if (limit < g_ChocoboRacers[0].stamina) {
                g_ChocoboRacers[0].stamina = limit;
            }
            shoulderPresses = 0;
        }
        if (g_ChocoboFadeAlpha >= CHOCOBO_FADE_BLACK && g_ChocoboFadeSpeed > 0) {
            g_ChocoboFadeSpeed = 0;
            break;
        }
        g_ChocoboRacers[0].cryDelay--;
        VSync(2);
        g_ChocoboFrame++;
        g_ChocoboDrawNext = VSync(1);
        PutDrawEnv(&g_ChocoboCurBuf->draw);
        PutDispEnv(&g_ChocoboCurBuf->disp);
        ClearImage(&g_ChocoboCurBuf->draw.clip, segment->r, segment->g, segment->b);
        if (segment->flags & SEGMENT_BACKDROP) {
            DrawOTag(g_ChocoboCurBuf->backdropOt);
        }
        SetSpadStack(getScratchAddr(0xFF));
        ChocoboDrawHud();
        ResetSpadStack();
        DrawOTag(&g_ChocoboCurBuf->ot[LEN(g_ChocoboCurBuf->ot) - 1]);
        ChocoboDrawFade();
    }

    n = 0;
    place = 0;
    // The racers that are still running get the last places in their order.
    for (k = 0; k < NUM_CHOCOBO; k++) {
        if (place < g_ChocoboRacers[k].finishPlace) {
            place = g_ChocoboRacers[k].finishPlace;
        }
    }
    place++;
    for (k = 0; k < NUM_CHOCOBO; k++) {
        if (!g_ChocoboRacers[k].finishPlace) {
            ids[n] = k;
            keys[n] = g_ChocoboRacers[k].segment;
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
        g_ChocoboRacers[ids[k]].finishPlace = place++;
    }
    g_AkaoCmd.opcode = AKAO_SET_REVERB_MUL;
    g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
    AkaoExec();
    if (!Savemap.memory_bank_3[CHOCOBO_VAR_NO_BETTING]) {
        ChocoboBetResult();
    }
    Savemap.memory_bank_3[CHOCOBO_VAR_PLACE] = g_ChocoboRacers[0].finishPlace - 1;
}

// Draws the models beside the visible part of the course, which can pass the start line.
void ChocoboDrawTrackProps(void) {
    s32 count;
    s32 end;
    s32 start;

    count = g_ChocoboTrack->count;
    start = (g_ChocoboFirstVisibleSegment + count) % count;
    end = (g_ChocoboLastVisibleSegment + count) % count;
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
    ChocoboTrackProp* prop;
    FieldModel* model;
    FieldModelAnimation* animation;
    s32 flag;
    s32 i;
    u8 n;
    s32 id;

    for (i = start; i < end; i++) {
        n = g_ChocoboSegments[i].prop;
        if (n == 0) {
            continue;
        }
        prop = &g_ChocoboTrack->props[n - 1];
        id = prop->model;
        gte_ldv0(prop);
        gte_rtps();
        model = &g_ChocoboModelData->models[id];
        animation = (FieldModelAnimation*)(model->modelData + model->animationOffset);
        gte_stflg(&flag);
        if (flag < 0) {
            continue;
        }
        model->translationX = prop->x;
        model->translationY = prop->y;
        model->translationZ = prop->z;
        model->rotationX = prop->rotX;
        model->rotationY = prop->rotY;
        model->rotationZ = prop->rotZ;
        PushMatrix();
        *getScratchAddr(0) = KAWAI_MOVE_BONES | KAWAI_PLACE_MODEL;
        KawaiBuildBoneMatrices(&g_ChocoboModelData->models[id], &g_ChocoboWorldMatrix, 0, prop->frame);
        g_ChocoboDrawQueue[g_ChocoboDrawCount++] = &g_ChocoboModelData->models[id];
        PopMatrix();
        prop->frame += prop->step;
        if (prop->frame >= animation->frameCount) {
            if (prop->flags & PROP_LOOP) {
                prop->frame = 0;
            } else {
                prop->frame = animation->frameCount - 1;
            }
        }
        if (prop->frame < 0) {
            prop->frame = 0;
        }
    }
}

void ChocoboResetRacerRotations(void) {
    FieldModel* model;
    Chocobo* chocobo;
    s32 i;

    for (i = 0; i < NUM_CHOCOBO; i++) {
        chocobo = &g_ChocoboRacers[i];
        model = &g_ChocoboModelData->models[chocobo->mountModel];
        g_ChocoboModelData->models[chocobo->riderModel].rotationX = model->rotationX = 0xC0;
        g_ChocoboModelData->models[chocobo->riderModel].rotationY = model->rotationY = 0;
        g_ChocoboModelData->models[chocobo->riderModel].rotationZ = model->rotationZ = 0x80;
    }
}
