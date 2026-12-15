"""M4 W-P (MC 12705, plan AMENDMENT-17): THE inline pass. W-R (MC
12714, plan AMENDMENT-19) extends THE SAME seam — no second pipeline.

ONE mechanism at the existing seam. For a file-scope `static inline`
(gnu89 header-helper, with or without `__always_inline` — rows i05/i08:
gcc -Os inlines AND discards BOTH spellings) whose every call site is
covered — statement seam (W-P) AND, since W-R, value seam too (the
epilogue answers %rax; the §2.2 copy-in law UNCHANGED: blcc stays
left-to-right, the ORDER-UNDEFINED twin values stand) — and whose body
is in the splice universe, the call is REPLACED by the body: params
copy-in to fresh caller-frame slots left-to-right with the §2.2
conversion law (row i01: `f(i++, i)` measures 8 both sides — one
call-by-value copy per param), the body rides the SAME statement
emitter (`_stmt` — the pipeline is not forked), and a param whose
argument folds to a constant answers the imm-closure fold with that
literal (row i03: gcc answers `.word` 245 post-inline — the
nospec-branch.h:375 `"i" (param)` law; W-R row i16: the SAME engine
answers the literal THROUGH composed operands — cpufeature `[bitnum]
"i" (1 << (bit & 7))` folds 16 at a bit=4 site — and W-R TRANSITIVELY
through nested splices, own table w02).

What it REPLACES: (1) at a covered site, the `_stage_call` staging +
`call sym` text; (2) for a static-inline whose sites are ALL spliced
AND that HAS sites, the standalone `_emit_func` copy. MEASURED-TRUTH
REPAIR (W-Q MC 12712, gate MC 12708 F-1): a ZERO-call-site static
inline KEEPS its copy in all three spellings — THAT was the measured
truth AT W-Q bytes; it is SUPERSEDED at M4b K1a (MC 12912, design
truth .tmp/evidence/m4-wau-sims.md §3 K1a + plants p01/p08 + plants
p10-family NAMED to the plain-`static` spelling): a static inline with
NO live reference anywhere (no call site in any LIVE body, never
address-taken, never an alias target, never `used`-marked — the
closure below) emits NO standalone copy, exactly gcc -Os. M4b W5 (card
12957) EXTENDS THAT SAME LAW IN PLACE to every static spelling — the
plain `static` (the p10/K1b family it deferred) joins the same `sid`
universe, the same `_inl_defer` set and the same emit-loop
consumption — and adds the asm-string over-keep root; NOTHING beside
it is a new mechanism. The W-Q era was the
honest reading of ITS OWN corpus of evidence (nm pin
test_wp1_zero_site_keeps_copy, the 11319 extra copies over 46 accepts
it measured): the W-AT/W-AU link-fate ledger turned those copies into
22,163 UNDEFINED-with-no-definer F4 items — 89.57% of the unresolved
mass (K1a) — and the AMENDMENT-18 F-8 route ("the real zero-site
discard rides the code-size family") is what SHIPS here. The defer
discrimination itself is UNMOVED — the SAME set seam (`_inl_defer`)
now carries the live-closure face of the same shape, and every
spliced-site law (W-P/W-R/W-W rename law) is untouched: emission is
suppressed only where NOTHING LIVE ever referenced the copy.

Universe guards — a MISS keeps today's call+copy posture untouched
(including today's LOUD walls; never a silent rewrite):
  * scalar/pointer params, void-or-scalar return (sret door and fp
    classes stay the CALL law; `self._sret` masked during a splice);
  * no C `goto`, no `__label__`, no static locals, no `register … asm`
    binds. W-R: an `asm goto` whose targets are C labels defined FLAT
    at the body top (the cpufeature.h:187 `_static_cpu_has` shape) is
    IN — each splice emits a PER-SITE clone with FRESH minted labels
    (w01: shared `t_yes` merges the arms; w11: caller-same-named
    labels must not collide). `asm goto` WITH outputs (w05: gcc value
    DIVERGE — refused, named), a plain C `goto` (w03), a label no
    asm-goto targets, and any label below top level stay the CALL law;
  * not recursive / no call cycle (row i06 twin: values pair, copy
    kept);
  * not address-taken; not an alias target (§6 `.set` needs its body);
  * per-param: the imm-map applies only when the body neither writes
    the param nor takes its address — slot and literal must not
    diverge. A slot-only param keeps the S5/L4 refusal at
    `"i"(param)`-under-runtime (named LOUD twin; closure UNTOUCHED).
"""

from blcc.inliner.inl_tables import _NOT_SCALAR, _ASM_ID, _ASM_REF
from blcc.inliner._is_stmt import _is_stmt
from blcc.inliner._is_expr import _is_expr
from blcc.inliner._stmts_of import _stmts_of
from blcc.inliner._exprs_of import _exprs_of
from blcc.inliner._writes_ident import _writes_ident
from blcc.inliner._inl_goto_names import _inl_goto_names
from blcc.inliner._g_descend import _g_descend
from blcc.inliner._g_calls import _g_calls
from blcc.inliner._g_addr import _g_addr
from blcc.inliner._g_asm_tokens import _g_asm_tokens
from blcc.inliner.inliner_mixin import InlinerMixin
