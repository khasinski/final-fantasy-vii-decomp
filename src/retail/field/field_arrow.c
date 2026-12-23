//! PSYQ=3.3 CC1=2.6.3 COMM=true
#ifndef RETAIL_JP
#include "field_retail.h"

// Settings of the arrows in the saved variables of the field scripts.
#define ARROW_MODE (Savemap.memory_bank_4[0x1E])
#define ARROW_MODE_FREE 1   // only while the player can move
#define ARROW_MODE_ALWAYS 2

#define ARROW_SECOND_COLOR 2 // FieldArrow.type

u16 g_FieldArrowFrame;

void FieldArrowsInit(SPRT_16* sprite, DR_MODE* drawMode) {
    s16 i;

    for (i = 0; i < NUM_EXIT_ARROWS * 2; i++, sprite++) {
        SetSprt16(sprite);
        SetShadeTex(sprite, 1);
        SetSemiTrans(sprite, 0);
        sprite->r0 = 128;
        sprite->g0 = 128;
        sprite->b0 = 128;
        sprite->clut = GetClut(256, 489);
    }
    SetDrawMode(drawMode, 0, 1, GetTPage(0, 0, 960, 256) & 0xFFFF, NULL);
}

// Draws the arrows over the exits of the map. Each has an animation of four frames.
void FieldArrowsAddToRender(FieldRenderData* renderData, MATRIX* matrix, FieldGateway* gateways) {
    SVECTOR pos;
    int p;
    int flag;
    s16 i;

    if ((ARROW_MODE == ARROW_MODE_FREE && !g_FieldState.characterLock) || ARROW_MODE == ARROW_MODE_ALWAYS) {
        PushMatrix();
        SetRotMatrix(matrix);
        SetTransMatrix(matrix);

        for (i = 0; i < NUM_EXIT_ARROWS; i++) {
            if (g_FieldTriggers->showArrow[i] == 1) {
                pos.vx = (gateways[i].pos.x1 + gateways[i].pos.x2) / 2;
                pos.vy = (gateways[i].pos.y1 + gateways[i].pos.y2) / 2;
                pos.vz = (gateways[i].pos.z1 + gateways[i].pos.z2) / 2;
                if (pos.vx != 0 || pos.vy != 0) {
                    RotTransPers(&pos, (int*)&pos, &p, &flag);
                    setUV0(&renderData->arrows.sprites[i], ((g_FieldArrowFrame * 4) & 0x30) + 48, 208);
                    renderData->arrows.sprites[i].x0 = pos.vx - 7;
                    renderData->arrows.sprites[i].y0 = pos.vy - 8;
                    addPrim(renderData->ot, &renderData->arrows.sprites[i]);
                }
            }
        }

        for (i = 0; i < NUM_EXIT_ARROWS; i++) {
            if (g_FieldTriggers->arrows[i].type != 0) {
                pos.vx = g_FieldTriggers->arrows[i].x;
                pos.vy = g_FieldTriggers->arrows[i].z;
                pos.vz = g_FieldTriggers->arrows[i].y;
                RotTransPers(&pos, (int*)&pos, &p, &flag);
                setUV0(&renderData->arrows.sprites[i + NUM_EXIT_ARROWS], ((g_FieldArrowFrame * 4) & 0x30) + 48, 208);
                renderData->arrows.sprites[i + NUM_EXIT_ARROWS].x0 = pos.vx - 7;
                renderData->arrows.sprites[i + NUM_EXIT_ARROWS].y0 = pos.vy - 8;
                if (g_FieldTriggers->arrows[i].type == ARROW_SECOND_COLOR) {
                    renderData->arrows.sprites[i + NUM_EXIT_ARROWS].clut = GetClut(256, 488);
                }
                addPrim(renderData->ot, &renderData->arrows.sprites[i + NUM_EXIT_ARROWS]);
            }
        }

        PopMatrix();
        addPrim(renderData->ot, &renderData->arrows.drawMode);
        g_FieldArrowFrame++;
    }
}
#endif
