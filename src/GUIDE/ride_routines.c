//! PSYQ=4.0 G=8 COMM=true CC1=2.6.3
#include "model_routines.h"

// Chooses the polygon routines of GsSortObject4J, and with that the ones that are linked.
extern ModelRoutines GsFCALL4;

extern LitRoutine GsTMDfastF3GL, GsTMDfastF3GLFG, GsTMDfastF3GNL, GsTMDfastF3M, GsTMDfastF3MFG, GsTMDfastF4GL,
    GsTMDfastF4GLFG, GsTMDfastF4GNL, GsTMDfastF4M, GsTMDfastF4MFG, GsTMDfastG3GL, GsTMDfastG3GLFG, GsTMDfastG3GNL,
    GsTMDfastG3M, GsTMDfastG3MFG, GsTMDfastG4GL, GsTMDfastG4GLFG, GsTMDfastG4GNL, GsTMDfastG4M, GsTMDfastG4MFG,
    GsTMDfastTF3L, GsTMDfastTF3M, GsTMDfastTF3MFG, GsTMDfastTF4L, GsTMDfastTF4M, GsTMDfastTF4MFG, GsTMDfastTG3M,
    GsTMDfastTG3MFG, GsTMDfastTG4M, GsTMDfastTG4MFG, dmyGsTMDdivF3L, dmyGsTMDdivF3LFG, dmyGsTMDdivF3NL, dmyGsTMDdivF4L,
    dmyGsTMDdivF4LFG, dmyGsTMDdivF4NL, dmyGsTMDdivG3L, dmyGsTMDdivG3LFG, dmyGsTMDdivG3NL, dmyGsTMDdivG4L,
    dmyGsTMDdivG4LFG, dmyGsTMDdivG4NL, dmyGsTMDdivTF3L, dmyGsTMDdivTF3LFG, dmyGsTMDdivTF3NL, dmyGsTMDdivTF4L,
    dmyGsTMDdivTF4LFG, dmyGsTMDdivTF4NL, dmyGsTMDdivTG3L, dmyGsTMDdivTG3LFG, dmyGsTMDdivTG3NL, dmyGsTMDdivTG4L,
    dmyGsTMDdivTG4LFG, dmyGsTMDdivTG4NL, dmyGsTMDfastF3NL, dmyGsTMDfastF4NL, dmyGsTMDfastG3NL, dmyGsTMDfastG4NL,
    dmyGsTMDfastTF3NL, dmyGsTMDfastTF4NL, dmyGsTMDfastTG3NL, dmyGsTMDfastTG4NL;
extern UnlitRoutine GsTMDfastNF3, GsTMDfastNF4, GsTMDfastTNF3, GsTMDfastTNF4, GsTMDfastTNG3, GsTMDfastTNG4,
    dmyGsTMDdivNF3, dmyGsTMDdivNF4, dmyGsTMDdivNG3, dmyGsTMDdivNG4, dmyGsTMDdivTNF3, dmyGsTMDdivTNF4, dmyGsTMDdivTNG3,
    dmyGsTMDdivTNG4, dmyGsTMDfastNG3, dmyGsTMDfastNG4, dmyGsTMDfastTNF3, dmyGsTMDfastTNG3, dmyGsTMDfastTNG4;

// The table for models without fog whose textured triangles are lit without a material.
void GuideUseTexturedRoutines(void) {
    GsFCALL4.polygons[KIND_F3].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastF3M;
    GsFCALL4.polygons[KIND_G3].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastG3M;
    GsFCALL4.polygons[KIND_TF3].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastTF3L;
    GsFCALL4.polygons[KIND_TG3].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastTG3M;
    GsFCALL4.polygons[KIND_F4].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastF4M;
    GsFCALL4.polygons[KIND_G4].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastG4M;
    GsFCALL4.polygons[KIND_TF4].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastTF4L;
    GsFCALL4.polygons[KIND_TG4].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastTG4M;
    GsFCALL4.gradients[GRADIENT_F3][LIGHT_NORMAL] = GsTMDfastF3GL;
    GsFCALL4.gradients[GRADIENT_F3][LIGHT_FOG] = GsTMDfastF3GLFG;
    GsFCALL4.gradients[GRADIENT_F3][LIGHT_NONE] = GsTMDfastF3GNL;
    GsFCALL4.gradients[GRADIENT_G3][LIGHT_NORMAL] = GsTMDfastG3GL;
    GsFCALL4.gradients[GRADIENT_G3][LIGHT_FOG] = GsTMDfastG3GLFG;
    GsFCALL4.gradients[GRADIENT_G3][LIGHT_NONE] = GsTMDfastG3GNL;
    GsFCALL4.gradients[GRADIENT_F4][LIGHT_NORMAL] = GsTMDfastF4GL;
    GsFCALL4.gradients[GRADIENT_F4][LIGHT_FOG] = GsTMDfastF4GLFG;
    GsFCALL4.gradients[GRADIENT_F4][LIGHT_NONE] = GsTMDfastF4GNL;
    GsFCALL4.gradients[GRADIENT_G4][LIGHT_NORMAL] = GsTMDfastG4GL;
    GsFCALL4.gradients[GRADIENT_G4][LIGHT_FOG] = GsTMDfastG4GLFG;
    GsFCALL4.gradients[GRADIENT_G4][LIGHT_NONE] = GsTMDfastG4GNL;
}

