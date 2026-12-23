//! PSYQ=3.5
#include "ifleet.h"
#include "move_prim.h"

#define VIEW_WIDTH 320
#define VIEW_HEIGHT 166
#define STRIP_HEIGHT 8
#define LEFT_STRIPS 21         // the left 255 columns, all rows
#define RIGHT_TOP_STRIPS 11    // the other 65 columns, the upper 88 rows
#define RIGHT_BOTTOM_STRIPS 10 // and the rows below
#define STRIP_COUNT (LEFT_STRIPS + RIGHT_TOP_STRIPS + RIGHT_BOTTOM_STRIPS)
#define FADE_LENGTH 5

#define COLOR_WORD(prim) (*(u_long*)&(prim)->r0)

extern IfleetEffect g_BattleEffectSlots[];
extern POLY_FT4* g_MagicStripBuffer; // two pages of STRIP_COUNT
extern RECT g_MagicHeatTextureRect;
extern u_long g_MagicHeatTexture[];
extern MagicMovePrim g_MagicScreenMoves[2][3];
extern POLY_FT4* g_MagicStrip;
extern POLY_FT4 g_MagicHeatVeil[2];

void BattleEnqueueLoadImage(RECT* rect, u_long* ptr);

// The heat of the fire: for ten frames a red copy of the picture lies over the scene, cut into strips that
// swing sideways.
void MagicDrawIfleetHeat(void) {
    IfleetEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;
    s32 i;
    s32 j;
    s32 top;
    s32 bottom;
    s16 x;
    s32 unused[1]; // only for the size of the stack frame
    u8 level;

    if (slot->frame == 0) {
        BattleEnqueueLoadImage(&g_MagicHeatTextureRect, g_MagicHeatTexture);
        for (i = 0; i < 2; i++) {
            g_MagicStrip = &g_MagicStripBuffer[i * STRIP_COUNT];
            for (j = 0; j < LEFT_STRIPS; j++) {
                top = j * STRIP_HEIGHT;
                bottom = j < LEFT_STRIPS - 1 ? (j + 1) * STRIP_HEIGHT : VIEW_HEIGHT;
                g_MagicStrip->tag = 0x09000000;
                COLOR_WORD(g_MagicStrip) = 0x2E8080FF;
                g_MagicStrip->tpage = 0x10C;
                g_MagicStrip->u0 = g_MagicStrip->u2 = 0;
                g_MagicStrip->u1 = g_MagicStrip->u3 = 255;
                g_MagicStrip->v0 = g_MagicStrip->v1 = top;
                g_MagicStrip->v2 = g_MagicStrip->v3 = bottom;
                g_MagicStrip->y0 = g_MagicStrip->y1 = top;
                g_MagicStrip->y2 = g_MagicStrip->y3 = bottom;
                g_MagicStrip++;
            }
            for (j = 0; j < RIGHT_TOP_STRIPS; j++) {
                top = j * STRIP_HEIGHT;
                bottom = (j + 1) * STRIP_HEIGHT;
                g_MagicStrip->tag = 0x09000000;
                COLOR_WORD(g_MagicStrip) = 0x2E8080FF;
                g_MagicStrip->tpage = 0x10C;
                g_MagicStrip->u0 = g_MagicStrip->u2 = 0;
                g_MagicStrip->u1 = g_MagicStrip->u3 = 65;
                g_MagicStrip->v0 = g_MagicStrip->v1 = top + VIEW_HEIGHT;
                g_MagicStrip->v2 = g_MagicStrip->v3 = bottom + VIEW_HEIGHT;
                g_MagicStrip->y0 = g_MagicStrip->y1 = top;
                g_MagicStrip->y2 = g_MagicStrip->y3 = bottom;
                g_MagicStrip++;
            }
            for (j = 0; j < RIGHT_BOTTOM_STRIPS; j++) {
                top = j * STRIP_HEIGHT;
                bottom = j < RIGHT_BOTTOM_STRIPS - 1 ? (j + 1) * STRIP_HEIGHT : 78;
                g_MagicStrip->tag = 0x09000000;
                COLOR_WORD(g_MagicStrip) = 0x2E8080FF;
                g_MagicStrip->tpage = 0x10C;
                g_MagicStrip->u0 = g_MagicStrip->u2 = 65;
                g_MagicStrip->u1 = g_MagicStrip->u3 = 130;
                g_MagicStrip->v0 = g_MagicStrip->v1 = top + VIEW_HEIGHT;
                g_MagicStrip->v2 = g_MagicStrip->v3 = bottom + VIEW_HEIGHT;
                g_MagicStrip->y0 = g_MagicStrip->y1 = top + 88;
                g_MagicStrip->y2 = g_MagicStrip->y3 = bottom + 88;
                g_MagicStrip++;
            }
            g_MagicScreenMoves[i][0].to.x = 0x300;
            g_MagicScreenMoves[i][0].to.y = 0;
            g_MagicScreenMoves[i][0].to.w = 256;
            g_MagicScreenMoves[i][0].to.h = VIEW_HEIGHT;
            g_MagicScreenMoves[i][1].to.x = 0x300;
            g_MagicScreenMoves[i][1].to.y = VIEW_HEIGHT;
            g_MagicScreenMoves[i][1].to.w = 65;
            g_MagicScreenMoves[i][1].to.h = 88;
            g_MagicScreenMoves[i][1].fromX = 255;
            g_MagicScreenMoves[i][2].to.x = 0x300 + 65;
            g_MagicScreenMoves[i][2].to.y = VIEW_HEIGHT;
            g_MagicScreenMoves[i][2].to.w = 65;
            g_MagicScreenMoves[i][2].to.h = 78;
            g_MagicScreenMoves[i][2].fromX = 255;
            g_MagicHeatVeil[i].tag = 0x09000000;
            COLOR_WORD(&g_MagicHeatVeil[i]) = 0x2E000000;
            g_MagicHeatVeil[i].tpage = 0x12C;
            g_MagicHeatVeil[i].u0 = g_MagicHeatVeil[i].u1 = g_MagicHeatVeil[i].u2 = g_MagicHeatVeil[i].u3 = 255;
            g_MagicHeatVeil[i].v0 = g_MagicHeatVeil[i].v1 = g_MagicHeatVeil[i].v2 = g_MagicHeatVeil[i].v3 = 255;
            g_MagicHeatVeil[i].x0 = g_MagicHeatVeil[i].x2 = 0;
            g_MagicHeatVeil[i].x1 = g_MagicHeatVeil[i].x3 = VIEW_WIDTH;
            g_MagicHeatVeil[i].y0 = g_MagicHeatVeil[i].y1 = 0;
            g_MagicHeatVeil[i].y2 = g_MagicHeatVeil[i].y3 = VIEW_HEIGHT;
        }
    }
    frame = slot->frame;
    if (frame < FADE_LENGTH) {
        level = frame * 127 / FADE_LENGTH + 128;
    } else if ((frame -= FADE_LENGTH) < FADE_LENGTH) {
        level = frame * -127 / FADE_LENGTH + 255;
    } else {
        slot->state = EFFECT_DONE;
        return;
    }
    SET_MOVE_PRIM(&g_MagicScreenMoves[g_dbIndex][0]);
    g_MagicScreenMoves[g_dbIndex][0].fromX = 0;
    g_MagicScreenMoves[g_dbIndex][0].fromY = (g_dbIndex ^ 1) * 240;
    AddPrim(&g_cDb->otFront[1], &g_MagicScreenMoves[g_dbIndex][0]);
    SET_MOVE_PRIM(&g_MagicScreenMoves[g_dbIndex][1]);
    g_MagicScreenMoves[g_dbIndex][1].fromY = (g_dbIndex ^ 1) * 240;
    AddPrim(&g_cDb->otFront[1], &g_MagicScreenMoves[g_dbIndex][1]);
    SET_MOVE_PRIM(&g_MagicScreenMoves[g_dbIndex][2]);
    g_MagicScreenMoves[g_dbIndex][2].fromY = (g_dbIndex ^ 1) * 240 + 88;
    AddPrim(&g_cDb->otFront[1], &g_MagicScreenMoves[g_dbIndex][2]);
    AddPrim(&g_cDb->otFront[1], &g_MagicHeatVeil[g_dbIndex]);
    if (slot->frame != 0) {
        g_MagicStrip = &g_MagicStripBuffer[g_dbIndex * STRIP_COUNT];
        for (i = 0; i < LEFT_STRIPS; i++) {
            top = i * STRIP_HEIGHT;
            bottom = i < LEFT_STRIPS - 1 ? (i + 1) * STRIP_HEIGHT : VIEW_HEIGHT;
            g_MagicStrip->r0 = level;
            x = (rsin((top + slot->frame * 8) << 6) + 0x200) >> 10;
            g_MagicStrip->x0 = x;
            g_MagicStrip->x1 = x + 255;
            x = (rsin((bottom + slot->frame * 8) << 6) + 0x200) >> 10;
            g_MagicStrip->x2 = x;
            g_MagicStrip->x3 = x + 255;
            AddPrim(&g_cDb->otFront[1], g_MagicStrip);
            g_MagicStrip++;
        }
        for (i = 0; i < RIGHT_TOP_STRIPS; i++) {
            top = i * STRIP_HEIGHT;
            bottom = (i + 1) * STRIP_HEIGHT;
            g_MagicStrip->r0 = level;
            x = (rsin((top + slot->frame * 8) << 6) + 0x200) >> 10;
            g_MagicStrip->x0 = x + 255;
            g_MagicStrip->x1 = x + VIEW_WIDTH;
            x = (rsin((bottom + slot->frame * 8) << 6) + 0x200) >> 10;
            g_MagicStrip->x2 = x + 255;
            g_MagicStrip->x3 = x + VIEW_WIDTH;
            AddPrim(&g_cDb->otFront[1], g_MagicStrip);
            g_MagicStrip++;
        }
        for (i = 0; i < RIGHT_BOTTOM_STRIPS; i++) {
            top = i * STRIP_HEIGHT + 88;
            bottom = i < RIGHT_BOTTOM_STRIPS - 1 ? (i + 1) * STRIP_HEIGHT + 88 : VIEW_HEIGHT;
            g_MagicStrip->r0 = level;
            x = (rsin((top + slot->frame * 8) << 6) + 0x200) >> 10;
            g_MagicStrip->x0 = x + 255;
            g_MagicStrip->x1 = x + VIEW_WIDTH;
            x = (rsin((bottom + slot->frame * 8) << 6) + 0x200) >> 10;
            g_MagicStrip->x2 = x + 255;
            g_MagicStrip->x3 = x + VIEW_WIDTH;
            AddPrim(&g_cDb->otFront[1], g_MagicStrip);
            g_MagicStrip++;
        }
    }
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
