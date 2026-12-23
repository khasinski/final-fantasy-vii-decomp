//! PSYQ=3.3 CC1=2.6.3

#include <game.h>
#include <libetc.h>
#include <psxsdk/inline_c.h>
#include <psxsdk/gtemac.h>
#include <gte.h>
#include "field/field_private.h"

#define KAWAI_PART_MODEL 1
#define KAWAI_PART_LIGHT 2

typedef struct {
    u8 modelCount;
    u8 unused;
    u8 modelParams[15][2];
} FieldKawaiState;

typedef struct {
    FieldKawaiState state;
    u8 params[32];
    u32 data[16][15];
} FieldKawaiWorkspace;

typedef struct {
    s16 r;
    s16 g;
    s16 b;
    s16 targetR;
    s16 targetG;
    s16 targetB;
    s16 stepR;
    s16 stepG;
    s16 stepB;
    u8 flags;
    u8 finished;
} FieldKawaiColorFade;

typedef struct {
    s16 r;
    s16 g;
    s16 b;
    s16 level;
    s16 targetR;
    s16 targetG;
    s16 targetB;
    s16 targetLevel;
    s16 stepR;
    s16 stepG;
    s16 stepB;
    s16 stepLevel;
    u8 flags;
    u8 finished;
} FieldKawaiColorFadeBelowLvl;

typedef struct {
    u8 ambient[3];
    u8 lightColors[3][3];
    s16 lightMatrix[3][3];
} FieldKawaiLighting;

typedef struct {
    s16 r;
    s16 g;
    s16 b;
    s16 level;
    s16 targetR;
    s16 targetG;
    s16 targetB;
    s16 targetLevel;
    u8 flags;
} FieldKawaiGradient;

typedef struct {
    s16 level;
    s16 r;
    s16 g;
    s16 b;
    s16 frame;
    s16 timer;
    u8 flags;
} FieldKawaiSplash;

typedef struct {
    s16 phase;
    s16 timer;
    s16 state;
    s16 phaseStep;
    s16 r;
    s16 g;
    s16 b;
    s16 waitFrames;
    s16 radius;
    s16 xShift;
    s16 yShift;
    s16 zShift;
    s16 zPhaseShift;
    s16 zOffset;
} FieldKawaiPointLight;

#define KAWAI_PART_FLAGS (*(s32*)getScratchAddr(128))
#define KAWAI_PART_LEVEL (*(s16*)getScratchAddr(129))
#define KAWAI_GRADIENT_FLAGS (*getScratchAddr(251))
// The other values of the FieldKawaiGradient being applied.
#define KAWAI_GRADIENT_R (((s16*)getScratchAddr(252))[0])
#define KAWAI_GRADIENT_G (((s16*)getScratchAddr(252))[1])
#define KAWAI_GRADIENT_B (((s16*)getScratchAddr(252))[2])
#define KAWAI_GRADIENT_LEVEL (((s16*)getScratchAddr(252))[3])
#define KAWAI_GRADIENT_TARGET_R (((s16*)getScratchAddr(252))[4])
#define KAWAI_GRADIENT_TARGET_G (((s16*)getScratchAddr(252))[5])
#define KAWAI_GRADIENT_TARGET_B (((s16*)getScratchAddr(252))[6])
#define KAWAI_GRADIENT_TARGET_LEVEL (((s16*)getScratchAddr(252))[7])
#define KAWAI_READ_U16(params, offset) ((params)[(offset)] | ((params)[(offset) + 1] << 8))

// FieldKawaiGradient.flags: the axis the gradient follows and whether it is one of the view.
#define GRADIENT_AXIS 0xC
#define GRADIENT_AXIS_X 0
#define GRADIENT_AXIS_Y 4
#define GRADIENT_AXIS_Z 8
#define GRADIENT_VIEW 0x10

typedef s32 (*FieldKawaiHandler)(FieldModel* model, u8* params);

static s32 KawaiSetModelTransparency(FieldModel* model, u8* params);
static void KawaiSetColorToPartPkts(FieldModelPart* part, s16 r, s16 g, s16 b);
static void KawaiSetColorToPartPktsBelowLvl(FieldModelPart* part, s16 r, s16 g, s16 b);
static void KawaiSetLightingToPartPkts(FieldModelPart* part, s16* light);
static s32 KawaiSetCustomLightToModelPkts(FieldModel* model, u8* params);
static void KawaiSetVertexColorFromLighting(FieldModelPart* part);
static void KawaiLightingApplyToPolyColor(FieldModelPart* part, s32 force);
static s32 KawaiSetColorToPktsBelowLvl(FieldModel* model, u8* params);
static s32 KawaiSetLightingToModelPkts(FieldModel* model, u8* params);
static s32 KawaiFadeModelColor(FieldModel* model, u8* params);
static s32 KawaiSetCustomLighting(FieldModel* model, u8* params);
static s32 KawaiColorFadeBelowLvl(FieldModel* model, u8* params);
static s32 KawaiSetPartAttribute(FieldModel* model, u8* params);
static s32 KawaiApplyBoneTransform(FieldModel* model, u8* params);
static void KawaiRenderClippedPart(FieldModelPart* part, SVECTOR* normal, MATRIX* toPlane, MATRIX* fromPlane);
static void KawaiInitSplashPkts(FieldModel* model, s32 slot);
static s32 KawaiSetSplashToPktsBelowLvl(FieldModel* model, u8* params);
static s32 KawaiDirectionalColorGradient(FieldModel* model, u8* params);
static void KawaiGradientColor(FieldModelPart* part);
static s32 KawaiAnimatedPointLight(FieldModel* model, u8* params);

#ifdef KAWAI_PART // the world map takes only the parts for models and lights
extern SVECTOR normal_table[240];
extern FieldKawaiWorkspace kawai_work;
extern KawaiClippedVertex* clipped_verts;
#else

static FieldKawaiHandler kawai_handlers[14] = {
    KawaiLoadEyesMouthTexToVram, KawaiSetModelTransparency, KawaiSetColorToModelPkts, KawaiSetCustomLightToModelPkts,
    KawaiSetColorToPktsBelowLvl, KawaiSetLightingToModelPkts, KawaiFadeModelColor, KawaiSetCustomLighting,
    KawaiColorFadeBelowLvl, KawaiSetSplashToPktsBelowLvl, KawaiSetPartAttribute, KawaiDirectionalColorGradient,
    KawaiApplyBoneTransform, KawaiAnimatedPointLight,
};
u8 g_FieldPrimitiveBufferIndex = 0;
u8 g_KawaiParam0 = 12;
u8 g_KawaiParam1 = 14;
FieldRenderData* g_FieldCurrentRenderData = 0;
FieldKawaiHandler* kawai_ops = kawai_handlers;
s16 g_FieldSinCosTable[256][2] = {
    {0, 4096},
    {100, 4094},
    {200, 4091},
    {301, 4084},
    {401, 4076},
    {501, 4065},
    {601, 4051},
    {700, 4035},
    {799, 4017},
    {897, 3996},
    {995, 3973},
    {1092, 3947},
    {1189, 3919},
    {1284, 3889},
    {1379, 3856},
    {1474, 3821},
    {1567, 3784},
    {1659, 3744},
    {1751, 3702},
    {1841, 3658},
    {1930, 3612},
    {2018, 3563},
    {2105, 3513},
    {2191, 3460},
    {2275, 3405},
    {2358, 3348},
    {2439, 3289},
    {2519, 3229},
    {2598, 3166},
    {2675, 3101},
    {2750, 3034},
    {2824, 2966},
    {2896, 2896},
    {2966, 2824},
    {3034, 2750},
    {3101, 2675},
    {3166, 2598},
    {3229, 2519},
    {3289, 2439},
    {3348, 2358},
    {3405, 2275},
    {3460, 2191},
    {3513, 2105},
    {3563, 2018},
    {3612, 1930},
    {3658, 1841},
    {3702, 1751},
    {3744, 1659},
    {3784, 1567},
    {3821, 1474},
    {3856, 1379},
    {3889, 1284},
    {3919, 1189},
    {3947, 1092},
    {3973, 995},
    {3996, 897},
    {4017, 799},
    {4035, 700},
    {4051, 601},
    {4065, 501},
    {4076, 401},
    {4084, 301},
    {4091, 200},
    {4094, 100},
    {4096},
    {4094, -100},
    {4091, -200},
    {4084, -301},
    {4076, -401},
    {4065, -501},
    {4051, -601},
    {4035, -700},
    {4017, -799},
    {3996, -897},
    {3973, -995},
    {3947, -1092},
    {3919, -1189},
    {3889, -1284},
    {3856, -1379},
    {3821, -1474},
    {3784, -1567},
    {3744, -1659},
    {3702, -1751},
    {3658, -1841},
    {3612, -1930},
    {3563, -2018},
    {3513, -2105},
    {3460, -2191},
    {3405, -2275},
    {3348, -2358},
    {3289, -2439},
    {3229, -2519},
    {3166, -2598},
    {3101, -2675},
    {3034, -2750},
    {2966, -2824},
    {2896, -2896},
    {2824, -2966},
    {2750, -3034},
    {2675, -3101},
    {2598, -3166},
    {2519, -3229},
    {2439, -3289},
    {2358, -3348},
    {2275, -3405},
    {2191, -3460},
    {2105, -3513},
    {2018, -3563},
    {1930, -3612},
    {1841, -3658},
    {1751, -3702},
    {1659, -3744},
    {1567, -3784},
    {1474, -3821},
    {1379, -3856},
    {1284, -3889},
    {1189, -3919},
    {1092, -3947},
    {995, -3973},
    {897, -3996},
    {799, -4017},
    {700, -4035},
    {601, -4051},
    {501, -4065},
    {401, -4076},
    {301, -4084},
    {200, -4091},
    {100, -4094},
    {0, -4096},
    {-100, -4094},
    {-200, -4091},
    {-301, -4084},
    {-401, -4076},
    {-501, -4065},
    {-601, -4051},
    {-700, -4035},
    {-799, -4017},
    {-897, -3996},
    {-995, -3973},
    {-1092, -3947},
    {-1189, -3919},
    {-1284, -3889},
    {-1379, -3856},
    {-1474, -3821},
    {-1567, -3784},
    {-1659, -3744},
    {-1751, -3702},
    {-1841, -3658},
    {-1930, -3612},
    {-2018, -3563},
    {-2105, -3513},
    {-2191, -3460},
    {-2275, -3405},
    {-2358, -3348},
    {-2439, -3289},
    {-2519, -3229},
    {-2598, -3166},
    {-2675, -3101},
    {-2750, -3034},
    {-2824, -2966},
    {-2896, -2896},
    {-2966, -2824},
    {-3034, -2750},
    {-3101, -2675},
    {-3166, -2598},
    {-3229, -2519},
    {-3289, -2439},
    {-3348, -2358},
    {-3405, -2275},
    {-3460, -2191},
    {-3513, -2105},
    {-3563, -2018},
    {-3612, -1930},
    {-3658, -1841},
    {-3702, -1751},
    {-3744, -1659},
    {-3784, -1567},
    {-3821, -1474},
    {-3856, -1379},
    {-3889, -1284},
    {-3919, -1189},
    {-3947, -1092},
    {-3973, -995},
    {-3996, -897},
    {-4017, -799},
    {-4035, -700},
    {-4051, -601},
    {-4065, -501},
    {-4076, -401},
    {-4084, -301},
    {-4091, -200},
    {-4094, -100},
    {-4096},
    {-4094, 100},
    {-4091, 200},
    {-4084, 301},
    {-4076, 401},
    {-4065, 501},
    {-4051, 601},
    {-4035, 700},
    {-4017, 799},
    {-3996, 897},
    {-3973, 995},
    {-3947, 1092},
    {-3919, 1189},
    {-3889, 1284},
    {-3856, 1379},
    {-3821, 1474},
    {-3784, 1567},
    {-3744, 1659},
    {-3702, 1751},
    {-3658, 1841},
    {-3612, 1930},
    {-3563, 2018},
    {-3513, 2105},
    {-3460, 2191},
    {-3405, 2275},
    {-3348, 2358},
    {-3289, 2439},
    {-3229, 2519},
    {-3166, 2598},
    {-3101, 2675},
    {-3034, 2750},
    {-2966, 2824},
    {-2896, 2896},
    {-2824, 2966},
    {-2750, 3034},
    {-2675, 3101},
    {-2598, 3166},
    {-2519, 3229},
    {-2439, 3289},
    {-2358, 3348},
    {-2275, 3405},
    {-2191, 3460},
    {-2105, 3513},
    {-2018, 3563},
    {-1930, 3612},
    {-1841, 3658},
    {-1751, 3702},
    {-1659, 3744},
    {-1567, 3784},
    {-1474, 3821},
    {-1379, 3856},
    {-1284, 3889},
    {-1189, 3919},
    {-1092, 3947},
    {-995, 3973},
    {-897, 3996},
    {-799, 4017},
    {-700, 4035},
    {-601, 4051},
    {-501, 4065},
    {-401, 4076},
    {-301, 4084},
    {-200, 4091},
    {-100, 4094},
};
SVECTOR normal_table[240] = {
    {4012, -69, 818, 0},
    {4012, -700, 428, 0},
    {4012, 700, -428, 0},
    {4012, 69, -818, 0},
    {4011, 705, 435, 0},
    {4011, -705, -435, 0},
    {3853, -1181, -730, 0},
    {3853, 1181, 730, 0},
    {3727, 69, -1696, 0},
    {3727, -1486, 821, 0},
    {3727, -69, 1696, 0},
    {3727, 1486, -821, 0},
    {3546, 1181, 1673, 0},
    {3546, -1181, -1673, 0},
    {3546, -2025, -308, 0},
    {3546, 2025, 308, 0},
    {3501, 705, 2005, 0},
    {3501, -705, -2005, 0},
    {3501, -2108, 265, 0},
    {3501, 2108, -265, 0},
    {3498, 1486, -1526, 0},
    {3498, 700, -2011, 0},
    {3498, -700, 2011, 0},
    {3498, -1486, 1526, 0},
    {3050, 2547, 991, 0},
    {3050, 2025, 1835, 0},
    {3050, -2547, -991, 0},
    {3050, -2025, -1835, 0},
    {2994, -2733, 583, 0},
    {2994, 700, 2705, 0},
    {2994, 2733, -583, 0},
    {2994, -700, -2705, 0},
    {2988, -705, 2710, 0},
    {2988, 705, -2710, 0},
    {2988, -2108, 1843, 0},
    {2988, 2108, -1843, 0},
    {2765, 69, 3020, 0},
    {2765, -69, -3020, 0},
    {2765, -2733, 1288, 0},
    {2765, 2733, -1288, 0},
    {2687, -2025, 2334, 0},
    {2687, -1181, 2855, 0},
    {2687, 1181, -2855, 0},
    {2687, 2025, -2334, 0},
    {2676, 2108, 2273, 0},
    {2676, 2976, 869, 0},
    {2676, -2976, -869, 0},
    {2676, -2108, -2273, 0},
    {2532, -3218, -52, 0},
    {2532, 3218, 52, 0},
    {2532, -1486, -2855, 0},
    {2532, 1486, 2855, 0},
    {2079, 2733, 2231, 0},
    {2079, 3218, 1446, 0},
    {2079, -3218, -1446, 0},
    {2079, -2733, -2231, 0},
    {2018, -3218, 1531, 0},
    {2018, 69, 3563, 0},
    {2018, -69, -3563, 0},
    {2018, 3218, -1531, 0},
    {1932, 1486, 3291, 0},
    {1932, -1486, -3291, 0},
    {1932, 3608, -142, 0},
    {1932, -3608, 142, 0},
    {1885, -1181, 3438, 0},
    {1885, 1181, -3438, 0},
    {1885, -2547, 2594, 0},
    {1885, 2547, -2594, 0},
    {1654, 705, -3680, 0},
    {1654, -2976, 2276, 0},
    {1654, 2976, -2276, 0},
    {1654, -705, 3680, 0},
    {1647, -700, -3683, 0},
    {1647, -3608, 1020, 0},
    {1647, 700, 3683, 0},
    {1647, 3608, -1020, 0},
    {1480, -2733, -2667, 0},
    {1480, 2733, 2667, 0},
    {1480, 3608, 1251, 0},
    {1480, -3608, -1251, 0},
    {1389, 2025, -3277, 0},
    {1389, -2025, 3277, 0},
    {1334, 2108, 3247, 0},
    {1334, -2108, -3247, 0},
    {1334, -3848, -433, 0},
    {1334, 3848, 433, 0},
    {832, 3218, -2392, 0},
    {832, -3218, 2392, 0},
    {832, 700, -3948, 0},
    {832, -700, 3948, 0},
    {829, 2108, -3412, 0},
    {829, -2108, 3412, 0},
    {824, 3848, -1135, 0},
    {824, -3848, 1135, 0},
    {824, 705, 3949, 0},
    {824, -705, -3949, 0},
    {802, -4008, -260, 0},
    {802, 4008, 260, 0},
    {802, 2025, 3468, 0},
    {802, -2025, -3468, 0},
    {732, -3608, -1794, 0},
    {732, -3218, -2425, 0},
    {732, 3608, 1794, 0},
    {732, 3218, 2425, 0},
    {496, -4008, 682, 0},
    {496, 4008, -682, 0},
    {496, 1181, 3890, 0},
    {496, -1181, -3890, 0},
    {461, 69, -4069, 0},
    {461, -69, 4069, 0},
    {461, 3608, -1882, 0},
    {461, -3608, 1882, 0},
    {370, 2733, -3028, 0},
    {370, 1486, -3798, 0},
    {370, -2733, 3028, 0},
    {370, -1486, 3798, 0},
    {0, -2976, -2814, 0},
    {0, -2547, -3207, 0},
    {0, 2547, 3207, 0},
    {0, 2976, 2814, 0},
    {0, 3848, 1403, 0},
    {0, 4008, 843, 0},
    {0, -4008, -843, 0},
    {0, -3848, -1403, 0},
    {-370, -1486, 3798, 0},
    {-370, 1486, -3798, 0},
    {-370, -2733, 3028, 0},
    {-370, 2733, -3028, 0},
    {-461, 3608, -1882, 0},
    {-461, -3608, 1882, 0},
    {-461, -69, 4069, 0},
    {-461, 69, -4069, 0},
    {-496, 1181, 3890, 0},
    {-496, 4008, -682, 0},
    {-496, -4008, 682, 0},
    {-496, -1181, -3890, 0},
    {-732, 3218, 2425, 0},
    {-732, 3608, 1794, 0},
    {-732, -3608, -1794, 0},
    {-732, -3218, -2425, 0},
    {-802, -2025, -3468, 0},
    {-802, 2025, 3468, 0},
    {-802, 4008, 260, 0},
    {-802, -4008, -260, 0},
    {-824, 705, 3949, 0},
    {-824, -705, -3949, 0},
    {-824, 3848, -1135, 0},
    {-824, -3848, 1135, 0},
    {-829, -2108, 3412, 0},
    {-829, 2108, -3412, 0},
    {-832, -700, 3948, 0},
    {-832, 700, -3948, 0},
    {-832, -3218, 2392, 0},
    {-832, 3218, -2392, 0},
    {-1334, 3848, 433, 0},
    {-1334, -3848, -433, 0},
    {-1334, 2108, 3247, 0},
    {-1334, -2108, -3247, 0},
    {-1389, -2025, 3277, 0},
    {-1389, 2025, -3277, 0},
    {-1479, 3608, 1251, 0},
    {-1480, -3608, -1251, 0},
    {-1480, 2733, 2667, 0},
    {-1480, -2733, -2667, 0},
    {-1647, -3608, 1020, 0},
    {-1647, 3608, -1020, 0},
    {-1647, 700, 3683, 0},
    {-1647, -700, -3683, 0},
    {-1654, -2976, 2276, 0},
    {-1654, 2976, -2276, 0},
    {-1654, -705, 3680, 0},
    {-1654, 705, -3680, 0},
    {-1885, -2547, 2594, 0},
    {-1885, 2547, -2594, 0},
    {-1885, -1181, 3438, 0},
    {-1885, 1181, -3438, 0},
    {-1932, 3608, -142, 0},
    {-1932, -3608, 142, 0},
    {-1932, 1486, 3291, 0},
    {-1932, -1486, -3291, 0},
    {-2018, -3218, 1531, 0},
    {-2018, 3218, -1531, 0},
    {-2018, 69, 3563, 0},
    {-2018, -69, -3563, 0},
    {-2079, 2733, 2231, 0},
    {-2079, -2733, -2231, 0},
    {-2079, -3218, -1446, 0},
    {-2079, 3218, 1446, 0},
    {-2532, 1486, 2855, 0},
    {-2532, -3218, -52, 0},
    {-2532, -1486, -2855, 0},
    {-2532, 3218, 52, 0},
    {-2676, 2108, 2273, 0},
    {-2676, -2108, -2273, 0},
    {-2676, -2976, -869, 0},
    {-2676, 2976, 869, 0},
    {-2687, -1181, 2855, 0},
    {-2687, 2025, -2334, 0},
    {-2687, -2025, 2334, 0},
    {-2687, 1181, -2855, 0},
    {-2765, 69, 3020, 0},
    {-2765, -2733, 1288, 0},
    {-2765, 2733, -1288, 0},
    {-2765, -69, -3020, 0},
    {-2988, -705, 2710, 0},
    {-2988, -2108, 1843, 0},
    {-2988, 2108, -1843, 0},
    {-2988, 705, -2710, 0},
    {-2994, -2733, 583, 0},
    {-2994, 2733, -583, 0},
    {-2994, -700, -2705, 0},
    {-2994, 700, 2705, 0},
    {-3050, -2025, -1835, 0},
    {-3050, 2025, 1835, 0},
    {-3050, 2547, 991, 0},
    {-3050, -2547, -991, 0},
    {-3498, 700, -2011, 0},
    {-3498, 1486, -1526, 0},
    {-3498, -700, 2011, 0},
    {-3498, -1486, 1526, 0},
    {-3501, 705, 2005, 0},
    {-3501, -705, -2005, 0},
    {-3501, -2108, 265, 0},
    {-3501, 2108, -265, 0},
    {-3546, 2025, 308, 0},
    {-3546, -2025, -308, 0},
    {-3546, 1181, 1673, 0},
    {-3546, -1181, -1673, 0},
    {-3727, -1486, 821, 0},
    {-3727, 1486, -821, 0},
    {-3727, 69, -1696, 0},
    {-3727, -69, 1696, 0},
    {-3853, 1181, 730, 0},
    {-3853, -1181, -730, 0},
    {-4011, 705, 435, 0},
    {-4011, -705, -435, 0},
    {-4012, -69, 818, 0},
    {-4012, -700, 428, 0},
    {-4012, 700, -428, 0},
    {-4012, 69, -818, 0},
};
FieldFaceTextureHeader* g_FieldFaceTextureData = (void*)0x801E01F0;
u8 eye_tex_ids[34][7] = {
    {126, 0, 1, 2, 3, 4, 7},
    {126, 8, 9, 10, 11, 12, 15},
    {126, 16, 17, 18, 19, 20, 23},
    {126, 24, 25, 26, 27, 28, 31},
    {126, 32, 33, 34, 35, 36, 39},
    {126, 40, 41, 42, 43, 44, 47},
    {126, 48, 49, 50, 51, 52, 55},
    {126, 56, 57, 58, 59, 60, 63},
    {126, 64, 65, 66, 67, 68, 71},
    {126, 72, 73, 74, 75, 76, 79},
    {126, 80, 126, 126, 126, 126, 126},
    {126, 82, 126, 126, 126, 126, 126},
    {126, 84, 126, 126, 126, 126, 126},
    {126, 86, 126, 126, 126, 126, 126},
    {126, 88, 126, 126, 126, 126, 126},
    {126, 90, 126, 126, 126, 126, 126},
    {126, 92, 126, 126, 126, 126, 126},
    {126, 94, 126, 126, 126, 126, 126},
    {126, 96, 126, 126, 126, 126, 126},
    {126, 98, 126, 126, 126, 126, 126},
    {126, 100, 126, 126, 126, 126, 126},
    {126, 102, 126, 126, 126, 126, 126},
    {126, 104, 126, 126, 126, 126, 126},
    {126, 106, 126, 126, 126, 126, 126},
    {126, 108, 126, 126, 126, 126, 126},
    {126, 110, 126, 126, 126, 126, 126},
    {126, 112, 126, 126, 126, 126, 126},
    {126, 114, 126, 126, 126, 126, 126},
    {126, 116, 126, 126, 126, 126, 126},
    {126, 118, 126, 126, 126, 126, 126},
    {126, 120, 126, 126, 126, 126, 126},
    {126, 122, 126, 126, 126, 126, 126},
    {126, 124, 126, 126, 126, 126, 126},
    {126, 126, 126, 126, 126, 126, 126},
};
u8 mouth_tex_ids[34][3] = {
    {126, 5, 6},
    {126, 13, 14},
    {126, 21, 22},
    {126, 29, 30},
    {126, 38, 39},
    {126, 45, 46},
    {126, 53, 54},
    {126, 61, 62},
    {126, 69, 70},
    {126, 77, 78},
    {126, 81, 126},
    {126, 83, 126},
    {126, 85, 126},
    {126, 87, 126},
    {126, 89, 126},
    {126, 91, 126},
    {126, 93, 126},
    {126, 95, 126},
    {126, 97, 126},
    {126, 99, 126},
    {126, 101, 126},
    {126, 103, 126},
    {126, 105, 126},
    {126, 107, 126},
    {126, 109, 126},
    {126, 111, 126},
    {126, 113, 126},
    {126, 115, 126},
    {126, 117, 126},
    {126, 119, 126},
    {126, 121, 126},
    {126, 123, 126},
    {126, 125, 126},
    {126, 126, 126},
};
FieldKawaiWorkspace kawai_work = {
    {
        0,
        0,
        {
            {0},
        },
    },
    {0},
    {
        {0},
    },
};
KawaiClippedVertex* clipped_verts = (void*)0x801AF800;
FieldSplashEntry* g_FieldKawaiSplashEntries = 0;
u8* g_FieldModelLoadCursor = 0;

