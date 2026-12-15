from __future__ import annotations

from blcc import ast
from blcc.types.sizes import I128_NAMES

def is_i128(ty) -> bool:
    return isinstance(ty, ast.BuiltinType) and ty.name in I128_NAMES
