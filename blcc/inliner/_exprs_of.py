from __future__ import annotations

import dataclasses

from blcc import ast
from blcc.inliner._is_expr import _is_expr
from blcc.inliner._is_stmt import _is_stmt

def _exprs_of(node):
    """Every expression of a body (descends `({...})` bodies too).
    W-R repair: an EXPRESSION root (`int (*p)(void) = f;` — the whole
    vd.init is a bare Ident/Call) now walks too; the statement-root
    assumption left every global-init address-taken blind (the taken
    law never saw `= f`, `[f]`-style decay — W-P hid it because plain
    value sites were not covered then)."""
    out = []

    def ex(e):
        if not _is_expr(e):
            return
        out.append(e)
        if not dataclasses.is_dataclass(e) or isinstance(
                e, (ast.StructType, ast.Member)):
            return
        for f in dataclasses.fields(e):
            v = getattr(e, f.name, None)
            for x in (v if isinstance(v, (tuple, list)) else (v,)):
                if isinstance(x, ast.StmtExpr):
                    st(x)
                elif _is_expr(x):
                    ex(x)

    def st(s):
        if s is None:
            return
        if isinstance(s, ast.StmtExpr):
            for x in s.stmts:
                st(x)
            if s.value is not None:
                ex(s.value)
            return
        if not _is_stmt(s) or not dataclasses.is_dataclass(s):
            return
        for f in dataclasses.fields(s):
            v = getattr(s, f.name, None)
            for x in (v if isinstance(v, (tuple, list)) else (v,)):
                if _is_expr(x):
                    ex(x)
                elif x is not None and _is_stmt(x):
                    st(x)

    if _is_expr(node):          # W-R: an expression root (vd.init) walks
        ex(node)
    else:
        st(node)
    return out
