//! PSYQ=3.5
// antlion
#include "antlion.h"

extern AntlionEffect g_BattleEffectSlots[];

#define POLY_GT4_TAG 0x0C000000
#define SEGMENT_ANGLE(segment) ((segment) * 256)

extern s32 g_MagicPitBuffer;
extern AntlionPitWork* g_MagicPitWork;

// Sixteen rings of sixteen faces. The picture of the whirling sand is wound around the middle.
void MagicInitPitMesh(void) {
    AntlionPitQuad* quad;
    s32 ring;
    s32 segment;
    s32 inner;
    s32 outer;
    s32 radius;
    s32 i;
    s32 next;
    s32 angle;
    s32 nextAngle;

    for (ring = 0; ring < 16; ring++) {
        inner = ring * 4;
        outer = inner + 4;
        if (outer >= 64) {
            outer = 63;
        }
        for (segment = 0; segment < 16; segment++) {
            next = segment + 1;
            quad = &g_MagicPitMesh->quads[ring][segment];
            quad->v[0] = &g_MagicPitMesh->verts[ring][segment];
            quad->v[1] = &g_MagicPitMesh->verts[ring][next % 16];
            quad->v[2] = &g_MagicPitMesh->verts[ring + 1][segment];
            quad->v[3] = &g_MagicPitMesh->verts[ring + 1][next % 16];
            angle = segment * 256;
            nextAngle = next * 256;
            for (i = 0; i < 2; i++) {
                quad->bgPrims[i].tag = POLY_GT4_TAG;
                quad->bgPrims[i].tpage = 0x12E;
            }
            for (i = 0; i < 4; i++) {
                quad->drawPrims[i].tag = POLY_GT4_TAG;
                quad->drawPrims[i].u0 = ((inner * rsin(angle)) >> 11) + 128;
                quad->drawPrims[i].v0 = ((inner * rcos(angle)) >> 11) + 128;
                quad->drawPrims[i].u1 = ((inner * rsin(nextAngle)) >> 11) + 128;
                quad->drawPrims[i].v1 = ((inner * rcos(nextAngle)) >> 11) + 128;
                quad->drawPrims[i].u2 = ((outer * rsin(angle)) >> 11) + 128;
                quad->drawPrims[i].v2 = ((outer * rcos(angle)) >> 11) + 128;
                quad->drawPrims[i].u3 = ((outer * rsin(nextAngle)) >> 11) + 128;
                quad->drawPrims[i].v3 = ((outer * rcos(nextAngle)) >> 11) + 128;
                quad->drawPrims[i].tpage = 0xAC;
                quad->drawPrims[i].clut = 0x3FF0;
            }
        }
    }
    for (ring = 0; ring < 17; ring++) {
        radius = ring < 16 ? ring * 256 : 0xFC0;
        for (segment = 0; segment < 16; segment++) {
            angle = segment * 256;
            g_MagicPitMesh->verts[ring][segment].vx = (radius * rsin(angle)) >> 12;
            g_MagicPitMesh->verts[ring][segment].vy = 0;
            g_MagicPitMesh->verts[ring][segment].vz = (-radius * rcos(angle)) >> 12;
        }
        *(u32*)&g_MagicPitMesh->colors[ring] = 0x3C808080;
    }
    g_MagicPitScale = 0;
}

// The pit is deepest in the middle and gets darker towards it.
void MagicDeformPitMesh(s32 depth, s32 innerGrey, s32 outerGrey) {
    s32 ring;
    s32 i;
    s32 ease;
    s32 ratio;
    s32 grey;
    u32 color;

    ratio = (depth << 12) / 1000;
    for (ring = 0; ring < 16; ring++) {
        ease = (ring << 12) / 15;
        ease = MagicEaseCamera(ease, -1023);
        for (i = 0; i < 16; i++) {
            g_MagicPitMesh->verts[ring][i].vy = (depth * (0x1000 - ease)) >> 12;
        }
        grey = innerGrey + (((outerGrey - innerGrey) * ((ratio * ease) >> 12)) >> 12);
        // the grey for all three channels, with the code of the primitive on top
        *(u32*)&g_MagicPitMesh->colors[ring] = grey | (color = grey << 8 | 0x3C000000) | grey << 16;
    }
}