// The table for models without fog, some of whose textured polygons have no light.
void GuideUseUnlitRoutines(void) {
    GsFCALL4.polygons[KIND_F3].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastF3M;
    GsFCALL4.polygons[KIND_G3].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastG3M;
    GsFCALL4.polygons[KIND_TF3].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastTF3M;
    GsFCALL4.polygons[KIND_TG3].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastTG3M;
    GsFCALL4.polygons[KIND_F4].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastF4M;
    GsFCALL4.polygons[KIND_G4].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastG4M;
    GsFCALL4.polygons[KIND_TF4].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastTF4M;
    GsFCALL4.polygons[KIND_TG4].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastTG4M;
    GsFCALL4.polygons[KIND_TF3].unlit[DIVIDE_NONE] = GsTMDfastTNF3;
    GsFCALL4.polygons[KIND_TG3].unlit[DIVIDE_NONE] = GsTMDfastTNG3;
    GsFCALL4.polygons[KIND_TF4].unlit[DIVIDE_NONE] = GsTMDfastTNF4;
    GsFCALL4.polygons[KIND_TG4].unlit[DIVIDE_NONE] = GsTMDfastTNG4;
    GsFCALL4.gradients[GRADIENT_F3][LIGHT_NORMAL] = GsTMDfastF3GL;
    GsFCALL4.gradients[GRADIENT_F3][LIGHT_FOG] = GsTMDfastF3GLFG;
    GsFCALL4.gradients[GRADIENT_F3][LIGHT_NONE] = GsTMDfastF3GNL;
    GsFCALL4.gradients[GRADIENT_G3][LIGHT_NORMAL] = GsTMDfastG3GL;
    GsFCALL4.gradients[GRADIENT_G3][LIGHT_FOG] = GsTMDfastG3GLFG;
    GsFCALL4.gradients[GRADIENT_G3][LIGHT_NONE] = GsTMDfastG3GNL;
    GsFCALL4.gradients[GRADIENT_F4][LIGHT_NORMAL] = GsTMDfastF4GL;
    GsFCALL4.gradients[GRADIENT_F4][LIGHT_FOG] = GsTMDfastF4GLFG;
    GsFCALL4.gradients[GRADIENT_F4][LIGHT_NONE] = GsTMDfastF4GNL;
    GsFCALL4.gradients[GRADIENT_G4][LIGHT_NORMAL] = GsTMDfastG4GL;
    GsFCALL4.gradients[GRADIENT_G4][LIGHT_FOG] = GsTMDfastG4GLFG;
    GsFCALL4.gradients[GRADIENT_G4][LIGHT_NONE] = GsTMDfastG4GNL;
}

