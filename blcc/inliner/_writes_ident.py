from __future__ import annotations

from blcc import ast

def _writes_ident(e):
    """Param-name written by this expression (assign / ++ / --), else None."""
    if isinstance(e, (ast.Assign, ast.AssignOp)):
        t = e.target
        while isinstance(t, ast.Cast):
            t = t.operand
        if isinstance(t, ast.Ident):
            return t.name
    if isinstance(e, ast.IncDec) and isinstance(e.operand, ast.Ident):
        return e.operand.name
    return None
