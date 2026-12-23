//! PSYQ=3.3 CC1=2.7.2 UNROLL=true FORCE_ADDR=true

#include <game.h>
#include <libgte.h>
#include <libgpu.h>
#include <libetc.h>
#include "chocobo_retail.h"

extern s32 g_ChocoboPrizeTableS[];
extern s32 g_ChocoboPrizeTableA[];
extern s32 g_ChocoboPrizeTableB[];
extern s32 g_ChocoboPrizeTableC[];
extern ChocoboPrizePtr g_ChocoboPrizePtr[1];
extern ChocoboBetSlot g_ChocoboBetSlots[5][3];
extern u8* g_ChocoboGilPtr;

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

    switch (g_ChocoboTrackHolder.unk20) {
    case 0:
        g_ChocoboPrizePtr->entries = (ChocoboPrize*)g_ChocoboPrizeTableC;
        break;
    case 1:
        g_ChocoboPrizePtr->entries = (ChocoboPrize*)g_ChocoboPrizeTableB;
        break;
    case 2:
        g_ChocoboPrizePtr->entries = (ChocoboPrize*)g_ChocoboPrizeTableA;
        break;
    case 3:
        g_ChocoboPrizePtr->entries = (ChocoboPrize*)g_ChocoboPrizeTableS;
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
        if (table->entries[prizeIndex].unk1) {
            if (locked && table->entries[prizeIndex].unk3) {
                continue;
            }
            if (g_ChocoboBonusFlag) {
                *out++ = id;
                i++;
            }
            if (table->entries[prizeIndex].unk3) {
                strIndex = table->entries[prizeIndex].strIndex;
                locked = -1;
            }
        } else {
            e = &table->entries[prizeIndex];
            if (locked && e->unk3) {
                continue;
            }
            *out++ = id;
            i++;
            if (e->unk3) {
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
            (&g_ChocoboBetSlots[i][k])->unk0 = 0;
            (&g_ChocoboBetSlots[i][k])->unk2 = 0;
            (&g_ChocoboBetSlots[i][k])->unk3 = 0;
            (&g_ChocoboBetSlots[i][k])->unk6 = ids[k * 5 + i];
            (&g_ChocoboBetSlots[i][k])->unk7 = groups[k * 5 + i];
            (&g_ChocoboBetSlots[i][k])->unk5 = 2;
            setlen(&g_ChocoboBuffers[0].unk1E368[i][k], 9);
            setlen(&g_ChocoboBuffers[1].unk1E368[i][k], 9);
        }
    }
    g_ChocoboGilPtr = (u8*)&Savemap.gil;
    g_ChocoboPadState.unkC = 0;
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
