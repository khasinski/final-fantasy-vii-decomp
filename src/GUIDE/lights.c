//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "frame.h"

typedef struct {
    GuideLight lights[3];
    s16 ambient[3];
} GuideLighting;

extern GuideLight g_DirectionalLights[3];
extern s32 g_Light[3];
volatile s32 g_UnpackState;

s32 GuideUnpackStatus(void) { return g_UnpackState; }

void GuideApplyLighting(GuideLighting* preset) {
    g_DirectionalLights[0] = preset->lights[0];
    g_DirectionalLights[1] = preset->lights[1];
    g_DirectionalLights[2] = preset->lights[2];
    g_Light[0] = preset->ambient[0];
    g_Light[1] = preset->ambient[1];
    g_Light[2] = preset->ambient[2];
    GuideSetLight(0, &g_DirectionalLights[0]);
    GuideSetLight(1, &g_DirectionalLights[1]);
    GuideSetLight(2, &g_DirectionalLights[2]);
    GuideSetAmbient(g_Light[0], g_Light[1], g_Light[2]);
}

void GuideInitLights(s32 mode, s32 intensity) {
    g_Light[0] = g_Light[1] = g_Light[2] = 1024;
    GuideSetAmbient(1024, 1024, 1024);
    if (mode == 0) {
        g_DirectionalLights[0].x = 2;
        g_DirectionalLights[0].y = 1;
        g_DirectionalLights[0].z = 1;
        g_DirectionalLights[0].r = g_DirectionalLights[0].g = g_DirectionalLights[0].b = intensity;
        GuideSetLight(0, &g_DirectionalLights[0]);
        g_DirectionalLights[1].x = 200;
        g_DirectionalLights[1].y = 0;
        g_DirectionalLights[1].z = -1;
        g_DirectionalLights[1].r = g_DirectionalLights[1].g = g_DirectionalLights[1].b = intensity;
        GuideSetLight(1, &g_DirectionalLights[1]);
        g_DirectionalLights[2].x = -20;
        g_DirectionalLights[2].y = 20;
        g_DirectionalLights[2].z = 100;
        g_DirectionalLights[2].r = g_DirectionalLights[2].g = g_DirectionalLights[2].b = intensity;
        GuideSetLight(2, &g_DirectionalLights[2]);
    } else {
        g_DirectionalLights[0].x = 200;
        g_DirectionalLights[0].y = 100;
        g_DirectionalLights[0].z = 0;
        g_DirectionalLights[0].r = intensity;
        g_DirectionalLights[0].g = 0;
        g_DirectionalLights[0].b = 0;
        GuideSetLight(0, &g_DirectionalLights[0]);
        g_DirectionalLights[1].x = -200;
        g_DirectionalLights[1].y = 100;
        g_DirectionalLights[1].z = 0;
        g_DirectionalLights[1].r = 0;
        g_DirectionalLights[1].g = 0;
        g_DirectionalLights[1].b = intensity;
        GuideSetLight(1, &g_DirectionalLights[1]);
        g_DirectionalLights[2].x = 0;
        g_DirectionalLights[2].y = -200;
        g_DirectionalLights[2].z = 0;
        g_DirectionalLights[2].r = 0;
        g_DirectionalLights[2].g = intensity;
        g_DirectionalLights[2].b = 0;
        GuideSetLight(2, &g_DirectionalLights[2]);
    }
}
