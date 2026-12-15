from __future__ import annotations

from blcc import ast
from blcc.inliner._g_descend import _g_descend

def _g_calls(body):
    """Every direct-call callee name anywhere in the tree."""
    return {n.callee.name for n in _g_descend(body)
            if isinstance(n, ast.Call) and isinstance(n.callee,
                                                     ast.Ident)}
