//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"
#include "effect_data.h"

// One slot for the sparks, the meteors and their spawner.
typedef struct {
    s16 state; // of a meteor: its newest node; of the spawner: how many are left
    s16 frame; // of a meteor: the nodes it has made
    SVECTOR pos;
    SVECTOR vel;
    s16 scale;
    s16 life; // nodes until the meteor branches
    s16 pad18[4];
} KujataMeteorEffect;

#define METEOR_NODES 14

// A spark that stays where a meteor passed.
void MagicDrawSpark(void) {
    KujataMeteorEffect* slot = (KujataMeteorEffect*)CURRENT_EFFECT;

    MagicSetSpriteMatrix(&slot->pos, slot->scale, -1000);
    g_MagicSparkDesc.frameIndex = slot->frame | SPRITE_CLUT_BIAS;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSparkDesc, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= (u8)g_MagicSparkFrames.frameCount) {
            slot->state = EFFECT_DONE;
        }
    }
}

// Draws the trails of the meteors: a quad from every node to its parent.
void MagicDrawMeteorNodes(void) {
    SVECTOR points[KUJATA_NODES];
    POLY_FT4* poly = g_BattlePrim;
    KujataMeteorNode* node;
    KujataMeteorEffect* spark;
    SVECTOR* parent;
    s32 i;
    s32 frame;

    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    node = g_MagicMeteorNodes;
    for (i = 0; i < g_MagicMeteorNodeCount; node++, i++) {
        points[i].vx =
            node->x + ((rsin(node->angle) * node->radius) >> 12) + ((rsin(node->angle2) * node->radius) >> 12);
        points[i].vy = node->y;
        points[i].vz =
            node->z + ((rcos(node->angle) * node->radius) >> 12) + ((rcos(node->angle2) * node->radius) >> 12);
        if (node->parent) {
            parent = &points[node->parent];
            g_MagicMeteorQuad->v[0].vx = parent->vx - node->width / 2;
            g_MagicMeteorQuad->v[1].vx = g_MagicMeteorQuad->v[0].vx + node->width;
            g_MagicMeteorQuad->v[0].vy = g_MagicMeteorQuad->v[1].vy = parent->vy;
            g_MagicMeteorQuad->v[0].vz = g_MagicMeteorQuad->v[1].vz = parent->vz;
            g_MagicMeteorQuad->v[2].vx = points[i].vx - node->width / 2;
            g_MagicMeteorQuad->v[3].vx = g_MagicMeteorQuad->v[2].vx + node->width;
            g_MagicMeteorQuad->v[2].vy = g_MagicMeteorQuad->v[3].vy = points[i].vy;
            g_MagicMeteorQuad->v[2].vz = g_MagicMeteorQuad->v[3].vz = points[i].vz;
            g_MagicMeteorQuad->otz =
                RotAverage4(&g_MagicMeteorQuad->v[0], &g_MagicMeteorQuad->v[1], &g_MagicMeteorQuad->v[2],
                            &g_MagicMeteorQuad->v[3], (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2,
                            (long*)&poly->x3, &g_MagicMeteorQuad->p, &g_MagicMeteorQuad->flag);
            if (!(g_MagicMeteorQuad->flag & GTE_CLIP_FLAGS)) {
                frame = node->frame;
                poly->tag = PRIM_LENGTH(9);
                PRIM_WORD(poly->r0) = FT4_GREY_TRANS;
                PRIM_WORD(poly->u0) = g_MagicMeteorUv[frame].uv0 | (PALETTE(0) << 16);
                PRIM_WORD(poly->u1) = g_MagicMeteorUv[frame].uv1 | (PAGE(1, 768, 0) << 16);
                PRIM_HALF(poly->u2) = g_MagicMeteorUv[frame].uv2;
                PRIM_HALF(poly->u3) = g_MagicMeteorUv[frame].uv3;
                AddPrim(&g_cDb->ot[g_MagicMeteorQuad->otz >> 2], poly);
                poly++;
            }
        }
        if (node->sparkle && !g_BattlePaused) {
            if ((node->sparkle & 0x7F) % 3 == 0) {
                spark = (KujataMeteorEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
                spark->pos.vx = (g_MagicMeteorQuad->v[2].vx + g_MagicMeteorQuad->v[3].vx) / 2;
                spark->pos.vy = g_MagicMeteorQuad->v[2].vy;
                spark->pos.vz = g_MagicMeteorQuad->v[2].vz;
                spark->scale = rand() % 0x1000 + 0x6000;
            }
            node->sparkle = (node->sparkle + 1) | 0x80;
        }
    }
    g_BattlePrim = poly;
}

// Swings the nodes, the newest first: each takes over the swing of its parent, a little wider, and the first of a
// meteor sways at random.
void MagicMoveMeteorNodes(void) {
    KujataMeteorNode* node = &g_MagicMeteorNodes[g_MagicMeteorNodeCount];
    KujataMeteorNode* parent;
    KujataMeteorSway* sway;
    s32 i;

    for (i = 0; i < g_MagicMeteorNodeCount; i++) {
        node--;
        if (node->parent == 0) {
            sway = &g_MagicMeteorSways[node->sway];
            sway->angleSpeed += rand() % 512 - 256;
            sway->angleSpeed2 += rand() % 512 - 256;
            sway->radiusSpeed += rand() % 512 - 256;
            sway->radius += (rsin(sway->radiusSpeed) * 256) >> 12;
            sway->widthSpeed += rand() % 32 - 16;
            sway->width += (rsin(sway->widthSpeed) * 256) >> 12;
            node->frame = rand() & 0xF;
            node->angle += (rsin(sway->angleSpeed) * 256) >> 12;
            node->angle2 += (rsin(sway->angleSpeed2) * 256) >> 12;
            node->radius = ((rsin(sway->radius) * 250) >> 12) + 250;
            node->width = ((rsin(sway->width) * 150) >> 12) + 1350;
        } else {
            parent = &g_MagicMeteorNodes[node->parent];
            node->angle = parent->angle;
            node->angle2 = parent->angle2;
            node->radius = parent->radius + 100;
            node->width = parent->width;
            node->frame = (node->frame & 0x10) | (parent->frame & 0xF);
        }
    }
}

// A falling meteor: adds two nodes to its trail per frame, and branches now and then.
void MagicUpdateMeteor(void) {
    KujataMeteorEffect* slot = (KujataMeteorEffect*)CURRENT_EFFECT;
    KujataMeteorNode* node;
    KujataMeteorSway* sway;
    s32 root;
    s32 i;
    s32 back;

    if (g_BattlePaused) {
        return;
    }
    node = &g_MagicMeteorNodes[g_MagicMeteorNodeCount];
    if (slot->frame == 0) {
        node->parent = 0;
        node->frame = (rand() & 0xF) + 0x10;
        node->sway = g_MagicMeteorSwayCount;
        node->x = slot->pos.vx;
        node->y = slot->pos.vy;
        node->z = slot->pos.vz;
        node->angle = node->angle2 = 0;
        node->radius = rand() % 500;
        node->width = rand() % 300 + 1200;
        node->sparkle = 0;
        root = g_MagicMeteorNodeCount++;
        node++;
        sway = &g_MagicMeteorSways[g_MagicMeteorSwayCount++];
        sway->angleSpeed = sway->angleSpeed2 = 0;
        sway->radiusSpeed = 0;
        sway->widthSpeed = 0;
        slot->state = root;
    }
    for (i = 0; i < 2; node++, i++) {
        slot->pos.vx += slot->vel.vx;
        slot->pos.vy += slot->vel.vy;
        slot->pos.vz += slot->vel.vz;
        slot->vel.vx = (slot->vel.vx * 7) >> 3;
        slot->vel.vz = (slot->vel.vz * 7) >> 3;
        node->parent = slot->state;
        node->frame = (rand() & 0xF) | 0x10;
        node->x = slot->pos.vx;
        node->y = slot->pos.vy;
        node->z = slot->pos.vz;
        node->angle = node->angle2 = 0;
        node->radius = rand() % 500;
        node->width = rand() % 300 + 1200;
        node->sparkle = 0;
        g_MagicMeteorNodes[slot->state].frame &= 0xF;
        slot->state = g_MagicMeteorNodeCount++;
        slot->frame++;
        if (slot->frame >= METEOR_NODES) {
            slot->state = EFFECT_DONE;
            return;
        }
        slot->life--;
        if (slot->life == 0) {
            if (slot->frame == 10) {
                node->frame &= 0xF;
                node->sparkle = 0x80;
            }
            back = rand() % (METEOR_NODES - slot->frame) + 1;
            for (i = 0; i < back + 1; i++) { // original quirk: reuses outer loop counter i, ending outer loop
                slot->state = g_MagicMeteorNodes[slot->state].parent;
            }
            slot->pos.vx = g_MagicMeteorNodes[slot->state].x;
            slot->pos.vy = g_MagicMeteorNodes[slot->state].y;
            slot->pos.vz = g_MagicMeteorNodes[slot->state].z;
            g_MagicMeteorTurn->dir.vx = slot->pos.vx - g_MagicMeteorNodes[g_MagicMeteorNodes[slot->state].parent].x;
            g_MagicMeteorTurn->dir.vy = slot->pos.vy - g_MagicMeteorNodes[g_MagicMeteorNodes[slot->state].parent].y;
            g_MagicMeteorTurn->dir.vz = slot->pos.vz - g_MagicMeteorNodes[g_MagicMeteorNodes[slot->state].parent].z;
            g_MagicMeteorTurn->rot.vy = g_MagicMeteorTurn->rot.vx = 0;
            g_MagicMeteorTurn->rot.vz = rand() % 384 + 128;
            if (g_MagicMeteorTurn->dir.vx < 0) {
                g_MagicMeteorTurn->rot.vz = -g_MagicMeteorTurn->rot.vz;
            }
            RotMatrixYXZ(&g_MagicMeteorTurn->rot, &g_MagicMeteorTurn->mat);
            ApplyMatrixSV(&g_MagicMeteorTurn->mat, &g_MagicMeteorTurn->dir, &slot->vel);
            slot->life = back;
        }
    }
}

void MagicSpawnMeteors(void) {
    KujataMeteorEffect* slot = (KujataMeteorEffect*)CURRENT_EFFECT;
    KujataMeteorEffect* child;
    s32 i;
    s32 radius;

    if (!g_BattlePaused) {
        for (i = 0; i < 2; i++) {
            child = (KujataMeteorEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicUpdateMeteor)];
            child->pos.vx = child->pos.vz = 0;
            child->pos.vy = -10000;
            g_MagicMeteorAngle += (rand() & 0x3FF) + 0x200;
            radius = rand() % 700 + 100;
            child->vel.vx = (radius * rsin(g_MagicMeteorAngle)) >> 12;
            child->vel.vy = 1000;
            child->vel.vz = (radius * rcos(g_MagicMeteorAngle)) >> 12;
            child->life = 10;
            slot->state--;
            if (slot->state == 0) {
                slot->state = EFFECT_DONE;
                return;
            }
        }
        slot->frame++;
    }
}

// Breaks the trails into the pieces that gather to the crystal: two for every node, which
// start where the node is.
void MagicStartGatheringShards(void) {
    SVECTOR unused[KUJATA_NODES]; // the original reserves the stack for it
    SVECTOR* origin;
    SVECTOR* place;
    u16* uv;
    SVECTOR* burst;
    KujataMeteorNode* node;
    s32 i;
    s32 j;
    s32 k;
    s32 uvBase;

    // Nothing reads these.
    g_MagicShardSpans[0].vx = 0;
    g_MagicShardSpans[0].vy = -600;
    g_MagicShardSpans[1].vx = 0;
    g_MagicShardSpans[1].vy = 600;
    g_MagicShardSpans[2].vx = -1000;
    g_MagicShardSpans[2].vy = -500;
    g_MagicShardSpans[3].vx = 0;
    g_MagicShardSpans[3].vy = -500;
    origin = g_MagicShardOrigins = (SVECTOR*)g_MagicTimData + KUJATA_SHARDS;
    place = g_MagicShardPlaces = origin + KUJATA_SHARDS;
    uv = g_MagicShardUvs = (u16*)(origin + 4 * KUJATA_SHARDS);
    node = g_MagicMeteorNodes;
    burst = g_MagicShardBurst;
    for (i = 0; i < g_MagicMeteorNodeCount; i++) {
        if (node->parent != 0) {
            for (j = 0; j < 2; j++) {
                origin->vx =
                    node->x + ((rsin(node->angle) * node->radius) >> 12) + ((rsin(node->angle2) * node->radius) >> 12);
                origin->vy = node->y;
                origin->vz =
                    node->z + ((rcos(node->angle) * node->radius) >> 12) + ((rcos(node->angle2) * node->radius) >> 12);
                place->vx = burst->vx + ((origin->vx * 0x400) >> 12);
                place->vy = burst->vy + ((origin->vy * 0x400) >> 12);
                place->vz = burst->vz + ((origin->vz * 0x400) >> 12);
                uvBase = ((g_MagicMeteorNodes[i].frame & 3) << 6) | ((g_MagicMeteorNodes[i].frame & 4) << 12);
                for (k = 0; k < 3; k++) {
                    *uv++ = uvBase + g_MagicShardUvBase[j][k];
                }
                origin++;
                place++;
                burst++;
            }
        }
        node++;
    }
}
