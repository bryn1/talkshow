from __future__ import annotations

from blcc.types import _FOLD_BARE_DECL, _fold_unsafe

# ---------------------------------------------------------------------------
def _fold_ok(n, k, fn_refs=None) -> bool:
    """May the constant control `k` (non-None) fold the `ast.If` `n` away —
    i.e. emit ONLY the arm `k` selects and discard the other? NAMED
    conservative refusals, all of them: the shipped emission rides."""
    keep = n.then if k != 0 else n.orelse
    drop = n.orelse if k != 0 else n.then
    if isinstance(keep, _FOLD_BARE_DECL) or isinstance(drop, _FOLD_BARE_DECL):
        return False
    return not _fold_unsafe(drop, fn_refs)
