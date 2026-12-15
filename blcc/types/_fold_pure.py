from __future__ import annotations

from blcc import ast

# M4 W20 DCE-1 ROOT-2 (MC 12404.2.230 / card 13247): the side-effect question
# the AND-WITH-ZERO identity asks. `_fold_const` answers 0 for `X & 0` in
# EVERY width and signedness WITHOUT evaluating X — so the only thing that
# may not be true is that dropping X drops an effect. The list is the
# effect-carrying node family, expression-scoped: a CALL (an extern, or a
# static whose body the fold did NOT close — a closed stub folds on its own
# and never reaches here), an assignment or increment/decrement (a WRITE), an
# `asm` (its own effect contract, §2A), a statement-expression (it carries
# statements: writes, loops, asm), `&&label`/computed-goto (a re-entry
# surface the label pre-pass owns) and a compound literal (a materialized
# object). Every one REFUSES: the shipped two-sided raise rides, which is the
# conservative direction (`& 0` then reaches the emitter as today's AND).
# NAMED limit, measured: a `volatile` scalar read inside the dropped operand
# is folded away too — gcc -Os does the same at this shape; no accepted
# corpus stream and no kernel unit in this wave depends on the read surviving
# (`READ_ONCE` is a statement-expression with asm, refused above).
_FOLD_IMPURE = (ast.Call, ast.Assign, ast.AssignOp, ast.IncDec, ast.AsmStmt,
                ast.StmtExpr, ast.LabelAddr, ast.ComputedGoto,
                ast.CompoundLit)

def _fold_pure(node, tm=None, _seen=None) -> bool:
    """May this subtree be dropped without dropping an effect? Dataclass-
    generic like `_fold_unsafe`, and deliberately a SEPARATE question: the
    dead-arm guard protects label/layout facts a LIVE region still reads,
    this one protects EFFECTS a discarded operand owed.

    M4 W20b D3b (MC 12404.2.231 / card 13255): a CALL joins the droppable
    shapes ONLY through the closed static body itself — `tm` given (the
    fold engine answering), the callee a TU-STATIC function with a body,
    no `weak`/asm-name binding on it, and its whole body pure under THIS
    same walk (recursion, cycle-REFUSED by `_seen`): a body the walk
    carries no Assign/AssignOp/IncDec/asm/StmtExpr through simply CANNOT
    write — reads, local temporaries and calls to pure statics inlines
    are all it can hold. An extern answers False like before (an extern
    may write the world); a cycle answers False; a `weak`/asm-bound name
    answers False (the bytes the call reaches may not be this body).
    The callee's ARGUMENTS ride the walk themselves (their dataclass
    fields descend like any other subtree), so an effectful argument
    refuses the whole operand exactly as the shipped bar does."""
    def _static_body_pure(call, tm, _seen) -> bool:
        """The pure-through-the-closed-body law behind `_fold_pure`'s Call
        arm (M4 W20b D3b). NAME-gated, static-only, cycle-refused, weak-
        refused, asm-name-refused; the body answers through the SAME walk —
        one purity law, one home."""
        import dataclasses as _dc
        callee = getattr(call, "callee", None)
        if not isinstance(callee, ast.Ident):
            return False
        name = callee.name
        funcs = getattr(tm, "funcs", None)
        if not funcs:
            return False
        fd = funcs.get(name)
        if fd is None or not getattr(fd, "is_static", False) \
                or getattr(fd, "body", None) is None:
            return False
        if getattr(fd, "asm_bind", None):
            return False
        if any(k == "weak" for k, _a in getattr(fd, "attrs", ())):
            return False
        seen = _seen or frozenset()
        if name in seen:
            return False                      # cycle: the shipped refusal
        if not isinstance(getattr(fd, "params", ()), (list, tuple)):
            return False
        for p in fd.params:                   # a param pack that is not a
            if not _dc.is_dataclass(p):       # plain decl list: refuse blind
                return False
        return _fold_pure(fd.body, tm, frozenset(seen | {name}))

    stack = [node]
    while stack:
        cur = stack.pop()
        if isinstance(cur, (list, tuple)):
            stack.extend(cur)
            continue
        if not isinstance(cur, ast.Node):
            continue
        if isinstance(cur, _FOLD_IMPURE):
            if not (isinstance(cur, ast.Call) and tm is not None
                    and _static_body_pure(cur, tm, _seen)):
                return False
        for fld in cur.__dataclass_fields__:
            v = getattr(cur, fld, None)
            if v is not None and v is not cur:
                stack.append(v)
    return True
