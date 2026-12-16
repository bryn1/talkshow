"""Expression emission of blcc's x86-64 emitter (ARCHITECTURE.md §3/§4/§6).

Split from blcc/codegen.py the way blcc/expr_parser.py was split from
blcc/parser.py — the expression half alone would push one file past 400
lines. ExprEmitter never imports blcc.codegen (same idiom: expr_parser never
imports parser.py); everything it touches on self is provided by
blcc.codegen.Codegen: emit helpers (_e/_imm/_load/_store/_label/_t/_unt/
_str_label, fn.locals) and the TypeMap tables (_ty/_size/_decay, sigs,
globals, enums).

Convention: an expression leaves its interned 64-bit value in %rax;
temporaries are self._t() slots (rsp-relative, LIFO). `_emit_addr` leaves the
ADDRESS of an l-value in %rax (§4 lvalues: idents, *p, [], . and ->)."""

from blcc.expr_codegen.expr_tables import (REG_ARGS, _SETCC, _SETCC_U, _ARITH, _CONV, _REGFAM)
from blcc.expr_codegen.fp import _fp
from blcc.expr_codegen.rsp_slot import _rsp_slot
from blcc.expr_codegen.expr_emitter import ExprEmitter
