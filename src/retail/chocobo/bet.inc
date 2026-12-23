#include <game.h>
#include <libgte.h>
#include <libgpu.h>
#include <libetc.h>
#include "chocobo_retail.h"

void ChocoboDrawBetNumber(u32 number, s32 x, s32 y) {
    SPRT_16 digits[11];
    s32 i;
    s32 digit;

    g_ChocoboDigitPage.tpage = GetTPage(0, 0, 640, 256);
    g_ChocoboCurBuf->prims[g_ChocoboPrimCount].ft3 = g_ChocoboDigitPage;
    addPrim(&g_ChocoboCurBuf->ot[61], &g_ChocoboCurBuf->prims[g_ChocoboPrimCount]);
    g_ChocoboPrimCount++;

    if (!number) {
        digits[0].x0 = x;
        digits[0].y0 = y;
        digits[0].u0 = 8;
        digits[0].v0 = 240;
        digits[0].clut = 0x79E4;
        setlen(&digits[0], 3);
        *(u32*)&digits[0].r0 = 0x7C808080;
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].sprt16 = digits[0];
        addPrim(&g_ChocoboCurBuf->ot[60], &g_ChocoboCurBuf->prims[g_ChocoboPrimCount]);
        g_ChocoboPrimCount++;
    } else {
        for (i = 0; i < LEN(digits); i++) {
            digit = number % 10;
            digits[i].x0 = x - i * 12;
            digits[i].y0 = y;
            if (number) {
                digits[i].u0 = digit * 16 + 8;
            } else {
                digits[i].u0 = 240;
            }
            digits[i].v0 = 240;
            digits[i].clut = 0x79E4;
            setlen(&digits[i], 3);
            *(u32*)&digits[i].r0 = 0x7C808080;
            number /= 10;
            g_ChocoboCurBuf->prims[g_ChocoboPrimCount].sprt16 = digits[i];
            addPrim(&g_ChocoboCurBuf->ot[60], &g_ChocoboCurBuf->prims[g_ChocoboPrimCount]);
            g_ChocoboPrimCount++;
        }
    }
}

