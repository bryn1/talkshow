from __future__ import annotations

import re

_ID_RE = re.compile(r"[A-Za-z_][A-Za-z0-9_]*$")

def is_id(tok: str) -> bool:
    return bool(_ID_RE.match(tok))
