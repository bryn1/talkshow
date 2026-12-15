from __future__ import annotations

from blcc import ast

def _w20_written(node):
    """Every name a statement subtree WRITES or lets escape (M4 W20 DCE-1
    ROOT-3): plain and compound assignment, ++/--, an `&name` address
    (the oracle may write through it, and it is how `va_start` reaches a
    named parameter) and a nested declaration (its name SHADOWS the old
    one, whose recorded value must not answer past the shadow). Dataclass-
    generic like `_tail_reachable`; expression nodes are walked too, so a
    write buried in a condition or a loop step is collected."""
    out = set()

    def walk(n):
        if isinstance(n, (list, tuple)):
            for x in n:
                walk(x)
            return
        if not isinstance(n, ast.Node):
            return
        if isinstance(n, (ast.Assign, ast.AssignOp)) \
                and isinstance(n.target, ast.Ident):
            out.add(n.target.name)
        elif isinstance(n, ast.IncDec) and isinstance(n.operand, ast.Ident):
            out.add(n.operand.name)
        elif isinstance(n, ast.Unary) and n.op == "&" \
                and isinstance(n.operand, ast.Ident):
            out.add(n.operand.name)
        elif isinstance(n, ast.VarDecl):
            out.add(n.name)
        for f in n.__dataclass_fields__:
            v = getattr(n, f, None)
            if v is not None and v is not n:
                walk(v)
    walk(node)
    return out
