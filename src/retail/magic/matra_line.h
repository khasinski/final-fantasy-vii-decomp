// The body of a function that matra.c and reazer_line.c share. Nothing calls it.

// Draws a line between two points of the battle scene.
void MagicAddWorldLine(MagicTubeWork* work, SVECTOR* from, SVECTOR* to, s32 color) {
    LINE_G2* line;

    SetRotMatrix(&g_BattleWorldView);
    SetTransMatrix(&g_BattleWorldView);
    line = g_MagicPrimBuffer;
    work->otz = RotTransPers(from, (long*)&line->x0, (long*)&work->p, (long*)&work->flag);
    RotTransPers(to, (long*)&line->x1, (long*)&work->p, (long*)&work->flag);
    *(s32*)&line->r0 = color;
    *(s32*)&line->r1 = color;
    setlen(line, 4);
    line->code = 0x52;
    addPrim(&g_cDb->ot[work->otz >> 2], line);
    line++;
    g_MagicPrimBuffer = line;
}
