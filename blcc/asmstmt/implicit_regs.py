from __future__ import annotations

import re

from typing import List, Tuple

from blcc.asmstmt.constraint_tables import _IMPLICIT

_WORD_RE = re.compile(r"[A-Za-z][A-Za-z0-9_]*")


def implicit_regs(template: str) -> Tuple[List[str], List[str]]:
    """Scan the template ONCE per stmt (§3.2): (uses, defs). Over-matching
    costs pool colors only — never a wrong color."""
    uses: List[str] = []
    defs: List[str] = []
    hit = set()
    for w in _WORD_RE.findall(template):
        w = w.lower()
        for stem, u, d in _IMPLICIT:
            if w == stem or (w.startswith(stem)
                             and set(w[len(stem):]) <= set("blwq016")):
                if stem not in hit:
                    hit.add(stem)
                    uses.extend(x for x in u if x not in uses)
                    defs.extend(x for x in d if x not in defs)
                break
    if "%cl" in template or "%ecx" in template:
        if "rcx" not in uses:                   # shift/rotate by cl row
            uses.append("rcx")
    return uses, defs
