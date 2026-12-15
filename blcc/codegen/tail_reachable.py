from __future__ import annotations

import dataclasses

from blcc import ast

def _tail_reachable(stmts):
    """CL-6 guard: does a statement tail carry ANY re-entry surface —
    a `Label:` statement (goto target), a `&&label` address node, or a
    `case/default:` MARKER (the enclosing switch's compare chain jumps
    to it by label — dropping the marker dangles the chain's `je`;
    measured by the g02 W16 pin going RED, the W16 battery's teeth).
    Dataclass-generic; True = keep the shipped emission UNMOVED."""
    def walk(n):
        if isinstance(n, (ast.Label, ast.LabelAddr, ast.LabelDecl,
                          ast.Case, ast.CaseRange, ast.Default)):
            return True
        if dataclasses.is_dataclass(n) and not isinstance(n, type):
            for f in dataclasses.fields(n):
                v = getattr(n, f.name)
                if isinstance(v, (list, tuple)):
                    for x in v:
                        if (dataclasses.is_dataclass(x)
                                and not isinstance(x, type) and walk(x)):
                            return True
                elif (dataclasses.is_dataclass(v)
                        and not isinstance(v, type) and walk(v)):
                    return True
        return False
    return any(walk(s) for s in stmts)
