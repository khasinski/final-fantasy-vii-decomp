// The original is 1024 nops (4096 bytes, the size of the R3000A instruction cache) and
// jr $ra: running it replaces every cache line. It is called right after an effect overlay
// was loaded over the previous one and before the code in it is called. No C compiles to
// that; the library call with the same purpose is FlushCache. UNTESTED.
void func_800D19A8_flush(void) __asm__("FlushCache");
void func_800D19A8_c(void) __asm__("BattleFlushInstructionCache");
void func_800D19A8_c(void) {
    func_800D19A8_flush();
}
