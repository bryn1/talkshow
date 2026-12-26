"""The blcc scanner: SourceLine list -> Token list (ARCHITECTURE.md §3/§8).

Concern: the Lexer itself — tokenize, number/literal scanning, the
juxtaposed-literal merge. Split out of blcc/lexer.py by MC 13792 T0
(hygiene A1); vocabularies live in blcc.lex_tables, the token model in
blcc.lex_model; the public face stays blcc/lexer.py.
"""
from __future__ import annotations

import struct
from typing import List

from blcc.lex_model import DiagError, SourceLine, Token
from blcc.lex_tables import (DIGITS, HEX_DIGITS, ID_CHARS, ID_START,
                             KEYWORDS, OCT_DIGITS, _PUNCT, _SIMPLE_ESCAPES,
                             _esc_byte, char_value)


class Lexer:
    """Turns a list of SourceLine into a token list; block comments may span lines."""

    def __init__(self, lines):
        self.lines = list(lines)

    def tokenize(self) -> List[Token]:
        toks: List[Token] = []
        last = self.lines[-1] if self.lines else SourceLine("<input>", 1, "")
        in_block = False
        block_open = (last.file, 1, 1)
        for src in self.lines:
            i = 0
            text = src.text.rstrip("\r")
            n = len(text)
            while i < n:
                c = text[i]
                if in_block:
                    j = text.find("*/", i)
                    if j < 0:
                        i = n
                    else:
                        in_block = False
                        i = j + 2
                    continue
                if c in " \t\r\f\v":
                    i += 1
                    continue
                if text.startswith("//", i):
                    break
                if text.startswith("/*", i):
                    in_block = True
                    block_open = (src.file, src.line, i + 1)
                    i += 2
                    continue
                if c == "#":
                    raise DiagError("lex", src.file, src.line, i + 1,
                                    "stray '#' outside a preprocessor directive", c)
                if c in ID_START:
                    j = i
                    while j < n and text[j] in ID_CHARS:
                        j += 1
                    word = text[i:j]
                    if word == "L" and j < n and text[j] == '"':
                        # M6k K-5 (card 13665 / MC 12404.28): the L
                        # prefix glued to a string is the WIDE literal
                        # (quirks.c:80 `= L"DUMMY"`, the base read `L`
                        # as an identifier and walled `expected ';',
                        # found '"DUMMY"'`). Same escape scanner, kind
                        # "wstr"; the kernel -fshort-wchar law lives
                        # downstream (WStrLit). U"/u"/u8" spellings are
                        # volume 0 in the measured universe and keep
                        # the base posture (named LOUD, not lexed).
                        return_i = self._literal(src, text, j, toks)
                        toks[-1] = Token("wstr", "L" + toks[-1].text,
                                         src.file, src.line, i + 1,
                                         toks[-1].value)
                        i = return_i
                        continue
                    kind = "kw" if word in KEYWORDS else "id"
                    toks.append(Token(kind, word, src.file, src.line, i + 1))
                    i = j
                    continue
                if c in DIGITS:
                    tok, i = self._number(src, text, i)
                    toks.append(tok)
                    continue
                if c in "\"'":
                    i = self._literal(src, text, i, toks)
                    continue
                matched = None
                for p in _PUNCT:
                    if text.startswith(p, i):
                        matched = p
                        break
                if matched is None:
                    raise DiagError("lex", src.file, src.line, i + 1,
                                    "unclassifiable input", c)
                toks.append(Token("punct", matched, src.file, src.line, i + 1))
                i += len(matched)
        if in_block:
            raise DiagError("lex", block_open[0], block_open[1], block_open[2],
                            "unterminated block comment", "/*")
        toks = self._merge_juxtaposed(toks)
        toks.append(Token("eof", "<eof>", last.file, last.line, 1))
        return toks

    @staticmethod
    def _merge_juxtaposed(toks: List[Token]) -> List[Token]:
        """§1 row 6g (M2): C concatenates ALL adjacent string literals —
        same-line gap, zero gap (the retired L1 in-loop case) and cross-line
        (`puts("WARNING: ... "\n "may be limited!\n")`). Whitespace and
        comments emit no token, so consecutive 'str' tokens ARE juxtaposed
        literals; gcc -Os proves ONE merged .string (b8_juxt_sem.s). ONE
        mechanism replaces the zero-gap-only loop (M50)."""
        out: List[Token] = []
        for t in toks:
            if t.kind == "str" and out and out[-1].kind == "str":
                p = out.pop()
                # M4 W19 CL-3 (MC 13216): the merged token IS ONE literal
                # — quotes OUTSIDE, concatenated CONTENTS inside. The old
                # raw-text join kept BOTH quote pairs inside `text`, so
                # every `text[1:-1]` reader (the section/alias attribute
                # names) saw `.data""`-family NAMES: ELF sections the
                # linker cannot match (the percpu/shared_aligned class,
                # orphaned) and modpost cannot see. `value` was already
                # the correct concatenation; `text` now agrees with it.
                out.append(Token("str", '"' + (p.value + t.value) + '"',
                                 p.file, p.line, p.col, p.value + t.value))
            else:
                out.append(t)
        return out

    def _number(self, src: SourceLine, text: str, i: int):
        """Integer/float literal per §2.1 (gcc 11.4 -std=gnu89 measured).
        Radices: 0x hex, 0b binary (GNU, rc 0 in gnu89), 0 octal, decimal.
        Suffixes: u, l, ll (and LL/UU spellings, order-free — `1lU` rc 0);
        floats take f/F/l/L. Type selection: DECIMAL literals only reach
        signed types first (int→long→long long→unsigned long long);
        HEX/OCTAL/BINARY may take the unsigned type early (int→unsigned→
        long→unsigned long→long long→unsigned long long). 08/09 are LOUD
        (gcc rc 1); so are bad suffixes and out-of-range values."""
        start = i
        n = len(text)
        # -- optional radix prefix ------------------------------------------
        radix = 10
        if text[i] == "0" and i + 1 < n and text[i + 1] in "xX":
            radix = 16
            i += 2
            j = i
            while j < n and text[j] in HEX_DIGITS:
                j += 1
            if j == i:
                raise DiagError("lex", src.file, src.line, start + 1,
                                "malformed hex integer literal", text[start:j + 1])
            i = j
        elif text[i] == "0" and i + 1 < n and text[i + 1] in "bB":
            radix = 2
            i += 2
            j = i
            while j < n and text[j] in "01":
                j += 1
            if j == i:
                raise DiagError("lex", src.file, src.line, start + 1,
                                "malformed binary integer literal",
                                text[start:j + 1])
            i = j
        elif text[i] == "0" and i + 1 < n and text[i + 1] in DIGITS:
            radix = 8
            i += 1
            j = i
            while j < n and text[j] in OCT_DIGITS:
                j += 1
            if j < n and text[j] in "89":
                raise DiagError("lex", src.file, src.line, start + 1,
                                "octal literal has invalid digit '{}'".format(
                                    text[j]), text[start:j + 1])
            i = j
        else:
            while i < n and text[i] in DIGITS:
                i += 1

        # -- float spellings: '.' exponent part, or e/E exponent ------------
        is_float = False
        size_f = 8
        if radix == 10 and i < n and text[i] == ".":
            is_float = True
            i += 1
            while i < n and text[i] in DIGITS:
                i += 1
            if i < n and text[i] in "eE":
                i += 1
                if i < n and text[i] in "+-":
                    i += 1
                while i < n and text[i] in DIGITS:
                    i += 1
        elif radix == 10 and i < n and text[i] in "eE":
            j = i + 1
            if j < n and text[j] in "+-":
                j += 1
            k = j
            while k < n and text[k] in DIGITS:
                k += 1
            if k > j:
                is_float = True
                i = k
        if is_float:
            if i < n and text[i] in "fF":
                size_f = 4
                i += 1
            elif i < n and text[i] in "lL":
                i += 1
            raw = text[start:i]
            bits, = struct.unpack("<Q" if size_f == 8 else "<I",
                                  struct.pack("<d" if size_f == 8 else "<f",
                                              float(raw.rstrip("fFlL"))))
            return Token("flt", raw, src.file, src.line, start + 1,
                         bits, "double" if size_f == 8 else "float"), i

        # -- integer suffix: u/U + l/ll in any order (measured `1lU` rc 0) --
        sfx_start = i
        while i < n and text[i] in "uUlL":
            i += 1
        sfx = text[sfx_start:i].lower()
        if sfx and sfx not in ("u", "l", "ll", "ul", "lu", "ull", "llu"):
            j = i
            while j < n and text[j] in ID_CHARS:
                j += 1
            raise DiagError("lex", src.file, src.line, start + 1,
                            "malformed number literal", text[start:j])
        if i < n and text[i] in ID_CHARS:
            j = i
            while j < n and text[j] in ID_CHARS:
                j += 1
            raise DiagError("lex", src.file, src.line, start + 1,
                            "malformed number literal", text[start:j])
        raw = text[start:sfx_start]
        digits = raw[2:] if radix == 16 else \
            (raw[2:] if radix == 2 else (raw[1:] if radix == 8 else raw))
        value = int(digits, radix)
        unsigned = "u" in sfx
        width = 1 if not sfx or sfx in ("u",) else (2 if sfx in ("l", "ul", "lu")
                                                    else 3)
        if radix == 10 and not unsigned:
            chain = [(1, "int"), (2, "long"), (3, "long long"),
                     (3, "unsigned long long")]      # decimal: signed first
        else:
            chain = [(1, "int"), (1, "unsigned int"), (2, "long"),
                     (2, "unsigned long"), (3, "long long"),
                     (3, "unsigned long long")]
        if unsigned:
            chain = [(w, t) for (w, t) in chain if t.startswith("unsigned")]
        if width > 1:
            chain = [(w, t) for (w, t) in chain if w >= width]
        _BITS = {"int": 32, "unsigned int": 32, "long": 64,
                 "unsigned long": 64, "long long": 64,
                 "unsigned long long": 64}
        for w, tname in chain:
            bitsz = _BITS[tname]
            signed = not tname.startswith("unsigned")
            if value < 1 << (bitsz - (1 if signed else 0)):
                return Token("int", text[start:i], src.file, src.line,
                             start + 1, value, tname), i
        raise DiagError("lex", src.file, src.line, start + 1,
                        "integer constant out of range", text[start:i])

    def _literal(self, src: SourceLine, text: str, i: int, toks: List[Token]) -> int:
        quote = text[i]
        col = i + 1
        n = len(text)
        i += 1
        buf: List[str] = []
        while True:
            if i >= n:
                raise DiagError("lex", src.file, src.line, col,
                                "unterminated {} literal".format(
                                    "string" if quote == '"' else "char"),
                                text[col - 1:i])
            c = text[i]
            if c == quote:
                i += 1
                break
            if c == "\\":
                if i + 1 >= n:
                    raise DiagError("lex", src.file, src.line, col,
                                    "unterminated escape in literal", text[col - 1:i])
                e = text[i + 1]
                if e == "x":
                    j = i + 2
                    k = j
                    while k < n and text[k] in HEX_DIGITS and k - j < 2:
                        k += 1
                    if k == j:
                        raise DiagError("lex", src.file, src.line, i + 1,
                                        "'\\x' escape needs at least one hex digit",
                                        text[i:k + 1])
                    buf.append(_esc_byte(int(text[j:k], 16)))
                    i = k
                    continue
                if e in OCT_DIGITS:               # §2.3: octal WITHOUT the
                    j = i + 1                     # leading zero is legal;
                    k = j                         # max 3 octal digits total
                    while k < n and text[k] in OCT_DIGITS and k - j < 3:
                        k += 1
                    buf.append(_esc_byte(int(text[j:k], 8) & 0xFF))
                    i = k                         # \400 wraps to byte 0
                    continue
                if e in _SIMPLE_ESCAPES:
                    buf.append(_SIMPLE_ESCAPES[e])
                    i += 2
                    continue
                raise DiagError("lex", src.file, src.line, i + 1,
                                "unknown escape '\\{}' is not in the pinned "
                                "escape set (§3)".format(e), "\\{}".format(e))
            buf.append(c)
            i += 1
        raw = text[col - 1:i]
        s = "".join(buf)
        if quote == '"':
            toks.append(Token("str", raw, src.file, src.line, col, s))
        else:
            if len(s) == 0:
                raise DiagError("lex", src.file, src.line, col,
                                "empty char literal", raw)
            if len(s) > 1:
                raise DiagError("lex", src.file, src.line, col,
                                "char literal too long", raw)
            toks.append(Token("char", raw, src.file, src.line, col, char_value(s)))
        return i
