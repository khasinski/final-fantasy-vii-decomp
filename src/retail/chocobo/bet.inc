#include <game.h>
#include <libgte.h>
#include <libgpu.h>
#include <libetc.h>
#include "chocobo_retail.h"

// The race reads these words as members of g_ChocoboPadState, g_ChocoboFocus, g_ChocoboModeFlags and
// g_ChocoboEventState. This file must see plain variables, whose loads and stores the compiler orders in another way.
extern s32 g_ChocoboFrame;
extern s32 g_ChocoboFocusRacer;
extern s32 g_ChocoboPlayerRacing;
extern s32 g_ChocoboFadeSpeed;

// The longest names; the French release has room for ten letters.
#ifdef RETAIL_PAL_FR
#define CHOCOBO_BET_NAME_LEN 10
#else
#define CHOCOBO_BET_NAME_LEN 6
#endif

// The next free packet of the frame.
#define NEXT_PRIM g_ChocoboCurBuf->prims[g_ChocoboPrimCount]

// The labels and icons of the bet menu; the last one is the number of the shown racer.
const SPRT g_ChocoboBetSprites[] = {
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 14, 14, 0, 0, 0x79A4, 168, 24},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 191, 10, 0, 32, 0x79A4, 80, 24},
#if defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_FR) || defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 194, 40, 136, 31, 0x79A4, 64, 10},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 194, 63, 136, 47, 0x79A4, 64, 10},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 194, 86, 152, 63, 0x79A4, 32, 10},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 11, 155, 216, 63, 0x79A4, 32, 13},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 295, 48, 216, 47, 0x79A4, 24, 13},
#else
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 194, 40, 136, 32, 0x79A4, 64, 9},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 194, 63, 136, 48, 0x79A4, 64, 9},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 194, 86, 152, 64, 0x79A4, 32, 9},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 11, 155, 216, 64, 0x79A4, 32, 12},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 295, 48, 216, 48, 0x79A4, 24, 12},
#endif
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 290, 218, 216, 32, 0x79A4, 32, 12},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 256, 192, 184, 240, 0x79E4, 26, 16},
#if defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_FR) || defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 276, 10, 80, 32, 0x7AE4, 30, 32},
#else
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 276, 10, 80, 32, 0x7AE4, 28, 32},
#endif
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 286, 181, 0, 208, 0x79E4, 20, 24},
};

// The labels of the result screen.
const SPRT g_ChocoboResultSprites[] = {
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 11, 155, 216, 64, 0x79A4, 32, 12},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 187, 36, 176, 112, 0x7AA4, 32, 26},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 187, 68, 176, 143, 0x7AA4, 32, 24},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 195, 108, 208, 112, 0x79E4, 28, 16},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 195, 139, 208, 128, 0x79E4, 28, 16},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 195, 168, 176, 176, 0x79E4, 28, 16},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 195, 198, 176, 192, 0x79E4, 28, 16},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 20, 10, 0, 64, 0x79A4, 144, 24},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 220, 37, 0, 88, 0x7A24, 24, 16},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 220, 70, 32, 88, 0x7A24, 16, 16},
    {4 << 24, 0x80, 0x80, 0x80, 0x66, 232, 15, 192, 216, 0x7D24, 12, 10},
};

// Parts of both bet screens. Inline functions would load the buffer address at every use.
#define BET_BEGIN_FRAME()                                                                                              \
    {                                                                                                                  \
        ChocoboGpuBuffer* gfx;                                                                                         \
                                                                                                                       \
        g_ChocoboGpuPtr.index ^= 1;                                                                                    \
        gfx = &g_ChocoboBuffers[0];                                                                                    \
        if (g_ChocoboCurBuf == &g_ChocoboBuffers[0]) {                                                                 \
            gfx++;                                                                                                     \
        }                                                                                                              \
        g_ChocoboCurBuf = gfx;                                                                                         \
        ClearOTagR(gfx->ot, LEN(gfx->ot));                                                                             \
        ClearOTagR(g_ChocoboCurBuf->menuOt, 1);                                                                        \
        SysMenuSetOtag(g_ChocoboCurBuf->menuOt);                                                                       \
        if (g_ChocoboGpuPtr.index) {                                                                                   \
            SysMenuSetPoly(&g_MenuPolyBuffers[0][0x1000]);                                                             \
        } else {                                                                                                       \
            SysMenuSetPoly(g_MenuPolyBuffers[0]);                                                                      \
        }                                                                                                              \
        g_ChocoboPrimCount = 0;                                                                                        \
        g_ChocoboGpuPtr.cur = g_ChocoboCurBuf;                                                                         \
    }

