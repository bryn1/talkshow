from __future__ import annotations

from typing import Optional

from blcc.asmstmt._loud import _loud
from blcc.asmstmt.constraint_tables import _HIGH8, _NAMES, _WIDX

def reg_name(reg: str, width: int, mod: Optional[str] = None,
             at=None) -> str:
    """S3.5: assigned physical reg printed at a C width / size modifier.
    %b/%w/%q/%k map onto the width table; %h = legacy high byte only
    (ah/ch/dh/bh -- r8+ LOUD, never silent); unknown reg = LOUD."""
    if mod == "h":
        if reg not in _HIGH8:
            _loud(at, "'%h' (high byte) exists only for the legacy regs "
                      "(ah/ch/dh/bh); '%{}' has none -- S3.5 LOUD".format(
                          reg), "%h")
        return _HIGH8[reg]
    if mod == "b":
        width = 1
    elif mod == "k":
        # M4 W-O (MC 12690), MEASURED at REC (probe kmod): `%k` prints
        # the 32-BIT name of the assigned register (gcc `movl %edi`);
        # the tip mapped it to the BYTE width — `%cl`, a wrong value
        # (and `%cl not allowed with cmpxchgl' in the dead-arm family).
        # The loose W-M pin (test_asm_m1 %k leg) still matches %edi.
        width = 4
    elif mod == "w":
        width = 2
    elif mod == "q":
        width = 8
    names = _NAMES.get(reg)
    if names is None or width not in _WIDX:
        _loud(at, "no S3.5 register name for '%{}' at width {}".format(
            reg, width), "%" + reg)
    return names[_WIDX[width]]
