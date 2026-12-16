from __future__ import annotations

from typing import List

from blcc import ast
from blcc.lexer import Token

from blcc.parser.parser_core import Parser

def parse_tokens(toks: List[Token]) -> ast.TranslationUnit:
    return Parser(toks).parse_translation_unit()
