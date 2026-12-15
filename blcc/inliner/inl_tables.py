from __future__ import annotations

import re

from blcc import ast

_NOT_SCALAR = (ast.StructType, ast.ArrayType)


_ASM_ID = re.compile(r"[A-Za-z_]\w*")
_ASM_REF = re.compile(
    r"\b(?:call(?:w|l|q)?|jmp(?:w|l|q)?|lea(?:w|l|q)?|j[a-z]{1,3}"
    r"[a-z0-9]*)\s+\*?([A-Za-z_][\w.]*)")