void ChocoboDrawBetPreview(s32 racerId) {
    MATRIX matrix;
    SVECTOR rotation;
    VECTOR position;
    Chocobo* racer = &g_ChocoboRacers[racerId];
    FieldModel* mount;
    FieldModelAnimation* animations;
    s32 animation;
    u32 pad;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0x800;
    RotMatrix(&rotation, &matrix);
    position.vx = g_ChocoboPreviewX;
    position.vy = g_ChocoboPreviewY;
    position.vz = g_ChocoboPreviewZ;
    TransMatrix(&matrix, &position);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    PushMatrix();

    animation = racer->effectMode == 2;
    mount = &g_ChocoboModelTable.data->models[racer->mountModel];
    animations = (FieldModelAnimation*)(mount->modelData + mount->animationOffset);
    // Holding R2 on the first pad hands manual preview controls to the second.
    if (g_ChocoboPadState.pressed & PAD_R2) {
        pad = g_ChocoboPadState.pressed >> 16;
        if (pad & PAD_LEFT) {
            g_ChocoboPreviewYaw++;
        }
        if (pad & PAD_RIGHT) {
            g_ChocoboPreviewYaw--;
        }
        if (pad & PAD_UP) {
            g_ChocoboPreviewPitch++;
        }
        if (pad & PAD_DOWN) {
            g_ChocoboPreviewPitch--;
        }
        if (pad & PAD_L1) {
            g_ChocoboPreviewRoll++;
        }
        if (pad & PAD_L2) {
            g_ChocoboPreviewRoll--;
        }
        if (pad & PAD_R1) {
            g_ChocoboPreviewZ -= 20;
            if (g_ChocoboPreviewZ < 150) {
                g_ChocoboPreviewZ = 150;
            }
        }
        if (pad & PAD_R2) {
            g_ChocoboPreviewZ += 20;
            if (g_ChocoboPreviewZ > 2048) {
                g_ChocoboPreviewZ = 2048;
            }
        }
        if (pad & PAD_SQUARE) {
            g_ChocoboPreviewX -= 20;
            if (g_ChocoboPreviewX < -1024) {
                g_ChocoboPreviewX = -1024;
            }
        }
        if (pad & PAD_CIRCLE) {
            g_ChocoboPreviewX += 20;
            if (g_ChocoboPreviewX > 1024) {
                g_ChocoboPreviewX = 1024;
            }
        }
        if (pad & PAD_TRIANGLE) {
            g_ChocoboPreviewY -= 20;
            if (g_ChocoboPreviewY < -1024) {
                g_ChocoboPreviewY = -1024;
            }
        }
        if (pad & PAD_CROSS) {
            g_ChocoboPreviewY += 20;
            if (g_ChocoboPreviewY > 1024) {
                g_ChocoboPreviewY = 1024;
            }
        }
        if (pad & PAD_SELECT) {
            g_ChocoboPreviewZ = 900;
            g_ChocoboPreviewY = 240;
            g_ChocoboPreviewX = 320;
        }
    } else if (g_ChocoboPadState.frame & 2) {
        g_ChocoboPreviewYaw++;
    }
    g_ChocoboModelTable.data->models[racer->riderModel].rotationX = mount->rotationX = -g_ChocoboPreviewPitch;
    g_ChocoboModelTable.data->models[racer->riderModel].rotationY = mount->rotationY = -g_ChocoboPreviewYaw;
    g_ChocoboModelTable.data->models[racer->riderModel].rotationZ = mount->rotationZ = -g_ChocoboPreviewRoll;
    g_ChocoboPreviewFrame += 256;
    if (g_ChocoboPreviewFrame >> 8 >= animations[animation].frameCount) {
        g_ChocoboPreviewFrame &= 0xFF;
    }
    *(u32*)getScratchAddr(0) = 3;
    KawaiBuildBoneMatrices(mount, &matrix, animation, g_ChocoboPreviewFrame >> 8);
    KawaiDrawModel(mount);
    *(u32*)getScratchAddr(0) = 3;
    KawaiBuildBoneMatrices(&g_ChocoboModelTable.data->models[racer->riderModel], &matrix, animation,
                           g_ChocoboPreviewFrame >> 8);
    KawaiDrawModel(&g_ChocoboModelTable.data->models[racer->riderModel]);
    PopMatrix();
}