#define BET_DRAW_BACKGROUND()                                                                                          \
    {                                                                                                                  \
        VSync(2);                                                                                                      \
        PutDrawEnv(&g_ChocoboCurBuf->draw);                                                                            \
        PutDispEnv(&g_ChocoboCurBuf->disp);                                                                            \
        ClearImage(&g_ChocoboCurBuf->draw.clip, 0, 0, 0);                                                              \
        g_ChocoboDigitPage.tpage = GetTPage(1, 0, 448, 256);                                                           \
        DrawPrim(&g_ChocoboDigitPage);                                                                                 \
        DrawPrim(&g_ChocoboBetBackground);                                                                             \
        g_ChocoboDigitPage.tpage = GetTPage(1, 0, 576, 256);                                                           \
        DrawPrim(&g_ChocoboDigitPage);                                                                                 \
        DrawPrim(&g_ChocoboBetBackgroundRight);                                                                        \
    }

// Before the race: look at the racers and buy up to three tickets. A racing player only sees the board.
void ChocoboBetMenu(void) {
    s32 bets[3];
    s32 count;
    s32 slot;
    s32 playSound;
    s32 i;
    s32 k;

    g_AkaoCmd.opcode = AKAO_PLAY_MUSIC;
    g_AkaoCmd.params[0] = (u_long)&g_ChocoboMusic[0][0x3000];
    AkaoExec();
    count = 0;
    ClearImage(&g_ChocoboBetScreen, 0, 0, 0);
    g_ChocoboPreviewZ = 900;
    g_ChocoboPreviewY = 240;
    g_ChocoboPreviewX = 320;
    slot = 0;
    ChocoboSetPrizeTable();
    g_ChocoboBetColumn = g_ChocoboBetRow = 0;
    g_ChocoboBetBlink = 0;
    g_ChocoboBetCursorVisible = bets[0] = bets[1] = bets[2] = -1;

    while (1) {
        playSound = 0;
        BET_BEGIN_FRAME();
        ChocoboDrawBetTickets(1);
        if (g_ChocoboFadeAlpha >= 0x100 && g_ChocoboFadeSpeed > 0) {
            g_ChocoboFadeSpeed = 0;
            *g_ChocoboGilPtr -= g_ChocoboBetCost[g_ChocoboTrackHolder.raceClass][count];
            break;
        }
        g_ChocoboFrame++;
        g_ChocoboBetBlink++;
        g_ChocoboPadState.pressed = InputReadPadsRaw();
        if (g_ChocoboPadState.pressed != g_ChocoboTrackHolder.previousButtons) {
            if (g_ChocoboPadState.pressed & PAD_START) {
                g_ChocoboFadeSpeed = 0x10;
            }
            g_ChocoboBetBlink = 0;
            if (g_ChocoboPadState.pressed & PAD_L1) {
                if (--g_ChocoboFocusRacer < 0) {
                    g_ChocoboFocusRacer = NUM_CHOCOBO - 1;
                }
                playSound = -1;
            }
            if (g_ChocoboPadState.pressed & (PAD_R1 | PAD_L2)) {
                if (++g_ChocoboFocusRacer >= NUM_CHOCOBO) {
                    g_ChocoboFocusRacer = 0;
                }
                playSound = -1;
            }
            if ((g_ChocoboPadState.pressed & (PAD_SELECT | PAD_CIRCLE)) && !g_ChocoboPlayerRacing) {
                playSound = -1;
                // A chosen ticket is given back.
                for (k = 0; k < LEN(bets); k++) {
                    if (++slot >= LEN(bets)) {
                        slot = 0;
                    }
                    if (bets[slot] == g_ChocoboBetColumn * 10 + g_ChocoboBetRow) {
                        g_ChocoboBetSlots[g_ChocoboBetColumn][g_ChocoboBetRow].request = CHOCOBO_TICKET_CLEAR;
                        bets[slot] = -1;
                        break;
                    }
                }
                if (k == LEN(bets)) {
                    for (k = 0; k < LEN(bets); k++) {
                        if (++slot >= LEN(bets)) {
                            slot = 0;
                        }
                        if (bets[slot] == -1 || bets[slot] == g_ChocoboBetColumn * 10 + g_ChocoboBetRow) {
                            g_ChocoboBetSlots[g_ChocoboBetColumn][g_ChocoboBetRow].request = CHOCOBO_TICKET_SELECT;
                            bets[slot] = g_ChocoboBetColumn * 10 + g_ChocoboBetRow;
                            break;
                        }
                    }
                    // The fourth ticket replaces the oldest one.
                    if (k == LEN(bets)) {
                        if (++slot >= LEN(bets)) {
                            slot = 0;
                        }
                        g_ChocoboBetSlots[bets[slot] / 10][bets[slot] % 10].request = CHOCOBO_TICKET_CLEAR;
                        g_ChocoboBetSlots[g_ChocoboBetColumn][g_ChocoboBetRow].request = CHOCOBO_TICKET_SELECT;
                        bets[slot] = g_ChocoboBetColumn * 10 + g_ChocoboBetRow;
                    }
                }
                count = 0;
                for (i = 0; i < LEN(bets); i++) {
                    if (bets[i] != -1) {
                        count++;
                    }
                }
                if (*g_ChocoboGilPtr < *g_ChocoboGilPtr - g_ChocoboBetCost[g_ChocoboTrackHolder.raceClass][count]) {
                    count--;
                    g_ChocoboBetSlots[g_ChocoboBetColumn][g_ChocoboBetRow].request = CHOCOBO_TICKET_CLEAR;
                    bets[slot] = -1;
                }
            }
        }
        if (!g_ChocoboPlayerRacing && g_ChocoboTrackHolder.previousButtons != g_ChocoboPadState.pressed) {
            if (g_ChocoboPadState.pressed & PAD_LEFT) {
                if (--g_ChocoboBetColumn < 0) {
                    g_ChocoboBetColumn = 4;
                }
                playSound = -1;
            }
            if (g_ChocoboPadState.pressed & PAD_RIGHT) {
                if (++g_ChocoboBetColumn >= 5) {
                    g_ChocoboBetColumn = 0;
                }
                playSound = -1;
            }
            if (g_ChocoboPadState.pressed & PAD_UP) {
                if (--g_ChocoboBetRow < 0) {
                    g_ChocoboBetRow = 2;
                }
                playSound = -1;
            }
            if (g_ChocoboPadState.pressed & PAD_DOWN) {
                if (++g_ChocoboBetRow >= 3) {
                    g_ChocoboBetRow = 0;
                }
                playSound = -1;
            }
        }
        g_ChocoboTrackHolder.previousButtons = g_ChocoboPadState.pressed;
        VSync(1);
        DrawSync(0);
        VSync(1);
        if (playSound) {
            g_AkaoCmd.opcode = 0x20;
            g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
            g_AkaoCmd.params[1] = 1;
            AkaoExec();
        }
        BET_DRAW_BACKGROUND();
        ChocoboDrawBetPreview(g_ChocoboFocusRacer);
        for (i = 0; i < 10; i++) {
            NEXT_PRIM.ft4 = g_ChocoboBetPanels[g_ChocoboTrackHolder.raceClass * 10 + i];
            addPrim(&g_ChocoboCurBuf->ot[4000], &NEXT_PRIM);
            g_ChocoboPrimCount++;
        }
        g_ChocoboDigitPage.tpage = GetTPage(0, 0, 640, 256);
        NEXT_PRIM.ft3 = g_ChocoboDigitPage;
        addPrim(&g_ChocoboCurBuf->ot[131], &NEXT_PRIM);
        g_ChocoboPrimCount++;
        for (i = 0; i < 10; i++) {
            NEXT_PRIM.sprt = g_ChocoboBetSprites[i];
            addPrim(&g_ChocoboCurBuf->ot[130], &NEXT_PRIM);
            g_ChocoboPrimCount++;
        }
        NEXT_PRIM.sprt = g_ChocoboBetSprites[i];
        NEXT_PRIM.sprt.u0 = g_ChocoboFocusRacer * 32;
        addPrim(&g_ChocoboCurBuf->ot[130], &NEXT_PRIM);
        g_ChocoboPrimCount++;
        ChocoboDrawBetNumber(*g_ChocoboGilPtr - g_ChocoboBetCost[g_ChocoboTrackHolder.raceClass][count], 276, 214);
        ChocoboDrawBetNumber((s16)(g_ChocoboRacers[g_ChocoboFocusRacer].topSpeed / 34), 284, 43);
        ChocoboDrawBetNumber(g_ChocoboRacers[g_ChocoboFocusRacer].stamina / 10, 284, 66);
        ChocoboDrawPrizes();
        ChocoboDrawText(g_ChocoboRacers[g_ChocoboFocusRacer].name, CHOCOBO_BET_NAME_LEN, 240, 88);
        DrawOTag(&g_ChocoboCurBuf->ot[LEN(g_ChocoboCurBuf->ot) - 1]);
        DrawOTag(g_ChocoboCurBuf->menuOt);
        ChocoboDrawFade();
    }
}