// Draws the ground again, with the picture of the stage on the faces.
void MagicDrawPit(MATRIX* view) {
    AntlionPitQuad* quad;
    POLY_GT4* prim;
    s32 ring;
    s32 segment;
    s32 inner;
    s32 outer;

    g_MagicPitWork->scale.vx = g_MagicPitWork->scale.vy = g_MagicPitWork->scale.vz = g_MagicPitScale;
    g_MagicPitWork->mat = *view;
    ScaleMatrix(&g_MagicPitWork->mat, &g_MagicPitWork->scale);
    SetRotMatrix(&g_MagicPitWork->mat);
    SetTransMatrix(&g_MagicPitWork->mat);
    for (ring = 0; ring < 16; ring++) {
        inner = ring * 4;
        outer = inner + 4;
        if (outer >= 64) {
            outer = 63;
        }
        for (segment = 0; segment < 16; segment++) {
            quad = &g_MagicPitMesh->quads[ring][segment];
            prim = &quad->bgPrims[g_MagicPitBuffer];
            g_MagicPitWork->otz =
                RotAverage4(quad->v[0], quad->v[1], quad->v[2], quad->v[3], (s32*)&prim->x0, (s32*)&prim->x1,
                            (s32*)&prim->x2, (s32*)&prim->x3, &g_MagicPitWork->p, &g_MagicPitWork->flag);
            if (g_MagicPitWork->flag & 0x60000) {
                continue;
            }
#define PICTURE_U(radius, angle) ((((((radius) * rsin(angle)) >> 12) * g_MagicPitScale) >> 12) + 64)
#define PICTURE_V(radius, angle) ((((((radius) * rcos(angle)) >> 11) * g_MagicPitScale) >> 12) + 128)
            quad->bgPrims[g_MagicPitBuffer].u0 = PICTURE_U(inner, SEGMENT_ANGLE(segment));
            quad->bgPrims[g_MagicPitBuffer].v0 = PICTURE_V(inner, SEGMENT_ANGLE(segment));
            quad->bgPrims[g_MagicPitBuffer].u1 = PICTURE_U(inner, SEGMENT_ANGLE(segment + 1));
            quad->bgPrims[g_MagicPitBuffer].v1 = PICTURE_V(inner, SEGMENT_ANGLE(segment + 1));
            quad->bgPrims[g_MagicPitBuffer].u2 = PICTURE_U(outer, SEGMENT_ANGLE(segment));
            quad->bgPrims[g_MagicPitBuffer].v2 = PICTURE_V(outer, SEGMENT_ANGLE(segment));
            quad->bgPrims[g_MagicPitBuffer].u3 = PICTURE_U(outer, SEGMENT_ANGLE(segment + 1));
            quad->bgPrims[g_MagicPitBuffer].v3 = PICTURE_V(outer, SEGMENT_ANGLE(segment + 1));
            *(u32*)&quad->bgPrims[g_MagicPitBuffer].r0 = *(u32*)&quad->bgPrims[g_MagicPitBuffer].r1 =
                *(u32*)&g_MagicPitMesh->colors[ring];
            *(u32*)&quad->bgPrims[g_MagicPitBuffer].r2 = *(u32*)&quad->bgPrims[g_MagicPitBuffer].r3 =
                *(u32*)&g_MagicPitMesh->colors[ring + 1];
            AddPrim(&g_cDb->otShadow, &quad->bgPrims[g_MagicPitBuffer]);
        }
    }
    g_MagicPitBuffer ^= 1;
}

// Opens in 30 frames, stays for 60 and closes in 30.
void MagicUpdatePit(void) {
    AntlionEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = effect->frame;
    s32 time;
    s32 scale;

    if (frame == 0) {
        MagicDrawGroundWave();
        MagicInitPitMesh();
        effect->frame++;
    } else {
        time = frame;
        if (time < 30) {
            scale = (time << 12) / 30;
            g_MagicPitScale = scale;
            scale = MagicEaseCamera(scale, 0x3FF);
            MagicDeformPitMesh((scale * 1000) >> 12, (-(scale * 80) >> 12) + 128, 128);
        } else {
            time -= 30;
            if (time < 60) {
                g_MagicPitScale = 0x1000;
            } else {
                time -= 60;
                if (time < 30) {
                    scale = ((30 - time) << 12) / 30;
                    g_MagicPitScale = scale;
                    scale = MagicEaseCamera(scale, 0);
                    MagicDeformPitMesh((scale * 1000) >> 12, (-(scale * 80) >> 12) + 128, 128);
                } else {
                    effect->startFrame = EFFECT_DONE;
                    return;
                }
            }
        }
        if (!g_BattlePaused) {
            effect->frame++;
        }
    }
}

void MagicDrawPitEffect(void) {
    AntlionEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    if (effect->frame < 120) {
        MagicDrawPit(&g_MagicView);
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