// The full table. The routines that the models do not need are the ones that only print their names.
void GuideUseAllRoutines(void) {
    GsFCALL4.polygons[KIND_F3].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastF3M;
    GsFCALL4.polygons[KIND_F3].lit[DIVIDE_NONE][LIGHT_FOG] = GsTMDfastF3MFG;
    GsFCALL4.polygons[KIND_F3].lit[DIVIDE_NONE][LIGHT_NONE] = dmyGsTMDfastF3NL;
    GsFCALL4.polygons[KIND_F3].lit[DIVIDE][LIGHT_NORMAL] = dmyGsTMDdivF3L;
    GsFCALL4.polygons[KIND_F3].lit[DIVIDE][LIGHT_FOG] = dmyGsTMDdivF3LFG;
    GsFCALL4.polygons[KIND_F3].lit[DIVIDE][LIGHT_NONE] = dmyGsTMDdivF3NL;
    GsFCALL4.polygons[KIND_F3].unlit[DIVIDE_NONE] = GsTMDfastNF3;
    GsFCALL4.polygons[KIND_F3].unlit[DIVIDE] = dmyGsTMDdivNF3;
    GsFCALL4.polygons[KIND_G3].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastG3M;
    GsFCALL4.polygons[KIND_G3].lit[DIVIDE_NONE][LIGHT_FOG] = GsTMDfastG3MFG;
    GsFCALL4.polygons[KIND_G3].lit[DIVIDE_NONE][LIGHT_NONE] = dmyGsTMDfastG3NL;
    GsFCALL4.polygons[KIND_G3].lit[DIVIDE][LIGHT_NORMAL] = dmyGsTMDdivG3L;
    GsFCALL4.polygons[KIND_G3].lit[DIVIDE][LIGHT_FOG] = dmyGsTMDdivG3LFG;
    GsFCALL4.polygons[KIND_G3].lit[DIVIDE][LIGHT_NONE] = dmyGsTMDdivG3NL;
    GsFCALL4.polygons[KIND_G3].unlit[DIVIDE_NONE] = dmyGsTMDfastNG3;
    GsFCALL4.polygons[KIND_G3].unlit[DIVIDE] = dmyGsTMDdivNG3;
    GsFCALL4.polygons[KIND_TF3].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastTF3M;
    GsFCALL4.polygons[KIND_TF3].lit[DIVIDE_NONE][LIGHT_FOG] = GsTMDfastTF3MFG;
    GsFCALL4.polygons[KIND_TF3].lit[DIVIDE_NONE][LIGHT_NONE] = dmyGsTMDfastTF3NL;
    GsFCALL4.polygons[KIND_TF3].lit[DIVIDE][LIGHT_NORMAL] = dmyGsTMDdivTF3L;
    GsFCALL4.polygons[KIND_TF3].lit[DIVIDE][LIGHT_FOG] = dmyGsTMDdivTF3LFG;
    GsFCALL4.polygons[KIND_TF3].lit[DIVIDE][LIGHT_NONE] = dmyGsTMDdivTF3NL;
    GsFCALL4.polygons[KIND_TF3].unlit[DIVIDE_NONE] = dmyGsTMDfastTNF3;
    GsFCALL4.polygons[KIND_TF3].unlit[DIVIDE] = dmyGsTMDdivTNF3;
    GsFCALL4.polygons[KIND_TG3].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastTG3M;
    GsFCALL4.polygons[KIND_TG3].lit[DIVIDE_NONE][LIGHT_FOG] = GsTMDfastTG3MFG;
    GsFCALL4.polygons[KIND_TG3].lit[DIVIDE_NONE][LIGHT_NONE] = dmyGsTMDfastTG3NL;
    GsFCALL4.polygons[KIND_TG3].lit[DIVIDE][LIGHT_NORMAL] = dmyGsTMDdivTG3L;
    GsFCALL4.polygons[KIND_TG3].lit[DIVIDE][LIGHT_FOG] = dmyGsTMDdivTG3LFG;
    GsFCALL4.polygons[KIND_TG3].lit[DIVIDE][LIGHT_NONE] = dmyGsTMDdivTG3NL;
    GsFCALL4.polygons[KIND_TG3].unlit[DIVIDE_NONE] = dmyGsTMDfastTNG3;
    GsFCALL4.polygons[KIND_TG3].unlit[DIVIDE] = dmyGsTMDdivTNG3;
    GsFCALL4.polygons[KIND_F4].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastF4M;
    GsFCALL4.polygons[KIND_F4].lit[DIVIDE_NONE][LIGHT_FOG] = GsTMDfastF4MFG;
    GsFCALL4.polygons[KIND_F4].lit[DIVIDE_NONE][LIGHT_NONE] = dmyGsTMDfastF4NL;
    GsFCALL4.polygons[KIND_F4].lit[DIVIDE][LIGHT_NORMAL] = dmyGsTMDdivF4L;
    GsFCALL4.polygons[KIND_F4].lit[DIVIDE][LIGHT_FOG] = dmyGsTMDdivF4LFG;
    GsFCALL4.polygons[KIND_F4].lit[DIVIDE][LIGHT_NONE] = dmyGsTMDdivF4NL;
    GsFCALL4.polygons[KIND_F4].unlit[DIVIDE_NONE] = GsTMDfastNF4;
    GsFCALL4.polygons[KIND_F4].unlit[DIVIDE] = dmyGsTMDdivNF4;
    GsFCALL4.polygons[KIND_G4].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastG4M;
    GsFCALL4.polygons[KIND_G4].lit[DIVIDE_NONE][LIGHT_FOG] = GsTMDfastG4MFG;
    GsFCALL4.polygons[KIND_G4].lit[DIVIDE_NONE][LIGHT_NONE] = dmyGsTMDfastG4NL;
    GsFCALL4.polygons[KIND_G4].lit[DIVIDE][LIGHT_NORMAL] = dmyGsTMDdivG4L;
    GsFCALL4.polygons[KIND_G4].lit[DIVIDE][LIGHT_FOG] = dmyGsTMDdivG4LFG;
    GsFCALL4.polygons[KIND_G4].lit[DIVIDE][LIGHT_NONE] = dmyGsTMDdivG4NL;
    GsFCALL4.polygons[KIND_G4].unlit[DIVIDE_NONE] = dmyGsTMDfastNG4;
    GsFCALL4.polygons[KIND_G4].unlit[DIVIDE] = dmyGsTMDdivNG4;
    GsFCALL4.polygons[KIND_TF4].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastTF4M;
    GsFCALL4.polygons[KIND_TF4].lit[DIVIDE_NONE][LIGHT_FOG] = GsTMDfastTF4MFG;
    GsFCALL4.polygons[KIND_TF4].lit[DIVIDE_NONE][LIGHT_NONE] = dmyGsTMDfastTF4NL;
    GsFCALL4.polygons[KIND_TF4].lit[DIVIDE][LIGHT_NORMAL] = dmyGsTMDdivTF4L;
    GsFCALL4.polygons[KIND_TF4].lit[DIVIDE][LIGHT_FOG] = dmyGsTMDdivTF4LFG;
    GsFCALL4.polygons[KIND_TF4].lit[DIVIDE][LIGHT_NONE] = dmyGsTMDdivTF4NL;
    GsFCALL4.polygons[KIND_TF4].unlit[DIVIDE_NONE] = GsTMDfastTNF4;
    GsFCALL4.polygons[KIND_TF4].unlit[DIVIDE] = dmyGsTMDdivTNF4;
    GsFCALL4.polygons[KIND_TG4].lit[DIVIDE_NONE][LIGHT_NORMAL] = GsTMDfastTG4M;
    GsFCALL4.polygons[KIND_TG4].lit[DIVIDE_NONE][LIGHT_FOG] = GsTMDfastTG4MFG;
    GsFCALL4.polygons[KIND_TG4].lit[DIVIDE_NONE][LIGHT_NONE] = dmyGsTMDfastTG4NL;
    GsFCALL4.polygons[KIND_TG4].lit[DIVIDE][LIGHT_NORMAL] = dmyGsTMDdivTG4L;
    GsFCALL4.polygons[KIND_TG4].lit[DIVIDE][LIGHT_FOG] = dmyGsTMDdivTG4LFG;
    GsFCALL4.polygons[KIND_TG4].lit[DIVIDE][LIGHT_NONE] = dmyGsTMDdivTG4NL;
    GsFCALL4.polygons[KIND_TG4].unlit[DIVIDE_NONE] = dmyGsTMDfastTNG4;
    GsFCALL4.polygons[KIND_TG4].unlit[DIVIDE] = dmyGsTMDdivTNG4;
    GsFCALL4.gradients[GRADIENT_F3][LIGHT_NORMAL] = GsTMDfastF3GL;
    GsFCALL4.gradients[GRADIENT_F3][LIGHT_FOG] = GsTMDfastF3GLFG;
    GsFCALL4.gradients[GRADIENT_F3][LIGHT_NONE] = GsTMDfastF3GNL;
    GsFCALL4.gradients[GRADIENT_G3][LIGHT_NORMAL] = GsTMDfastG3GL;
    GsFCALL4.gradients[GRADIENT_G3][LIGHT_FOG] = GsTMDfastG3GLFG;
    GsFCALL4.gradients[GRADIENT_G3][LIGHT_NONE] = GsTMDfastG3GNL;
    GsFCALL4.gradients[GRADIENT_F4][LIGHT_NORMAL] = GsTMDfastF4GL;
    GsFCALL4.gradients[GRADIENT_F4][LIGHT_FOG] = GsTMDfastF4GLFG;
    GsFCALL4.gradients[GRADIENT_F4][LIGHT_NONE] = GsTMDfastF4GNL;
    GsFCALL4.gradients[GRADIENT_G4][LIGHT_NORMAL] = GsTMDfastG4GL;
    GsFCALL4.gradients[GRADIENT_G4][LIGHT_FOG] = GsTMDfastG4GLFG;
    GsFCALL4.gradients[GRADIENT_G4][LIGHT_NONE] = GsTMDfastG4GNL;
}
