from __future__ import annotations

from blcc.lexer import DiagError
from blcc.types._fold_pure import _fold_pure

def _and_zero_side(n, tm) -> bool:
    """Is `ast.Binary(_, '&', _)` an AND with a folded-zero side whose OTHER
    operand may be dropped (so the whole node IS the constant 0)? A side that
    raises is simply not a constant — the caller then runs the shipped
    two-sided path and the LOUD law it carries (never a swallowed raise)."""
    for side, other in ((n.left, n.right), (n.right, n.left)):
        try:
            v = tm._fold_const(side, n)
        except DiagError:
            continue
        if v == 0:
            return _fold_pure(other, tm)
    return False
