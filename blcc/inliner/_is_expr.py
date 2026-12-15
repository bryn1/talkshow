from __future__ import annotations

from blcc import ast
from blcc.inliner._is_stmt import _is_stmt

def _is_expr(x):
    """An EXPRESSION field value: an AST node that is neither a
    statement nor a struct/member decl node."""
    return (isinstance(x, ast.Node) and not _is_stmt(x)
            and not isinstance(x, (ast.StructType, ast.Member)))
