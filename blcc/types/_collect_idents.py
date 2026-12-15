from __future__ import annotations

import dataclasses

from blcc import ast

def _collect_idents(node, out):
    """M4 W19 CL-5 helper: every free Ident NAME in an expression subtree
    (const-stub-fold shadow guard). Dataclass-generic; TYPE nodes carry no
    runtime reads — the walk is expression-scoped by construction."""
    if isinstance(node, ast.Ident):
        out.add(node.name)
        return
    if dataclasses.is_dataclass(node) and not isinstance(node, type):
        for f in dataclasses.fields(node):
            v = getattr(node, f.name)
            if isinstance(v, (list, tuple)):
                for x in v:
                    if dataclasses.is_dataclass(x) and not isinstance(x, type):
                        _collect_idents(x, out)
            elif dataclasses.is_dataclass(v) and not isinstance(v, type):
                _collect_idents(v, out)
