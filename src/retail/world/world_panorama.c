//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"
#include <psxsdk/inline_o.h>

#define SCREEN_WIDTH 320
#define TEXTURE_WIDTH 256

// Corners of the quads. The horizon needs a second one when the end of the texture is on the screen
enum { LEFT = 0, REPEAT = 2, MIDDLE = 4, RIGHT = 6, METEOR_LEFT = 8, METEOR_RIGHT = 10, NUM_CORNERS = 12 };

extern POLY_FT4 g_WorldHorizon[2][3];
extern POLY_FT4 g_WorldMeteor[2];
extern s32 g_WorldMeteorVisible;
extern s32 g_WorldHorizonScroll;
extern s32 g_WorldHorizonAngle;

extern WorldLight* g_WorldActiveLight;

OT_TYPE* WorldGetSkyOt(void);
s32 WorldGetHorizonY(void);

#define SET_CORNERS(poly, left, right)                                                                                 \
    (poly)->x0 = out[left].vx;                                                                                         \
    (poly)->x2 = out[(left) + 1].vx;                                                                                   \
    (poly)->x1 = out[right].vx;                                                                                        \
    (poly)->x3 = out[(right) + 1].vx;                                                                                  \
    (poly)->y0 = out[left].vy;                                                                                         \
    (poly)->y2 = out[(left) + 1].vy;                                                                                   \
    (poly)->y1 = out[right].vy;                                                                                        \
    (poly)->y3 = out[(right) + 1].vy

// Draws the clouds on the horizon and Meteor
void WorldHorizonDraw(s16 angle) {
    SVECTOR v[NUM_CORNERS];
    SVECTOR rotation;
    VECTOR out[NUM_CORNERS];
    MATRIX m;
    POLY_FT4* poly;
    POLY_FT4* meteor;
    OT_TYPE* ot;
    s32 buffer;
    s32 distance;
    s32 moved;
    s32 x;
    s32 y;
    s32 lift;
    s32 i;
    s16 turned;

    turned = angle;
    buffer = WmGetCurrRenderBufferId();
    poly = g_WorldHorizon[buffer];
    ot = WorldGetSkyOt();
    if (ot == NULL) {
        return;
    }
    distance = WorldGetCameraDistance();
    if (distance == 0) {
        distance = 1;
    }
    y = WorldGetHorizonY();
    lift = (distance >> 8) + 44;
    y -= lift;
    if (angle - g_WorldHorizonAngle > HALF_TURN) {
        turned = angle - FULL_TURN;
    } else if (g_WorldHorizonAngle - angle > HALF_TURN) {
        turned = angle + FULL_TURN;
    }
    moved = (turned - g_WorldHorizonAngle) * distance / 10000;
    g_WorldHorizonScroll -= moved;
    if (g_WorldHorizonScroll < 0) {
        g_WorldHorizonScroll += TEXTURE_WIDTH;
    } else if (g_WorldHorizonScroll >= TEXTURE_WIDTH) {
        g_WorldHorizonScroll -= TEXTURE_WIDTH;
    }
    g_WorldHorizonAngle = (moved * 10000 / distance + g_WorldHorizonAngle) & (FULL_TURN - 1);

    v[LEFT].vx = v[LEFT + 1].vx = -SCREEN_WIDTH / 2;
    v[RIGHT].vx = v[RIGHT + 1].vx = SCREEN_WIDTH / 2;
    v[LEFT + 1].vy = v[REPEAT + 1].vy = v[MIDDLE + 1].vy = v[RIGHT + 1].vy = y;
    v[LEFT].vy = v[REPEAT].vy = v[MIDDLE].vy = v[RIGHT].vy = y - 64;
    v[REPEAT].vx = v[REPEAT + 1].vx = g_WorldHorizonScroll - 352;
    v[MIDDLE].vx = v[MIDDLE + 1].vx = g_WorldHorizonScroll - 96;
    x = (-(turned << 20) >> 20) * (distance - 500) / 10000;
    v[METEOR_LEFT].vx = v[METEOR_LEFT + 1].vx = x - 72;
    v[METEOR_RIGHT].vx = v[METEOR_RIGHT + 1].vx = x + 72;
    v[METEOR_LEFT].vy = v[METEOR_RIGHT].vy = y - 112;
    v[METEOR_LEFT + 1].vy = v[METEOR_RIGHT + 1].vy = y - 48;
    rotation.vx = rotation.vy = 0;
    rotation.vz = WorldGetCameraRoll();
    RotMatrix(&rotation, &m);
    SetRotMatrix(&m);
    m.t[0] = SCREEN_WIDTH / 2;
    m.t[1] = 40;
    SetTransMatrix(&m);
    for (i = 0; i < NUM_CORNERS; i++) {
        gte_ldv0(&v[i]);
        gte_rt();
        gte_stlvnl(&out[i]);
    }

    if (g_WorldHorizonScroll < 192) {
        SET_CORNERS(poly, LEFT, MIDDLE);
        poly->u0 = poly->u2 = -64 - g_WorldHorizonScroll;
        poly->u1 = poly->u3 = 255;
        addPrim(ot, poly);
    } else {
        SET_CORNERS(poly, LEFT, REPEAT);
        poly->u0 = poly->u2 = -65 - g_WorldHorizonScroll;
        poly->u1 = poly->u3 = 255;
        addPrim(ot, poly);
        poly++;
        SET_CORNERS(poly, REPEAT, MIDDLE);
        poly->u0 = poly->u2 = 0;
        poly->u1 = poly->u3 = 255;
        addPrim(ot, poly);
    }
    poly++;
    SET_CORNERS(poly, MIDDLE, RIGHT);
    poly->u0 = poly->u2 = 0;
    poly->u1 = poly->u3 = 255 - g_WorldHorizonScroll;
    addPrim(ot, poly);
    if (g_WorldMeteorVisible && out[METEOR_RIGHT].vx > 0 && out[METEOR_LEFT].vx < SCREEN_WIDTH) {
        meteor = &g_WorldMeteor[buffer];
        meteor->x0 = out[METEOR_LEFT].vx;
        meteor->y0 = out[METEOR_LEFT].vy;
        meteor->x2 = out[METEOR_LEFT + 1].vx;
        meteor->y2 = out[METEOR_LEFT + 1].vy;
        meteor->x1 = out[METEOR_RIGHT].vx;
        meteor->y1 = out[METEOR_RIGHT].vy;
        meteor->x3 = out[METEOR_RIGHT + 1].vx;
        meteor->y3 = out[METEOR_RIGHT + 1].vy;
        addPrim(ot, meteor);
    }
}

void WorldSetMeteorVisible(s32 visible) { g_WorldMeteorVisible = visible; }

void WorldLightInit(void) {
    s32 i;

    for (i = 0; i < NUM_WORLD_LIGHTS; i++) {
        g_WorldLights[i].color.cd = 0;
        g_WorldLights[i].position.vy = 0;
    }
    g_WorldActiveLight = NULL;
    WmSetGteColourSettings();
}
