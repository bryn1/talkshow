from __future__ import annotations

import dataclasses

def _g_descend(node):
    """M4b K1a (MC 12912): the GENERIC dataclass-graph walk — every AST
    node anywhere below `node`. The splice walkers above are the SHIPPED
    splice law and deliberately NOT widened (widening them would open
    new splice seams — WALK law, not this wave); they miss call sites
    nested under shapes like `return ({ … switch … })` (measured own
    hands on the l12 verbatim stream shape), which at base were HARM-
    LESS (zero-sites merely meant the defer face compiled the copy).
    EMISSION liveness must not inherit that blind spot: a copy the
    EMITTER calls must stay emitted (link bites otherwise). So the
    dead-set consults this exhaustive walk only."""
    stack = [node]
    while stack:
        x = stack.pop()
        if x is None or isinstance(x, str):
            continue
        if isinstance(x, (list, tuple)):
            stack.extend(x)
            continue
        if dataclasses.is_dataclass(x):
            yield x
            for f in dataclasses.fields(x):
                v = getattr(x, f.name, None)
                if v is not None and not isinstance(v, (str, int, float,
                                                        bool)):
                    stack.append(v)
