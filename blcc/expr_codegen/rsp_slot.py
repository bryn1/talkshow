from __future__ import annotations

def _rsp_slot(slot: str):
    """Split a temp-slot operand "N(%rsp)" into (N, "(%rsp)"): the
    MEMORY-class tail bytes address N+1..N+7 INSIDE one staged temp word
    (m4-wx-sims l16 byte-exact-through-the-stack law, M4 W-X MC 12756).
    codegen._t owns the format; this is its ONE reader (parse, never a
    blind re-format)."""
    cut = slot.index("(")
    return int(slot[:cut]), slot[cut:]
