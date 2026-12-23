static void DrawElementPage(s32 x, s32 y) {
    s32 row;
    s32 i;
    s32 active;
    s32 index;
    s32 labelX;
    s32 labelY;
    s32 baseY;
    u8* label;

    switch (g_StatPage) {
    case 1:
        SysMenuDrawString(x - 16, y - 16, g_StatElementLabels[0], 5);
        SysMenuDrawString(x, y, g_StatElementLabels[2], 5);
        SysMenuDrawString(x, y + 34, g_StatElementLabels[4], 5);
        SysMenuDrawString(x, y + 68, g_StatElementLabels[5], 5);
        SysMenuDrawString(x, y + 102, g_StatElementLabels[6], 5);
        for (row = 0, baseY = y; row < 4; row++) {
            labelX = x + ELEMENT_MARGIN;
            for (i = 0, index = 0, labelY = baseY; i < NUM_ELEMENTS; i++, index += ELEMENT_NAME_SIZE) {
                u32 mask = 1U << i;

                // The original compiler keeps the shift operand in t0 across this scope.
                {
                    switch (row) {
                    case 0:
                        active = g_ActiveCharacters[g_StatPartySlot].physicalAttackElements & mask;
                        break;
                    case 1:
                        active = g_ActiveCharacters[g_StatPartySlot].halvedElements & mask;
                        break;
                    case 2:
                        active = g_ActiveCharacters[g_StatPartySlot].nullifiedElements & mask;
                        break;
                    case 3:
                        active = g_ActiveCharacters[g_StatPartySlot].absorbedElements & mask;
                        break;
                    }
                }
                label = (u8*)g_StatElementNames + index;
                if (SysGetSingleStringWidth(label) + labelX > 350) {
                    labelY += 14;
                    labelX = x + ELEMENT_MARGIN;
                }
                SysMenuDrawString(labelX, labelY, label, active ? 7 : 0);
                labelX += 10 + SysGetSingleStringWidth(label);
            }
            baseY += 34;
        }
        break;
    case 2:
        x -= 16;
        y -= 2;
        SysMenuDrawString(x - 14, y - 14, g_StatElementLabels[1], 5);
        SysMenuDrawString(x - 10, y, g_StatElementLabels[2], 5);
        SysMenuDrawString(x - 10, y + 72, g_StatElementLabels[3], 5);
        for (row = 0, baseY = y; row < 2; row++) {
            labelX = x + STATUS_MARGIN;
#ifdef STAT_POLYS_FOR_IMMUNITIES
            if (row == 1) {
                SysMenuSavePoly();
                SysMenuSetPoly(g_StatStatusPolys[g_MenuRenderBufferIndex]);
            }
#endif
            for (i = 0, index = 0, labelY = baseY; i < NUM_STATUSES; i++, index += 20) {
                u32 mask;

                if (i == 19) {
                    continue;
                }
                mask = 1U << i;
                switch (row) {
                case 0:
                    active = g_ActiveCharacters[g_StatPartySlot].physicalAttackStatuses & mask;
                    break;
                case 1:
                    active = g_ActiveCharacters[g_StatPartySlot].immuneStatuses & mask;
                    break;
                }
                label = (u8*)&g_StatStatusNames + index;
                if (SysGetSingleStringWidth(label) + labelX > STATUS_RIGHT) {
                    labelY += 14;
                    labelX = x + STATUS_MARGIN;
                }
                SysMenuDrawString(labelX + STATUS_INDENT, labelY, label, active ? 7 : 0);
                labelX += 6 + SysGetSingleStringWidth(label);
            }
            baseY += 72;
        }
#ifdef STAT_POLYS_FOR_IMMUNITIES
        SysMenuRestorePoly();
#endif
        break;
    }
}