void ChocoboDrawBetNumber(u32 number, s32 x, s32 y) {
    SPRT_16 digits[11];
    s32 i;
    s32 digit;

    g_ChocoboDigitPage.tpage = GetTPage(0, 0, 640, 256);
    NEXT_PRIM.ft3 = g_ChocoboDigitPage;
    addPrim(&g_ChocoboCurBuf->ot[61], &NEXT_PRIM);
    g_ChocoboPrimCount++;

    if (!number) {
        digits[0].x0 = x;
        digits[0].y0 = y;
        digits[0].u0 = 8;
        digits[0].v0 = 240;
        digits[0].clut = 0x79E4;
        setlen(&digits[0], 3);
        *(u32*)&digits[0].r0 = 0x7C808080;
        NEXT_PRIM.sprt16 = digits[0];
        addPrim(&g_ChocoboCurBuf->ot[60], &NEXT_PRIM);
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
            NEXT_PRIM.sprt16 = digits[i];
            addPrim(&g_ChocoboCurBuf->ot[60], &NEXT_PRIM);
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
    } else if (g_ChocoboFrame & 2) {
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
            g_ChocoboBetSlots[i][k].phase = TICKET_HIDDEN;
            g_ChocoboBetSlots[i][k].width = 0;
            g_ChocoboBetSlots[i][k].prizeVisible = 0;
            g_ChocoboBetSlots[i][k].prizeId = ids[k * 5 + i];
            g_ChocoboBetSlots[i][k].prizeGroup = groups[k * 5 + i];
            g_ChocoboBetSlots[i][k].request = CHOCOBO_TICKET_CLEAR;
            setlen(&g_ChocoboBuffers[0].betIcons[i][k], 9);
            setlen(&g_ChocoboBuffers[1].betIcons[i][k], 9);
        }
    }
    g_ChocoboGilPtr = (u32*)&Savemap.gil;
    g_ChocoboFocusRacer = 0;
}

