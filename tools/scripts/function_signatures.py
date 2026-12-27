"""Known differences between external declarations. Show them with check_declarations.py --strict-functions."""

# The SDK headers, BIOS wrappers and individual PsyQ objects use different spellings or return types.
SDK = {
    "BreakDraw": {"int(void)", "unsigned long*(void)"},
    "ContinueDraw": {"void(unsigned long*, int)", "void(unsigned long*, unsigned long*)"},
    "SetIntrMask": {"unsigned short(unsigned short)", "int(int)"},
    "WaitEvent": {"long(long)", "void(int)"},
    "_SpuDataCallback": {"void(SpuTransferCallbackProc)", "void(void(?)*)"},
    "memcpy": {"void*(unsigned char*, unsigned char*, int)", "void*(void*, void*, int)"},
    "memmove": {"unsigned char*(unsigned char*, unsigned char*, int)", "void*(unsigned char*, unsigned char*, int)"},
    "strlen": {"int(char*)", "int(unsigned char*)"},
}

# The menu overlays pass whole registers to routines that narrow their inputs in MAIN.
# Changing the caller's prototype can insert masks or sign extensions in the original code.
MENU = {
    "SysMenuAddItem": {"void(int)", "void(unsigned short)"},
    "SysMenuDraw8widthFont": {"void(int, int, char*, int)", "void(short, short, unsigned char*, unsigned char)"},
    "SysMenuDrawProgressBar": {
        "void(int, int, int, int, int, int, int)",
        "void(short, short, short, short, unsigned char, unsigned char, unsigned char)",
    },
    "SysMenuDrawSingleFontLetter": {"void(int, int, int, int)", "void(short, short, int, unsigned char)"},
    "SysMenuDrawTexturedRect": {
        "void(short, short, short, short, short, short, short, short)",
        "void(short, short, unsigned char, unsigned char, short, short, short, short)",
        "void(short, short, int, int, int, int, short, int)",
    },
    "SysMenuGetInventoryRestrictionMask": {"int(int)", "unsigned short(int)"},
    "SysMenuRemoveItem": {"void(int)", "unsigned short(unsigned short)"},
    "SysMenuRequestAddWindow": {"void(char*, int)", "void(unsigned char*, char)"},
    # FIELD reads a result from an empty stub.
    "SysMenuSearchMateria": {"unsigned char(int, unsigned char)", "void(void)"},
}

# An effect can share code with another effect that uses a different view of the scratchpad.
TRAIL_CAPACITY = {"magic_lgirl": 8, "magic_tifa": 48, "magic_wep3": 10}
GLOW = {
    "MagicAddGlowModel": "void*(GlowWork*, int)",
    "MagicAddGlowQuads": "void*(GlowWork*, unsigned char*, GlowFaceList*, int)",
}
TUBE = {
    "MagicAddTube": "void(MagicTubeWork*, int, int, int)",
    "MagicProjectTube": "void(MagicTubeWork*, int, int)",
}
RIBBON = {
    "MagicProjectEdge": {"void(MagicTrailWork*, SVECTOR*, SVECTOR*)", "void(MagicRibbonWork*, SVECTOR*, SVECTOR*)"},
    "MagicAddTrailSegment": {"void(MagicTrailWork*, int, int)", "void(MagicRibbonWork*, int, int)"},
}


def reviewed_signatures(name, rows, group):
    """Match only the reviewed pair of signatures or the specific difference in a shared work area."""
    types = {shown for _, shown, _, _ in rows}
    # MAIN and BATTLE are also present when checking the effects that call them.
    if name in SDK or name in MENU or name == "SysGetRandomByteFromTable":
        if len(types) != len(rows):
            return False
        types.discard("void(?)")  # old declarations add no parameter information
        if name == "SysGetRandomByteFromTable" and group == "battle":
            # The SAMPLER battle caller uses the entire return register.
            return types == {"int(void)", "unsigned char(void)"}
        known = SDK.get(name, MENU.get(name, set()))
        return len(types) >= 2 and types <= known
    if len(rows) != 2:
        return False
    if group == "magic_sldfang":
        # The edge and ribbon routines share the leading points of the work area.
        return types == RIBBON.get(name)
    layouts = {layout for _, _, layout, _ in rows}
    if name == "MagicTrailPush" and group in TRAIL_CAPACITY and types == {"void(MagicTrail*, SVECTOR*)"}:
        # trail.c indexes the final array using the length stored at run time.
        changes = [(f"*[{TRAIL_CAPACITY[group]}]", "*[20]")]
    elif group == "magic_night" and types == {GLOW.get(name)}:
        # glow_model.c only uses the common prefix. The quad renderer supplies the three pad sizes.
        changes = [(f"unsigned char[{a}]", f"unsigned char[{b}]") for a, b in ((68, 8), (80, 104), (4, 132))]
    elif group == "magic_reazer" and types == {TUBE.get(name)}:
        # tube_line.c includes the long form of tube.h. The effect omits pad70.
        changes = [(";int[4];struct{short[3][3]", ";struct{short[3][3]")]
    else:
        return False
    for layout in layouts:
        changed = layout
        for before, after in changes:
            changed = changed.replace(before, after, 1)
        if changed != layout and changed in layouts:
            return True
    return False
