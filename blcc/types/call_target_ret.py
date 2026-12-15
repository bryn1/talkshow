from __future__ import annotations

from blcc import ast

def call_target_ret(callee_ty):
    """M4 W-AA (MC 12780): THE one home of "what does a call return" —
    the body `TypeMap._ind_call_ty` shipped (the M4 W3 (MC 12563) §2 R1
    law), lifted to module level so the light parse-side mirror
    `Parser.expr_type` can answer a Call with the SAME text instead of
    restating it: the sims (card 12778 §5) planted exactly that second
    call-law home and their one-home law is binding here — engine and
    mirror type the same callee or not at all. The callee arrives in its
    undecayed typing view: the callee DECAYS to PtrType(FuncType) (the
    fn-ptr value; the FuncType designator `(*fp)` and an array element
    ride the same decay, C 6.3.2.1/6.7.6.3p7 — the `_decay` law this file
    owns) and the call's TYPE is the TARGET's return. NO qualifier eat
    here: the lifted body never had one, and the engine hands this home
    only unqualified types (`_ty` untypes at every arm) — a top-qualified
    callee is eaten by each CALLER's decay view, the engine's `_decay`
    upstream of `_ind_call_ty` and the light mirror's per-arm `_unqual`
    (the shipped posture at parser.py's Ident/Select arms; measured at
    the a22/a29/a30 rows), so the two sides can never disagree about a
    qualified callee. None answers every
    shape that is NOT a callable target — the home stays silent and each
    CALLER keeps its own refusal sentence: `_ind_call_ty` LOUDs the §8
    gcc-rc1 twin, the light mirror answers None so the parse gate keeps
    its §8 sentence (ca16/ca17 stay BOTH-REFUSE, the safe direction)."""
    ty = callee_ty
    if isinstance(ty, ast.ArrayType):
        ty = ast.PtrType(ty.file, ty.line, ty.col, ty.inner)
    elif isinstance(ty, ast.FuncType):
        ty = ast.PtrType(ty.file, ty.line, ty.col, ty)
    if isinstance(ty, ast.PtrType) and isinstance(ty.inner, ast.FuncType):
        return ty.inner.ret
    return None