void KawaiClearData(void) {
    s32 count;
    s32 i;
    FieldKawaiState* state = &kawai_work.state;

    count = 16;
    state->modelCount = count;
    // The last pass is past the table and clears the first two bytes of the params.
    for (i = 0; i < count; i++) {
        state->modelParams[i][0] = 0;
        state->modelParams[i][1] = 0;
    }
}

#define KAWAI_CALL(params) kawai_ops[model->kawaiType](model, params)

s32 KawaiExecute(FieldModel* model, u8* params, s32 slot, MATRIX* matrix) {
    if (g_KawaiPointLightState[slot] >= POINT_LIGHT_INIT && g_KawaiPointLightState[slot] <= POINT_LIGHT_ON &&
        model->kawaiType != KAWAI_POINT_LIGHT) {
        model->kawaiType = KAWAI_POINT_LIGHT;
        g_KawaiPointLightState[slot] = POINT_LIGHT_OFF;
    }
    if (model->kawaiType == KAWAI_NONE) {
        FieldModelPart* parts = (FieldModelPart*)(model->modelData + model->partsOffset);
        s32 i;
        for (i = 0; i < model->partCount; i++) {
            parts[i].flags = 1;
        }
        return 1;
    }
    switch (model->kawaiType) {
    case KAWAI_EYES_MOUTH:
        params[3] = slot;
        KAWAI_CALL(params);
        model->kawaiType = KAWAI_NONE;
        return 1;
    case KAWAI_COLOR_FADE:
    case KAWAI_CUSTOM_LIGHTING:
    case KAWAI_COLOR_FADE_BELOW_LEVEL:
    case KAWAI_SPLASH:
    case KAWAI_COLOR_GRADIENT:
    case KAWAI_CLIP_PLANE: {
        FieldKawaiState* state = &kawai_work.state;
        if (params[0] == 0) {
            state->modelParams[slot][0] = 0;
            state->modelParams[slot][1] = slot;
            params[1] = slot;
            return KAWAI_CALL(params);
        }
        if (state->modelParams[slot][0] == 1) {
            return KAWAI_CALL(state->modelParams[slot]);
        }
        if (params[0] == 1) {
            state->modelParams[slot][0] = 1;
            state->modelParams[slot][1] = slot;
            return KAWAI_CALL(state->modelParams[slot]);
        }
        return 1;
    }
    case KAWAI_TRANSPARENCY:
    case KAWAI_COLOR:
    case KAWAI_CUSTOM_LIGHT:
    case KAWAI_COLOR_BELOW_LEVEL:
    case KAWAI_PART_ATTRIBUTE:
        KAWAI_CALL(params);
        model->kawaiType = KAWAI_NONE;
        return 1;
    case KAWAI_LIGHTING: {
        SVECTOR* position = (SVECTOR*)getScratchAddr(128);
        SVECTOR* transformed = (SVECTOR*)getScratchAddr(130);
        u8* lightParams = kawai_work.params;
        position->vx = KAWAI_READ_S16(params, 0);
        position->vy = KAWAI_READ_S16(params, 2);
        position->vz = KAWAI_READ_S16(params, 4);
        gte_SetRotMatrix(matrix);
        gte_SetTransMatrix(matrix);
        gte_ldv0(position);
        gte_rt();
        gte_stsv(transformed);
        KAWAI_WRITE_S16(lightParams, 0, transformed->vx);
        KAWAI_WRITE_S16(lightParams, 2, transformed->vy);
        KAWAI_WRITE_S16(lightParams, 4, transformed->vz);
        KAWAI_WRITE_S16(lightParams, 6, KAWAI_READ_S16(params, 6));
        KAWAI_WRITE_S16(lightParams, 8, KAWAI_READ_S16(params, 8));
        KAWAI_WRITE_S16(lightParams, 10, KAWAI_READ_S16(params, 10));
        KAWAI_WRITE_S16(lightParams, 12, KAWAI_READ_S16(params, 12));
        KAWAI_WRITE_S16(lightParams, 14, KAWAI_READ_S16(params, 14));
        KAWAI_WRITE_S16(lightParams, 16, KAWAI_READ_S16(params, 16));
        KAWAI_WRITE_S16(lightParams, 18, KAWAI_READ_S16(params, 18));
        KAWAI_CALL(lightParams);
        model->kawaiType = KAWAI_NONE;
        return 1;
    }
    case KAWAI_POINT_LIGHT: {
        u8* lightParams = kawai_work.params;
        FieldKawaiState* state = &kawai_work.state;
        if (params[0] == 2) {
            s32 i;
            FieldModelPart* parts = (FieldModelPart*)(model->modelData + model->partsOffset);
            MATRIX* partMatrices = model->partMatrices;
            g_KawaiPointLightState[slot] = POINT_LIGHT_OFF;
            model->kawaiType = KAWAI_NONE;
            state->modelParams[slot][0] = 0;
            for (i = 0; i < model->partCount; i++) {
                parts[i].flags = 1;
                gte_SetRotMatrix(&partMatrices[parts[i].boneIndex]);
                gte_SetTransMatrix(&partMatrices[parts[i].boneIndex]);
                FieldModelAddToRender(&parts[i]);
            }
            return 0;
        }
        if (state->modelParams[slot][0] == 1) {
            g_KawaiPointLightState[slot] = POINT_LIGHT_ON;
            lightParams[0] = 1;
        } else if (g_KawaiPointLightState[slot] == POINT_LIGHT_OFF) {
            g_KawaiPointLightState[slot] = POINT_LIGHT_INIT;
            lightParams[0] = 0;
        } else if (g_KawaiPointLightState[slot] == POINT_LIGHT_INIT) {
            g_KawaiPointLightState[slot] = POINT_LIGHT_ON;
            state->modelParams[slot][0] = 1;
            state->modelParams[slot][1] = slot;
            lightParams[0] = 1;
        }
        lightParams[1] = slot;
        KAWAI_WRITE_S16(lightParams, 2, matrix->m[0][0]);
        KAWAI_WRITE_S16(lightParams, 4, matrix->m[0][1]);
        KAWAI_WRITE_S16(lightParams, 6, matrix->m[0][2]);
        KAWAI_WRITE_S16(lightParams, 8, matrix->m[1][0]);
        KAWAI_WRITE_S16(lightParams, 10, matrix->m[1][1]);
        KAWAI_WRITE_S16(lightParams, 12, matrix->m[1][2]);
        KAWAI_WRITE_S16(lightParams, 14, matrix->m[2][0]);
        KAWAI_WRITE_S16(lightParams, 16, matrix->m[2][1]);
        KAWAI_WRITE_S16(lightParams, 18, matrix->m[2][2]);
        KAWAI_WRITE_S16(lightParams, 14, matrix->m[2][0]);
        KAWAI_WRITE_S16(lightParams, 16, matrix->m[2][1]);
        KAWAI_WRITE_S16(lightParams, 18, matrix->m[2][2]);
        KAWAI_WRITE_S32(lightParams, 20, matrix->t[0]);
        KAWAI_WRITE_S32(lightParams, 24, matrix->t[1]);
        KAWAI_WRITE_S32(lightParams, 28, matrix->t[2]);
        KAWAI_CALL(lightParams);
        return 0;
    }
    }
    return 1;
}

#endif
#if !defined(KAWAI_PART) || KAWAI_PART == KAWAI_PART_LIGHT
static s32 KawaiSetCustomLightToModelPkts(FieldModel* model, u8* params) {
    MATRIX direction;
    MATRIX* partMatrices;
    FieldModelPart* parts;
    u32 i;
    MATRIX* color;

    parts = (FieldModelPart*)(model->modelData + model->partsOffset);
    partMatrices = model->partMatrices;
    gte_SetBackColor(params[0], params[1], params[2]);
    color = (MATRIX*)getScratchAddr(128);
    color->m[0][0] = params[3] << 4;
    color->m[1][0] = params[4] << 4;
    color->m[2][0] = params[5] << 4;
    color->m[0][1] = params[6] << 4;
    color->m[1][1] = params[7] << 4;
    color->m[2][1] = params[8] << 4;
    color->m[0][2] = params[9] << 4;
    color->m[1][2] = params[10] << 4;
    color->m[2][2] = params[11] << 4;
    color->t[0] = color->t[1] = color->t[2] = 0;
    gte_SetColorMatrix(color);
    direction.m[0][0] = KAWAI_READ_S16(params, 12);
    direction.m[0][1] = KAWAI_READ_S16(params, 14);
    direction.m[0][2] = KAWAI_READ_S16(params, 16);
    direction.m[1][0] = KAWAI_READ_S16(params, 18);
    direction.m[1][1] = KAWAI_READ_S16(params, 20);
    direction.m[1][2] = KAWAI_READ_S16(params, 22);
    direction.m[2][0] = KAWAI_READ_S16(params, 24);
    direction.m[2][1] = KAWAI_READ_S16(params, 26);
    direction.m[2][2] = KAWAI_READ_S16(params, 28);
    direction.t[0] = direction.t[1] = direction.t[2] = 0;
    for (i = 0; i < model->partCount; i++) {
        if (parts[i].flags) {
            MATRIX* light = (MATRIX*)getScratchAddr(136);
            gte_CompMatrix(&direction, &partMatrices[parts[i].boneIndex], light);
            gte_SetLightMatrix(light);
        }
        KawaiSetVertexColorFromLighting(&parts[i]);
    }
    return 1;
}

static void KawaiSetVertexColorFromLighting(FieldModelPart* part) {
    u8* packets;
    SVECTOR* normalTable;
    u8* polygons;
    u32 counts, count, i, j;

    normalTable = normal_table;
    packets = part->packets;
    polygons = part->data + part->polygonsOffset;
    if (g_FieldPrimitiveBufferIndex) {
        packets += part->packetBufferSize;
    }
    counts = *(u32*)&part->polyGT4Count;
    count = counts & 0xFF;
    for (i = 0; i < count; i++, packets += sizeof(POLY_GT4), polygons += sizeof(FieldModelPolyGT4)) {
        POLY_GT4* poly = (POLY_GT4*)packets;
        if (poly->tag) {
            FieldModelPolyGT4* source = (FieldModelPolyGT4*)polygons;
            u8* output;
            u8 code = getcode(poly);
            for (j = 0, output = &poly->r0; j < 4; output += 12, j++) {
                gte_NormalColorCol(&normalTable[source->colors[j].normalIndex], &source->colors[j], output);
            }
            setcode(poly, code);
        }
    }
    count = (counts & 0xFF00) >> 8;
    for (i = 0; i < count; i++, packets += sizeof(POLY_GT3), polygons += sizeof(FieldModelPolyGT3)) {
        POLY_GT3* poly = (POLY_GT3*)packets;
        if (poly->tag) {
            FieldModelPolyGT3* source = (FieldModelPolyGT3*)polygons;
            u8* output;
            u8 code = getcode(poly);
            for (j = 0, output = &poly->r0; j < 3; output += 12, j++) {
                gte_NormalColorCol(&normalTable[source->colors[j].normalIndex], &source->colors[j], output);
            }
            setcode(poly, code);
        }
    }
    count = (counts >> 16) & 0xFF;
    for (i = 0; i < count; i++, packets += sizeof(POLY_FT4), polygons += sizeof(FieldModelPolyFT4)) {
        POLY_FT4* poly = (POLY_FT4*)packets;
        if (poly->tag) {
            FieldModelPolyFT4* source = (FieldModelPolyFT4*)polygons;
            u8 code = getcode(poly);
            u8* output = &poly->r0;
            gte_NormalColorCol(&normalTable[source->color.normalIndex], &source->color, output);
            setcode(poly, code);
        }
    }
    count = counts >> 24;
    for (i = 0; i < count; i++, packets += sizeof(POLY_FT3), polygons += sizeof(FieldModelPolyFT3)) {
        POLY_FT3* poly = (POLY_FT3*)packets;
        if (poly->tag) {
            FieldModelPolyFT3* source = (FieldModelPolyFT3*)polygons;
            u8 code = getcode(poly);
            u8* output = &poly->r0;
            gte_NormalColorCol(&normalTable[source->color.normalIndex], &source->color, output);
            setcode(poly, code);
        }
    }
    counts = *(u32*)&part->polyF3Count;
    count = counts & 0xFF;
    for (i = 0; i < count; i++, packets += sizeof(POLY_F3), polygons += sizeof(FieldModelPolyF3)) {
        POLY_F3* poly = (POLY_F3*)packets;
        if (poly->tag) {
            FieldModelPolyF3* source = (FieldModelPolyF3*)polygons;
            u8 code = getcode(poly);
            u8* output = &poly->r0;
            gte_NormalColorCol(&normalTable[source->color.normalIndex], &source->color, output);
            setcode(poly, code);
        }
    }
    count = (counts & 0xFF00) >> 8;
    for (i = 0; i < count; i++, packets += sizeof(POLY_F4), polygons += sizeof(FieldModelPolyF4)) {
        POLY_F4* poly = (POLY_F4*)packets;
        if (poly->tag) {
            FieldModelPolyF4* source = (FieldModelPolyF4*)polygons;
            u8 code = getcode(poly);
            u8* output = &poly->r0;
            gte_NormalColorCol(&normalTable[source->color.normalIndex], &source->color, output);
            setcode(poly, code);
        }
    }
    count = (counts >> 16) & 0xFF;
    for (i = 0; i < count; i++, packets += sizeof(POLY_G3), polygons += sizeof(FieldModelPolyG3)) {
        POLY_G3* poly = (POLY_G3*)packets;
        if (poly->tag) {
            FieldModelPolyG3* source = (FieldModelPolyG3*)polygons;
            u8* output;
            u8 code = getcode(poly);
            for (j = 0, output = &poly->r0; j < 3; output += 8, j++) {
                gte_NormalColorCol(&normalTable[source->colors[j].normalIndex], &source->colors[j], output);
            }
            setcode(poly, code);
        }
    }
    count = counts >> 24;
    for (i = 0; i < count; i++, packets += sizeof(POLY_G4), polygons += sizeof(FieldModelPolyG4)) {
        POLY_G4* poly = (POLY_G4*)packets;
        if (poly->tag) {
            FieldModelPolyG4* source = (FieldModelPolyG4*)polygons;
            u8* output;
            u8 code = getcode(poly);
            for (j = 0, output = &poly->r0; j < 4; output += 8, j++) {
                gte_NormalColorCol(&normalTable[source->colors[j].normalIndex], &source->colors[j], output);
            }
            setcode(poly, code);
        }
    }
}