// A packet of the ticket that stands in column i and row j.
#define TICKET(packets) g_ChocoboCurBuf->packets[i][j]

// Moves each ticket one step towards the side it was asked to show, and draws the 5 x 3 board.
void ChocoboDrawBetTickets(s32 betting) {
    s32 i;
    s32 j;

    for (j = 0; j < 3; j++) {
        for (i = 0; i < 5; i++) {
            switch (g_ChocoboBetSlots[i][j].request) {
            case 0:
                break;
            case CHOCOBO_TICKET_SELECT:
                switch (g_ChocoboBetSlots[i][j].phase) {
                case TICKET_HIDDEN:
                    g_ChocoboBetSlots[i][j].width = 0;
                    g_ChocoboBetSlots[i][j].phase = TICKET_OPEN_FRONT;
                    break;
                case TICKET_FRONT:
                    g_ChocoboBetSlots[i][j].request = 0xFF;
                    break;
                case TICKET_BACK:
                    g_ChocoboBetSlots[i][j].width = 16;
                    g_ChocoboBetSlots[i][j].phase = TICKET_CLOSE_BACK;
                    break;
                case TICKET_CLOSE_FRONT:
                    g_ChocoboBetSlots[i][j].phase = TICKET_OPEN_FRONT;
                    break;
                case TICKET_OPEN_BACK:
                    g_ChocoboBetSlots[i][j].phase = TICKET_CLOSE_BACK;
                    break;
                }
                break;
            case CHOCOBO_TICKET_CLEAR:
                switch (g_ChocoboBetSlots[i][j].phase) {
                case TICKET_HIDDEN:
                    g_ChocoboBetSlots[i][j].width = 0;
                    g_ChocoboBetSlots[i][j].phase = TICKET_OPEN_BACK;
                    break;
                case TICKET_FRONT:
                    g_ChocoboBetSlots[i][j].width = 16;
                    g_ChocoboBetSlots[i][j].phase = TICKET_CLOSE_FRONT;
                    break;
                case TICKET_BACK:
                    g_ChocoboBetSlots[i][j].request = 0xFF;
                    break;
                case TICKET_OPEN_FRONT:
                    g_ChocoboBetSlots[i][j].phase = TICKET_CLOSE_FRONT;
                    break;
                case TICKET_CLOSE_BACK:
                    g_ChocoboBetSlots[i][j].phase = TICKET_OPEN_BACK;
                    break;
                case TICKET_OPEN_BACK:
                    break;
                }
                break;
            }

            switch (g_ChocoboBetSlots[i][j].phase) {
            case TICKET_CLOSE_FRONT:
                g_ChocoboBetSlots[i][j].back = 0;
                g_ChocoboBetSlots[i][j].width -= 2;
                if (g_ChocoboBetSlots[i][j].width == 0) {
                    g_ChocoboBetSlots[i][j].phase = TICKET_HIDDEN;
                }
                break;
            case TICKET_OPEN_FRONT:
                g_ChocoboBetSlots[i][j].back = 0;
                g_ChocoboBetSlots[i][j].width += 2;
                if (g_ChocoboBetSlots[i][j].width >= 16) {
                    g_ChocoboBetSlots[i][j].phase = TICKET_FRONT;
                }
                break;
            case TICKET_CLOSE_BACK:
                g_ChocoboBetSlots[i][j].back = 0xFF;
                g_ChocoboBetSlots[i][j].width -= 2;
                if (g_ChocoboBetSlots[i][j].width == 0) {
                    g_ChocoboBetSlots[i][j].phase = TICKET_HIDDEN;
                }
                break;
            case TICKET_OPEN_BACK:
                g_ChocoboBetSlots[i][j].back = 0xFF;
                g_ChocoboBetSlots[i][j].width += 2;
                if (g_ChocoboBetSlots[i][j].width >= 16) {
                    g_ChocoboBetSlots[i][j].phase = TICKET_BACK;
                }
                break;
            }

            TICKET(betIcons).x0 = TICKET(betIcons).x2 = i * 34 + 23 - g_ChocoboBetSlots[i][j].width;
            TICKET(betIcons).x1 = TICKET(betIcons).x3 = i * 34 + 23 + g_ChocoboBetSlots[i][j].width;
            if (g_ChocoboPlayerRacing && betting) {
                *(u32*)&TICKET(betIcons).r0 = 0x2E808080;
                // A racing player holds all the tickets of his own bird.
                if (g_ChocoboBetPairs[j * 5 + i].first == 0 || g_ChocoboBetPairs[j * 5 + i].second == 0) {
                    g_ChocoboBetSlots[i][j].request = CHOCOBO_TICKET_SELECT;
                }
            } else if (i == g_ChocoboBetColumn && j == g_ChocoboBetRow && g_ChocoboBetCursorVisible) {
                TICKET(betIcons).r0 = TICKET(betIcons).b0 = TICKET(betIcons).g0 = (g_ChocoboBetBlink & 8) ? 0xB0 : 0x50;
                TICKET(betIcons).code = 0x2E;
            } else {
                *(u32*)&TICKET(betIcons).r0 = 0x2E808080;
            }
            TICKET(betIcons).u0 = TICKET(betIcons).u2 = 64;
            TICKET(betIcons).u1 = TICKET(betIcons).u3 = 64 + 34;
            if (g_ChocoboBetSlots[i][j].back == 0) {
                TICKET(betIcons).tpage = GetTPage(1, 1, 576, 256);
                TICKET(betIcons).clut = GetClut(320, 490);
                TICKET(betIcons).v0 = TICKET(betIcons).v1 = 0;
                TICKET(betIcons).v2 = TICKET(betIcons).v3 = 34;
                TICKET(betIcons).y0 = j * 34 - (g_ChocoboBetSlots[i][j].width >> 2) + 45;
                TICKET(betIcons).y1 = (g_ChocoboBetSlots[i][j].width >> 2) + j * 34 + 37;
                TICKET(betIcons).y2 = (g_ChocoboBetSlots[i][j].width >> 2) + j * 34 + 71;
                TICKET(betIcons).y3 = j * 34 - (g_ChocoboBetSlots[i][j].width >> 2) + 79;
            } else {
                TICKET(betIcons).tpage = GetTPage(1, 1, 576, 256);
                TICKET(betIcons).clut = GetClut(320, 491);
                TICKET(betIcons).v0 = TICKET(betIcons).v1 = 34;
                TICKET(betIcons).v2 = TICKET(betIcons).v3 = 34 + 34;
                TICKET(betIcons).y0 = (g_ChocoboBetSlots[i][j].width >> 2) + j * 34 + 37;
                TICKET(betIcons).y1 = j * 34 - (g_ChocoboBetSlots[i][j].width >> 2) + 45;
                TICKET(betIcons).y2 = j * 34 - (g_ChocoboBetSlots[i][j].width >> 2) + 79;
                TICKET(betIcons).y3 = (g_ChocoboBetSlots[i][j].width >> 2) + j * 34 + 71;
            }

            TICKET(betLabels) = TICKET(betIcons);
            TICKET(betLabels).tpage = GetTPage(0, 0, 640, 256);
            TICKET(betLabels).clut = 0x7A24;
            TICKET(betLabels).u0 = TICKET(betLabels).u2 = i * 34;
            TICKET(betLabels).u1 = TICKET(betLabels).u3 = i * 34 + 34;
            TICKET(betLabels).v0 = TICKET(betLabels).v1 = j * 34 + 104;
            TICKET(betLabels).v2 = TICKET(betLabels).v3 = j * 34 + 104 + 34;

            if (g_ChocoboBetSlots[i][j].prizeVisible) {
                TICKET(betFrames) = TICKET(betIcons);
                TICKET(betFrames).tpage = GetTPage(0, 0, 640, 256);
                TICKET(betFrames).clut = 0x7A64;
                TICKET(betFrames).u0 = TICKET(betFrames).u2 = 208;
                TICKET(betFrames).u1 = TICKET(betFrames).u3 = 208 + 34;
                TICKET(betFrames).v0 = TICKET(betFrames).v1 = g_ChocoboBetSlots[i][j].prizeGroup * 34 + 144;
                TICKET(betFrames).v2 = TICKET(betFrames).v3 = g_ChocoboBetSlots[i][j].prizeGroup * 34 + 144 + 34;
                *(u32*)&TICKET(betFrames).r0 = 0x2E808080;
                addPrim(&g_ChocoboCurBuf->ot[1002], &TICKET(betFrames));
            }
            addPrim(&g_ChocoboCurBuf->ot[1003], &TICKET(betLabels));
            addPrim(&g_ChocoboCurBuf->ot[1004], &TICKET(betIcons));
        }
    }
}

