from __future__ import annotations

from typing import List, Optional

class Macro:
    """One macro. kind: std | line | file | base | counter | date | time |
    hasattr | pragma. params None = object-like; variadic = tail exists;
    var_name = the name the tail tokens answer to (R15: `x...` names it,
    `...` spells it __VA_ARGS__)."""

    def __init__(self, name: str, body: List[str],
                 params: Optional[List[str]], variadic: bool = False,
                 kind: str = "std", builtin: bool = False,
                 var_name: str = "__VA_ARGS__"):
        self.name = name
        self.body = body
        self.params = params
        self.variadic = variadic
        self.var_name = var_name
        self.kind = kind
        self.builtin = builtin