#endif
#ifndef KAWAI_PART
s32 KawaiSetColorToModelPkts(FieldModel* model, u8* params) {
    FieldModelPart* parts;
    u32 i, count;
    s16 r, g, b;

    count = model->partCount;
    parts = (FieldModelPart*)(model->modelData + model->partsOffset);
    r = KAWAI_READ_S16(params, 0);
    g = KAWAI_READ_S16(params, 2);
    b = KAWAI_READ_S16(params, 4);
    KAWAI_PART_FLAGS = params[6];
    for (i = 0; i < count; i++) {
        KawaiSetColorToPartPkts(&parts[i], r, g, b);
    }
    return 1;
}

static void KawaiSetColorToPartPkts(FieldModelPart* part, s16 r, s16 g, s16 b) {
    u8* packets;
    u8* polygons;
    u32 i, counts, count;
    u8 code;
    s32 rOffset, gOffset, bOffset;

    packets = part->packets;
    polygons = part->data + part->polygonsOffset;
    if (g_FieldPrimitiveBufferIndex) {
        packets += part->packetBufferSize;
    }
    gte_lddp(16);
    rOffset = r << 4;
    gOffset = g << 4;
    bOffset = b << 4;

    if (KAWAI_PART_FLAGS & 1) {
        counts = *(u32*)&part->polyGT4Count;
        count = counts & 0xFF;
        for (i = 0; i < count; i++, packets += sizeof(POLY_GT4), polygons += sizeof(FieldModelPolyGT4)) {
            POLY_GT4* polyGT4 = (POLY_GT4*)packets;
            FieldModelPolyGT4* source = (FieldModelPolyGT4*)polygons;
            code = getcode(polyGT4);
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->colors[0]);
            gte_gpl0();
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->colors[1]);
            gte_gpl0();
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->colors[2]);
            gte_gpl0();
            gte_stRGB0(&polyGT4->r0);
            gte_stRGB1(&polyGT4->r1);
            gte_strgb(&polyGT4->r2);
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->colors[3]);
            gte_gpl0();
            gte_strgb(&polyGT4->r3);
            setcode(polyGT4, code);
        }

        count = (counts & 0xFF00) >> 8;
        for (i = 0; i < count; i++, packets += sizeof(POLY_GT3), polygons += sizeof(FieldModelPolyGT3)) {
            POLY_GT3* polyGT3 = (POLY_GT3*)packets;
            FieldModelPolyGT3* source = (FieldModelPolyGT3*)polygons;
            code = getcode(polyGT3);
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->colors[0]);
            gte_gpl0();
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->colors[1]);
            gte_gpl0();
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->colors[2]);
            gte_gpl0();
            gte_stRGB0(&polyGT3->r0);
            gte_stRGB1(&polyGT3->r1);
            gte_strgb(&polyGT3->r2);
            setcode(polyGT3, code);
        }

        count = (counts >> 16) & 0xFF;
        for (i = 0; i < count; i++, packets += sizeof(POLY_FT4), polygons += sizeof(FieldModelPolyFT4)) {
            POLY_FT4* polyFT4 = (POLY_FT4*)packets;
            FieldModelPolyFT4* source = (FieldModelPolyFT4*)polygons;
            code = getcode(polyFT4);
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->color);
            gte_gpl0();
            gte_strgb(&polyFT4->r0);
            setcode(polyFT4, code);
        }

        count = counts >> 24;
        for (i = 0; i < count; i++, packets += sizeof(POLY_FT3), polygons += sizeof(FieldModelPolyFT3)) {
            POLY_FT3* polyFT3 = (POLY_FT3*)packets;
            FieldModelPolyFT3* source = (FieldModelPolyFT3*)polygons;
            code = getcode(polyFT3);
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->color);
            gte_gpl0();
            gte_strgb(&polyFT3->r0);
            setcode(polyFT3, code);
        }

        counts = *(u32*)&part->polyF3Count;
        count = counts & 0xFF;
        for (i = 0; i < count; i++, packets += sizeof(POLY_F3), polygons += sizeof(FieldModelPolyF3)) {
            POLY_F3* polyF3 = (POLY_F3*)packets;
            FieldModelPolyF3* source = (FieldModelPolyF3*)polygons;
            code = getcode(polyF3);
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->color);
            gte_gpl0();
            gte_strgb(&polyF3->r0);
            setcode(polyF3, code);
        }

        count = (counts & 0xFF00) >> 8;
        for (i = 0; i < count; i++, packets += sizeof(POLY_F4), polygons += sizeof(FieldModelPolyF4)) {
            POLY_F4* polyF4 = (POLY_F4*)packets;
            FieldModelPolyF4* source = (FieldModelPolyF4*)polygons;
            code = getcode(polyF4);
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->color);
            gte_gpl0();
            gte_strgb(&polyF4->r0);
            setcode(polyF4, code);
        }

        count = (counts >> 16) & 0xFF;
        for (i = 0; i < count; i++, packets += sizeof(POLY_G3), polygons += sizeof(FieldModelPolyG3)) {
            POLY_G3* polyG3 = (POLY_G3*)packets;
            FieldModelPolyG3* source = (FieldModelPolyG3*)polygons;
            code = getcode(polyG3);
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->colors[0]);
            gte_gpl0();
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->colors[1]);
            gte_gpl0();
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->colors[2]);
            gte_gpl0();
            gte_stRGB0(&polyG3->r0);
            gte_stRGB1(&polyG3->r1);
            gte_strgb(&polyG3->r2);
            setcode(polyG3, code);
        }

        count = counts >> 24;
        for (i = 0; i < count; i++, packets += sizeof(POLY_G4), polygons += sizeof(FieldModelPolyG4)) {
            POLY_G4* polyG4 = (POLY_G4*)packets;
            FieldModelPolyG4* source = (FieldModelPolyG4*)polygons;
            code = getcode(polyG4);
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->colors[0]);
            gte_gpl0();
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->colors[1]);
            gte_gpl0();
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->colors[2]);
            gte_gpl0();
            gte_stRGB0(&polyG4->r0);
            gte_stRGB1(&polyG4->r1);
            gte_strgb(&polyG4->r2);
            gte_LoadMAC(rOffset, gOffset, bOffset);
            gte_ldcv(&source->colors[3]);
            gte_gpl0();
            gte_strgb(&polyG4->r3);
            setcode(polyG4, code);
        }
    } else {
        counts = *(u32*)&part->polyGT4Count;
        count = counts & 0xFF;
        for (i = 0; i < count; i++, packets += sizeof(POLY_GT4), polygons += sizeof(FieldModelPolyGT4)) {
            POLY_GT4* polyGT4 = (POLY_GT4*)packets;
            FieldModelPolyGT4* source = (FieldModelPolyGT4*)polygons;
            if (polyGT4->tag << 8) {
                code = getcode(polyGT4);
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->colors[0]);
                gte_gpl0();
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->colors[1]);
                gte_gpl0();
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->colors[2]);
                gte_gpl0();
                gte_stRGB0(&polyGT4->r0);
                gte_stRGB1(&polyGT4->r1);
                gte_strgb(&polyGT4->r2);
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->colors[3]);
                gte_gpl0();
                gte_strgb(&polyGT4->r3);
                setcode(polyGT4, code);
            }
        }

        count = (counts & 0xFF00) >> 8;
        for (i = 0; i < count; i++, packets += sizeof(POLY_GT3), polygons += sizeof(FieldModelPolyGT3)) {
            POLY_GT3* polyGT3 = (POLY_GT3*)packets;
            FieldModelPolyGT3* source = (FieldModelPolyGT3*)polygons;
            if (polyGT3->tag << 8) {
                code = getcode(polyGT3);
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->colors[0]);
                gte_gpl0();
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->colors[1]);
                gte_gpl0();
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->colors[2]);
                gte_gpl0();
                gte_stRGB0(&polyGT3->r0);
                gte_stRGB1(&polyGT3->r1);
                gte_strgb(&polyGT3->r2);
                setcode(polyGT3, code);
            }
        }

        count = (counts >> 16) & 0xFF;
        for (i = 0; i < count; i++, packets += sizeof(POLY_FT4), polygons += sizeof(FieldModelPolyFT4)) {
            POLY_FT4* polyFT4 = (POLY_FT4*)packets;
            FieldModelPolyFT4* source = (FieldModelPolyFT4*)polygons;
            if (polyFT4->tag << 8) {
                code = getcode(polyFT4);
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->color);
                gte_gpl0();
                gte_strgb(&polyFT4->r0);
                setcode(polyFT4, code);
            }
        }

        count = counts >> 24;
        for (i = 0; i < count; i++, packets += sizeof(POLY_FT3), polygons += sizeof(FieldModelPolyFT3)) {
            POLY_FT3* polyFT3 = (POLY_FT3*)packets;
            FieldModelPolyFT3* source = (FieldModelPolyFT3*)polygons;
            if (polyFT3->tag << 8) {
                code = getcode(polyFT3);
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->color);
                gte_gpl0();
                gte_strgb(&polyFT3->r0);
                setcode(polyFT3, code);
            }
        }

        counts = *(u32*)&part->polyF3Count;
        count = counts & 0xFF;
        for (i = 0; i < count; i++, packets += sizeof(POLY_F3), polygons += sizeof(FieldModelPolyF3)) {
            POLY_F3* polyF3 = (POLY_F3*)packets;
            FieldModelPolyF3* source = (FieldModelPolyF3*)polygons;
            if (polyF3->tag << 8) {
                code = getcode(polyF3);
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->color);
                gte_gpl0();
                gte_strgb(&polyF3->r0);
                setcode(polyF3, code);
            }
        }

        count = (counts & 0xFF00) >> 8;
        for (i = 0; i < count; i++, packets += sizeof(POLY_F4), polygons += sizeof(FieldModelPolyF4)) {
            POLY_F4* polyF4 = (POLY_F4*)packets;
            FieldModelPolyF4* source = (FieldModelPolyF4*)polygons;
            if (polyF4->tag << 8) {
                code = getcode(polyF4);
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->color);
                gte_gpl0();
                gte_strgb(&polyF4->r0);
                setcode(polyF4, code);
            }
        }

        count = (counts >> 16) & 0xFF;
        for (i = 0; i < count; i++, packets += sizeof(POLY_G3), polygons += sizeof(FieldModelPolyG3)) {
            POLY_G3* polyG3 = (POLY_G3*)packets;
            FieldModelPolyG3* source = (FieldModelPolyG3*)polygons;
            if (polyG3->tag << 8) {
                code = getcode(polyG3);
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->colors[0]);
                gte_gpl0();
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->colors[1]);
                gte_gpl0();
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->colors[2]);
                gte_gpl0();
                gte_stRGB0(&polyG3->r0);
                gte_stRGB1(&polyG3->r1);
                gte_strgb(&polyG3->r2);
                setcode(polyG3, code);
            }
        }

        count = counts >> 24;
        for (i = 0; i < count; i++, packets += sizeof(POLY_G4), polygons += sizeof(FieldModelPolyG4)) {
            POLY_G4* polyG4 = (POLY_G4*)packets;
            FieldModelPolyG4* source = (FieldModelPolyG4*)polygons;
            if (polyG4->tag << 8) {
                code = getcode(polyG4);
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->colors[0]);
                gte_gpl0();
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->colors[1]);
                gte_gpl0();
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->colors[2]);
                gte_gpl0();
                gte_stRGB0(&polyG4->r0);
                gte_stRGB1(&polyG4->r1);
                gte_strgb(&polyG4->r2);
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_ldcv(&source->colors[3]);
                gte_gpl0();
                gte_strgb(&polyG4->r3);
                setcode(polyG4, code);
            }
        }
    }
}

s32 KawaiLoadEyesMouthTexToVram(FieldModel* model, u8* params) {
    RECT rect;
    s32 slot;
    s32 x, y;
    u_long* image;
    s32 textureIndex;

    slot = params[3];
    if (slot < 33) {
        textureIndex = params[0];
        image = (u_long*)((u8*)g_FieldFaceTextureData + g_FieldFaceTextureData->texturesOffset +
                          eye_tex_ids[model->textureFaceId][textureIndex] * 512);
        x = (slot % 4) * 16;
        y = (slot / 4) * 32 + 256;
        setRECT(&rect, x + 768, y, 8, 32);
        LoadImage(&rect, image);

        textureIndex = params[1];
        image = (u_long*)((u8*)g_FieldFaceTextureData + g_FieldFaceTextureData->texturesOffset +
                          eye_tex_ids[model->textureFaceId][textureIndex] * 512);
        setRECT(&rect, x + 776, y, 8, 32);
        LoadImage(&rect, image);

        textureIndex = params[2];
        image = (u_long*)((u8*)g_FieldFaceTextureData + g_FieldFaceTextureData->texturesOffset +
                          mouth_tex_ids[model->textureFaceId][textureIndex] * 512);
        setRECT(&rect, (slot % 8) * 8 + 768, (slot / 8) * 32 + 416, 8, 32);
        LoadImage(&rect, image);
    }
    return 1;
}

#endif
#if !defined(KAWAI_PART) || KAWAI_PART == KAWAI_PART_MODEL
s32 KawaiLightingApplyToModel(FieldModel* model, u8* params) {
    MATRIX direction;
    MATRIX* partMatrices;
    FieldModelPart* parts;
    u32 i;
    MATRIX* color;
    s32 force;

    parts = (FieldModelPart*)(model->modelData + model->partsOffset);
    partMatrices = model->partMatrices;
    gte_SetBackColor((s32)params[0], (s32)params[1], (s32)params[2]);
    color = (MATRIX*)getScratchAddr(128);
    color->m[0][0] = params[3] << 4;
    color->m[1][0] = params[4] << 4;
    color->m[2][0] = params[5] << 4;
    color->m[0][1] = params[6] << 4;
    color->m[1][1] = params[7] << 4;
    color->m[2][1] = params[8] << 4;
    color->m[0][2] = params[9] << 4;
    color->m[1][2] = params[10] << 4;
    color->m[2][2] = params[11] << 4;
    color->t[0] = color->t[1] = color->t[2] = 0;
    gte_SetColorMatrix(color);
    direction.m[0][0] = KAWAI_READ_S16(params, 12);
    direction.m[0][1] = KAWAI_READ_S16(params, 14);
    direction.m[0][2] = KAWAI_READ_S16(params, 16);
    direction.m[1][0] = KAWAI_READ_S16(params, 18);
    direction.m[1][1] = KAWAI_READ_S16(params, 20);
    direction.m[1][2] = KAWAI_READ_S16(params, 22);
    direction.m[2][0] = KAWAI_READ_S16(params, 24);
    direction.m[2][1] = KAWAI_READ_S16(params, 26);
    direction.m[2][2] = KAWAI_READ_S16(params, 28);
    direction.t[0] = direction.t[1] = direction.t[2] = 0;
    force = params[30];
    for (i = 0; i < model->partCount; i++) {
        if (parts[i].flags) {
            MATRIX* light = (MATRIX*)getScratchAddr(136);
            if (model->kawaiType != -1) {
                MATRIX* transformedLight = (MATRIX*)getScratchAddr(144);
                gte_CompMatrix(partMatrices, &partMatrices[parts[i].boneIndex], light);
                gte_CompMatrix(&direction, light, transformedLight);
                gte_SetLightMatrix(transformedLight);
            } else {
                gte_CompMatrix(&direction, &partMatrices[parts[i].boneIndex], light);
                gte_SetLightMatrix(light);
            }
        }
        KawaiLightingApplyToPolyColor(&parts[i], force);
    }
    return 1;
}

static void KawaiLightingApplyToPolyColor(FieldModelPart* part, s32 force) {
    u8* polygons;
    SVECTOR* normalTable;
    CVECTOR* result;
    u32 counts, count, i, j;

    normalTable = normal_table;
    result = (CVECTOR*)getScratchAddr(0);
    if ((*(u32*)part->data & 0x2) && !force) {
        return;
    }
    polygons = part->data + part->polygonsOffset;
    counts = *(u32*)&part->polyGT4Count;
    count = counts & 0xFF;
    for (i = 0; i < count; i++, polygons += sizeof(FieldModelPolyGT4)) {
        FieldModelPolyGT4* source = (FieldModelPolyGT4*)polygons;
        for (j = 0; j < 4; j++) {
            gte_NormalColorCol(&normalTable[source->colors[j].normalIndex], &source->colors[j].r, result);
            source->colors[j].r = result->r;
            source->colors[j].g = result->g;
            source->colors[j].b = result->b;
        }
    }
    count = (counts & 0xFF00) >> 8;
    for (i = 0; i < count; i++, polygons += sizeof(FieldModelPolyGT3)) {
        FieldModelPolyGT3* source = (FieldModelPolyGT3*)polygons;
        for (j = 0; j < 3; j++) {
            gte_NormalColorCol(&normalTable[source->colors[j].normalIndex], &source->colors[j].r, result);
            source->colors[j].r = result->r;
            source->colors[j].g = result->g;
            source->colors[j].b = result->b;
        }
    }
    count = (counts >> 16) & 0xFF;
    for (i = 0; i < count; i++, polygons += sizeof(FieldModelPolyFT4)) {
        FieldModelPolyFT4* source = (FieldModelPolyFT4*)polygons;
        gte_NormalColorCol(&normalTable[source->color.normalIndex], &source->color.r, result);
        source->color.r = result->r;
        source->color.g = result->g;
        source->color.b = result->b;
    }
    count = counts >> 24;
    for (i = 0; i < count; i++, polygons += sizeof(FieldModelPolyFT3)) {
        FieldModelPolyFT3* source = (FieldModelPolyFT3*)polygons;
        gte_NormalColorCol(&normalTable[source->color.normalIndex], &source->color.r, result);
        source->color.r = result->r;
        source->color.g = result->g;
        source->color.b = result->b;
    }
    counts = *(u32*)&part->polyF3Count;
    count = counts & 0xFF;
    for (i = 0; i < count; i++, polygons += sizeof(FieldModelPolyF3)) {
        FieldModelPolyF3* source = (FieldModelPolyF3*)polygons;
        gte_NormalColorCol(&normalTable[source->color.normalIndex], &source->color.r, result);
        source->color.r = result->r;
        source->color.g = result->g;
        source->color.b = result->b;
    }
    count = (counts & 0xFF00) >> 8;
    for (i = 0; i < count; i++, polygons += sizeof(FieldModelPolyF4)) {
        FieldModelPolyF4* source = (FieldModelPolyF4*)polygons;
        gte_NormalColorCol(&normalTable[source->color.normalIndex], &source->color.r, result);
        source->color.r = result->r;
        source->color.g = result->g;
        source->color.b = result->b;
    }
    count = (counts >> 16) & 0xFF;
    for (i = 0; i < count; i++, polygons += sizeof(FieldModelPolyG3)) {
        FieldModelPolyG3* source = (FieldModelPolyG3*)polygons;
        for (j = 0; j < 3; j++) {
            gte_NormalColorCol(&normalTable[source->colors[j].normalIndex], &source->colors[j].r, result);
            source->colors[j].r = result->r;
            source->colors[j].g = result->g;
            source->colors[j].b = result->b;
        }
    }
    count = counts >> 24;
    for (i = 0; i < count; i++, polygons += sizeof(FieldModelPolyG4)) {
        FieldModelPolyG4* source = (FieldModelPolyG4*)polygons;
        for (j = 0; j < 4; j++) {
            gte_NormalColorCol(&normalTable[source->colors[j].normalIndex], &source->colors[j].r, result);
            source->colors[j].r = result->r;
            source->colors[j].g = result->g;
            source->colors[j].b = result->b;
        }
    }
    *(u32*)part->data |= 0x2;
}

