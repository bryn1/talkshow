"""Pinned scanning vocabularies for blcc (ARCHITECTURE.md §3).

Concern: the keyword set, character classes, the pinned escape byte map
and the punct table. Split out of blcc/lexer.py by MC 13792 T0 (hygiene
A1); the public face stays blcc/lexer.py.
"""
from __future__ import annotations

KEYWORDS = frozenset({
    "char", "short", "int", "long", "void", "const", "struct", "typedef",
    "enum", "static", "extern", "if", "else", "while", "do", "for", "switch",
    "case", "default", "break", "continue", "return", "sizeof",
    # §5 constructs kept as keywords so diagnostics can name them exactly:
    "goto", "float", "double", "union", "unsigned",
    # M2 (plan-m2-core §4.1): the extended declaration-specifier vocabulary
    # and the GNU spellings the parser must SEE as keywords to fold (or to
    # reject LOUD with a stable, classifiable diagnostic text):
    "signed", "__signed__", "__signed", "register", "inline", "__inline__",
    # M4 W-B (MC 12596): the 128-bit integer family. Kernel census
    # (5.10 tree, grep): the ONLY spellings in the corpus are `__int128`
    # (12 sites) and `unsigned __int128` (13); `__int128_t`/`__uint128_t`
    # are glibc stdint names — NOT keywords, NOT kernel spellings, they
    # stay identifiers (undeclared-loud both sides, measured).
    "__int128",
    "__inline", "__typeof",
    # M4 W-J (MC 12655): the C11 static assertion — keyword so the
    # top-level loop and diagnostics NAME it exactly (the corpus wall
    # sentence "found '_Static_assert'"), and so the parser's
    # declaration-opener law (§_DECL_START_KW) sees it.
    "_Static_assert",
    # M4 W-H (MC 12645): the GNU auto-typed declaration specifier — the
    # jiffies.h:427 __UNIQUE_ID class (406 first-blockers) is EXACTLY
    # this absent token class (gate LEG 7: paste mechanism proven
    # correct, `__auto_type`->`long` compiles clean). Declaration-level
    # only: parse_decl arms it; it is NOT a base-type word.
    "__auto_type",
    "volatile", "__volatile__", "__label__", "typeof", "__typeof__",
    "__extension__", "_Generic", "asm", "__asm__", "__attribute__",
    "__alignof__", "restrict", "__restrict__", "__restrict",
    # M4 W2.5 (MC 12557, AMENDMENT-3): the ONE alignof family. gcc 11.4
    # gnu89 accepts `__alignof__`, `__alignof` and `_Alignof` (the C11
    # spelling — 9 sites in arch/x86/kernel/fpu/init.c streams). BARE
    # `alignof` is NOT an operator (measured: it stays an identifier).
    "__alignof", "_Alignof",
    # M4 W2 COMMIT-0 (AMENDMENT-2 arm a, MC 12545): C99 `_Bool` — the type
    # keyword behind `typedef _Bool bool;` (include/linux/types.h:30), the
    # uniform first-blocker of all 689 kernel streams. `__Bool` is NOT a
    # keyword in gcc 11.4 (measured rc 1 "unknown type name") — stays an id.
    "_Bool",
})

DIGITS = set("0123456789")
HEX_DIGITS = set("0123456789abcdefABCDEF")
OCT_DIGITS = set("01234567")
ID_START = set("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_")
ID_CHARS = ID_START | DIGITS

# Pinned escape set (§3): \n \t \\ \" \0ddd \xHH. \' is accepted inside char
# literals only. Anything else — including \u — is an unknown escape.
# §2.3 escape byte map, gcc 11.4 objdump-verified (M2 §1 row 3):
# \a \b \f \n \r \t \v \\ \' \" \? + GNU \e; quotes valid in BOTH literal
# kinds (C rule; `\'` in strings was CONTRADICTED-as-accepted at HEAD).
_SIMPLE_ESCAPES = {"a": "\a", "b": "\b", "f": "\f", "n": "\n", "r": "\r",
                   "t": "\t", "v": "\v", "\\": "\\", '"': '"', "'": "'",
                   "?": "?", "e": "\x1b"}


def _esc_byte(v: int) -> str:
    """An escape's byte value 0-255 as one character. Values >= 0x80 stay a
    SINGLE byte: they are carried as their surrogate-escape code point so
    encode("utf-8", "surrogateescape") in the emitters yields one byte — the
    C rule (gcc: \\x80 is byte 0x80, never re-encoded as UTF-8)."""
    return chr(v) if v < 0x80 else chr(0xDC00 + v)


def char_value(s: str) -> int:
    """Char-literal int value; maps an escape byte carried as a surrogate
    (see _esc_byte) back to its 0-255 value."""
    o = ord(s)
    return o - 0xDC00 if 0xDC80 <= o <= 0xDCFF else o

_PUNCT = [
    "<<=", ">>=", "...",
    "->", "++", "--", "<<", ">>", "&&", "||", "==", "!=", "<=", ">=",
    "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=",
    "(", ")", "{", "}", "[", "]", ";", ",", ".", "+", "-", "*", "/", "%",
    "=", "!", "<", ">", "&", "|", "^", "~", "?", ":",
]
