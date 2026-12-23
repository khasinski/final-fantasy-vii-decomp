//! PSYQ=3.3 CC1=2.6.3
#include "gospel.h"

typedef struct {
    SVECTOR next;
    s32 otz;
    s32 p;
    s32 flag;
} MagicDropWork;

extern MagicDropWork* g_MagicDropWork;

void MagicDrawSplash(MagicParticle* splash);

// A line from this place to the next; on the ground it turns into a splash.
void MagicDrawDrop(MagicParticle* drop) {
    MagicParticle* splash;
    LINE_G2* prim;

    g_MagicDropWork->next.vx = drop->pos.vx + drop->velocity.vx;
    g_MagicDropWork->next.vy = drop->pos.vy + drop->velocity.vy;
    g_MagicDropWork->next.vz = drop->pos.vz + drop->velocity.vz;
    if (g_MagicDropWork->next.vy > 0) {
        splash = MagicAddParticle(MagicDrawSplash);
        splash->pos.vx = g_MagicDropWork->next.vx;
        splash->pos.vy = 0;
        splash->pos.vz = g_MagicDropWork->next.vz;
        drop->startFrame = EFFECT_DONE;
        return;
    }
    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    prim = g_MagicPrimBuffer;
    g_MagicDropWork->otz =
        RotTransPers3(&drop->pos, &g_MagicDropWork->next, &g_MagicDropWork->next, (s32*)&prim->x0, (s32*)&prim->x1,
                      (s32*)&prim->x1, &g_MagicDropWork->p, &g_MagicDropWork->flag);
    if (!(g_MagicDropWork->flag & GTE_CLIP_FLAGS)) {
        prim->tag = 0x04000000;
        *(s32*)&prim->r0 = 0x52202020;
        *(s32*)&prim->r1 = 0x606060;
        AddPrim(&g_cDb->ot[g_MagicDropWork->otz >> 2], prim);
        g_MagicPrimBuffer = prim + 1;
    }
    if (!g_BattlePaused) {
        drop->pos.vx = g_MagicDropWork->next.vx;
        drop->pos.vy = g_MagicDropWork->next.vy;
        drop->pos.vz = g_MagicDropWork->next.vz;
    }
}
