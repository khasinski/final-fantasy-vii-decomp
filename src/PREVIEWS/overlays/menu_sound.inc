// Plays a menu sound in both channels.
static void PlaySfx(u16 id) {
    g_AkaoCmd.opcode = AKAO_PLAY_MENU_SOUND;
    g_AkaoCmd.params[0] = id;
    g_AkaoCmd.params[1] = id;
    AkaoExec();
}
