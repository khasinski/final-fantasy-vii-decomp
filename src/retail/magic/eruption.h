#include "effect.h"

#define ERUPTION_PARTICLES 300

typedef struct {
    s16 startFrame;
    s16 frame;
    u8 pad4[20];
    s16 target;
    u8 pad1A[6];
} MagicEruptionEffect;

typedef struct {
    s16 active;
    s16 frame; // starts to count when the particle falls
    s16 scale;
    s16 pad6;
    SVECTOR pos;
    SVECTOR velocity;
} MagicParticle;

extern MagicEruptionEffect g_BattleEffectSlots[];
extern MagicParticle g_MagicParticles[ERUPTION_PARTICLES];
extern SpriteRenderDesc g_MagicParticle;
extern SVECTOR g_MagicPathStart;
extern s16 g_MagicTargets;
extern s16 g_MagicFlashLevel;
extern u_long g_MagicTexture[];

void MagicDrawEruption(void);
void MagicUpdatePath(void);
void MagicSpawnPath(s32 target, s32 caster);