#endif
#ifndef KAWAI_PART
static s32 KawaiSetModelTransparency(FieldModel* model, u8* params) {
    FieldModelPart* parts;
    FieldModelPart* part;
    u8* packets;
    u32 i, j, k;
    u32 count, enabled;

    parts = (FieldModelPart*)(model->modelData + model->partsOffset);
    enabled = params[0];
    for (i = 0; i < model->partCount; i++) {
        part = &parts[i];
        for (j = 0; j < 2; j++) {
            packets = part->packets;
            if (j) {
                packets += part->packetBufferSize;
            }

            count = part->polyGT4Count;
            for (k = 0; k < count; packets += sizeof(POLY_GT4), k++) {
                setSemiTrans(packets, enabled);
                setShadeTex(packets, enabled);
            }

            count = part->polyGT3Count;
            for (k = 0; k < count; packets += sizeof(POLY_GT3), k++) {
                setSemiTrans(packets, enabled);
                setShadeTex(packets, enabled);
            }

            count = part->polyFT4Count;
            for (k = 0; k < count; packets += sizeof(POLY_FT4), k++) {
                setSemiTrans(packets, enabled);
                setShadeTex(packets, enabled);
            }

            count = part->polyFT3Count;
            for (k = 0; k < count; packets += sizeof(POLY_FT3), k++) {
                setSemiTrans(packets, enabled);
                setShadeTex(packets, enabled);
            }

            count = part->polyF3Count;
            for (k = 0; k < count; packets += sizeof(POLY_F3), k++) {
                setSemiTrans(packets, enabled);
                setShadeTex(packets, enabled);
            }

            count = part->polyF4Count;
            for (k = 0; k < count; packets += sizeof(POLY_F4), k++) {
                setSemiTrans(packets, enabled);
                setShadeTex(packets, enabled);
            }

            count = part->polyG3Count;
            for (k = 0; k < count; packets += sizeof(POLY_G3), k++) {
                setSemiTrans(packets, enabled);
                setShadeTex(packets, enabled);
            }

            count = part->polyG4Count;
            for (k = 0; k < count; packets += sizeof(POLY_G4), k++) {
                setSemiTrans(packets, enabled);
                setShadeTex(packets, enabled);
            }
        }
    }
    return 1;
}

static s32 KawaiSetColorToPktsBelowLvl(FieldModel* model, u8* params) {
    FieldModelPart* parts;
    u32 i;
    u8 count;
    s16 r, g, b;
    s16 level;
    s32 flags;

    count = model->partCount;
    parts = (FieldModelPart*)(model->modelData + model->partsOffset);
    r = KAWAI_READ_S16(params, 0);
    g = KAWAI_READ_S16(params, 2);
    b = KAWAI_READ_S16(params, 4);
    level = KAWAI_READ_S16(params, 6);
    flags = KAWAI_READ_S16(params, 8);
    for (i = 0; i < count; i++) {
        KAWAI_PART_LEVEL = level;
        KAWAI_PART_FLAGS = flags;
        gte_SetRotMatrix(&model->partMatrices[parts[i].boneIndex]);
        gte_SetTransMatrix(&model->partMatrices[parts[i].boneIndex]);
        KawaiSetColorToPartPktsBelowLvl(&parts[i], r, g, b);
    }
    return 1;
}

