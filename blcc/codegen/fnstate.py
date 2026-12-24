from __future__ import annotations

from typing import Dict, List

class _FnState:
    def __init__(self, name: str):
        self.name = name
        self.lines: List[str] = []
        # M4 W-AB COMMIT-0 (MC 12783): the entry CARRIES its raw declared
        # type (slot 2, and slot 3 = "param" for parameters) so the
        # const-store door resolves a store root without a parallel
        # registry to drift — the block save/restore snapshots below
        # move the WHOLE dict, and the raw type rides with the object.
        # Layout/emission keep reading [0]/[1] exactly as before.
        self.locals: Dict[str, tuple] = {}
        # §1c (MC 12486): function-scope `static` locals — name to
        # (asm-symbol, type, init, raw declared type). Checked BEFORE
        # locals/globals everywhere: the static local SHADOWS the
        # same-name global (gcc w4 law).
        self.statics: Dict[str, tuple] = {}
        self.frame = 0
        # Lowest frame extent that must remain allocated.  Inline argument
        # evaluation can create storage whose address escapes the splice;
        # the floor keeps those slots out of later reuse, including through
        # nested splices.  Inline parameter/body slots stay reclaimable.
        self.frame_floor = 0
        self.temp_top = 0
        self.temp_high = 0
        self.epilogue = ".Lep"
        self.var_save = None      # §2.7: rbp offset of the 48-byte area
        # M3 §3.10 (L10): name → (shadow-slot rbp off, reg, STABLE?, type)
        # for `register … asm("reg")` bind vars declared in THIS function
        # (shadow slots are hidden locals — never .bss); reg → hidden
        # callee-saved save slot for the §3.6-T bracket of this function.
        self.regasms: Dict[str, tuple] = {}
        self.asm_t: Dict[str, int] = {}
