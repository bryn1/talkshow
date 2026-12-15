from __future__ import annotations

from blcc import ast
from blcc.types.sizes import UNSIGNED_NAMES

def is_unsigned(ty) -> bool:
    return isinstance(ty, ast.BuiltinType) and ty.name in UNSIGNED_NAMES
