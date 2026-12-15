from __future__ import annotations

from blcc import ast

def stmt_children(s):
    """Statement children of a node — the ONE walk shared by the label
    pre-pass (§2A M2-C1), the statement-expression type simulation and
    the jump-depth accounting (Codegen._child_stmts delegates)."""
    if isinstance(s, ast.Compound):
        return list(s.body)
    if isinstance(s, ast.If):
        return [x for x in (s.then, s.orelse) if x is not None]
    if isinstance(s, (ast.While, ast.DoWhile, ast.For)):
        return [s.body]
    if isinstance(s, ast.Switch):
        return list(s.body)
    if isinstance(s, ast.StmtExpr):
        return list(s.stmts)      # §2.4: labels live inside `({...})`
    if isinstance(s, (ast.Case, ast.Default, ast.CaseRange, ast.Label)):
        return [s.stmt] if s.stmt is not None else []
    return []
