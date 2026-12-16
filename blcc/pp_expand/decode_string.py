from __future__ import annotations

from typing import List

def decode_string(tok: str) -> str:
    """Decoded content of a str token: only \" \\ escapes decoded (the
    pragma text is re-emitted as bytes, not as C string values)."""
    body = tok[1:-1] if tok.startswith('"') and tok.endswith('"') else tok
    out: List[str] = []
    i = 0
    while i < len(body):
        c = body[i]
        if c == "\\" and i + 1 < len(body):
            e = body[i + 1]
            out.append({"n": "\n", "t": "\t", "\\": "\\", '"': '"'}.get(e,
                                                                  "\\" + e))
            i += 2
            continue
        out.append(c)
        i += 1
    return "".join(out)
