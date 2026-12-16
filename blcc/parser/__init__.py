"""Declarations + statements parser for blcc (ARCHITECTURE.md §3) + light sema.

Concerns: scopes/symbols, the declaration grammar (functions, variables,
structs, enums, typedefs), every §4 statement, and the §5 "loud diagnostic
naming the construct" rejections. Expression grammar lives in
expr_parser.py; type SIZING is codegen's (§4 table), never done here.
"""

from blcc.parser.parser_data import BUILTINS, _TYPE_KW, _QUAL_WORDS, _DECL_START_KW
from blcc.parser.uses_funcname import _uses_funcname
from blcc.parser.parse_tokens import parse_tokens
from blcc.parser.parse_text import parse_text
from blcc.parser.parser_core import Parser
