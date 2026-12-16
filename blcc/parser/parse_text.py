from __future__ import annotations

from blcc import ast
from blcc.lexer import DiagError, Lexer, SourceLine

from blcc.parser.parse_tokens import parse_tokens

def parse_text(text: str, filename: str = "<input>",
               require_main: bool = False) -> ast.TranslationUnit:
    """Lex + parse a source string (no preprocessor run). Used by tests and
    by the driver after preprocessing (see driver.py for the full pipeline)."""
    lines = [SourceLine(filename, i + 1, ln) for i, ln in enumerate(text.splitlines())]
    toks = Lexer(lines).tokenize()
    tu = parse_tokens(toks)
    if require_main and not any(
            isinstance(d, ast.FuncDecl) and d.name == "main" and d.body
            for d in tu.decls):
        eof = toks[-1]
        raise DiagError("sema", eof.file, eof.line, eof.col,
                        "no 'main' function defined (§8)", "<eof>")
    return tu
