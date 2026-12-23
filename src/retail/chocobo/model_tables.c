#include "chocobo_retail.h"

// The models are followed in RAM by their packets. The two courses have different model files.
u8* g_ChocoboLight = (u8*)0x1F800000;
ChocoboModelTable g_ChocoboModelTable = {(FieldModelData*)0x80190000};
CVECTOR g_ChocoboMountLight[NUM_CHOCOBO] = {
    {0, 80, 0}, {0, 0, 80}, {80, 20, 40}, {80, 216, 216}, {40, 216, 80}, {80, 80, 80},
};
CVECTOR g_ChocoboPlayerLight[5] = {
    {80, 80, 0}, {0, 80, 0}, {0, 80, 80}, {176, 176, 176}, {99, 47, 139},
};
CVECTOR g_ChocoboPlayerLightAlt[5] = {
    {80, 80, 0}, {0, 80, 0}, {0, 80, 80}, {176, 176, 176}, {51, 9, 229},
};
