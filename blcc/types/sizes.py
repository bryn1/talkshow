from __future__ import annotations

TYPE_SIZE = {
    # M2 §1 row 2 (gcc 11.4 LP64 measured): the full scalar family. Names are
    # the PARSER-NORMALIZED spellings (`signed int` → `int`, bare `signed`
    # → `int`; `signed char` keeps its distinct identity).
    # M4 W2 COMMIT-0 (MC 12545): C99 `_Bool` — measured sizeof == 1.
    "char": 1, "signed char": 1, "unsigned char": 1,
    "short": 2, "unsigned short": 2,
    "int": 4, "unsigned int": 4,
    "long": 8, "unsigned long": 8,
    "long long": 8, "unsigned long long": 8,
    # M4 W-B (MC 12596): __int128 family — sizeof/alignof MEASURED 16/16
    # (gcc 11.4, facts1.c); spec words commute with the sign family only.
    "__int128": 16, "unsigned __int128": 16,
    "float": 4, "double": 8,          # STORAGE only (§1 row 14): arith LOUD
    "_Bool": 1,                      # sizeof measured 1; promotes to int
    "void": 0,
}
UNSIGNED_NAMES = frozenset({"unsigned char", "unsigned short", "unsigned int",
                            "unsigned long", "unsigned long long",
                            "unsigned __int128"})
_RANK = {"int": 1, "unsigned int": 1, "long": 2, "unsigned long": 2,
         "long long": 3, "unsigned long long": 3,
         # M4 W-B (MC 12596): 128-bit sits ABOVE long long (gcc-measured
         # UAC: any 64-bit operand converts UP to the 128 operand's type).
         "__int128": 4, "unsigned __int128": 4}
_UNSIGNED_OF = {"int": "unsigned int", "long": "unsigned long",
                "long long": "unsigned long long",
                "__int128": "unsigned __int128"}

# M4 W-B (MC 12596): the 128-bit class, one membership test everywhere.
I128_NAMES = frozenset({"__int128", "unsigned __int128"})
