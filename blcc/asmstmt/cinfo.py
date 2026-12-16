from __future__ import annotations

class CInfo:
    __slots__ = ("mods", "cls", "alt", "fixed", "match", "sym", "raw", "cc")

    def __init__(self):
        self.mods = ""          # subset of "+&" ("=" implicit unless +)
        self.cls = ""           # fixed r q m p g i I N n match cc
        self.alt = ""           # composite fallback class (rm/iq/Ir/qm)
        self.fixed = ""         # physical reg when cls == fixed
        self.match = None       # numeric matching index (S9)
        self.sym = None         # symbolic matching output name (S9)
        self.raw = ""
        self.cc = ""            # setcc mnemonic when cls == "cc"

    @property
    def is_out(self) -> bool:
        return "+" in self.mods

    @property
    def readwrite(self) -> bool:
        return "+" in self.mods

    @property
    def early(self) -> bool:
        return "&" in self.mods
