//! PSYQ=3.3 CC1=2.7.2 COMM=true

extern int g_SubCounterBase;
extern int g_SubCounterDelta;
extern unsigned char g_SubTensU;
extern unsigned char g_SubUnitsU;
extern unsigned int g_SubFirstSprite;
extern unsigned int g_SubSecondSprite;

void SubSetCounterDigits(void) {
    int digit;
    int value = g_SubCounterBase + g_SubCounterDelta;

    digit = value / 10;
    g_SubTensU = digit * 16;
    digit = value % 10;
    digit *= 16;
    g_SubUnitsU = digit;
}

// SPRT command and neutral/dim modulation colours.
void SubSelectIndicator(int first) {
    unsigned int a = 0x64808080;
    unsigned int b = 0x64202020;
    if (!first) {
        a = 0x64202020;
        b = 0x64808080;
    }
    g_SubFirstSprite = a;
    g_SubSecondSprite = b;
}