void ChocoboSetPrizeTable(void) {
    s32 ids[16];
    s32 groups[16];
    ChocoboPrizePtr* table;
    s32* out;
    s32 i;
    s32 j;
    s32 nPrize;
    s32 prizeIndex;
    s32 x;
    s32 k;
    s32 locked;
    s32 strIndex;
    s32 id;
    s32 swap;
    ChocoboPrize* e;

    switch (g_ChocoboTrackHolder.raceClass) {
    case 0:
        g_ChocoboPrizePtr->entries = (ChocoboPrize*)&g_ChocoboPrizeTableC;
        break;
    case 1:
        g_ChocoboPrizePtr->entries = (ChocoboPrize*)&g_ChocoboPrizeTableB;
        break;
    case 2:
        g_ChocoboPrizePtr->entries = (ChocoboPrize*)&g_ChocoboPrizeTableA;
        break;
    case 3:
        g_ChocoboPrizePtr->entries = (ChocoboPrize*)&g_ChocoboPrizeTableS;
        break;
    }
    i = 0;
    locked = 0;
    nPrize = *(s32*)g_ChocoboPrizePtr->entries;
    g_ChocoboPrizePtr->entries++;
    g_ChocoboPrizeIndices[0] = g_ChocoboPrizeIndices[1] = g_ChocoboPrizeIndices[2] = -1;
    strIndex = -1;
    table = g_ChocoboPrizePtr;
    out = g_ChocoboPrizeIndices;
    while (i != 3) {
        prizeIndex = rand() % nPrize;
        id = table->entries[prizeIndex].strIndex;
        if (id == g_ChocoboPrizeIndices[0] || id == g_ChocoboPrizeIndices[1] || id == g_ChocoboPrizeIndices[2]) {
            continue;
        }
        if (table->entries[prizeIndex].bonusOnly) {
            if (locked && table->entries[prizeIndex].exclusive) {
                continue;
            }
            if (g_ChocoboBonusFlag) {
                *out++ = id;
                i++;
            }
            if (table->entries[prizeIndex].exclusive) {
                strIndex = table->entries[prizeIndex].strIndex;
                locked = -1;
            }
        } else {
            e = &table->entries[prizeIndex];
            if (locked && e->exclusive) {
                continue;
            }
            *out++ = id;
            i++;
            if (e->exclusive) {
                strIndex = e->strIndex;
                locked = -1;
            }
        }
        if (i >= 3) {
            break;
        }
    }

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 2; j++) {
            if (g_ChocoboPrizeIndices[j] > g_ChocoboPrizeIndices[j + 1]) {
                swap = g_ChocoboPrizeIndices[j];
                g_ChocoboPrizeIndices[j] = g_ChocoboPrizeIndices[j + 1];
                g_ChocoboPrizeIndices[j + 1] = swap;
            }
        }
    }

    if (strIndex != -1) {
        if (g_ChocoboPrizeIndices[0] == strIndex) {
            g_ChocoboPrizeIndices[0] = g_ChocoboPrizeIndices[2];
            g_ChocoboPrizeIndices[2] = strIndex;
        } else if (g_ChocoboPrizeIndices[1] == strIndex) {
            g_ChocoboPrizeIndices[1] = g_ChocoboPrizeIndices[2];
            g_ChocoboPrizeIndices[2] = strIndex;
        }
    }

    for (i = 0; i < 7; i++) {
        ids[i] = g_ChocoboPrizeIndices[0];
        groups[i] = 0;
    }
    for (i = 7; i < 12; i++) {
        ids[i] = g_ChocoboPrizeIndices[1];
        groups[i] = 1;
    }
    for (i = 12; i < 15; i++) {
        ids[i] = g_ChocoboPrizeIndices[2];
        groups[i] = 2;
    }

    for (i = 0; i < 100; i++) {
        x = rand() % 15;
        j = rand() % 15;
        swap = ids[x];
        ids[x] = ids[j];
        ids[j] = swap;
        swap = groups[x];
        groups[x] = groups[j];
        groups[j] = swap;
    }

    for (k = 0; k < 3; k++) {
        for (i = 0; i < 5; i++) {
            g_ChocoboBetSlots[i][k].amount = 0;
            g_ChocoboBetSlots[i][k].selected = 0;
            g_ChocoboBetSlots[i][k].state = 0;
            g_ChocoboBetSlots[i][k].prizeId = ids[k * 5 + i];
            g_ChocoboBetSlots[i][k].prizeGroup = groups[k * 5 + i];
            g_ChocoboBetSlots[i][k].mode = 2;
            setlen(&g_ChocoboBuffers[0].betIcons[i][k], 9);
            setlen(&g_ChocoboBuffers[1].betIcons[i][k], 9);
        }
    }
    g_ChocoboGilPtr = (u8*)&Savemap.gil;
    g_ChocoboPadState.focusRacer = 0;
}

void ChocoboDrawText(const u8* str, s32 len, s32 x, s32 y) { SysMenuDrawString(x, y, (const char*)str, 7); }

void ChocoboDrawFade(void) {
    DRAWENV env;
    DR_ENV dr;

    if (g_ChocoboFadeAlpha) {
        env = g_ChocoboCurBuf->draw;
        env.tpage = GetTPage(0, 2, 0, 0);
        env.isbg = 0;
        SetDrawEnv(&dr, &env);
        DrawPrim(&dr);
        g_ChocoboFadePoly.r0 = g_ChocoboFadePoly.g0 = g_ChocoboFadePoly.b0 = g_ChocoboFadeAlpha;
        DrawPrim(&g_ChocoboFadePoly);
    }
    g_ChocoboFadeAlpha += g_ChocoboEventState.fadeSpeed;
    if (g_ChocoboFadeAlpha < 0) {
        g_ChocoboFadeAlpha = 0;
        g_ChocoboEventState.fadeSpeed = 0;
    } else if (g_ChocoboFadeAlpha > 0x100) {
        g_ChocoboFadeAlpha = 0x100;
    }
}
