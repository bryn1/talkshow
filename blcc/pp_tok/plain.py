from __future__ import annotations

from blcc.pp_tok.item import Item

def plain(item: Item) -> str:
    """The token text of a stream item (items carry per-token hidden extras
    as (tok, extras) tuples — see Expander._expand, F-3/MC 12436)."""
    return item if isinstance(item, str) else item[0]
