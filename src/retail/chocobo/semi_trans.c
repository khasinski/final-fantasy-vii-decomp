//! PSYQ=3.3

#include "chocobo_retail.h"

// Makes the packets of a model semi-transparent, with textures that ignore the light, or normal when params[0] is 0.
// The same as KawaiSetModelTransparency of the field engine; no other minigame has it.
// It updates both buffers, in the same primitive order as KawaiCreatePartPackets.
s32 ChocoboSetSemiTrans(FieldModel* model, u8* params) {
    FieldModelPart* parts;
    FieldModelPart* part;
    u8* packet;
    u32 i, buffer, j;
    u32 count, enabled;

    parts = (FieldModelPart*)(model->modelData + model->partsOffset);
    enabled = params[0];
    for (i = 0; i < model->partCount; i++) {
        part = &parts[i];
        for (buffer = 0; buffer < 2; buffer++) {
            packet = part->packets;
            if (buffer) {
                packet += part->packetBufferSize;
            }
#define SET_PACKET_MODE(kind)                                       \
    count = part->poly##kind##Count;                                \
    for (j = 0; j < count; packet += sizeof(POLY_##kind), j++) {    \
        setSemiTrans(packet, enabled);                              \
        setShadeTex(packet, enabled);                               \
    }
            SET_PACKET_MODE(GT4)
            SET_PACKET_MODE(GT3)
            SET_PACKET_MODE(FT4)
            SET_PACKET_MODE(FT3)
            SET_PACKET_MODE(F3)
            SET_PACKET_MODE(F4)
            SET_PACKET_MODE(G3)
            SET_PACKET_MODE(G4)
#undef SET_PACKET_MODE
        }
    }
    return 1;
}
