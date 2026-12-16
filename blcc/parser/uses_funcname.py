from __future__ import annotations

def _uses_funcname(nodes) -> bool:
    """Any Ident named `__func__` anywhere under the given AST nodes
    (M4 W-N, MC 12687) — the ONE scan that decides the implicit
    binding's injection; frozen-dataclass children ride __dict__."""
    stack = list(nodes)
    while stack:
        n = stack.pop()
        if n is None or type(n) in (int, str, float, bytes, bool):
            continue
        if isinstance(n, (tuple, list)):
            stack.extend(n)
            continue
        if type(n).__name__ == "Ident" and getattr(n, "name", None) == \
                "__func__":
            return True
        stack.extend(getattr(n, "__dict__", {}).values())
    return False
