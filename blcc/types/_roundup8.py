from __future__ import annotations

def _roundup8(n: int) -> int:
    return (n + 7) & ~7
