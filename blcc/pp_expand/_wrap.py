from __future__ import annotations

from typing import List, Set

from blcc.pp_tok import Item, plain

_EMPTY = frozenset()


def _wrap(items: List[Item], extras: Set[str]) -> List[Item]:
    """Blue-paint the produced tokens: every token of a replacement list
    becomes (token, extras), hidden ONLY against those macro names — the
    macro being expanded plus everything already hidden at its use site.
    The OUTER continuation is never wrapped (F-3/MC 12436: the old
    set-scoped hiding is exactly what made the hide-then-emit boundary
    swallow invocations of expansion-produced names)."""
    ex = frozenset(extras)
    return [(plain(it), (it[1] if isinstance(it, tuple) else _EMPTY) | ex)
            for it in items]
