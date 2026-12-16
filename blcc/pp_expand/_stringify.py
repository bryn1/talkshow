from __future__ import annotations

from typing import List

from blcc.pp_tok import Item, is_ws, plain
from blcc.pp_expand.decode_string_raw import decode_string_raw

def _stringify(arg: List[Item]) -> str:
    parts: List[str] = []
    ws = False
    for item in arg:
        t = plain(item)
        if is_ws(t):
            ws = parts
            continue
        if parts and ws:
            parts.append(" ")
        if t.startswith('"'):
            parts.append(decode_string_raw(t))   # quotes escaped, not re-wrapped
        else:
            parts.append(t)
        ws = False
    return '"' + "".join(parts) + '"'
