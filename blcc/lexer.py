"""Tokenizer for blcc (ARCHITECTURE.md §3/§8) plus the shared diagnostic type.

Public face — unchanged import surface (`from blcc.lexer import ...`).
MC 13792 T0 (hygiene A1) split the implementation by concern: blcc.lex_model
(SourceLine, Token, DiagError, TokenStream), blcc.lex_tables (pinned
vocabularies) and blcc.lex_scan (the Lexer).
"""
from __future__ import annotations

from blcc.lex_model import DiagError, SourceLine, Token, TokenStream
from blcc.lex_scan import Lexer
from blcc.lex_tables import (DIGITS, HEX_DIGITS, ID_CHARS, ID_START,
                             KEYWORDS, OCT_DIGITS, char_value)

__all__ = ["DIGITS", "HEX_DIGITS", "ID_CHARS", "ID_START", "KEYWORDS",
           "OCT_DIGITS", "DiagError", "Lexer", "SourceLine", "Token",
           "TokenStream", "char_value"]