static inline void ChocoboTurnTickets(void) {
    s32 i;
    s32 j;

    for (j = 0; j < 3; j++) {
        for (i = 0; i < 5; i++) {
            g_ChocoboBetSlots[i][j].request =
                g_ChocoboBetSlots[i][j].back ? CHOCOBO_TICKET_SELECT : CHOCOBO_TICKET_CLEAR;
        }
    }
}

static inline void ChocoboSelectAllTickets(void) {
    s32 i;
    s32 j;

    for (j = 0; j < 3; j++) {
        for (i = 0; i < 5; i++) {
            g_ChocoboBetSlots[i][j].request = CHOCOBO_TICKET_SELECT;
        }
    }
}

static inline void ChocoboShowTicketPrizes(void) {
    s32 i;
    s32 j;

    for (j = 0; j < 3; j++) {
        for (i = 0; i < 5; i++) {
            g_ChocoboBetSlots[i][j].prizeVisible = 0xFF;
        }
    }
}

// After the race: the finishing order and the board. The ticket of the first two racers wins its prize.
void ChocoboBetResult(void) {
    s32 first;
    s32 second;
    s32 winner;
    s32 timer;
    s32 i;
    s32 j;

    g_ChocoboBetCursorVisible = -1;
    timer = 0;
    g_AkaoCmd.opcode = AKAO_VOL_SLIDE_FROM_CURR;
    g_AkaoCmd.params[0] = 30;
    g_AkaoCmd.params[1] = 30;
    AkaoExec();
    ClearImage(&g_ChocoboBetScreen, 0, 0, 0);
    ChocoboInitMusic();
    g_ChocoboFadeSpeed = -0x10;
    g_ChocoboFadeAlpha = 0xFF;
    g_AkaoCmd.opcode = AKAO_PLAY_MUSIC;
    g_AkaoCmd.params[0] = 0;
    AkaoExec();
    for (i = 0; i < NUM_CHOCOBO; i++) {
        if (g_ChocoboRacers[i].finishPlace == 1) {
            winner = first = i;
        }
        if (g_ChocoboRacers[i].finishPlace == 2) {
            second = i;
        }
    }
    if (second < first) {
        i = first;
        first = second;
        second = i;
    }
    for (i = 0; i < 16; i++) {
        if (first == g_ChocoboBetPairs[i].first && second == g_ChocoboBetPairs[i].second) {
            break;
        }
    }
    if (i == 16) {
        i = 0;
    }
    g_ChocoboBetColumn = g_ChocoboBetPairs[i].column;
    g_ChocoboBetRow = g_ChocoboBetPairs[i].row;
    while (1) {
        BET_BEGIN_FRAME();
        ChocoboDrawBetTickets(0);
        for (i = 0; i < NUM_CHOCOBO; i++) {
            for (j = 0; j < NUM_CHOCOBO; j++) {
                if (g_ChocoboRacers[j].finishPlace == i + 1) {
                    ChocoboDrawText(g_ChocoboRacers[j].name, 7, 220, g_ChocoboResultRows[i]);
                    *(u32*)&NEXT_PRIM.ft4.r0 = 0x2E808080;
                    NEXT_PRIM.ft4.x0 = NEXT_PRIM.ft4.x2 = 298;
                    NEXT_PRIM.ft4.x1 = NEXT_PRIM.ft4.x3 = 298 + 16;
                    NEXT_PRIM.ft4.y0 = NEXT_PRIM.ft4.y1 = g_ChocoboResultRows[i];
                    NEXT_PRIM.ft4.y2 = NEXT_PRIM.ft4.y3 = g_ChocoboResultRows[i] + 16;
                    NEXT_PRIM.ft4.u0 = NEXT_PRIM.ft4.u2 = g_ChocoboRacers[j].mountModel * 16 + 48;
                    NEXT_PRIM.ft4.u1 = NEXT_PRIM.ft4.u3 = g_ChocoboRacers[j].mountModel * 16 + 48 + 16;
                    NEXT_PRIM.ft4.v0 = NEXT_PRIM.ft4.v1 = 88;
                    NEXT_PRIM.ft4.v2 = NEXT_PRIM.ft4.v3 = 88 + 16;
                    NEXT_PRIM.ft4.clut = 0x7A24;
                    NEXT_PRIM.ft4.tpage = GetTPage(0, 0, 640, 256);
                    setlen(&NEXT_PRIM.ft4, 9);
                    addPrim(&g_ChocoboCurBuf->ot[4000], &NEXT_PRIM);
                    g_ChocoboPrimCount++;
                }
            }
        }
        if (timer == 10) {
            g_AkaoCmd.opcode = 0x28;
            g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
            g_AkaoCmd.params[1] = 0x84;
            AkaoExec();
            ChocoboTurnTickets();
        }
        // The tickets of a racing player only win with his own bird.
        if (timer == 30 && g_ChocoboPlayerRacing && winner != g_ChocoboRacers[0].mountModel) {
            ChocoboSelectAllTickets();
        }
        if (timer == 110) {
            ChocoboTurnTickets();
        }
        if (timer == 115) {
            ChocoboShowTicketPrizes();
            if (g_ChocoboBetSlots[g_ChocoboBetColumn][g_ChocoboBetRow].back) {
                Savemap.memory_bank_3[28] = g_ChocoboBetSlots[g_ChocoboBetColumn][g_ChocoboBetRow].prizeId;
            }
            Savemap.memory_bank_3[25] = g_ChocoboRacers[0].finishPlace - 1;
        }
        timer++;
        g_ChocoboFrame++;
        g_ChocoboBetBlink += 2;
        g_ChocoboPadState.pressed = InputReadPadsRaw();
        if (g_ChocoboPadState.pressed != g_ChocoboTrackHolder.previousButtons &&
            (g_ChocoboPadState.pressed & (PAD_START | PAD_TRIANGLE | PAD_CIRCLE | PAD_CROSS | PAD_SQUARE)) &&
            timer >= 160) {
            g_ChocoboFadeSpeed = 0x10;
        }
        if (g_ChocoboFadeAlpha >= 0x100 && g_ChocoboFadeSpeed > 0) {
            g_ChocoboFadeSpeed = 0;
            g_AkaoCmd.opcode = AKAO_VOL_SLIDE_FROM_CURR;
            g_AkaoCmd.params[0] = 30;
            g_AkaoCmd.params[1] = 30;
            AkaoExec();
            break;
        }
        VSync(1);
        DrawSync(0);
        VSync(1);
        BET_DRAW_BACKGROUND();
        for (i = 0; i < 9; i++) {
            NEXT_PRIM.ft4 = g_ChocoboResultPanels[g_ChocoboTrackHolder.raceClass * 9 + i];
            addPrim(&g_ChocoboCurBuf->ot[4000], &NEXT_PRIM);
            g_ChocoboPrimCount++;
        }
        g_ChocoboDigitPage.tpage = GetTPage(0, 0, 640, 256);
        g_ChocoboDigitPage.code = 0x24;
        NEXT_PRIM.ft3 = g_ChocoboDigitPage;
        addPrim(&g_ChocoboCurBuf->ot[31], &NEXT_PRIM);
        g_ChocoboPrimCount++;
        for (i = 0; i < 11; i++) {
            NEXT_PRIM.sprt = g_ChocoboResultSprites[i];
            addPrim(&g_ChocoboCurBuf->ot[30], &NEXT_PRIM);
            g_ChocoboPrimCount++;
        }
        *(u32*)&NEXT_PRIM.sprt.r0 = 0x64808080;
        setlen(&NEXT_PRIM.sprt, 4);
        NEXT_PRIM.sprt.x0 = 213;
        NEXT_PRIM.sprt.y0 = 10;
        NEXT_PRIM.sprt.v0 = 208;
        NEXT_PRIM.sprt.u0 = first * 32;
        NEXT_PRIM.sprt.clut = 0x7D24;
        NEXT_PRIM.sprt.w = 20;
        NEXT_PRIM.sprt.h = 24;
        addPrim(&g_ChocoboCurBuf->ot[30], &NEXT_PRIM);
        g_ChocoboPrimCount++;
        *(u32*)&NEXT_PRIM.sprt.r0 = 0x64808080;
        setlen(&NEXT_PRIM.sprt, 4);
        NEXT_PRIM.sprt.x0 = 243;
        NEXT_PRIM.sprt.y0 = 10;
        NEXT_PRIM.sprt.v0 = 208;
        NEXT_PRIM.sprt.u0 = second * 32;
        NEXT_PRIM.sprt.clut = 0x7D24;
        NEXT_PRIM.sprt.w = 20;
        NEXT_PRIM.sprt.h = 24;
        addPrim(&g_ChocoboCurBuf->ot[30], &NEXT_PRIM);
        g_ChocoboPrimCount++;
        ChocoboDrawPrizes();
        DrawOTag(&g_ChocoboCurBuf->ot[LEN(g_ChocoboCurBuf->ot) - 1]);
        DrawOTag(g_ChocoboCurBuf->menuOt);
        ChocoboDrawFade();
    }
}

