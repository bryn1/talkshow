from __future__ import annotations

# M4 W20d D-E3 (narrowed at the plain-suite measurement): the PURE-VALUE
# builtin family — evaluate operands, write nothing. ONLY these may the
# effect walk pass through; memory/IO builtins keep the base refusal.
_W20D_PURE_BUILTINS = frozenset(
    "__builtin_" + n + sfx
    for n in ("popcount", "parity", "clz", "ctz", "ffs", "clrsb")
    for sfx in ("", "l", "ll")) | frozenset((
    "__builtin_bswap16", "__builtin_bswap32", "__builtin_bswap64",
    "__builtin_expect", "__builtin_expect_with_pragma"))


_STORE_OP = {1: "movb", 2: "movw", 4: "movl", 8: "movq"}
_REG = {1: {"a": "%al", "c": "%cl", "d": "%dl"},
        2: {"a": "%ax", "c": "%cx", "d": "%dx"},
        4: {"a": "%eax", "c": "%ecx", "d": "%edx"},
        8: {"a": "%rax", "c": "%rcx", "d": "%rdx"}}


_W20D_MISS = object()          # M4 W20d D-E1 join: "edge carries no record"
