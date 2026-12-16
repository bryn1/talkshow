from __future__ import annotations

from typing import List

def decode_string_raw(tok: str) -> str:
    """Stringify keeps the operand's bytes but escapes quote/backslash — the
    WHOLE token including its own quotes (gcc: `"a"` stringifies to `"\"a\""`)."""
    out: List[str] = []
    for c in tok:
        if c in '"\\':
            out.append("\\")
        out.append(c)
    return "".join(out)
