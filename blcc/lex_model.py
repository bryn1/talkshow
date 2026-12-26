"""Token model + shared diagnostic for blcc (ARCHITECTURE.md §3/§8).

Concern: the data contract consumers read — SourceLine, Token, DiagError
(§8 format), TokenStream. Split out of blcc/lexer.py by MC 13792 T0
(hygiene A1); the public face stays blcc/lexer.py. Every token carries
file:line:col (1-based).
"""
from __future__ import annotations

from dataclasses import dataclass
from typing import List, Optional

@dataclass(frozen=True)
class SourceLine:
    """One physical source line with its origin, so tokens keep true positions."""

    file: str
    line: int
    text: str


@dataclass(frozen=True)
class Token:
    """kind: id | kw | int | flt | char | str | punct | eof; value = decoded
    literal. 'int' tokens carry C's literal TYPE in itype (§2.1: the
    hex/decimal paths differ — hex may take the unsigned type early,
    decimal only reaches signed types first); 'flt' value = IEEE-754 bits
    (8 bytes double, 4 bytes float — suffix f/F)."""

    kind: str
    text: str
    file: str
    line: int
    col: int
    value: object = None
    itype: str = "int"


class DiagError(Exception):
    """§8: file:line:col: <phase>: <message>, found '<token-or-construct>'."""

    def __init__(self, phase: str, file: str, line: int, col: int,
                 message: str, found: str):
        super().__init__(
            "{}:{}:{}: {}: {}, found '{}'".format(file, line, col, phase, message, found))
        self.phase = phase
        self.file = file
        self.line = line
        self.col = col
        self.message = message
        self.found = found


class TokenStream:
    """Peekable cursor over a token list with expect/accept helpers."""

    def __init__(self, toks: List[Token]):
        self.toks = toks
        self.i = 0

    def peek(self, k: int = 0) -> Token:
        j = self.i + k
        if j >= len(self.toks):
            j = len(self.toks) - 1
        return self.toks[j]

    def next(self) -> Token:
        t = self.peek()
        if t.kind != "eof":
            self.i += 1
        return t

    def at_punct(self, text: str, k: int = 0) -> bool:
        t = self.peek(k)
        return t.kind == "punct" and t.text == text

    def accept_punct(self, text: str) -> Optional[Token]:
        if self.at_punct(text):
            return self.next()
        return None

    def expect_punct(self, text: str, phase: str = "parse") -> Token:
        if not self.at_punct(text):
            t = self.peek()
            raise DiagError(phase, t.file, t.line, t.col,
                            "expected '{}'".format(text), t.text)
        return self.next()

    def expect_id(self, phase: str = "parse") -> Token:
        t = self.peek()
        if t.kind != "id":
            raise DiagError(phase, t.file, t.line, t.col,
                            "expected an identifier", t.text)
        return self.next()
