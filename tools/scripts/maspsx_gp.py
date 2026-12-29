#!/usr/bin/env python3
"""maspsx with habits of the game's assembler and retail matching hooks.

A jump table is always reached with lui/addiu/addu/lw 0($at), even where other indexed loads fold %lo into
the load. In .bss each static variable is aligned to 4 and each global one by its size. When
FF7D_FUNCTION_SYMBOLS=1, each .ent also emits .weak so internal calls keep named relocations. For
ASPSX <= 2.21, a load-delay nop is inserted before li/lui that overwrites the loaded register.
"""
import os
import re
import runpy
import sys
from pathlib import Path

MASPSX = Path(__file__).resolve().parents[1] / "maspsx"
sys.path.insert(0, str(MASPSX))

import maspsx  # noqa: E402

_orig = maspsx.MaspsxProcessor.preprocess_lines


def preprocess_lines(self):
    _orig(self)
    out = []
    ours = self.addiu_at  # the SDK was assembled with a later one
    for line in self.lines:
        m = ours and re.match(r"lw\s+(\$\w+),(\$L\d+)\((\$\w+)\)$", line.strip())
        if m:
            d, lab, src = m.groups()
            out += [".set\tnoat", f"lui\t$at,%hi({lab})", f"addiu\t$at,$at,%lo({lab})",
                    f"addu\t$at,$at,{src}", f"lw\t{d},0($at)", ".set\tat", "nop"]
        else:
            out.append(line)
    self.lines = out


_orig_process = maspsx.MaspsxProcessor.process_lines


def process_lines(self):
    out = []
    in_bss = False
    jump_table = False
    # In a partial retail link two functions from a shared source file can
    # move independently. Ask GAS to keep named relocations for function
    # references. Local branch labels retain their ordinary section offsets.
    named_calls = os.getenv("FF7D_FUNCTION_SYMBOLS") == "1"
    for line in _orig_process(self):
        s = line.strip()
        # maspsx discards source .set directives around expanded jump tables.
        if self.addiu_at and s.startswith("lui\t$at,%hi($L"):
            jump_table = True
            out.append(".set noat")
        if jump_table and re.match(r"lw\s+\$\w+,0\(\$at\)$", s):
            jump_table = False
            out.extend((line, ".set at"))
            continue
        # Early ASPSX uses a MIPS II trap for INT_MIN / -1. Only this
        # instruction needs the wider ISA. Keep the object target at R3000.
        if self.div_uses_tge and s.startswith("tge\t"):
            out.extend((".set push", ".set mips2", line, ".set pop"))
            continue
        if named_calls and (entry := re.match(r"\.ent\s+([A-Za-z_.$][A-Za-z0-9_.$]*)", s)):
            out.append(f"\t.weak {entry[1]}")
        if s.startswith(".section") or s in (".text", ".data", ".rdata", ".sdata"):
            in_bss = s in (".section .bss", ".section .sbss")
        elif in_bss and s.startswith(".align"):
            continue
        elif in_bss and s.endswith(":"):
            name = s[:-1]
            size = self.sbss_entries.get(name) or self.bss_entries.get(name, 0)
            align = 2 if size >= 4 or name not in self.comm_symbols else 1 if size >= 2 else 0
            if align:
                out.append(f"\t.align {align}")
        out.append(line)
    return out


_orig_loads = maspsx.line_loads_from_reg


def line_loads_from_reg(line: str, r_source: str, loads_to_reg=False) -> bool:
    if _orig_loads(line, r_source, loads_to_reg=loads_to_reg):
        return True
    # ASPSX <= 2.21 (nop_lw_lw=True) also emits a load-delay nop when a load to
    # $r is immediately followed by li/lui overwriting the same $r (R3000 WAW hazard).
    if loads_to_reg:
        s = maspsx.strip_comments(line)
        if re.match(rf"^(?:li|lui)\s+{re.escape(r_source)}\s*,", s):
            return True
    return False


maspsx.line_loads_from_reg = line_loads_from_reg
maspsx.MaspsxProcessor.preprocess_lines = preprocess_lines
maspsx.MaspsxProcessor.process_lines = process_lines
sys.argv[0] = str(MASPSX / "maspsx.py")
runpy.run_path(str(MASPSX / "maspsx.py"), run_name="__main__")
