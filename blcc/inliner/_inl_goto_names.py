from __future__ import annotations

from blcc import ast
from blcc.inliner._stmts_of import _stmts_of

def _inl_goto_names(body):
    """C identifiers the body's asm-gotos target."""
    names = set()
    for s in _stmts_of(body):
        if isinstance(s, ast.AsmStmt) and (s.goto_ or s.labels):
            names.update(s.labels)
    return names
