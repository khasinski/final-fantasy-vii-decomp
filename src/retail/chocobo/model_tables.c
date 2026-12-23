#include "chocobo_retail.h"

// The models are followed in RAM by their packets. The two courses have different model files.
u8* g_ChocoboLightParams = (u8*)0x1F800000;
FieldModelData* g_ChocoboModelData = (FieldModelData*)0x80190000;
// Signed amounts that are added to the colours of a model: positive tints it, negative darkens it.
ChocoboLight g_ChocoboMountLight[NUM_CHOCOBO] = {
    {0, 80, 0}, {0, 0, 80}, {80, 20, 40}, {80, -40, -40}, {40, -40, 80}, {80, 80, 80},
};
ChocoboLight g_ChocoboPlayerLight[5] = {
    {80, 80, 0}, {0, 80, 0}, {0, 80, 80}, {-80, -80, -80}, {99, 47, -117},
};
ChocoboLight g_ChocoboPlayerLightAlt[5] = {
    {80, 80, 0}, {0, 80, 0}, {0, 80, 80}, {-80, -80, -80}, {51, 9, -27},
};
