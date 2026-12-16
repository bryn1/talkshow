from __future__ import annotations

from blcc.runtime import BUILTINS as _RUNTIME_BUILTINS

# §6 implicit builtins: always callable, never re-declarable. The NAME set is
# DERIVED from blcc/runtime.py's BUILTINS — one table, no mirrored list (P3-4).
BUILTINS = frozenset(_RUNTIME_BUILTINS)

_TYPE_KW = ("char", "short", "int", "long", "void")
_QUAL_WORDS = {"const": "const", "volatile": "volatile",
               "__volatile__": "volatile", "restrict": "restrict",
               "__restrict": "restrict", "__restrict__": "restrict"}

_DECL_START_KW = _TYPE_KW + ("const", "struct", "enum", "static", "typedef",
                             "extern", "float", "double", "union", "unsigned",
                             # M4 W2 COMMIT-0 (MC 12545): `_Bool` opens a
                             # declaration like any other type keyword.
                             "_Bool",
                             # M4 W-J (MC 12655): the C11 static-assertion
                             # IS a declaration — parse_decl intercepts it
                             # BEFORE any base-type walk.
                             "_Static_assert",
                             # M4 W-B (MC 12596): so does `__int128`.
                             "__int128",
                             # M2: the extended specifier vocabulary (§4.1a)
                             "signed", "__signed__", "__signed", "register",
                             "inline", "__inline__", "__inline", "volatile",
                             "__volatile__", "restrict", "__restrict",
                             "__restrict__", "typeof", "__typeof__",
                             "__typeof", "__extension__",
                             # M4 W-H (MC 12645): opens a declaration —
                             # parse_decl intercepts it BEFORE any base
                             # type walk (it is NOT a base-type word).
                             "__auto_type")