void ChocoboDrawPrizes(void) {
    s32 i;

    ChocoboDrawText(g_ChocoboPrizeNames[g_ChocoboPrizeIndices[0]], CHOCOBO_PRIZE_NAME_LEN, 0x25, 0xAC);
    ChocoboDrawText(g_ChocoboPrizeNames[g_ChocoboPrizeIndices[1]], CHOCOBO_PRIZE_NAME_LEN, 0x25, 0xC0);
    ChocoboDrawText(g_ChocoboPrizeNames[g_ChocoboPrizeIndices[2]], CHOCOBO_PRIZE_NAME_LEN, 0x25, 0xD4);
    for (i = 0; i < 3; i++) {
        NEXT_PRIM.ft4.x0 = NEXT_PRIM.ft4.x2 = 15;
        NEXT_PRIM.ft4.y0 = NEXT_PRIM.ft4.y1 = i * 21 + 0xA9;
        NEXT_PRIM.ft4.x1 = NEXT_PRIM.ft4.x3 = 15 + 16;
        NEXT_PRIM.ft4.y2 = NEXT_PRIM.ft4.y3 = i * 21 + 0xA9 + 16;
        NEXT_PRIM.ft4.tpage = GetTPage(0, 0, 640, 256);
        NEXT_PRIM.ft4.clut = 0x7A64;
        NEXT_PRIM.ft4.u0 = NEXT_PRIM.ft4.u2 = 0xD8;
        NEXT_PRIM.ft4.u1 = NEXT_PRIM.ft4.u3 = 0xD8 + 16;
        NEXT_PRIM.ft4.v0 = NEXT_PRIM.ft4.v1 = i * 34 + 0x98;
        NEXT_PRIM.ft4.v2 = NEXT_PRIM.ft4.v3 = i * 34 + 0x98 + 16;
        *(u32*)&NEXT_PRIM.ft4.r0 = 0x2E808080;
        setlen(&NEXT_PRIM.ft4, 9);
        addPrim(&g_ChocoboCurBuf->ot[2], &NEXT_PRIM);
        g_ChocoboPrimCount++;
    }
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
    g_ChocoboFadeAlpha += g_ChocoboFadeSpeed;
    if (g_ChocoboFadeAlpha < 0) {
        g_ChocoboFadeAlpha = 0;
        g_ChocoboFadeSpeed = 0;
    } else if (g_ChocoboFadeAlpha > 0x100) {
        g_ChocoboFadeAlpha = 0x100;
    }
}
