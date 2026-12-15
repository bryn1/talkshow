from __future__ import annotations

from blcc import ast

# ---------------------------------------------------------------- fold law --
# M4 W20 DCE-1 (MC 12404.2.230 / card 13247): THE dead-arm guards MOVE HERE
# from blcc/codegen.py VERBATIM (zero behavior change) so the conditional
# EXPRESSION emitter in blcc/expr_codegen.py consults the SAME law the
# statement `if` fold ships on — expr_codegen never imports blcc.codegen
# (its own header law), and a second copy of the guard list would be a
# second oracle. types.py is the module BOTH sides already import, and it
# already owns the fold entry (`_fold_const`) and the dead-statement law
# (`_stmt_folds_dead`).


# M4 WHG-B (MC 12765): THE DEAD-BRANCH-FOLD GUARD — the ONE question the
# fold asks before it drops an arm, modelled on the W-O `_SwitchFallback`.
# A refusal is NOT a failure: it is the shipped posture, which is what the
# corpus accepted at, so a STRICTER guard can only refuse MORE folds than
# the sims' retained stub — never fewer (the acceptance-neutral law's whole
# argument; the 706-stream sweep measures it, LEDGER WHG-B rows).

_FOLD_UNSAFE = (ast.AsmStmt, ast.ComputedGoto, ast.Label,
                ast.LabelDecl,
                ast.LabelAddr, ast.StructDecl, ast.EnumDecl, ast.TypedefDecl)
# M4 W20b D3a (MC 12404.2.231 / card 13255): `ast.Goto` LEFT this list. The
# refusal it carried guarded TWO directions at once, and only one of them is
# real: a DEAD `goto L` dropped with its arm removes a JUMP, and a removed
# jump can dangle nothing — the label `next:` it pointed at lives in the
# LIVE region and survives emission untouched (an unreferenced label is
# valid asm). The dangerous direction — a LIVE `goto` whose TARGET
# DEFINITION sits inside the drop — is owned by `ast.Label`/`ast.LabelDecl`,
# which REMAIN: a drop subtree that DEFINES a label still refuses. The CL-8
# `_tail_reachable` walk already ships exactly this asymmetry (it refuses
# Label/LabelAddr/Case markers, never Goto). Kernel shape this law answers:
# mm/memory.c zap_pmd_range / zap_pud_range and mm/mprotect.c
# change_pmd_range — the THP-off guard `is_swap_pmd(*pmd) ||
# pmd_trans_huge(*pmd) || pmd_devmap(*pmd)` folds 0 at the shipped CL-5
# stub fold (measured: all three stubs pass every CL-5 guard at base), and
# ONLY the arm-internal `goto next;` held `_fold_ok` to the shipped
# emission, which carried `zap_huge_pmd`/`zap_huge_pud`/`change_huge_pmd`
# — externs of the never-built mm/huge_memory.o — to the vmlinux link.
# M4 W19 CL-7 (MC 13216): Switch/Case/CaseRange/Default LEAVE the flat
# guard list — the walk below answers them PRECISELY: a whole `Switch`
# inside a discarded arm carries its own compare chain and its own
# `.Lcase_*` definitions out with it (measured: the dead-arm switch
# `if (efi_enabled(EFI_BOOT)) { switch (efi_mem_type(a)) {…} }` assembles
# clean and takes the efi_mem_type reference with it — the vmlinux link
# class), while a CASE MARKER whose enclosing chain lives OUTSIDE the
# dropped arm still refuses (the sims' class C, `.Lcase_4` dangling,
# pinned by test_case_marker_under_a_folded_if_keeps_its_chain_label —
# it went RED the moment the flat entry left and is GREEN on this row).
#   AsmStmt/Goto/ComputedGoto/Label/LabelDecl/LabelAddr — the §2A
#     M2-C1 pre-pass minted
#     the name universe BEFORE any statement is emitted, and the W-R/W-W
#     splice law owns asm-goto label clones per site: a live `goto`/`&&label`
#     may target a definition that sits inside the arm, and a dead arm that
#     EXECUTES asm is the sims' corruption class B.
#   Switch/Case/CaseRange/Default — the enclosing switch's `_collect_cases`
#     pre-pass minted the `.Lcase_*`/`.Ldeflt_*` labels and wired them into
#     the compare chain BEFORE emission; dropping a marker's arm dangles the
#     chain's `je` (measured on the sims' stub, probe p02: `nm` answers
#     UNDEF `.Lcase_4` — class C, the relocation the sims' list missed).
#   StructDecl/EnumDecl/TypedefDecl — the W-T OWNERSHIP STACK interplay:
#     the emitter registers a layout/enum fact when it MEETS the
#     declaration, so a name a LIVE statement reads after the folded arm
#     would answer LOUD ("undefined").

_FOLD_BARE_DECL = (ast.VarDecl, ast.StructDecl, ast.EnumDecl, ast.TypedefDecl)
#   the W-O bare-decl family, generalized: an UNBRACED declaration arm keeps
#   its names in the enclosing scope for the LIVE region, so the fold may not
#   decide which of its two arms — kept or dropped — owns the declaration.

def _fold_unsafe(node) -> bool:
    """True when a subtree the fold would DISCARD carries a shape the fold
    refuses to drop. The walk is a stack over the dataclass fields (the
    sims' retained-stub reach: it must see the asm operand and `({...})`
    positions the statement walkers `stmt_children`/`stmtexprs_in_expr` own
    for OTHER questions, and it must not re-own either one's scope law) over
    the NAMED guard list above."""
    if node is None:
        return False
    stack = [node]
    while stack:
        cur = stack.pop()
        if isinstance(cur, (list, tuple)):
            stack.extend(cur)
            continue
        if not isinstance(cur, ast.Node):
            continue
        if isinstance(cur, (ast.Case, ast.CaseRange, ast.Default)):
            # CL-7: a marker reached WITHOUT passing through its own
            # Switch — its chain was minted outside the drop → refuse.
            return True
        if isinstance(cur, ast.Switch):
            # CL-7: a whole Switch drops with its chain and labels —
            # self-contained, do not descend.
            continue
        if isinstance(cur, _FOLD_UNSAFE):
            return True
        for fld in cur.__dataclass_fields__:
            v = getattr(cur, fld, None)
            if v is not None and v is not cur:
                stack.append(v)
    return False
