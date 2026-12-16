from __future__ import annotations

def canon_attr(name: str) -> str:
    """gcc normalizes __x__, _x_, x to the same attribute name."""
    n = name
    while n.startswith("_") and n.endswith("_") and len(n) > 2:
        n = n[1:-1]
    return n
