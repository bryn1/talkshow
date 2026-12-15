from __future__ import annotations

from blcc import ast
from blcc.inliner._g_descend import _g_descend
from blcc.inliner.inl_tables import _ASM_REF

def _g_asm_tokens(body):
    """M4b W5 (card 12957): the SYMBOL-REFERENCE tokens of the body's
    asm templates — the SIM-A over-keep root (m4-way-sims.md §2.3: "a
    name appearing in a string KEEPS — the law over-keeps by
    construction, never over-drops by silence") SCOPED to the forms gas
    can bind to a symbol: `call sym` / `jmp sym` / `jcc sym` operands
    only. Mnemonics and `%reg`-prefixed tokens NEVER bind (zero relocs
    ever name them — measured W5, the outw/%gs bootstrap bug this
    scoping kills) and never seed. Rides `_g_descend` for the same
    no-blind-spot reason as `_g_calls`."""
    out = set()
    for n in _g_descend(body):
        if isinstance(n, ast.AsmStmt):
            out.update(_ASM_REF.findall(n.tmpl or ""))
    return out
