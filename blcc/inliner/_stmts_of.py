from __future__ import annotations

from blcc.types import stmt_children
from blcc.inliner._is_stmt import _is_stmt

# --------------------------------------------------------------- walkers --

def _stmts_of(body):
    out, stack = [], [body]
    while stack:
        s = stack.pop()
        if s is None or not _is_stmt(s):
            continue
        out.append(s)
        stack.extend(stmt_children(s))
    return out