// The next vertex is read while the GTE turns the current one.
#define gte_FetchVertex(vertex, xy, z)                                                                                 \
    __asm__ volatile("lw $12, " #xy "(%0);lw $14, " #z "(%0)" : : "r"(vertex) : "$12", "$14")
#define gte_LoadFetchedVertex() __asm__ volatile("mtc2 $12, $0;mtc2 $14, $1")
#define gte_rt_nonop() __asm__ volatile(".word 0x4A480012")

// gte_LoadPackedColor, with its instructions split up in three other ways.
#define gte_LoadPackedRed(color)                                                                                       \
    __asm__ volatile("andi $12, %0, 0xFF" : : "r"(color) : "$12");                                                     \
    __asm__ volatile("mtc2 $12, $9" : :)
#define gte_LoadPackedBlue(color)                                                                                      \
    __asm__ volatile("srl $12, %0, 16;andi $12, $12, 0xFF" : : "r"(color) : "$12");                                    \
    __asm__ volatile("mtc2 $12, $11" : :)
#define gte_LoadPackedColor1(color)                                                                                    \
    gte_LoadPackedRed(color);                                                                                          \
    __asm__ volatile("srl $12, %0, 8;andi $12, $12, 0xFF;mtc2 $12, $10" : : "r"(color) : "$12");                       \
    gte_LoadPackedBlue(color)
#define gte_LoadPackedColor2(color)                                                                                    \
    gte_LoadPackedRed(color);                                                                                          \
    __asm__ volatile("srl $12, %0, 8;andi $12, $12, 0xFF" : : "r"(color) : "$12");                                     \
    __asm__ volatile("mtc2 $12, $10" : :);                                                                             \
    gte_LoadPackedBlue(color)
#define gte_LoadPackedColor3(color)                                                                                    \
    gte_LoadPackedRed(color);                                                                                          \
    __asm__ volatile("srl $12, %0, 8" : : "r"(color) : "$12");                                                         \
    __asm__ volatile("andi $12, $12, 0xFF" : : : "$12");                                                               \
    __asm__ volatile("mtc2 $12, $10");                                                                                 \
    gte_LoadPackedBlue(color)

// The colour of the next corner is read while the GTE blends the current one.
#define FETCH_FIRST_COLOR(color, source) __asm__ volatile("lw %0, 4(%1)" : "=r"(color), "=r"(source) : "1"(source))
#define FETCH_COLOR(color, source) __asm__ volatile("lw %0, 4(%1)" : "=r"(color) : "r"(source))
#define gte_gpl0_split()                                                                                               \
    __asm__ volatile("nop");                                                                                           \
    __asm__ volatile("nop");                                                                                           \
    __asm__ volatile(".word 0x4BA0003E")
#define gte_gpl0_nop1() __asm__ volatile("nop;.word 0x4BA0003E")
#define gte_gpl0_nonop() __asm__ volatile(".word 0x4BA0003E")
#define gte_stRGB2(dst, offs) __asm__ volatile("swc2 $22, %1(%0)" : : "r"(dst), "i"(offs) : "$7", "memory")

// The packet was put into the ordering table this frame.
#define IS_PACKET_LINKED(packet) (*(u32*)(packet) << 8)
#define AVERAGE_LEVEL4(levels, indices)                                                                                \
    (((levels)[(indices) & 0xFF] + (levels)[((indices) >> 8) & 0xFF] + (levels)[((indices) >> 16) & 0xFF] +            \
      (levels)[(indices) >> 24]) /                                                                                     \
     4)
#define AVERAGE_LEVEL3(levels, indices)                                                                                \
    (((levels)[(indices) & 0xFF] + (levels)[((indices) >> 8) & 0xFF] + (levels)[((indices) >> 16) & 0xFF]) / 3)

static void KawaiSetColorToPartPktsBelowLvl(FieldModelPart* part, s16 r, s16 g, s16 b) {
    s32 unused[4];
    s32 average;
    u32 i, j;
    u32 count;
    SVECTOR* vertices;
    u8* packets;
    u8* polygons;
    u32 counts;
    u32 color;
    u32 indices;
    u8 code;
    s32 rOffset, gOffset, bOffset;
    s32* levels;
    s32 flags;
    s16 level;

    levels = (s32*)getScratchAddr(4);
    count = part->vertexCount;
    flags = KAWAI_PART_FLAGS;
    level = KAWAI_PART_LEVEL;
    vertices = (SVECTOR*)(part->data + 4);
    if (flags & 4) {
        s32* output;
        SVECTOR* vertex = vertices;

        i = 0;
        if (count != 0) {
            output = (s32*)getScratchAddr(4);
            gte_FetchVertex(vertex, 0, 4);
            do {
                gte_LoadFetchedVertex();
                output++;
                i++;
                gte_rt_nonop();
                gte_FetchVertex(vertex, 8, 12);
                gte_stMAC2(output, -4);
                vertex++;
            } while (i < count);
        }
    } else {
        s32* output;
        SVECTOR* vertex = vertices;

        i = 0;
        if (count != 0) {
            output = (s32*)getScratchAddr(4);
            gte_FetchVertex(vertex, 0, 4);
            do {
                gte_LoadFetchedVertex();
                output++;
                i++;
                gte_rt_nonop();
                gte_FetchVertex(vertex, 8, 12);
                gte_stMAC3(output, -4);
                vertex++;
            } while (i < count);
        }
    }
    packets = part->packets;
    polygons = part->data + part->polygonsOffset;
    if (g_FieldPrimitiveBufferIndex) {
        packets += part->packetBufferSize;
    }
    gte_lddp(16);
    rOffset = r << 4;
    gOffset = g << 4;
    bOffset = b << 4;

    if (flags & 2) {
        counts = *(u32*)&part->polyGT4Count;
        count = counts & 0xFF;
        for (i = 0; i < count; i++, packets += sizeof(POLY_GT4), polygons += sizeof(FieldModelPolyGT4)) {
            indices = *(u32*)polygons;
            code = packets[7];
            if (flags & 1) {
                for (j = 0; j < 4; j++) {
                    u32 vertex = (indices >> (j * 8)) & 0xFF;
                    color = ((u32*)polygons)[j + 1];
                    if (levels[vertex] < level) {
                        gte_LoadMAC(rOffset, gOffset, bOffset);
                        gte_LoadPackedColor3(color);
                        gte_gpl0_split();
                        gte_strgb(packets + (j * 12 + 4));
                    } else {
                        *(u32*)(packets + j * 12 + 4) = color;
                    }
                }
            } else if ((average = AVERAGE_LEVEL4(levels, indices)) < level) {
                for (j = 0; j < 4; j++) {
                    color = ((u32*)polygons)[j + 1];
                    gte_LoadMAC(rOffset, gOffset, bOffset);
                    gte_LoadPackedColor1(color);
                    gte_gpl0_split();
                    gte_strgb(packets + (j * 12 + 4));
                }
            } else {
                for (j = 0; j < 4; j++) {
                    *(u32*)(packets + j * 12 + 4) = ((u32*)polygons)[j + 1];
                }
            }
            packets[7] = code;
        }
        count = (counts & 0xFF00) >> 8;
        for (i = 0; i < count; i++, packets += sizeof(POLY_GT3), polygons += sizeof(FieldModelPolyGT3)) {
            indices = *(u32*)polygons;
            code = packets[7];
            if (flags & 1) {
                for (j = 0; j < 3; j++) {
                    u32 vertex = (indices >> (j * 8)) & 0xFF;
                    color = ((u32*)polygons)[j + 1];
                    if (levels[vertex] < level) {
                        gte_LoadMAC(rOffset, gOffset, bOffset);
                        gte_LoadPackedColor3(color);
                        gte_gpl0_split();
                        gte_strgb(packets + (j * 12 + 4));
                    } else {
                        *(u32*)(packets + j * 12 + 4) = color;
                    }
                }
            } else if (AVERAGE_LEVEL3(levels, indices) < level) {
                for (j = 0; j < 3; j++) {
                    color = ((u32*)polygons)[j + 1];
                    gte_LoadMAC(rOffset, gOffset, bOffset);
                    gte_LoadPackedColor1(color);
                    gte_gpl0_split();
                    gte_strgb(packets + (j * 12 + 4));
                }
            } else {
                for (j = 0; j < 3; j++) {
                    *(u32*)(packets + j * 12 + 4) = ((u32*)polygons)[j + 1];
                }
            }
            packets[7] = code;
        }
        count = (counts >> 16) & 0xFF;
        for (i = 0; i < count; i++, packets += sizeof(POLY_FT4), polygons += sizeof(FieldModelPolyFT4)) {
            indices = *(u32*)polygons;
            code = packets[7];
            if (AVERAGE_LEVEL4(levels, indices) < level) {
                color = *(u32*)(polygons + 4);
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_LoadPackedColor2(color);
                gte_gpl0_split();
                gte_strgb(packets + 4);
            } else {
                *(u32*)(packets + 4) = *(u32*)(polygons + 4);
            }
            packets[7] = code;
        }
        count = counts >> 24;
        for (i = 0; i < count; i++, packets += sizeof(POLY_FT3), polygons += sizeof(FieldModelPolyFT3)) {
            indices = *(u32*)polygons;
            code = packets[7];
            if (AVERAGE_LEVEL3(levels, indices) < level) {
                color = *(u32*)(polygons + 4);
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_LoadPackedColor2(color);
                gte_gpl0_split();
                gte_strgb(packets + 4);
            } else {
                *(u32*)(packets + 4) = *(u32*)(polygons + 4);
            }
            packets[7] = code;
        }
        counts = *(u32*)&part->polyF3Count;
        count = counts & 0xFF;
        for (i = 0; i < count; i++, packets += sizeof(POLY_F3), polygons += sizeof(FieldModelPolyF3)) {
            indices = *(u32*)polygons;
            code = packets[7];
            if (AVERAGE_LEVEL3(levels, indices) < level) {
                color = *(u32*)(polygons + 4);
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_LoadPackedColor2(color);
                gte_gpl0_split();
                gte_strgb(packets + 4);
            } else {
                *(u32*)(packets + 4) = *(u32*)(polygons + 4);
            }
            packets[7] = code;
        }
        count = (counts & 0xFF00) >> 8;
        for (i = 0; i < count; i++, packets += sizeof(POLY_F4), polygons += sizeof(FieldModelPolyF4)) {
            indices = *(u32*)polygons;
            code = packets[7];
            if (AVERAGE_LEVEL4(levels, indices) < level) {
                color = *(u32*)(polygons + 4);
                gte_LoadMAC(rOffset, gOffset, bOffset);
                gte_LoadPackedColor2(color);
                gte_gpl0_split();
                gte_strgb(packets + 4);
            } else {
                *(u32*)(packets + 4) = *(u32*)(polygons + 4);
            }
            packets[7] = code;
        }
        count = (counts >> 16) & 0xFF;
        for (i = 0; i < count; i++, packets += sizeof(POLY_G3), polygons += sizeof(FieldModelPolyG3)) {
            indices = *(u32*)polygons;
            code = packets[7];
            if (flags & 1) {
                for (j = 0; j < 3; j++) {
                    u32 vertex = (indices >> (j * 8)) & 0xFF;
                    color = ((u32*)polygons)[j + 1];
                    if (levels[vertex] < level) {
                        gte_LoadMAC(rOffset, gOffset, bOffset);
                        gte_LoadPackedColor3(color);
                        gte_gpl0_split();
                        gte_strgb(packets + (j * 8 + 4));
                    } else {
                        *(u32*)(packets + j * 8 + 4) = color;
                    }
                }
            } else if (AVERAGE_LEVEL3(levels, indices) < level) {
                for (j = 0; j < 3; j++) {
                    color = ((u32*)polygons)[j + 1];
                    gte_LoadMAC(rOffset, gOffset, bOffset);
                    gte_LoadPackedColor1(color);
                    gte_gpl0_split();
                    gte_strgb(packets + (j * 8 + 4));
                }
            } else {
                for (j = 0; j < 3; j++) {
                    *(u32*)(packets + j * 8 + 4) = ((u32*)polygons)[j + 1];
                }
            }
            packets[7] = code;
        }
        count = counts >> 24;
        for (i = 0; i < count; i++, packets += sizeof(POLY_G4), polygons += sizeof(FieldModelPolyG4)) {
            indices = *(u32*)polygons;
            code = packets[7];
            if (flags & 1) {
                for (j = 0; j < 4; j++) {
                    u32 vertex = (indices >> (j * 8)) & 0xFF;
                    color = ((u32*)polygons)[j + 1];
                    if (levels[vertex] < level) {
                        gte_LoadMAC(rOffset, gOffset, bOffset);
                        gte_LoadPackedColor3(color);
                        gte_gpl0_split();
                        gte_strgb(packets + (j * 8 + 4));
                    } else {
                        *(u32*)(packets + j * 8 + 4) = color;
                    }
                }
            } else if ((average = AVERAGE_LEVEL4(levels, indices)) < level) {
                for (j = 0; j < 4; j++) {
                    color = ((u32*)polygons)[j + 1];
                    gte_LoadMAC(rOffset, gOffset, bOffset);
                    gte_LoadPackedColor1(color);
                    gte_gpl0_split();
                    gte_strgb(packets + (j * 8 + 4));
                }
            } else {
                for (j = 0; j < 4; j++) {
                    *(u32*)(packets + j * 8 + 4) = ((u32*)polygons)[j + 1];
                }
            }
            packets[7] = code;
        }
    } else {
        counts = *(u32*)&part->polyGT4Count;
        count = counts & 0xFF;
        for (i = 0; i < count; i++, packets += sizeof(POLY_GT4), polygons += sizeof(FieldModelPolyGT4)) {
            if (IS_PACKET_LINKED(packets)) {
                indices = *(u32*)polygons;
                code = packets[7];
                if (flags & 1) {
                    for (j = 0; j < 4; j++) {
                        u32 vertex = (indices >> (j * 8)) & 0xFF;
                        color = ((u32*)polygons)[j + 1];
                        if (levels[vertex] < level) {
                            gte_LoadMAC(rOffset, gOffset, bOffset);
                            gte_LoadPackedColor3(color);
                            gte_gpl0_split();
                            gte_strgb(packets + (j * 12 + 4));
                        } else {
                            *(u32*)(packets + j * 12 + 4) = color;
                        }
                    }
                } else if ((average = AVERAGE_LEVEL4(levels, indices)) < level) {
                    for (j = 0; j < 4; j++) {
                        color = ((u32*)polygons)[j + 1];
                        gte_LoadMAC(rOffset, gOffset, bOffset);
                        gte_LoadPackedColor1(color);
                        gte_gpl0_split();
                        gte_strgb(packets + (j * 12 + 4));
                    }
                } else {
                    for (j = 0; j < 4; j++) {
                        *(u32*)(packets + j * 12 + 4) = ((u32*)polygons)[j + 1];
                    }
                }
                packets[7] = code;
            }
        }
        count = (counts & 0xFF00) >> 8;
        for (i = 0; i < count; i++, packets += sizeof(POLY_GT3), polygons += sizeof(FieldModelPolyGT3)) {
            if (IS_PACKET_LINKED(packets)) {
                indices = *(u32*)polygons;
                code = packets[7];
                if (flags & 1) {
                    for (j = 0; j < 3; j++) {
                        u32 vertex = (indices >> (j * 8)) & 0xFF;
                        color = ((u32*)polygons)[j + 1];
                        if (levels[vertex] < level) {
                            gte_LoadMAC(rOffset, gOffset, bOffset);
                            gte_LoadPackedColor3(color);
                            gte_gpl0_split();
                            gte_strgb(packets + (j * 12 + 4));
                        } else {
                            *(u32*)(packets + j * 12 + 4) = color;
                        }
                    }
                } else if (AVERAGE_LEVEL3(levels, indices) < level) {
                    for (j = 0; j < 3; j++) {
                        gte_LoadMAC(rOffset, gOffset, bOffset);
                        color = ((u32*)polygons)[j + 1];
                        gte_LoadPackedColor1(color);
                        gte_gpl0_split();
                        gte_strgb(packets + (j * 12 + 4));
                    }
                } else {
                    for (j = 0; j < 3; j++) {
                        *(u32*)(packets + j * 12 + 4) = ((u32*)polygons)[j + 1];
                    }
                }
                packets[7] = code;
            }
        }
        count = (counts >> 16) & 0xFF;
        for (i = 0; i < count; i++, packets += sizeof(POLY_FT4), polygons += sizeof(FieldModelPolyFT4)) {
            if (IS_PACKET_LINKED(packets)) {
                indices = *(u32*)polygons;
                code = packets[7];
                if (AVERAGE_LEVEL4(levels, indices) < level) {
                    color = *(u32*)(polygons + 4);
                    gte_LoadMAC(rOffset, gOffset, bOffset);
                    gte_LoadPackedColor2(color);
                    gte_gpl0_split();
                    gte_strgb(packets + 4);
                } else {
                    *(u32*)(packets + 4) = *(u32*)(polygons + 4);
                }
                packets[7] = code;
            }
        }
        count = counts >> 24;
        for (i = 0; i < count; i++, packets += sizeof(POLY_FT3), polygons += sizeof(FieldModelPolyFT3)) {
            if (IS_PACKET_LINKED(packets)) {
                indices = *(u32*)polygons;
                code = packets[7];
                if (AVERAGE_LEVEL3(levels, indices) < level) {
                    color = *(u32*)(polygons + 4);
                    gte_LoadMAC(rOffset, gOffset, bOffset);
                    gte_LoadPackedColor2(color);
                    gte_gpl0_split();
                    gte_strgb(packets + 4);
                } else {
                    *(u32*)(packets + 4) = *(u32*)(polygons + 4);
                }
                packets[7] = code;
            }
        }
        counts = *(u32*)&part->polyF3Count;
        count = counts & 0xFF;
        for (i = 0; i < count; i++, packets += sizeof(POLY_F3), polygons += sizeof(FieldModelPolyF3)) {
            if (IS_PACKET_LINKED(packets)) {
                indices = *(u32*)polygons;
                code = packets[7];
                if (AVERAGE_LEVEL3(levels, indices) < level) {
                    color = *(u32*)(polygons + 4);
                    gte_LoadMAC(rOffset, gOffset, bOffset);
                    gte_LoadPackedColor2(color);
                    gte_gpl0_split();
                    gte_strgb(packets + 4);
                } else {
                    *(u32*)(packets + 4) = *(u32*)(polygons + 4);
                }
                packets[7] = code;
            }
        }
        count = (counts & 0xFF00) >> 8;
        for (i = 0; i < count; i++, packets += sizeof(POLY_F4), polygons += sizeof(FieldModelPolyF4)) {
            if (IS_PACKET_LINKED(packets)) {
                indices = *(u32*)polygons;
                code = packets[7];
                if (AVERAGE_LEVEL4(levels, indices) < level) {
                    color = *(u32*)(polygons + 4);
                    gte_LoadMAC(rOffset, gOffset, bOffset);
                    gte_LoadPackedColor2(color);
                    gte_gpl0_split();
                    gte_strgb(packets + 4);
                } else {
                    *(u32*)(packets + 4) = *(u32*)(polygons + 4);
                }
                packets[7] = code;
            }
        }
        count = (counts >> 16) & 0xFF;
        for (i = 0; i < count; i++, packets += sizeof(POLY_G3), polygons += sizeof(FieldModelPolyG3)) {
            if (IS_PACKET_LINKED(packets)) {
                indices = *(u32*)polygons;
                code = packets[7];
                if (flags & 1) {
                    // Pinned to match, here and for the quads below
                    register u8* output __asm__("$9");
                    u8* source;

                    j = 0;
                    output = packets;
                    source = polygons;
                    FETCH_FIRST_COLOR(color, source);
                    for (; (s32)j < 3; indices >>= 8) {
                        source += 4;
                        if (levels[indices & 0xFF] < level) {
                            gte_LoadMAC(rOffset, gOffset, bOffset);
                            gte_LoadPackedColor1(color);
                            j++;
                            gte_gpl0_nop1();
                            FETCH_COLOR(color, source);
                            gte_stRGB2(output, 4);
                            output += 8;
                        } else {
                            *(u32*)(output + 4) = color;
                            output += 8;
                            j++;
                            FETCH_COLOR(color, source);
                        }
                    }
                } else {
                    s32 vertex;
                    u8* output;
                    u8* source;
                    s32 sum;

                    sum = AVERAGE_LEVEL3(levels, indices);
                    __asm__ volatile(""); // keeps the two pointers after the sum
                    output = packets + 4;
                    source = polygons;
                    vertex = 0;
                    average = sum;
                    if (average < level) {
                        FETCH_FIRST_COLOR(color, source);
                        while (vertex < 3) {
                            gte_LoadMAC(rOffset, gOffset, bOffset);
                            gte_LoadPackedColor1(color);
                            vertex++;
                            source += 4;
                            gte_gpl0_nonop();
                            FETCH_COLOR(color, source);
                            gte_strgb(output);
                            output += 8;
                        }
                    } else {
                        for (; vertex < 3; source += 4, vertex++) {
                            *(u32*)(packets + vertex * 8 + 4) = *(u32*)(source + 4);
                        }
                    }
                }
                packets[7] = code;
            }
        }
        count = counts >> 24;
        for (i = 0; i < count; i++, packets += sizeof(POLY_G4), polygons += sizeof(FieldModelPolyG4)) {
            if (IS_PACKET_LINKED(packets)) {
                indices = *(u32*)polygons;
                code = packets[7];
                if (flags & 1) {
                    register u8* output __asm__("$9");
                    u8* source;

                    j = 0;
                    output = packets;
                    source = polygons;
                    FETCH_FIRST_COLOR(color, source);
                    for (; (s32)j < 4; indices >>= 8) {
                        if (levels[indices & 0xFF] < level) {
                            gte_LoadMAC(rOffset, gOffset, bOffset);
                            gte_LoadPackedColor1(color);
                            j++;
                            source += 4;
                            gte_gpl0_nonop();
                            FETCH_COLOR(color, source);
                            gte_stRGB2(output, 4);
                            output += 8;
                        } else {
                            *(u32*)(output + 4) = color;
                            output += 8;
                            source += 4;
                            j++;
                            FETCH_COLOR(color, source);
                        }
                    }
                } else {
                    s32 j;

                    if ((average = AVERAGE_LEVEL4(levels, indices)) < level) {
                        for (j = 0; j < 4; j++) {
                            color = ((u32*)polygons)[j + 1];
                            gte_LoadMAC(rOffset, gOffset, bOffset);
                            gte_LoadPackedColor1(color);
                            gte_gpl0_split();
                            gte_strgb(packets + (j * 8 + 4));
                        }
                    } else {
                        for (j = 0; j < 4; j++) {
                            *(u32*)(packets + j * 8 + 4) = ((u32*)polygons)[j + 1];
                        }
                    }
                }
                packets[7] = code;
            }
        }
    }
}

static s32 KawaiFadeModelColor(FieldModel* model, u8* params) {
    u8* colorParams;
    FieldKawaiColorFade* fade;
    s32 finished;

    fade = (FieldKawaiColorFade*)kawai_work.data[params[1]];
    switch (params[0]) {
    case 0:
        fade->r = KAWAI_READ_S16(params, 2);
        fade->g = KAWAI_READ_S16(params, 4);
        fade->b = KAWAI_READ_S16(params, 6);
        fade->targetR = KAWAI_READ_S16(params, 8);
        fade->targetG = KAWAI_READ_S16(params, 10);
        fade->targetB = KAWAI_READ_S16(params, 12);
        fade->stepR = KAWAI_READ_S16(params, 14);
        fade->stepG = KAWAI_READ_S16(params, 16);
        fade->stepB = KAWAI_READ_S16(params, 18);
        fade->flags = params[20];
        fade->finished = 0;
        return 1;
    case 1:
        finished = 0;
        colorParams = kawai_work.params;
        KAWAI_WRITE_S16(colorParams, 0, fade->r);
        KAWAI_WRITE_S16(colorParams, 2, fade->g);
        KAWAI_WRITE_S16(colorParams, 4, fade->b);
        colorParams[6] = fade->flags;
        KawaiSetColorToModelPkts(model, colorParams);
        if (!fade->finished) {
            fade->r += fade->stepR;
            if ((fade->stepR >= 0 && fade->r >= fade->targetR) || (fade->stepR < 0 && fade->r <= fade->targetR)) {
                finished |= 1;
                fade->r = fade->targetR;
            }
            fade->g += fade->stepG;
            if ((fade->stepG >= 0 && fade->g >= fade->targetG) || (fade->stepG < 0 && fade->g <= fade->targetG)) {
                finished |= 2;
                fade->g = fade->targetG;
            }
            fade->b += fade->stepB;
            if ((fade->stepB >= 0 && fade->b >= fade->targetB) || (fade->stepB < 0 && fade->b <= fade->targetB)) {
                finished |= 4;
                fade->b = fade->targetB;
            }
            if (finished == 7) {
                fade->finished++;
            }
            return 0;
        }
        break;
    }
    return 1;
}

static s32 KawaiSetCustomLighting(FieldModel* model, u8* params) {
    u8* lightParams;
    FieldKawaiLighting* lighting = (FieldKawaiLighting*)kawai_work.data[params[1]];

    switch (params[0]) {
    case 0:
        lighting->ambient[0] = params[2];
        lighting->ambient[1] = params[3];
        lighting->ambient[2] = params[4];
        lighting->lightColors[0][0] = params[5];
        lighting->lightColors[0][1] = params[6];
        lighting->lightColors[0][2] = params[7];
        lighting->lightColors[1][0] = params[8];
        lighting->lightColors[1][1] = params[9];
        lighting->lightColors[1][2] = params[10];
        lighting->lightColors[2][0] = params[11];
        lighting->lightColors[2][1] = params[12];
        lighting->lightColors[2][2] = params[13];
        lighting->lightMatrix[0][0] = KAWAI_READ_S16(params, 14);
        lighting->lightMatrix[0][1] = KAWAI_READ_S16(params, 16);
        lighting->lightMatrix[0][2] = KAWAI_READ_S16(params, 18);
        lighting->lightMatrix[1][0] = KAWAI_READ_S16(params, 20);
        lighting->lightMatrix[1][1] = KAWAI_READ_S16(params, 22);
        lighting->lightMatrix[1][2] = KAWAI_READ_S16(params, 24);
        lighting->lightMatrix[2][0] = KAWAI_READ_S16(params, 26);
        lighting->lightMatrix[2][1] = KAWAI_READ_S16(params, 28);
        lighting->lightMatrix[2][2] = KAWAI_READ_S16(params, 30);
        return 1;
    case 1:
        lightParams = kawai_work.params;
        lightParams[0] = lighting->ambient[0];
        lightParams[1] = lighting->ambient[1];
        lightParams[2] = lighting->ambient[2];
        lightParams[3] = lighting->lightColors[0][0];
        lightParams[4] = lighting->lightColors[0][1];
        lightParams[5] = lighting->lightColors[0][2];
        lightParams[6] = lighting->lightColors[1][0];
        lightParams[7] = lighting->lightColors[1][1];
        lightParams[8] = lighting->lightColors[1][2];
        lightParams[9] = lighting->lightColors[2][0];
        lightParams[10] = lighting->lightColors[2][1];
        lightParams[11] = lighting->lightColors[2][2];
        KAWAI_WRITE_S16(lightParams, 12, lighting->lightMatrix[0][0]);
        KAWAI_WRITE_S16(lightParams, 14, lighting->lightMatrix[0][1]);
        KAWAI_WRITE_S16(lightParams, 16, lighting->lightMatrix[0][2]);
        KAWAI_WRITE_S16(lightParams, 18, lighting->lightMatrix[1][0]);
        KAWAI_WRITE_S16(lightParams, 20, lighting->lightMatrix[1][1]);
        KAWAI_WRITE_S16(lightParams, 22, lighting->lightMatrix[1][2]);
        KAWAI_WRITE_S16(lightParams, 24, lighting->lightMatrix[2][0]);
        KAWAI_WRITE_S16(lightParams, 26, lighting->lightMatrix[2][1]);
        KAWAI_WRITE_S16(lightParams, 28, lighting->lightMatrix[2][2]);
        KawaiSetCustomLightToModelPkts(model, lightParams);
        break;
    }
    return 0;
}

static s32 KawaiColorFadeBelowLvl(FieldModel* model, u8* params) {
    u8* colorParams;
    s32 finished;
    FieldKawaiColorFadeBelowLvl* fade = (FieldKawaiColorFadeBelowLvl*)kawai_work.data[params[1]];

    switch (params[0]) {
    case 0:
        fade->r = KAWAI_READ_S16(params, 2);
        fade->g = KAWAI_READ_S16(params, 4);
        fade->b = KAWAI_READ_S16(params, 6);
        fade->level = KAWAI_READ_S16(params, 8);
        fade->targetR = KAWAI_READ_S16(params, 10);
        fade->targetG = KAWAI_READ_S16(params, 12);
        fade->targetB = KAWAI_READ_S16(params, 14);
        fade->targetLevel = KAWAI_READ_S16(params, 16);
        fade->stepR = KAWAI_READ_S16(params, 18);
        fade->stepG = KAWAI_READ_S16(params, 20);
        fade->stepB = KAWAI_READ_S16(params, 22);
        fade->stepLevel = KAWAI_READ_S16(params, 24);
        fade->flags = params[26];
        fade->finished = 0;
        return 1;
    case 1:
        finished = 0;
        colorParams = kawai_work.params;
        KAWAI_WRITE_S16(colorParams, 0, fade->r);
        KAWAI_WRITE_S16(colorParams, 2, fade->g);
        KAWAI_WRITE_S16(colorParams, 4, fade->b);
        KAWAI_WRITE_S16(colorParams, 6, fade->level);
        colorParams[8] = fade->flags;
        KawaiSetColorToPktsBelowLvl(model, colorParams);
        if (!fade->finished) {
            fade->r += fade->stepR;
            if ((fade->stepR >= 0 && fade->r >= fade->targetR) || (fade->stepR < 0 && fade->r <= fade->targetR)) {
                finished |= 1;
                fade->r = fade->targetR;
            }
            fade->g += fade->stepG;
            if ((fade->stepG >= 0 && fade->g >= fade->targetG) || (fade->stepG < 0 && fade->g <= fade->targetG)) {
                finished |= 2;
                fade->g = fade->targetG;
            }
            fade->b += fade->stepB;
            if ((fade->stepB >= 0 && fade->b >= fade->targetB) || (fade->stepB < 0 && fade->b <= fade->targetB)) {
                finished |= 4;
                fade->b = fade->targetB;
            }
            fade->level += fade->stepLevel;
            if ((fade->stepLevel >= 0 && fade->level >= fade->targetLevel) ||
                (fade->stepLevel < 0 && fade->level <= fade->targetLevel)) {
                finished |= 8;
                fade->level = fade->targetLevel;
            }
            if (finished == 0xF) {
                fade->finished++;
            }
            return 0;
        }
        break;
    }
    return 1;
}

static s32 KawaiSetLightingToModelPkts(FieldModel* model, u8* params) {
    u32 i;
    s16 light[4];
    MATRIX* color;
    MATRIX* partMatrices = model->partMatrices;
    FieldModelPart* parts = (FieldModelPart*)(model->modelData + model->partsOffset);

    gte_SetBackColor(KAWAI_READ_S16(params, 14), KAWAI_READ_S16(params, 16), KAWAI_READ_S16(params, 18));
    color = (MATRIX*)getScratchAddr(128);
    color->m[0][0] = KAWAI_READ_S16(params, 8) << 4;
    color->m[1][0] = KAWAI_READ_S16(params, 10) << 4;
    color->m[2][0] = KAWAI_READ_S16(params, 12) << 4;
    color->m[0][1] = 0;
    color->m[1][1] = 0;
    color->m[2][1] = 0;
    color->m[0][2] = 0;
    color->m[1][2] = 0;
    color->m[2][2] = 0;
    gte_SetColorMatrix(color);
    color->m[1][0] = 0;
    color->m[1][1] = 0;
    color->m[1][2] = 0;
    color->m[2][0] = 0;
    color->m[2][1] = 0;
    color->m[2][2] = 0;
    gte_SetLightMatrix(color);
    light[0] = KAWAI_READ_S16(params, 0);
    light[1] = KAWAI_READ_S16(params, 2);
    light[2] = KAWAI_READ_S16(params, 4);
    light[3] = KAWAI_READ_S16(params, 6);
    for (i = 0; i < model->partCount; i++) {
        if (parts[i].flags) {
            gte_SetRotMatrix(&partMatrices[parts[i].boneIndex]);
            gte_SetTransMatrix(&partMatrices[parts[i].boneIndex]);
            KawaiSetLightingToPartPkts(&parts[i], light);
        }
    }
    return 1;
}

static void KawaiSetLightingToPartPkts(FieldModelPart* part, s16* light) {
    MATRIX* matrix;
    VECTOR* transformed;
    SVECTOR* lightVectors;
    SVECTOR* vertices;
    SVECTOR* vector;
    SVECTOR* normalTable;
    u8* packets;
    u8* polygons;
    u32 counts, count, i, j;
    s16 lightX, lightY, lightZ;
    s32 dx, dy, dz, distance, attenuation;

    lightVectors = (SVECTOR*)getScratchAddr(16);
    matrix = (MATRIX*)getScratchAddr(8);
    transformed = (VECTOR*)getScratchAddr(0);
    vector = (SVECTOR*)getScratchAddr(0);
    normalTable = normal_table;
    vertices = (SVECTOR*)(part->data + 4);
    count = part->vertexCount;
    light[3]++;
    lightX = light[0];
    lightY = light[1];
    lightZ = light[2];
    for (i = 0; i < count; i++) {
        gte_ldv0(&vertices[i]);
        gte_rt();
        gte_stlvnl(transformed);
        dx = lightX - transformed->vx;
        dy = lightY - transformed->vy;
        dz = lightZ - transformed->vz;
        distance = SquareRoot0(dx * dx + dy * dy + dz * dz) + 2;
        setVector(&lightVectors[i], (dx << 12) / distance, (dy << 12) / distance, (dz << 12) / distance);
        attenuation = light[3] - distance;
        if (attenuation < 0) {
            attenuation = 0;
        }
        lightVectors[i].pad = (attenuation << 12) / light[3]; // Pad stores attenuation.
    }

    gte_ReadRotMatrix(matrix);
    TransposeMatrix(matrix, (MATRIX*)getScratchAddr(0));
    gte_SetRotMatrix((MATRIX*)getScratchAddr(0));
    gte_SetTransMatrix((MATRIX*)getScratchAddr(0));
    packets = part->packets;
    polygons = part->data + part->polygonsOffset;
    if (g_FieldPrimitiveBufferIndex) {
        packets += part->packetBufferSize;
    }
    counts = *(u32*)&part->polyGT4Count;
    count = counts & 0xFF;
    for (i = 0; i < count; i++, packets += sizeof(POLY_GT4), polygons += sizeof(FieldModelPolyGT4)) {
        POLY_GT4* poly = (POLY_GT4*)packets;
        if (poly->tag) {
            FieldModelPolyGT4* source = (FieldModelPolyGT4*)polygons;
            u8 code = getcode(poly);
            u8* output;
            for (j = 0, output = &poly->r0; j < 4; output += 12, j++) {
                SVECTOR* lightVector = &lightVectors[source->vertexIndices[j]];
                setVector(vector, (lightVector->vx * lightVector->pad) >> 12,
                          (lightVector->vy * lightVector->pad) >> 12, (lightVector->vz * lightVector->pad) >> 12);
                gte_ldv0(vector);
                gte_rtv0();
                gte_stsv(vector);
                gte_ldsvllrow0(vector);
                gte_NormalColorCol(&normalTable[source->colors[j].normalIndex], &source->colors[j], output);
            }
            setcode(poly, code);
        }
    }
    count = (counts & 0xFF00) >> 8;
    for (i = 0; i < count; i++, packets += sizeof(POLY_GT3), polygons += sizeof(FieldModelPolyGT3)) {
        POLY_GT3* poly = (POLY_GT3*)packets;
        if (poly->tag) {
            FieldModelPolyGT3* source = (FieldModelPolyGT3*)polygons;
            u8 code = getcode(poly);
            u8* output;
            for (j = 0, output = &poly->r0; j < 3; output += 12, j++) {
                SVECTOR* lightVector = &lightVectors[source->vertexIndices[j]];
                setVector(vector, (lightVector->vx * lightVector->pad) >> 12,
                          (lightVector->vy * lightVector->pad) >> 12, (lightVector->vz * lightVector->pad) >> 12);
                gte_ldv0(vector);
                gte_rtv0();
                gte_stsv(vector);
                gte_ldsvllrow0(vector);
                gte_NormalColorCol(&normalTable[source->colors[j].normalIndex], &source->colors[j], output);
            }
            setcode(poly, code);
        }
    }
    count = (counts >> 16) & 0xFF;
    for (i = 0; i < count; i++, packets += sizeof(POLY_FT4), polygons += sizeof(FieldModelPolyFT4)) {
        POLY_FT4* poly = (POLY_FT4*)packets;
        if (poly->tag) {
            FieldModelPolyFT4* source = (FieldModelPolyFT4*)polygons;
            u8 code = getcode(poly);
            u8* output = &poly->r0;
            SVECTOR* lightVector = &lightVectors[source->vertexIndices[0]];
            setVector(vector, (lightVector->vx * lightVector->pad) >> 12, (lightVector->vy * lightVector->pad) >> 12,
                      (lightVector->vz * lightVector->pad) >> 12);
            gte_ldv0(vector);
            gte_rtv0();
            gte_stsv(vector);
            gte_ldsvllrow0(vector);
            gte_NormalColorCol(&normalTable[source->color.normalIndex], &source->color, output);
            setcode(poly, code);
        }
    }
    count = counts >> 24;
    for (i = 0; i < count; i++, packets += sizeof(POLY_FT3), polygons += sizeof(FieldModelPolyFT3)) {
        POLY_FT3* poly = (POLY_FT3*)packets;
        if (poly->tag) {
            FieldModelPolyFT3* source = (FieldModelPolyFT3*)polygons;
            u8 code = getcode(poly);
            u8* output = &poly->r0;
            SVECTOR* lightVector = &lightVectors[source->vertexIndices[0]];
            setVector(vector, (lightVector->vx * lightVector->pad) >> 12, (lightVector->vy * lightVector->pad) >> 12,
                      (lightVector->vz * lightVector->pad) >> 12);
            gte_ldv0(vector);
            gte_rtv0();
            gte_stsv(vector);
            gte_ldsvllrow0(vector);
            gte_NormalColorCol(&normalTable[source->color.normalIndex], &source->color, output);
            setcode(poly, code);
        }
    }
    counts = *(u32*)&part->polyF3Count;
    count = counts & 0xFF;
    for (i = 0; i < count; i++, packets += sizeof(POLY_F3), polygons += sizeof(FieldModelPolyF3)) {
        POLY_F3* poly = (POLY_F3*)packets;
        if (poly->tag) {
            FieldModelPolyF3* source = (FieldModelPolyF3*)polygons;
            u8 code = getcode(poly);
            u8* output = &poly->r0;
            SVECTOR* lightVector = &lightVectors[source->vertexIndices[0]];
            setVector(vector, (lightVector->vx * lightVector->pad) >> 12, (lightVector->vy * lightVector->pad) >> 12,
                      (lightVector->vz * lightVector->pad) >> 12);
            gte_ldv0(vector);
            gte_rtv0();
            gte_stsv(vector);
            gte_ldsvllrow0(vector);
            gte_NormalColorCol(&normalTable[source->color.normalIndex], &source->color, output);
            setcode(poly, code);
        }
    }
    count = (counts & 0xFF00) >> 8;
    for (i = 0; i < count; i++, packets += sizeof(POLY_F4), polygons += sizeof(FieldModelPolyF4)) {
        POLY_F4* poly = (POLY_F4*)packets;
        if (poly->tag) {
            FieldModelPolyF4* source = (FieldModelPolyF4*)polygons;
            u8 code = getcode(poly);
            u8* output = &poly->r0;
            SVECTOR* lightVector = &lightVectors[source->vertexIndices[0]];
            setVector(vector, (lightVector->vx * lightVector->pad) >> 12, (lightVector->vy * lightVector->pad) >> 12,
                      (lightVector->vz * lightVector->pad) >> 12);
            gte_ldv0(vector);
            gte_rtv0();
            gte_stsv(vector);
            gte_ldsvllrow0(vector);
            gte_NormalColorCol(&normalTable[source->color.normalIndex], &source->color, output);
            setcode(poly, code);
        }
    }
    count = (counts >> 16) & 0xFF;
    for (i = 0; i < count; i++, packets += sizeof(POLY_G3), polygons += sizeof(FieldModelPolyG3)) {
        POLY_G3* poly = (POLY_G3*)packets;
        if (poly->tag) {
            FieldModelPolyG3* source = (FieldModelPolyG3*)polygons;
            u8 code = getcode(poly);
            u8* output;
            for (j = 0, output = &poly->r0; j < 3; output += 8, j++) {
                SVECTOR* lightVector = &lightVectors[source->vertexIndices[j]];
                setVector(vector, (lightVector->vx * lightVector->pad) >> 12,
                          (lightVector->vy * lightVector->pad) >> 12, (lightVector->vz * lightVector->pad) >> 12);
                gte_ldv0(vector);
                gte_rtv0();
                gte_stsv(vector);
                gte_ldsvllrow0(vector);
                gte_NormalColorCol(&normalTable[source->colors[j].normalIndex], &source->colors[j], output);
            }
            setcode(poly, code);
        }
    }
    count = counts >> 24;
    for (i = 0; i < count; i++, packets += sizeof(POLY_G4), polygons += sizeof(FieldModelPolyG4)) {
        POLY_G4* poly = (POLY_G4*)packets;
        if (poly->tag) {
            FieldModelPolyG4* source = (FieldModelPolyG4*)polygons;
            u8 code = getcode(poly);
            u8* output;
            for (j = 0, output = &poly->r0; j < 4; output += 8, j++) {
                SVECTOR* lightVector = &lightVectors[source->vertexIndices[j]];
                setVector(vector, (lightVector->vx * lightVector->pad) >> 12,
                          (lightVector->vy * lightVector->pad) >> 12, (lightVector->vz * lightVector->pad) >> 12);
                gte_ldv0(vector);
                gte_rtv0();
                gte_stsv(vector);
                gte_ldsvllrow0(vector);
                gte_NormalColorCol(&normalTable[source->colors[j].normalIndex], &source->colors[j], output);
            }
            setcode(poly, code);
        }
    }
}

static s32 KawaiSetSplashToPktsBelowLvl(FieldModel* model, u8* params) {
    s32 slot = params[1];
    FieldKawaiSplash* splash = (FieldKawaiSplash*)kawai_work.data[slot];

    switch (params[0]) {
    case 0:
        splash->level = KAWAI_READ_S16(params, 2);
        splash->r = KAWAI_READ_S16(params, 4);
        splash->g = KAWAI_READ_S16(params, 6);
        splash->b = KAWAI_READ_S16(params, 8);
        splash->frame = 0;
        splash->timer = 0;
        splash->flags = params[10];
        KawaiInitSplashPkts(model, slot);
        break;
    case 1: {
        FieldRenderData* renderData = g_FieldCurrentRenderData;
        u8* colorParams = kawai_work.params;

        KAWAI_WRITE_S16(colorParams, 0, splash->r);
        KAWAI_WRITE_S16(colorParams, 2, splash->g);
        KAWAI_WRITE_S16(colorParams, 4, splash->b);
        KAWAI_WRITE_S16(colorParams, 6, splash->level);
        colorParams[8] = splash->flags;
        KawaiSetColorToPktsBelowLvl(model, colorParams);
        if (g_FieldEntity[slot].activeAnimId) { // no splashes while standing
            MATRIX m;
            SVECTOR v;
            DVECTOR xy;
            s32 i, last;
            FieldModelBone* bones;
            FieldSplashEntry* entries;
            s32 buffer;

            last = model->boneCount;
            bones = (FieldModelBone*)model->modelData;
            m.m[0][0] = m.m[1][1] = m.m[2][2] = 4096;
            buffer = g_FieldPrimitiveBufferIndex;
            entries = &g_FieldKawaiSplashEntries[slot * FIELD_SPLASH_SLOTS];
            m.t[0] = m.t[1] = m.t[2] = 0;
            m.m[0][1] = m.m[0][2] = m.m[1][0] = m.m[1][2] = m.m[2][0] = m.m[2][1] = 0;
            for (i = 1; i < last; i++) {
                FieldSplashEntry* entry = &entries[i];
                if (bones[i].hasPart) {
                    SVECTOR* base;
                    SVECTOR* tip;
                    s32* otz;
                    s32 ratio;

                    gte_SetRotMatrix(&model->partMatrices[i]);
                    gte_SetTransMatrix(&model->partMatrices[i]);
                    base = (SVECTOR*)getScratchAddr(128);
                    tip = (SVECTOR*)getScratchAddr(130);
                    otz = (s32*)getScratchAddr(132);
                    v.vx = 0;
                    v.vy = 0;
                    v.vz = 0;
                    gte_ldv0(&v);
                    gte_rtps();
                    gte_stsv(base);
                    gte_stsz(&otz[0]);
                    v.vx = 0;
                    v.vy = 0;
                    v.vz = ~entry->effectScale;
                    gte_ldv0(&v);
                    gte_rtps();
                    gte_stsv(tip);
                    gte_stsz(&otz[1]);
                    // The bone goes through the water: the splash is where it crosses the surface.
                    if (tip->vz != base->vz &&
                        (u32)(ratio = ((splash->level - base->vz) << 12) / (tip->vz - base->vz)) < 4608) {
                        s16 size;

                        entry->flags = 1;
                        entry->position.vz = splash->level;
                        entry->position.vx = ((ratio * (tip->vx - base->vx)) >> 12) + base->vx;
                        entry->position.vy = ((ratio * (tip->vy - base->vy)) >> 12) + base->vy;
                        gte_SetRotMatrix(model->partMatrices);
                        gte_SetTransMatrix(model->partMatrices);
                        v.vx = entry->position.vx;
                        v.vy = entry->position.vy;
                        v.vz = entry->position.vz;
                        gte_ldv0(&v);
                        gte_rtps();
                        gte_stsxy(&xy);
                        gte_stsz(&otz[2]);
                        size = -(otz[2] * 20 / 2048);
                        size += 40;
                        if (size < 8) {
                            size = 8;
                        }
                        (buffer + entry->poly)->x0 = xy.vx - size / 2;
                        entry->poly[buffer].y0 = xy.vy - size / 2;
                        entry->poly[buffer].x1 = xy.vx - size / 2 + size;
                        entry->poly[buffer].y1 = xy.vy - size / 2;
                        entry->poly[buffer].x2 = xy.vx - size / 2;
                        entry->poly[buffer].y2 = xy.vy - size / 2 + size;
                        entry->poly[buffer].x3 = xy.vx - size / 2 + size;
                        entry->poly[buffer].y3 = xy.vy - size / 2 + size;
                        entry->poly[buffer].u0 = splash->frame * 32;
                        entry->poly[buffer].v0 = 144;
                        entry->poly[buffer].u1 = splash->frame * 32 + 32;
                        entry->poly[buffer].v1 = 144;
                        entry->poly[buffer].u2 = splash->frame * 32;
                        entry->poly[buffer].v2 = 176;
                        entry->poly[buffer].u3 = splash->frame * 32 + 32;
                        entry->poly[buffer].v3 = 176;
                    } else {
                        entry->flags = 0;
                    }
                    {
                        s32 depth, scale;

                        depth = (otz[0] + otz[1]) >> 1;
                        scale = entry->effectScale;
                        depth -= scale;
                        if (depth > 0) {
                            ratio *= scale; // nothing uses it afterwards
                        }
                        // The comparison binds first: the depth becomes 0 instead of a bit nearer.
                        if ((otz[2] -= scale / 8 < 0)) {
                            otz[2] = 0;
                        }
                    }
                    if (entry->flags == 1) {
                        addPrim(&renderData->ot[otz[2]], &entry->poly[buffer]);
                    }
                }
            }
        }
        break;
    }
    }
    if (++splash->timer >= 3) {
        splash->timer = 0;
        if (++splash->frame >= 4) {
            splash->frame = 0;
        }
    }
    return 0;
}

static void KawaiInitSplashPkts(FieldModel* model, s32 slot) {
    FieldSplashEntry* entries;
    FieldModelBone* bones;
    u16 clut, tpage;
    s32 i, last;

    entries = (FieldSplashEntry*)g_FieldKawaiSplashEntries + slot * FIELD_SPLASH_SLOTS;
    clut = getClut(704, 432);
    tpage = getTPage(1, 0, 704, 256);
    bones = (FieldModelBone*)model->modelData;
    last = FIELD_SPLASH_SLOTS + 1;
    for (i = 1; i < last; i++) {
        FieldSplashEntry* entry = &entries[i];
        setPolyFT4(&entry->poly[0]);
        setPolyFT4(&entry->poly[1]);
        entry->poly[1].b0 = 128;
        entry->poly[0].b0 = 128;
        entry->poly[1].g0 = 128;
        entry->poly[0].g0 = 128;
        entry->poly[1].r0 = 128;
        entry->poly[0].r0 = 128;
        entry->poly[1].clut = clut;
        entry->poly[0].clut = clut;
        entry->poly[1].tpage = tpage;
        entry->poly[0].tpage = tpage;
        setVector(&entry->position, 0, 0, 0);
        setSemiTrans(&entry->poly[0], 1);
        setSemiTrans(&entry->poly[1], 1);
        entry->effectScale = -bones[i].length;
        entry->flags = 0;
    }
}

static s32 KawaiSetPartAttribute(FieldModel* model, u8* params) {
    s32 count = params[0];
    s32 i;
    s32 partId;
    FieldModelPart* parts;

    if (count > 0) {
        parts = (FieldModelPart*)(model->modelData + model->partsOffset);
        for (i = 0; i < count; i++) {
            partId = params[i * 2 + 1];
            if (partId < model->partCount) {
                parts[partId].flags = params[i * 2 + 2];
            }
        }
    }
    return 1;
}

#endif
#if !defined(KAWAI_PART) || KAWAI_PART == KAWAI_PART_MODEL
static s32 KawaiApplyBoneTransform(FieldModel* model, u8* params) {
    KawaiClipPlane* plane;
    MATRIX* partMatrices;

    plane = (KawaiClipPlane*)kawai_work.data[params[1]];
    switch (params[0]) {
    case 0: {
        u32 i;
        FieldModelPart* parts;
        SVECTOR* normal = (SVECTOR*)getScratchAddr(128);
        SVECTOR* unit = (SVECTOR*)getScratchAddr(130);
        SVECTOR* anchor = (SVECTOR*)getScratchAddr(132);
        SVECTOR* reference = (SVECTOR*)getScratchAddr(134);
        SVECTOR* axis = (SVECTOR*)getScratchAddr(136);
        SVECTOR* unitAxis = (SVECTOR*)getScratchAddr(138);
        s16 cosine;
        s16 sine;
        s32 xx, yy, zz, xy, xz, yz, xs, ys, zs;
        s32 complement;

        plane->normal[0] = KAWAI_READ_S16(params, 2);
        plane->normal[1] = KAWAI_READ_S16(params, 4);
        plane->normal[2] = KAWAI_READ_S16(params, 6);
        plane->distance = KAWAI_READ_S16(params, 8);
        setVector(normal, plane->normal[0], plane->normal[1], plane->normal[2]);
        normal->pad = 0;
        VectorNormalSS(normal, unit);
        plane->unitNormal[0] = unit->vx;
        plane->unitNormal[1] = unit->vy;
        plane->unitNormal[2] = unit->vz;
        if (unit->vz) {
            anchor->vy = 0;
            anchor->vx = 0;
            anchor->vz = (plane->distance << 12) / unit->vz;
        } else if (unit->vy) {
            anchor->vz = 0;
            anchor->vx = 0;
            anchor->vy = (plane->distance << 12) / unit->vy;
        } else if (unit->vx) {
            anchor->vz = 0;
            anchor->vy = 0;
            anchor->vx = (plane->distance << 12) / unit->vx;
        } else {
            return 1;
        }
        plane->anchor[0] = anchor->vx;
        plane->anchor[1] = anchor->vy;
        plane->anchor[2] = anchor->vz;
        setVector(reference, 0, 0, 4096);
        cosine = (unit->vx * reference->vx + unit->vy * reference->vy + unit->vz * reference->vz) / 4096;
        setVector(axis, (unit->vy * reference->vz - reference->vy * unit->vz) / 4096,
                  (reference->vx * unit->vz - unit->vx * reference->vz) / 4096,
                  (unit->vx * reference->vy - reference->vx * unit->vy) / 4096);
        sine = SquareRoot0(axis->vx * axis->vx + axis->vy * axis->vy + axis->vz * axis->vz);
        VectorNormalSS(axis, unitAxis);
        if (!unitAxis->vx && !unitAxis->vy && !unitAxis->vz) {
            plane->rotation[0][0] = 4096;
            plane->rotation[0][1] = 0;
            plane->rotation[0][2] = 0;
            plane->rotation[1][0] = 0;
            plane->rotation[1][1] = 4096;
            plane->rotation[1][2] = 0;
            plane->rotation[2][0] = 0;
            plane->rotation[2][1] = 0;
            plane->rotation[2][2] = 4096;
        } else {
            xx = unitAxis->vx * unitAxis->vx;
            yy = unitAxis->vy * unitAxis->vy;
            zz = unitAxis->vz * unitAxis->vz;
            xy = unitAxis->vx * unitAxis->vy;
            xz = unitAxis->vx * unitAxis->vz;
            yz = unitAxis->vy * unitAxis->vz;
            xs = unitAxis->vx * sine;
            ys = unitAxis->vy * sine;
            zs = unitAxis->vz * sine;
            complement = 4096 - cosine;
            plane->rotation[0][0] = (xx + cosine * ((4096 * 4096 - xx) / 4096)) / 4096;
            plane->rotation[0][1] = ((xy / 4096) * complement - zs) / 4096;
            plane->rotation[0][2] = ((xz / 4096) * complement + ys) / 4096;
            plane->rotation[1][0] = ((xy / 4096) * complement + zs) / 4096;
            plane->rotation[1][1] = (yy + cosine * ((4096 * 4096 - yy) / 4096)) / 4096;
            plane->rotation[1][2] = ((yz / 4096) * complement - xs) / 4096;
            plane->rotation[2][0] = ((xz / 4096) * complement - ys) / 4096;
            plane->rotation[2][1] = ((yz / 4096) * complement + xs) / 4096;
            plane->rotation[2][2] = (zz + cosine * ((4096 * 4096 - zz) / 4096)) / 4096;
        }
        parts = (FieldModelPart*)(model->modelData + model->partsOffset);
        for (i = 0; i < model->partCount; i++) {
            parts[i].flags = 0;
        }
        break;
    }
    case 1: {
        u32 i;
        FieldModelPart* parts;
        SVECTOR* normal = (SVECTOR*)getScratchAddr(128);
        MATRIX* translation = (MATRIX*)getScratchAddr(130);
        MATRIX* rotation = (MATRIX*)getScratchAddr(138);
        MATRIX* transpose = (MATRIX*)getScratchAddr(146);
        MATRIX* toPlane = (MATRIX*)getScratchAddr(154);
        MATRIX* fromPlane = (MATRIX*)getScratchAddr(162);

        parts = (FieldModelPart*)(model->modelData + model->partsOffset);
        partMatrices = model->partMatrices;
        translation->m[0][0] = translation->m[1][1] = translation->m[2][2] = 4096;
        translation->t[0] = translation->t[1] = translation->t[2] = 0;
        translation->m[0][1] = translation->m[0][2] = translation->m[1][0] = translation->m[1][2] =
            translation->m[2][0] = translation->m[2][1] = 0;
        rotation->t[0] = rotation->t[1] = rotation->t[2] = 0;
        transpose->t[0] = transpose->t[1] = transpose->t[2] = 0;
        setVector(normal, plane->unitNormal[0], plane->unitNormal[1], plane->unitNormal[2]);
        normal->pad = 0;
        for (i = 0; i < model->partCount; i++) {
            translation->t[0] = -plane->anchor[0];
            translation->t[1] = -plane->anchor[1];
            translation->t[2] = -plane->anchor[2];
            rotation->m[0][0] = plane->rotation[0][0];
            rotation->m[0][1] = plane->rotation[0][1];
            rotation->m[0][2] = plane->rotation[0][2];
            rotation->m[1][0] = plane->rotation[1][0];
            rotation->m[1][1] = plane->rotation[1][1];
            rotation->m[1][2] = plane->rotation[1][2];
            rotation->m[2][0] = plane->rotation[2][0];
            rotation->m[2][1] = plane->rotation[2][1];
            rotation->m[2][2] = plane->rotation[2][2];
            gte_CompMatrix(translation, &partMatrices[parts[i].boneIndex], toPlane);
            gte_CompMatrix(rotation, toPlane, toPlane);
            translation->t[0] = plane->anchor[0];
            translation->t[1] = plane->anchor[1];
            translation->t[2] = plane->anchor[2];
            TransposeMatrix(rotation, transpose);
            gte_CompMatrix(partMatrices, translation, fromPlane);
            gte_CompMatrix(fromPlane, transpose, fromPlane);
            KawaiRenderClippedPart(&parts[i], normal, toPlane, fromPlane);
        }
        return 0;
    }
    }
    return 1;
}

static void KawaiRenderClippedPart(FieldModelPart* part, SVECTOR* normal, MATRIX* toPlane, MATRIX* fromPlane) {
    FieldRenderData* renderData;
    KawaiClippedVertex* vertices;
    u8* data;
    u8* packets;
    u32 counts;
    u32 count;
    u32 i;
    s32 reverse;

    renderData = g_FieldCurrentRenderData;
    gte_SetRotMatrix(toPlane);
    gte_SetTransMatrix(toPlane);
    data = part->data + 4;
    count = part->vertexCount;
    vertices = clipped_verts;
    reverse = !normal->vx && !normal->vy && normal->vz == -4096;
    for (i = 0; i < count; i++) {
        gte_ldv0(data);
        gte_rtv0tr();
        data += sizeof(SVECTOR);
        gte_stsv(&vertices[i].position);
        if (reverse) {
            if (vertices[i].position.vz > 0) {
                vertices[i].position.vz = 0;
            }
        } else if (vertices[i].position.vz < 0) {
            vertices[i].position.vz = 0;
        }
    }
    gte_SetRotMatrix(fromPlane);
    gte_SetTransMatrix(fromPlane);
    for (i = 0; i < count; i++) {
        gte_ldv0(&vertices[i].position);
        gte_rtps();
        gte_stsxy(&vertices[i].screen);
        gte_stsz(&vertices[i].depth);
    }
    packets = part->packets;
    if (g_FieldPrimitiveBufferIndex) {
        packets += part->packetBufferSize;
    }
    counts = *(u32*)&part->polyGT4Count;
    count = counts & 0xFF;
    for (i = 0; i < count; i++, packets += sizeof(POLY_GT4), data += sizeof(FieldModelPolyGT4)) {
        POLY_GT4* polygon = (POLY_GT4*)packets;
        u32 indices = *(u32*)data;
        KawaiClippedVertex* v0 = &vertices[indices & 0xFF];
        KawaiClippedVertex* v1 = &vertices[(indices & 0xFF00) >> 8];
        KawaiClippedVertex* v2 = &vertices[(indices >> 16) & 0xFF];
        KawaiClippedVertex* v3 = &vertices[indices >> 24];
        s32 facing;
        s32 screen0 = v0->screen;
        s32 screen1 = v1->screen;
        s32 screen2 = v2->screen;
        s32 screen3 = v3->screen;

        gte_ldsxy3(screen0, screen1, screen2);
        gte_nclip();
        *(s32*)&polygon->x0 = screen0;
        *(s32*)&polygon->x1 = screen1;
        *(s32*)&polygon->x2 = screen2;
        *(s32*)&polygon->x3 = screen3;
        gte_rdMAC0(facing);
        if (facing <= 0 || (!v0->position.vz && !v1->position.vz && !v2->position.vz && !v3->position.vz)) {
            setaddr(polygon, 0);
        } else {
            addPrim(&renderData->ot[(v0->depth + v1->depth + v2->depth + v3->depth) >> 4], polygon);
        }
    }
    count = (counts & 0xFF00) >> 8;
    for (i = 0; i < count; i++, packets += sizeof(POLY_GT3), data += sizeof(FieldModelPolyGT3)) {
        POLY_GT3* polygon = (POLY_GT3*)packets;
        u32 indices = *(u32*)data;
        KawaiClippedVertex* v0 = &vertices[indices & 0xFF];
        KawaiClippedVertex* v1 = &vertices[(indices & 0xFF00) >> 8];
        KawaiClippedVertex* v2 = &vertices[(indices >> 16) & 0xFF];
        s32 facing;
        u32 depth;
        s32 screen0 = v0->screen;
        s32 screen1 = v1->screen;
        s32 screen2 = v2->screen;

        gte_ldsxy3(screen0, screen1, screen2);
        gte_nclip();
        *(s32*)&polygon->x0 = screen0;
        *(s32*)&polygon->x1 = screen1;
        *(s32*)&polygon->x2 = screen2;
        gte_rdMAC0(facing);
        if (facing <= 0 || (!v0->position.vz && !v1->position.vz && !v2->position.vz)) {
            setaddr(polygon, 0);
        } else {
            gte_ldsz3(v0->depth, v1->depth, v2->depth);
            gte_avsz3();
            gte_rdOTZ(depth);
            addPrim(&renderData->ot[depth], polygon);
        }
    }
    count = (counts >> 16) & 0xFF;
    for (i = 0; i < count; i++, packets += sizeof(POLY_FT4), data += sizeof(FieldModelPolyFT4)) {
        POLY_FT4* polygon = (POLY_FT4*)packets;
        u32 indices = *(u32*)data;
        KawaiClippedVertex* v0 = &vertices[indices & 0xFF];
        KawaiClippedVertex* v1 = &vertices[(indices & 0xFF00) >> 8];
        KawaiClippedVertex* v2 = &vertices[(indices >> 16) & 0xFF];
        KawaiClippedVertex* v3 = &vertices[indices >> 24];
        s32 facing;
        s32 screen0 = v0->screen;
        s32 screen1 = v1->screen;
        s32 screen2 = v2->screen;
        s32 screen3 = v3->screen;

        gte_ldsxy3(screen0, screen1, screen2);
        gte_nclip();
        *(s32*)&polygon->x0 = screen0;
        *(s32*)&polygon->x1 = screen1;
        *(s32*)&polygon->x2 = screen2;
        *(s32*)&polygon->x3 = screen3;
        gte_rdMAC0(facing);
        if (facing <= 0 || (!v0->position.vz && !v1->position.vz && !v2->position.vz && !v3->position.vz)) {
            setaddr(polygon, 0);
        } else {
            addPrim(&renderData->ot[(v0->depth + v1->depth + v2->depth + v3->depth) >> 4], polygon);
        }
    }
    count = counts >> 24;
    for (i = 0; i < count; i++, packets += sizeof(POLY_FT3), data += sizeof(FieldModelPolyFT3)) {
        POLY_FT3* polygon = (POLY_FT3*)packets;
        u32 indices = *(u32*)data;
        KawaiClippedVertex* v0 = &vertices[indices & 0xFF];
        KawaiClippedVertex* v1 = &vertices[(indices & 0xFF00) >> 8];
        KawaiClippedVertex* v2 = &vertices[(indices >> 16) & 0xFF];
        s32 facing;
        u32 depth;
        s32 screen0 = v0->screen;
        s32 screen1 = v1->screen;
        s32 screen2 = v2->screen;

        gte_ldsxy3(screen0, screen1, screen2);
        gte_nclip();
        *(s32*)&polygon->x0 = screen0;
        *(s32*)&polygon->x1 = screen1;
        *(s32*)&polygon->x2 = screen2;
        gte_rdMAC0(facing);
        if (facing <= 0 || (!v0->position.vz && !v1->position.vz && !v2->position.vz)) {
            setaddr(polygon, 0);
        } else {
            gte_ldsz3(v0->depth, v1->depth, v2->depth);
            gte_avsz3();
            gte_rdOTZ(depth);
            addPrim(&renderData->ot[depth], polygon);
        }
    }
    counts = *(u32*)&part->polyF3Count;
    count = counts & 0xFF;
    for (i = 0; i < count; i++, packets += sizeof(POLY_F3), data += sizeof(FieldModelPolyF3)) {
        POLY_F3* polygon = (POLY_F3*)packets;
        u32 indices = *(u32*)data;
        KawaiClippedVertex* v0 = &vertices[indices & 0xFF];
        KawaiClippedVertex* v1 = &vertices[(indices & 0xFF00) >> 8];
        KawaiClippedVertex* v2 = &vertices[(indices >> 16) & 0xFF];
        s32 facing;
        u32 depth;
        s32 screen0 = v0->screen;
        s32 screen1 = v1->screen;
        s32 screen2 = v2->screen;

        gte_ldsxy3(screen0, screen1, screen2);
        gte_nclip();
        *(s32*)&polygon->x0 = screen0;
        *(s32*)&polygon->x1 = screen1;
        *(s32*)&polygon->x2 = screen2;
        gte_rdMAC0(facing);
        if (facing <= 0 || (!v0->position.vz && !v1->position.vz && !v2->position.vz)) {
            setaddr(polygon, 0);
        } else {
            gte_ldsz3(v0->depth, v1->depth, v2->depth);
            gte_avsz3();
            gte_rdOTZ(depth);
            addPrim(&renderData->ot[depth], polygon);
        }
    }
    count = (counts & 0xFF00) >> 8;
    for (i = 0; i < count; i++, packets += sizeof(POLY_F4), data += sizeof(FieldModelPolyF4)) {
        POLY_F4* polygon = (POLY_F4*)packets;
        u32 indices = *(u32*)data;
        KawaiClippedVertex* v0 = &vertices[indices & 0xFF];
        KawaiClippedVertex* v1 = &vertices[(indices & 0xFF00) >> 8];
        KawaiClippedVertex* v2 = &vertices[(indices >> 16) & 0xFF];
        KawaiClippedVertex* v3 = &vertices[indices >> 24];
        s32 facing;
        s32 screen0 = v0->screen;
        s32 screen1 = v1->screen;
        s32 screen2 = v2->screen;
        s32 screen3 = v3->screen;

        gte_ldsxy3(screen0, screen1, screen2);
        gte_nclip();
        *(s32*)&polygon->x0 = screen0;
        *(s32*)&polygon->x1 = screen1;
        *(s32*)&polygon->x2 = screen2;
        *(s32*)&polygon->x3 = screen3;
        gte_rdMAC0(facing);
        // Unlike GT4 and FT4, v3 is not part of this test.
        if (facing <= 0 || (!v0->position.vz && !v1->position.vz && !v2->position.vz)) {
            setaddr(polygon, 0);
        } else {
            addPrim(&renderData->ot[(v0->depth + v1->depth + v2->depth + v3->depth) >> 4], polygon);
        }
    }
    count = (counts >> 16) & 0xFF;
    for (i = 0; i < count; i++, packets += sizeof(POLY_G3), data += sizeof(FieldModelPolyG3)) {
        POLY_G3* polygon = (POLY_G3*)packets;
        u32 indices = *(u32*)data;
        KawaiClippedVertex* v0 = &vertices[indices & 0xFF];
        KawaiClippedVertex* v1 = &vertices[(indices & 0xFF00) >> 8];
        KawaiClippedVertex* v2 = &vertices[(indices >> 16) & 0xFF];
        s32 facing;
        u32 depth;
        s32 screen0 = v0->screen;
        s32 screen1 = v1->screen;
        s32 screen2 = v2->screen;

        gte_ldsxy3(screen0, screen1, screen2);
        gte_nclip();
        *(s32*)&polygon->x0 = screen0;
        *(s32*)&polygon->x1 = screen1;
        *(s32*)&polygon->x2 = screen2;
        gte_rdMAC0(facing);
        if (facing <= 0 || (!v0->position.vz && !v1->position.vz && !v2->position.vz)) {
            setaddr(polygon, 0);
        } else {
            gte_ldsz3(v0->depth, v1->depth, v2->depth);
            gte_avsz3();
            gte_rdOTZ(depth);
            addPrim(&renderData->ot[depth], polygon);
        }
    }
    count = counts >> 24;
    for (i = 0; i < count; i++, packets += sizeof(POLY_G4), data += sizeof(FieldModelPolyG4)) {
        POLY_G4* polygon = (POLY_G4*)packets;
        u32 indices = *(u32*)data;
        KawaiClippedVertex* v0 = &vertices[indices & 0xFF];
        KawaiClippedVertex* v1 = &vertices[(indices & 0xFF00) >> 8];
        KawaiClippedVertex* v2 = &vertices[(indices >> 16) & 0xFF];
        KawaiClippedVertex* v3 = &vertices[indices >> 24];
        s32 facing;
        s32 screen0 = v0->screen;
        s32 screen1 = v1->screen;
        s32 screen2 = v2->screen;
        s32 screen3 = v3->screen;

        gte_ldsxy3(screen0, screen1, screen2);
        gte_nclip();
        *(s32*)&polygon->x0 = screen0;
        *(s32*)&polygon->x1 = screen1;
        *(s32*)&polygon->x2 = screen2;
        *(s32*)&polygon->x3 = screen3;
        gte_rdMAC0(facing);
        // Unlike GT4 and FT4, v3 is not part of this test.
        if (facing <= 0 || (!v0->position.vz && !v1->position.vz && !v2->position.vz)) {
            setaddr(polygon, 0);
        } else {
            addPrim(&renderData->ot[(v0->depth + v1->depth + v2->depth + v3->depth) >> 4], polygon);
        }
    }
}

#endif
#ifndef KAWAI_PART
typedef struct {
    s32 w[8];
} MatrixWords;
#define KAWAI_MATRIX_WORDS ((MatrixWords*)getScratchAddr(0))

#define gte_LoadTranslation(x, y, z) __asm__ volatile("ctc2 %0, $5;ctc2 %1, $6;ctc2 %2, $7" : : "r"(x), "r"(y), "r"(z))

static s32 KawaiDirectionalColorGradient(FieldModel* model, u8* params) {
    FieldKawaiGradient* gradient = (FieldKawaiGradient*)kawai_work.data[params[1]];

    switch (params[0]) {
    case 0:
        gradient->r = KAWAI_READ_U16(params, 2);
        gradient->g = KAWAI_READ_U16(params, 4);
        gradient->b = KAWAI_READ_U16(params, 6);
        gradient->level = KAWAI_READ_U16(params, 8);
        gradient->targetR = KAWAI_READ_U16(params, 10);
        gradient->targetG = KAWAI_READ_U16(params, 12);
        gradient->targetB = KAWAI_READ_U16(params, 14);
        gradient->targetLevel = KAWAI_READ_U16(params, 16);
        gradient->flags = params[18];
        if ((gradient->flags & GRADIENT_AXIS_Z) && (gradient->flags & GRADIENT_VIEW)) {
            gradient->level = -gradient->level;
            gradient->targetLevel = -gradient->targetLevel;
        }
        break;
    case 1: {
        SVECTOR axis;
        s32 unused[12];
        FieldModelPart* parts;
        u32 i;
        u32 count;
        MATRIX* matrix;

        count = model->partCount;
        parts = (FieldModelPart*)(model->modelData + model->partsOffset);
        KAWAI_GRADIENT_R = gradient->r;
        KAWAI_GRADIENT_G = gradient->g;
        KAWAI_GRADIENT_B = gradient->b;
        KAWAI_GRADIENT_LEVEL = gradient->level;
        KAWAI_GRADIENT_TARGET_R = gradient->targetR;
        KAWAI_GRADIENT_TARGET_G = gradient->targetG;
        KAWAI_GRADIENT_TARGET_B = gradient->targetB;
        KAWAI_GRADIENT_TARGET_LEVEL = gradient->targetLevel;
        KAWAI_GRADIENT_FLAGS = gradient->flags;
        for (i = 0; i < count; i++) {
            matrix = (MATRIX*)getScratchAddr(0);
            if (KAWAI_GRADIENT_FLAGS & GRADIENT_VIEW) {
                gte_CompMatrix(model->partMatrices, &model->partMatrices[parts[i].boneIndex], matrix);
            } else {
                s32* src = (s32*)&model->partMatrices[parts[i].boneIndex];
                KAWAI_MATRIX_WORDS->w[0] = src[0];
                KAWAI_MATRIX_WORDS->w[1] = src[1];
                KAWAI_MATRIX_WORDS->w[2] = src[2];
                KAWAI_MATRIX_WORDS->w[3] = src[3];
                KAWAI_MATRIX_WORDS->w[4] = src[4];
                KAWAI_MATRIX_WORDS->w[5] = src[5];
                KAWAI_MATRIX_WORDS->w[6] = src[6];
                KAWAI_MATRIX_WORDS->w[7] = src[7];
            }
            switch (KAWAI_GRADIENT_FLAGS & GRADIENT_AXIS) {
            case GRADIENT_AXIS_X:
                axis.vx = matrix->m[0][0];
                axis.vy = matrix->m[0][1];
                axis.vz = matrix->m[0][2];
                matrix->t[0] -= KAWAI_GRADIENT_LEVEL;
                gte_ldv0(&axis);
                gte_LoadTranslation(matrix->t[0], matrix->t[0], matrix->t[0]);
                break;
            case GRADIENT_AXIS_Y:
                if (!(KAWAI_GRADIENT_FLAGS & GRADIENT_VIEW)) {
                    matrix->t[1] -= KAWAI_GRADIENT_LEVEL;
                } else {
                    matrix->m[1][0] = -matrix->m[1][0];
                    matrix->m[1][1] = -matrix->m[1][1];
                    matrix->m[1][2] = -matrix->m[1][2];
                    matrix->t[1] = -matrix->t[1] - KAWAI_GRADIENT_LEVEL;
                }
                axis.vx = matrix->m[1][0];
                axis.vy = matrix->m[1][1];
                axis.vz = matrix->m[1][2];
                gte_ldv0(&axis);
                gte_LoadTranslation(matrix->t[1], matrix->t[1], matrix->t[1]);
                break;
            case GRADIENT_AXIS_Z:
                if (!(KAWAI_GRADIENT_FLAGS & GRADIENT_VIEW)) {
                    matrix->t[2] -= KAWAI_GRADIENT_LEVEL;
                } else {
                    matrix->m[2][0] = -matrix->m[2][0];
                    matrix->m[2][1] = -matrix->m[2][1];
                    matrix->m[2][2] = -matrix->m[2][2];
                    matrix->t[2] = -matrix->t[2] - KAWAI_GRADIENT_LEVEL;
                }
                axis.vx = matrix->m[2][0];
                axis.vy = matrix->m[2][1];
                axis.vz = matrix->m[2][2];
                gte_ldv0(&axis);
                gte_LoadTranslation(matrix->t[2], matrix->t[2], matrix->t[2]);
                break;
            }
            KawaiGradientColor(&parts[i]);
        }
        return 0;
    }
    }
    return 1;
}

typedef struct {
    s32 inside; // the vertex is past the start of the gradient
    s32 ratio;  // how far, 4096 is the end of it
} KawaiGradientVertex;

// Three vertices go through the GTE at once as the rows of the rotation matrix; the axis is in V0.
#define gte_FetchVertices(v)                                                                                           \
    __asm__ volatile("lw %0, 0(%1)" : "=r"(w0) : "r"(v));                                                              \
    __asm__ volatile("lw %0, 4(%1)" : "=r"(w1) : "r"(v));                                                              \
    __asm__ volatile("lw %0, 8(%1)" : "=r"(w2) : "r"(v));                                                              \
    __asm__ volatile("lw %0, 12(%1)" : "=r"(w3) : "r"(v))
#define gte_LoadTwoVertices()                                                                                          \
    __asm__ volatile("ctc2 $12, $0;"                                                                                   \
                     "andi $13, $13, 0xFFFF;"                                                                          \
                     "sll $12, $14, 16;"                                                                               \
                     "or $13, $13, $12;"                                                                               \
                     "ctc2 $13, $1;"                                                                                   \
                     "srl $13, $14, 16;"                                                                               \
                     "andi $12, $15, 0xFFFF;"                                                                          \
                     "sll $12, $12, 16;"                                                                               \
                     "or $14, $13, $12;"                                                                               \
                     "ctc2 $14, $2"                                                                                    \
                     : "=r"(w0), "=r"(w1), "=r"(w2)                                                                    \
                     : "0"(w0), "1"(w1), "2"(w2), "r"(w3))
#define gte_LoadThirdVertex(v)                                                                                         \
    __asm__ volatile("lw $12, 16(%0);lw $13, 20(%0)" : : "r"(v) : "$12", "$13");                                       \
    __asm__ volatile("ctc2 $12, $3");                                                                                  \
    __asm__ volatile("ctc2 $13, $4");                                                                                  \
    __asm__ volatile("lw $14, 8(%0)" : : "r"(v) : "$14")
#define gte_LoadOneVertex(v)                                                                                           \
    __asm__ volatile("lw $12, 0(%0);lw $13, 4(%0);ctc2 $12, $0;ctc2 $13, $1" : : "r"(v) : "$12", "$13")
#define gte_SetFarColor(r, g, b)                                                                                       \
    __asm__ volatile("sll $12, %0, 4;sll $13, %1, 4;sll $14, %2, 4;ctc2 $12, $21;ctc2 $13, $22;ctc2 $14, $23"          \
                     :                                                                                                 \
                     : "r"(r), "r"(g), "r"(b)                                                                          \
                     : "$12", "$13", "$14")

// One asm statement each, where gte.h has one per register.
#define gte_ldIR3x(r, g, b) __asm__ volatile("mtc2 %0, $9;mtc2 %1, $10;mtc2 %2, $11" : : "r"(r), "r"(g), "r"(b))
#define gte_stIR3x(r, g, b) __asm__ volatile("mfc2 %0, $9;mfc2 %1, $10;mfc2 %2, $11" : "=r"(r), "=r"(g), "=r"(b))
#define gte_ldMACx(r, g, b) __asm__ volatile("mtc2 %0, $25;mtc2 %1, $26;mtc2 %2, $27" : : "r"(r), "r"(g), "r"(b))
#define gte_LoadPackedColor0(color)                                                                                    \
    __asm__ volatile("andi $12, %0, 0xFF;mtc2 $12, $9" : : "r"(color) : "$12");                                        \
    __asm__ volatile("srl $12, %0, 8;andi $12, $12, 0xFF;mtc2 $12, $10" : : "r"(color) : "$12");                       \
    __asm__ volatile("srl $12, %0, 16;andi $12, $12, 0xFF;mtc2 $12, $11" : : "r"(color) : "$12")
#define gte_intpl_op() __asm__ volatile("nop;nop;.word 0x4A980011")

#define SUM_INSIDE3(vertices, indices)                                                                                 \
    ((vertices)[(indices) & 0xFF].inside + (vertices)[((indices) >> 8) & 0xFF].inside +                                \
     (vertices)[((indices) >> 16) & 0xFF].inside - 2)
#define SUM_INSIDE4(vertices, indices)                                                                                 \
    ((vertices)[(indices) & 0xFF].inside + (vertices)[((indices) >> 8) & 0xFF].inside +                                \
     (vertices)[((indices) >> 16) & 0xFF].inside + (vertices)[(indices) >> 24].inside - 2)

static void KawaiGradientColor(FieldModelPart* part) {
    u32 i, j;
    u32 count;
    SVECTOR* positions;
    u8* packets;
    u8* polygons;
    u32 counts;
    u32 color;
    u32 indices;
    u8 code;
    s32 r, g, b;
    s32 blendR, blendG, blendB;
    s32 distance;
    KawaiGradientVertex* vertices;
    // The registers which the macros above name in their text; the first two vertices are loaded in C
    register u32 w0 __asm__("$12");
    register u32 w1 __asm__("$13");
    register u32 w2 __asm__("$14");
    register u32 w3 __asm__("$15");
    u32* data;
    s16 level;
    s16 range;

    count = part->vertexCount;
    i = 0;
    vertices = (KawaiGradientVertex*)getScratchAddr(0);
    level = KAWAI_GRADIENT_LEVEL;
    range = KAWAI_GRADIENT_TARGET_LEVEL - level;
    data = (u32*)part->data;
    w0 = data[1];
    w1 = data[2];
    w2 = data[3];
    w3 = data[4];
    positions = (SVECTOR*)(data + 1);
    for (; i < count / 3; i++) {
        s32 vertex = i * 3;

        gte_LoadTwoVertices();
        gte_LoadThirdVertex(&positions[vertex]);
        gte_rt();
        gte_FetchVertices(&positions[vertex + 3]);
        gte_rdMAC1(distance);
        vertices[vertex].inside = distance < 0;
        vertices[vertex].ratio = (distance << 12) / range;
        vertex++;
        gte_rdMAC2(distance);
        vertices[vertex].inside = distance < 0;
        vertices[vertex].ratio = (distance << 12) / range;
        vertex++;
        gte_rdMAC3(distance);
        vertices[vertex].inside = distance < 0;
        vertices[vertex].ratio = (distance << 12) / range;
    }
    for (i *= 3; i < count; i++) {
        gte_LoadOneVertex(&positions[i]);
        gte_rt();
        gte_rdMAC1(distance);
        vertices[i].inside = distance < 0;
        vertices[i].ratio = (distance << 12) / range;
    }

    packets = part->packets;
    polygons = part->data + part->polygonsOffset;
    if (g_FieldPrimitiveBufferIndex) {
        packets += part->packetBufferSize;
    }
    gte_lddp(16);
    r = KAWAI_GRADIENT_R << 4;
    g = KAWAI_GRADIENT_G << 4;
    b = KAWAI_GRADIENT_B << 4;
    gte_SetFarColor((s32)KAWAI_GRADIENT_TARGET_R, (s32)KAWAI_GRADIENT_TARGET_G, (s32)KAWAI_GRADIENT_TARGET_B);
    counts = *(u32*)&part->polyGT4Count;
    count = counts & 0xFF;
    for (i = 0; i < count; i++, packets += sizeof(POLY_GT4), polygons += sizeof(FieldModelPolyGT4)) {
        if (IS_PACKET_LINKED(packets)) {
            indices = *(u32*)polygons;
            code = packets[7];
            for (j = 0; j < 4; j++) {
                u32 vertex = (indices >> (j * 8)) & 0xFF;
                color = ((u32*)polygons)[j + 1];
                if ((s16)vertices[vertex].inside) {
                    gte_lddp(vertices[vertex].ratio);
                    gte_ldIR3x(r, g, b);
                    gte_intpl_op();
                    gte_stIR3x(blendR, blendG, blendB);
                    gte_lddp(16);
                    gte_ldMAC1((s32)(s16)blendR);
                    gte_ldMAC2((s32)(s16)blendG);
                    gte_ldMAC3((s32)(s16)blendB);
                    gte_LoadPackedColor0(color);
                    gte_gpl0();
                    gte_strgb(packets + (j * 12 + 4));
                } else {
                    *(u32*)(packets + j * 12 + 4) = color;
                }
            }
            packets[7] = code;
        }
    }
    count = (counts & 0xFF00) >> 8;
    for (i = 0; i < count; i++, packets += sizeof(POLY_GT3), polygons += sizeof(FieldModelPolyGT3)) {
        if (IS_PACKET_LINKED(packets)) {
            indices = *(u32*)polygons;
            code = packets[7];
            for (j = 0; j < 3; j++) {
                u32 vertex = (indices >> (j * 8)) & 0xFF;
                color = ((u32*)polygons)[j + 1];
                if ((s16)vertices[vertex].inside) {
                    gte_lddp(vertices[vertex].ratio);
                    gte_ldIR3x(r, g, b);
                    gte_intpl_op();
                    gte_stIR3x(blendR, blendG, blendB);
                    gte_lddp(16);
                    gte_ldMAC1((s32)(s16)blendR);
                    gte_ldMAC2((s32)(s16)blendG);
                    gte_ldMAC3((s32)(s16)blendB);
                    gte_LoadPackedColor0(color);
                    gte_gpl0();
                    gte_strgb(packets + (j * 12 + 4));
                } else {
                    *(u32*)(packets + j * 12 + 4) = color;
                }
            }
            packets[7] = code;
        }
    }
    count = (counts >> 16) & 0xFF;
    for (i = 0; i < count; i++, packets += sizeof(POLY_FT4), polygons += sizeof(FieldModelPolyFT4)) {
        if (IS_PACKET_LINKED(packets)) {
            s32 sum;
            s32 blendR, blendG, blendB;

            indices = *(u32*)polygons;
            code = packets[7];
            sum = SUM_INSIDE4(vertices, indices);
            if (sum) {
                gte_lddp(((sum - level) << 12) / range);
                gte_ldIR3x(r, g, b);
                gte_intpl_op();
                gte_stIR3x(blendR, blendG, blendB);
                gte_lddp(16);
                gte_ldMAC1((s32)(s16)blendR);
                gte_ldMAC2((s32)(s16)blendG);
                gte_ldMAC3((s32)(s16)blendB);
                color = *(u32*)(polygons + 4);
                gte_LoadPackedColor0(color);
                gte_gpl0();
                gte_strgb(packets + 4);
            } else {
                *(u32*)(packets + 4) = *(u32*)(polygons + 4);
            }
            packets[7] = code;
        }
    }
    count = counts >> 24;
    for (i = 0; i < count; i++, packets += sizeof(POLY_FT3), polygons += sizeof(FieldModelPolyFT3)) {
        if (IS_PACKET_LINKED(packets)) {
            s16 sum;

            indices = *(u32*)polygons;
            code = packets[7];
            sum = SUM_INSIDE3(vertices, indices);
            if (sum) {
                gte_lddp(((sum - level) << 12) / range);
                gte_ldIR3x(r, g, b);
                gte_intpl_op();
                gte_stIR3x(blendR, blendG, blendB);
                gte_lddp(16);
                gte_ldMAC1((s32)(s16)blendR);
                gte_ldMAC2((s32)(s16)blendG);
                gte_ldMAC3((s32)(s16)blendB);
                color = *(u32*)(polygons + 4);
                gte_LoadPackedColor0(color);
                gte_gpl0();
                gte_strgb(packets + 4);
            } else {
                *(u32*)(packets + 4) = *(u32*)(polygons + 4);
            }
            packets[7] = code;
        }
    }
    counts = *(u32*)&part->polyF3Count;
    count = counts & 0xFF;
    for (i = 0; i < count; i++, packets += sizeof(POLY_F3), polygons += sizeof(FieldModelPolyF3)) {
        if (IS_PACKET_LINKED(packets)) {
            s16 sum;

            indices = *(u32*)polygons;
            code = packets[7];
            sum = SUM_INSIDE3(vertices, indices);
            if (sum) {
                gte_lddp(((sum - level) << 12) / range);
                gte_ldIR3x(r, g, b);
                gte_intpl_op();
                gte_stIR3x(blendR, blendG, blendB);
                gte_lddp(16);
                gte_ldMAC1((s32)(s16)blendR);
                gte_ldMAC2((s32)(s16)blendG);
                gte_ldMAC3((s32)(s16)blendB);
                color = *(u32*)(polygons + 4);
                gte_LoadPackedColor0(color);
                gte_gpl0();
                gte_strgb(packets + 4);
            } else {
                *(u32*)(packets + 4) = *(u32*)(polygons + 4);
            }
            packets[7] = code;
        }
    }
    count = (counts & 0xFF00) >> 8;
    for (i = 0; i < count; i++, packets += sizeof(POLY_F4), polygons += sizeof(FieldModelPolyF4)) {
        if (IS_PACKET_LINKED(packets)) {
            s16 sum;

            indices = *(u32*)polygons;
            code = packets[7];
            sum = SUM_INSIDE4(vertices, indices);
            if (sum) {
                gte_lddp(((sum - level) << 12) / range);
                gte_ldIR3x(r, g, b);
                gte_intpl_op();
                gte_stIR3x(blendR, blendG, blendB);
                gte_lddp(16);
                gte_ldMAC1((s32)(s16)blendR);
                gte_ldMAC2((s32)(s16)blendG);
                gte_ldMAC3((s32)(s16)blendB);
                color = *(u32*)(polygons + 4);
                gte_LoadPackedColor0(color);
                gte_gpl0();
                gte_strgb(packets + 4);
            } else {
                *(u32*)(packets + 4) = *(u32*)(polygons + 4);
            }
            packets[7] = code;
        }
    }
    count = (counts >> 16) & 0xFF;
    for (i = 0; i < count; i++, packets += sizeof(POLY_G3), polygons += sizeof(FieldModelPolyG3)) {
        if (IS_PACKET_LINKED(packets)) {
            indices = *(u32*)polygons;
            code = packets[7];
            for (j = 0; j < 3; j++) {
                u32 vertex = indices & 0xFF;
                indices >>= 8;
                if ((s16)vertices[vertex].inside) {
                    u32 red;

                    gte_lddp(vertices[vertex].ratio);
                    gte_ldIR3x(r, g, b);
                    gte_intpl_op();
                    color = ((u32*)polygons)[j + 1];
                    red = (color << 4) & 0xFF0;
                    gte_lddp(1);
                    gte_ldMACx(red, (color >> 4) & 0xFF0, (color >> 12) & 0xFF0);
                    gte_gpl0();
                    gte_strgb(packets + (j * 8 + 4));
                } else {
                    color = ((u32*)polygons)[j + 1];
                    *(u32*)(packets + j * 8 + 4) = color;
                }
            }
            packets[7] = code;
        }
    }
    count = counts >> 24;
    for (i = 0; i < count; i++, packets += sizeof(POLY_G4), polygons += sizeof(FieldModelPolyG4)) {
        if (IS_PACKET_LINKED(packets)) {
            indices = *(u32*)polygons;
            code = packets[7];
            for (j = 0; j < 4; j++) {
                u32 vertex = indices & 0xFF;
                indices >>= 8;
                if ((s16)vertices[vertex].inside) {
                    gte_lddp(vertices[vertex].ratio);
                    gte_ldIR3x(r, g, b);
                    gte_intpl_op();
                    color = ((u32*)polygons)[j + 1];
                    gte_lddp(1);
                    gte_LoadMAC((color << 4) & 0xFF0, (color >> 4) & 0xFF0, (color >> 12) & 0xFF0);
                    gte_gpl0();
                    gte_strgb(packets + (j * 8 + 4));
                } else {
                    color = ((u32*)polygons)[j + 1];
                    *(u32*)(packets + j * 8 + 4) = color;
                }
            }
            packets[7] = code;
        }
    }
}

// The light waits, circles the model twice with a short break in between and starts again.
enum { POINT_LIGHT_WAIT, POINT_LIGHT_TURN1, POINT_LIGHT_BREAK, POINT_LIGHT_TURN2 };

static s32 KawaiAnimatedPointLight(FieldModel* model, u8* params) {
    FieldKawaiPointLight* light = (FieldKawaiPointLight*)kawai_work.data[params[1]];

    switch (params[0]) {
    case 0: {
        FieldModelPart* parts = (FieldModelPart*)(model->modelData + model->partsOffset);
        s32 i;

        for (i = 0; i < model->partCount; i++) {
            parts[i].flags = 0;
        }
        light->phase = 0;
        light->timer = 0;
        light->state = POINT_LIGHT_WAIT;
        light->r = 0;
        light->g = 0;
        light->b = 0;
        light->phaseStep = 16;
        light->waitFrames = 100;
        light->radius = 2048;
        light->xShift = 4;
        light->yShift = 4;
        light->zShift = 5;
        light->zPhaseShift = 0;
        light->zOffset = 0;
        // The orbit depends on the model, which is told by the size of its parts.
        if (model->partCount == 1) {
            if (parts[0].vertexCount == 54 && parts[0].polyG4Count == 48) {
                light->phaseStep = 32;
                light->radius = 1024;
                light->waitFrames = 16;
                light->zShift = 9;
            } else if (parts[0].vertexCount == 30 && parts[0].polyG4Count >= 27) {
                light->radius = 512;
                light->xShift = 7;
                light->yShift = 7;
                light->zShift = 6;
                light->zOffset = 16;
            } else if ((parts[0].vertexCount == 34 &&
                        ((parts[0].polyG3Count >= 62 && parts[0].polyG3Count <= 63) || parts[0].polyG3Count == 59)) ||
                       (parts[0].vertexCount == 33 && parts[0].polyG3Count == 54)) {
                light->radius = 224;
                light->xShift = 6;
                light->yShift = 6;
                light->zShift = 7;
            } else if (parts[0].vertexCount == 72 && parts[0].polyG3Count == 140) {
                light->phaseStep = 32;
            } else if (parts[0].vertexCount == 40 && parts[0].polyG3Count == 36) {
                light->phaseStep = 12;
                light->radius = 1024;
                light->xShift = 7;
                light->yShift = 7;
                light->zShift = 7;
            }
        } else if (model->partCount == 4) {
            if (parts[0].vertexCount == 24 && parts[1].vertexCount == 32) {
                light->phaseStep = 24;
                light->radius = 1024;
                light->xShift = 5;
                light->yShift = 5;
                light->zShift = 6;
                light->zOffset = 40;
            } else if (parts[0].vertexCount == 16 && parts[1].vertexCount == 34) {
                light->phaseStep = 16;
                light->radius = 1024;
                light->xShift = 6;
                light->yShift = 6;
                light->zShift = 5;
                light->zOffset = 16;
            } else if (parts[0].vertexCount == 36 && parts[1].vertexCount == 36) {
                light->phaseStep = 8;
                light->radius = 2048;
                light->xShift = 6;
                light->yShift = 6;
                light->zShift = 5;
                light->zOffset = 64;
            }
        } else if (model->partCount >= 2 && model->partCount <= 3) {
            light->phaseStep = 24;
            light->radius = 1024;
            light->xShift = 5;
            light->yShift = 5;
            light->zShift = 5;
            light->zOffset = 16;
        }
        return 1;
    }
    case 1: {
        u8* lightParams = kawai_work.params;

        if (model->flags) {
            FieldModelPart* parts = (FieldModelPart*)(model->modelData + model->partsOffset);
            MATRIX* partMatrices = model->partMatrices;
            SVECTOR* position;
            SVECTOR* transformed;
            MATRIX* matrix;
            s32 i;
            s32 scale;
            s32 radius;

            for (i = 0; i < model->partCount; i++) {
                gte_SetRotMatrix(&partMatrices[parts[i].boneIndex]);
                gte_SetTransMatrix(&partMatrices[parts[i].boneIndex]);
                FieldModelAddToRender(&parts[i]);
            }
            position = (SVECTOR*)getScratchAddr(128);
            transformed = (SVECTOR*)getScratchAddr(130);
            matrix = (MATRIX*)getScratchAddr(132);
            if (model->scale > 512) {
                scale = model->scale / 512;
            } else {
                scale = 1;
            }
            position->vx = (g_FieldSinCosTable[(u8)light->phase][1] >> light->xShift) * scale;
            position->vy = (-g_FieldSinCosTable[(u8)light->phase][0] >> light->yShift) * scale;
            position->vz =
                ((g_FieldSinCosTable[(u8)(light->phase >> light->zPhaseShift)][0] >> light->zShift) + light->zOffset) *
                scale;
            position->vx += model->translationX;
            position->vy += model->translationY;
            position->vz += model->translationZ;
            matrix->m[0][0] = KAWAI_READ_S16(params, 2);
            matrix->m[0][1] = KAWAI_READ_S16(params, 4);
            matrix->m[0][2] = KAWAI_READ_S16(params, 6);
            matrix->m[1][0] = KAWAI_READ_S16(params, 8);
            matrix->m[1][1] = KAWAI_READ_S16(params, 10);
            matrix->m[1][2] = KAWAI_READ_S16(params, 12);
            matrix->m[2][0] = KAWAI_READ_S16(params, 14);
            matrix->m[2][1] = KAWAI_READ_S16(params, 16);
            matrix->m[2][2] = KAWAI_READ_S16(params, 18);
            matrix->t[0] = KAWAI_READ_S32(params, 20);
            matrix->t[1] = KAWAI_READ_S32(params, 24);
            matrix->t[2] = KAWAI_READ_S32(params, 28);
            gte_SetRotMatrix(matrix);
            gte_SetTransMatrix(matrix);
            gte_ldv0(position);
            gte_rt();
            gte_stsv(transformed);
            radius = light->radius * scale;
            KAWAI_WRITE_S16(lightParams, 0, transformed->vx);
            KAWAI_WRITE_S16(lightParams, 2, transformed->vy);
            KAWAI_WRITE_S16(lightParams, 4, transformed->vz);
            KAWAI_WRITE_S16(lightParams, 6, radius);
            KAWAI_WRITE_S16(lightParams, 8, light->r);
            KAWAI_WRITE_S16(lightParams, 10, light->g);
            KAWAI_WRITE_S16(lightParams, 12, light->b);
            KAWAI_WRITE_S16(lightParams, 14, 192);
            KAWAI_WRITE_S16(lightParams, 16, 192);
            KAWAI_WRITE_S16(lightParams, 18, 192);
            for (i = 0; i < model->partCount; i++) {
                parts[i].flags = 1;
            }
            if (model->partCount == 4) {
                if (parts[0].vertexCount == 24 && parts[1].vertexCount == 32) {
                    parts[3].flags = 0;
                    parts[0].flags = 0;
                } else if (parts[0].vertexCount == 16 && parts[1].vertexCount == 34) {
                    parts[2].flags = 0;
                    parts[0].flags = 0;
                } else if (parts[0].vertexCount == 36 && parts[1].vertexCount == 36) {
                    parts[1].flags = 0;
                    parts[0].flags = 0;
                }
            }
            KawaiSetLightingToModelPkts(model, lightParams);
            for (i = 0; i < model->partCount; i++) {
                parts[i].flags = 0;
            }
            switch (light->state) {
            case POINT_LIGHT_WAIT:
                if (++light->timer >= light->waitFrames) {
                    light->r = 1024;
                    light->g = 1024;
                    light->b = 1024;
                    light->phase = 0;
                    light->state = POINT_LIGHT_TURN1;
                }
                break;
            case POINT_LIGHT_TURN1:
                light->phase += light->phaseStep;
                if (light->phase >= 288) {
                    light->timer = 0;
                    light->r = 0;
                    light->g = 0;
                    light->b = 0;
                    light->state = POINT_LIGHT_BREAK;
                }
                break;
            case POINT_LIGHT_BREAK:
                if (++light->timer >= 10) {
                    light->r = 1024;
                    light->g = 1024;
                    light->b = 1024;
                    light->phase = 0;
                    light->state = POINT_LIGHT_TURN2;
                }
                break;
            case POINT_LIGHT_TURN2:
                light->phase += light->phaseStep;
                if (light->phase >= 288) {
                    light->timer = 0;
                    light->r = 0;
                    light->g = 0;
                    light->b = 0;
                    light->state = POINT_LIGHT_WAIT;
                }
                break;
            }
        }
        return 0;
    }
    }
    return 0;
}
#endif
