from __future__ import annotations

from typing import Tuple

from blcc.asmstmt.constraint_tables import _REG_ALIAS

def norm_clobber(name: str) -> Tuple[str, ...]:
    """Resolve one clobber-section string to normalized tokens:
    ("memory",) | ("cc",) | (phys-reg,). ValueError = the caller raises the
    §8 `asm:` diagnostic NAMING THE CLOBBER (§3.2-N(4): UNKNOWN = loud,
    NEVER silently dropped). Legacy 16/32-bit spellings ride the measured
    table (uaccess.h:225 "ebx", msr.h:234 "ecx", hypercall "flags"→cc)."""
    s = name.strip()
    if s.startswith("%"):
        s = s[1:]
    low = s.lower()
    if low == "memory":
        return ("memory",)
    if low in ("cc", "flags"):                  # flags → cc class (§N(3))
        return ("cc",)
    if low in _REG_ALIAS:
        return (_REG_ALIAS[low],)
    raise ValueError(name)
