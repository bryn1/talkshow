from __future__ import annotations

from typing import List, Optional

from blcc import ast
from blcc.lexer import DiagError

# ------------------------------------------------------------- grammar --
class AsmParseMixin:
    """Parser mixin: asm statements + the L10 `register … asm("…")`
    declarator suffix (S17 parse posture)."""

    def parse_asm_statement(self) -> ast.Node:
        t = self.s.next()                        # asm / __asm__ keyword
        self._accept("__inline", "__inline__", "inline")
        vol = self._accept("volatile", "__volatile__") is not None
        goto = self._accept("goto") is not None
        self.s.expect_punct("(")
        tmpl = self._asm_lit_run(t, "template")
        outs: List[ast.Node] = []
        ins: List[ast.Node] = []
        clo: List[str] = []
        labels: List[str] = []
        # M4 W18 D2 (MC 12404.2.225, THE delay.o door): a section list
        # also ENDS at the closing ')' — the empty-final-section posture
        # `asm(t : outs : )` (arch/x86/lib/delay.c delay_loop VERBATIM,
        # the base face `asm constraint must be a single string literal`,
        # found ')'). gcc-11.4 receipts (own hands, -Os -std=gnu89):
        # `asm("nop" : : );` `asm("nop" : );` `asm("nop" : : : );`
        # `asm("nop" : "+a"(x) : );` `asm("nop" : "+a"(x) : : );` ALL
        # rc0 (battery a01/a02). The FOURTH-COLON empty-labels refusal
        # below is UNMOVED (gcc rc1, MC 12506 face, h06).
        if self.s.accept_punct(":"):
            if not (self.s.at_punct(":") or self.s.at_punct(")")):
                outs = self._asm_operand_list()
            if self.s.accept_punct(":"):
                if not (self.s.at_punct(":") or self.s.at_punct(")")):
                    ins = self._asm_operand_list()
                if self.s.accept_punct(":"):
                    if not (self.s.at_punct(":") or self.s.at_punct(")")):
                        clo = self._asm_clobber_list(t)
                    if self.s.accept_punct(":"):
                        if self.s.at_punct(")"):
                            # gcc-11.4 REJECTS the fourth colon with
                            # NOTHING after it, goto or not (measured
                            # MC 12506 both -O0/-Os: non-goto "expected
                            # ')' before ':' token" — without goto there
                            # IS no labels section; goto "expected
                            # identifier before ')' token"). blcc
                            # accepted rc=0 — LOUD here, naming the
                            # position (census 0 sites, LEG 4g).
                            self._asm_parse_err(
                                self.s.peek(),
                                "empty 'asm' labels section — the fourth "
                                "':' of 'asm(t : : : : )' must name at "
                                "least one label (gcc-11.4 rejects both "
                                "the non-goto fourth colon and an empty "
                                "goto list)")
                        labels = self._asm_label_list()
        self.s.expect_punct(")")
        self.s.expect_punct(";")
        return ast.AsmStmt(t.file, t.line, t.col, vol, goto, tmpl,
                           tuple(outs), tuple(ins), tuple(clo),
                           tuple(labels))

    # -- helpers --------------------------------------------------------
    def _asm_parse_err(self, tok, message):
        # grammar walls INSIDE an asm statement carry the `asm:` phase —
        # the §8 sweep law: an asm-class wall must be countable as such.
        raise DiagError("asm", tok.file, tok.line, tok.col, message,
                        tok.text)

    def _asm_lit_run(self, at, what: str) -> str:
        """ONE merged literal: juxtaposed StrLit tokens concat (M1 zero-gap
        + M2 §6g same-line-gap/cross-line law). Anything else = L5 LOUD."""
        tok = self.s.peek()
        if tok.kind != "str":
            self._asm_parse_err(
                tok, "asm {} must be a single string literal — a COMPUTED "
                "template is L5 LOUD (S13 grammar note)".format(what))
        parts = []
        while self.s.peek().kind == "str":
            parts.append(self.s.next().value)   # Token.value is the DECODED
        return "".join(parts)                   # literal (lexer law)

    def _asm_operand_list(self) -> List[ast.Node]:
        out = []
        while True:
            out.append(self._asm_operand())
            if not self.s.accept_punct(","):
                return out

    def _asm_operand(self) -> ast.Node:
        pos = self.s.peek()
        name = None
        if self.s.at_punct("["):                 # [name] operand name
            self.s.next()
            name = self.s.expect_id().text
            self.s.expect_punct("]")
        cstr = self._asm_lit_run(pos, "constraint")
        self.s.expect_punct("(")
        expr = self.expr.parse_expression()
        self.s.expect_punct(")")
        folded = None
        try:
            folded = self.fold_truthy(expr)      # parse-time const (§3.2
        except DiagError:                        # imm classes use it)
            folded = None
        return ast.AsmOperand(pos.file, pos.line, pos.col, name, cstr,
                              expr, folded)

    def _asm_clobber_list(self, at) -> List[str]:
        out = []
        while True:
            tok = self.s.peek()
            if tok.kind == "str":
                out.append(self._asm_lit_run(tok, "clobber name"))
                if self.s.at_punct("("):         # clobber section carries
                    self._asm_parse_err(               # an OPERAND (paravirt
                        self.s.peek(),              # _PARAVIRT_TYPE shape):
                        "clobber-section entry is an OPERAND (the paravirt "
                        "ASM_CALL_CONSTRAINT-in-clobbers shape) — §8 loud, "
                        "the SUPPORT posture never models it (§1.3)")
            elif tok.kind == "id" or tok.kind == "punct" and tok.text == "[":
                self._asm_parse_err(
                    tok, "clobber-section entry must be a quoted string; a "
                    "bare [op]/operand spelling is §8 loud (§3 L0)")
            else:
                self._asm_parse_err(tok, "malformed clobber section (§3 L0)")
            if not self.s.accept_punct(","):
                return out

    def _asm_label_list(self) -> List[str]:
        out = []
        while True:
            out.append(self.s.expect_id().text)
            if not self.s.accept_punct(","):
                return out

    def asm_bind_suffix(self, at) -> Optional[str]:
        """L10 parse posture: accept `asm("binding")` on a var declarator.
        The CALLER enforces the `register`-specifier law and the L4
        non-register alias wall (parser.py). Returns the raw binding text."""
        self.s.next()                            # the asm keyword
        self.s.expect_punct("(")
        raw = self._asm_lit_run(at, "register-bind")
        self.s.expect_punct(")")
        return raw
