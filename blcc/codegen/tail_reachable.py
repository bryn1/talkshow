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


# M6o D-C2 (MC 13713): THE DEAD RUN ENDS AT A CASE MARKER. When
# `_ends_unconditional` fires and the tail HOLDS a marker, the shipped
# CL-6 answer keeps the WHOLE tail UNMOVED (the refusal above is blunt:
# the marker's chain-label must survive — true — but the statements
# BETWEEN the unconditional transfer and the FIRST marker are behind
# that transfer: no chain jumps into them, no fallthrough crosses the
# break/return that just fired. gcc -Os emits NOTHING for that run
# (measured twin: the `case 3: if (!is_mesh(v)) break; mesh_work();`
# arm of net/mac80211/iface.c-rx.c — `mesh_work`'s relocation dies, the
# chain's `je .Ldeflt` survives). This helper answers HOW FAR the dead
# run reaches: the index of the first top-level MARKER when every
# statement before it is surface-free; None = the shipped UNMOVED
# posture (a Label/`&&label`/LabelDecl/ComputedGoto surface, an asm-goto
# statement, or a marker NESTED inside a dropped statement's body —
# that marker's chain label lives at that depth, and a whole `Switch`
# stays self-contained per CL-7 — its subtree is surface-free).
def _surface(n):
    if isinstance(n, ast.Switch):
        return False
    if isinstance(n, ast.AsmStmt) and n.labels:
        return True
    if isinstance(n, (ast.Label, ast.LabelAddr, ast.LabelDecl,
                     ast.ComputedGoto, ast.Case, ast.CaseRange,
                     ast.Default)):
        return True
    if dataclasses.is_dataclass(n) and not isinstance(n, type):
        for f in dataclasses.fields(n):
            v = getattr(n, f.name)
            if isinstance(v, (list, tuple)):
                for x in v:
                    if (dataclasses.is_dataclass(x)
                            and not isinstance(x, type) and _surface(x)):
                        return True
            elif (dataclasses.is_dataclass(v)
                    and not isinstance(v, type) and _surface(v)):
                return True
    return False


def _dead_run_to_marker(tail):
    for k, t in enumerate(tail):
        if isinstance(t, (ast.Case, ast.CaseRange, ast.Default)):
            return k if k else None
        if _surface(t):
            return None
    return None
