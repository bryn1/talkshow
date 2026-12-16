from __future__ import annotations

from blcc.lexer import DiagError

def _loud(at, message: str, found: str) -> None:
    raise DiagError("asm", at.file, at.line, at.col, message, found)
