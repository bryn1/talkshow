"""Module-level emission of blcc's x86-64 emitter (ARCHITECTURE.md §3/§4/§6):
collection pass, per-function frames, statements, the switch compare chain,
and global .rodata/.data/.bss (§4: zero -> .bss, non-zero -> .data).

Frame: pushq %rbp; movq %rsp,%rbp; subq $FRAME,%rsp, FRAME % 16 == 0, and
expressions never push — so rsp is 16-byte aligned at every call (§6).
Locals/params sit at fixed rbp offsets (§4); expression temporaries live at
fixed 8,16,...(%rsp) slots, LIFO, the frame reserving the high-water mark
(plus an 8-byte gap) once the body is done. Interning widths (§4) are the
movsbq/movswq/movl+movslq/movq and movb/movw/movl/movq tables below.
Expression emission: blcc/expr_codegen.py; type sizing/layout: blcc/types.py.
"""

from blcc.codegen.cg_tables import _W20D_PURE_BUILTINS, _STORE_OP, _REG, _W20D_MISS
from blcc.codegen.fnstate import _FnState
from blcc.codegen.fold_ok import _fold_ok
from blcc.codegen.tail_reachable import _tail_reachable
from blcc.codegen.w20_written import _w20_written
from blcc.codegen.w20_qualified import _w20_qualified
from blcc.codegen.switch_fallback import _SwitchFallback
from blcc.codegen.codegen_core import Codegen, compile_tu
