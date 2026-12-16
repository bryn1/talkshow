from __future__ import annotations

from blcc import ast

def _fp(ty) -> bool:
    return isinstance(ty, ast.BuiltinType) and ty.name in ("float", "double")
