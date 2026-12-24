//! PSYQ=3.5
// Provenance: parasite-eve-decomp (src/main/psyq/libgte/fog_02.c), see docs/sdk-sources.md.

void SetDQA(int iDQA);
void SetDQB(long iDQB);

void SetFogNearFar(int near, int far, int h) {
    int range;
    int depth_scale;
    int dqa;
    int dqb_base;
    int dqb;
    int h_reg;
    range = far - near;
    h_reg = h;
    if (range < 100) {
        return;
    }

    depth_scale = (-near * far) / range;
    dqb_base = (far << 12) / range;
    dqa = (depth_scale << 8) / h_reg;
    dqb = dqb_base << 12;

    if (dqa < -0x8000) {
        dqa = -0x8000;
    }
    if (dqa > 0x7FFF) {
        dqa = 0x7FFF;
    }

    SetDQA(dqa);
    SetDQB(dqb);
}
