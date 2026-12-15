from __future__ import annotations

import dataclasses

from blcc import ast

def _w20_qualified(ty, qual) -> bool:
    """Does a declared type carry `qual` anywhere (M4 W20 DCE-1 ROOT-3)?
    Conservative on purpose: the emitter folds a READ of the local, and a
    `volatile` read must never be answered from a map no matter where the
    qualifier sits in the type."""
    stack = [ty]
    while stack:
        cur = stack.pop()
        if isinstance(cur, (list, tuple)):
            stack.extend(cur)
            continue
        if isinstance(cur, ast.Qualified) and cur.qual == qual:
            return True
        if dataclasses.is_dataclass(cur) and not isinstance(cur, type):
            for f in cur.__dataclass_fields__:
                v = getattr(cur, f, None)
                if v is not None and v is not cur:
                    stack.append(v)
    return False
