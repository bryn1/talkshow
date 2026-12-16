from __future__ import annotations

import re

from typing import List

# One chunk: string | char | identifier | pp-number-ish | multi-char operator
# | whitespace | other. Multi-char operators stay ONE token so pp_eval sees
# '=='/'<<'/'&&' whole. Comments never reach here (pp strips them in pass 1,
# R21).
_CHUNK_RE = re.compile(
    r'"(?:\\.|[^"\\])*"?|\'(?:\\.|[^\'\\])*\'?'
    r"|[A-Za-z_][A-Za-z0-9_]*|[0-9][0-9A-Za-z_.]*|\s+"
    r"|<<=|>>=|\.\.\.|->|\+\+|--|<<|>>|&&|\|\||==|!=|<=|>=|\+=|-=|\*=|/="
    r"|%=|&=|\^=|\|=|##|.", re.S)

def tokenize(text: str) -> List[str]:
    return _CHUNK_RE.findall(text) or []
