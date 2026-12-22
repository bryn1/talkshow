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

_FOLD_UNSAFE = (ast.StructDecl, ast.EnumDecl, ast.TypedefDecl,
                ast.ComputedGoto)
#   StructDecl/EnumDecl/TypedefDecl — the W-T OWNERSHIP STACK interplay:
#     the emitter registers a layout/enum fact when it MEETS the
#     declaration, so a name a LIVE statement reads after the folded arm
#     would answer LOUD ("undefined").
#   ComputedGoto — M6o KEPT on the flat list (MC 13713, named): a `goto
#     *ptr` jumps through a POINTER VALUE; the label set that feeds it can
#     live anywhere (`&&label` table inits), and the ref-COUNTING below
#     counts NAMES, not value-flow through a pointer slot. The kernel's
#     labels-as-values state machines (the W16 family) ride the shipped
#     refusal UNMOVED.
# M4 W19 CL-7 (MC 13216): Switch/Case/CaseRange/Default LEAVE the flat
# guard list — the walk below answers them PRECISELY (a whole `Switch`
# drops with its own chain; a CASE MARKER whose chain lives OUTSIDE the
# dropped arm still refuses — the sims' class C, `.Lcase_4` dangling,
# pinned by test_case_marker_under_a_folded_if_keeps_its_chain_label).
# M4 W20b D3a (MC 12404.2.231 / card 13255): `ast.Goto` LEFT the list: a
# DEAD `goto L` dropped with its arm removes a JUMP and dangles nothing
# (the LIVE label survives; an unreferenced label is valid asm). The
# dangerous direction — a live `goto` whose TARGET DEFINITION sits in the
# drop — is answered PRECISELY since M6o (below), and by the Label/
# LabelDecl flat refusal before it.
#
#                                M6o {DOOR-14} PRECISION (MC 13713 /
#                                card 13713): AsmStmt, Label, LabelDecl and
# LabelAddr LEAVE the flat list for folds that run WITH the function's
# label-reference view (`fn_refs` — a per-function NAME→reference count the
# codegen owns: `goto`/`&&label`/asm-goto uses counted across the whole
# function); the flat REFUSAL rides UNMOVED for every caller that runs
# WITHOUT the view (the parse-side door and the sealed WHG-B posture).
# The measured walls this answers (own-hands twins + real-TU .i,
# .tmp/m6o-build/red/):
#   AsmStmt — `if (0) { …of_reconfig_notifier_register(&i2c_of_notifier)…
#     WARN asm… }` (drivers/i2c/i2c-core-base.c:1942): an arm that never
#     EXECUTES never reaches gas, and the gcc twin emits NOTHING for it
#     (the .i literally reads `if (0)`; blcc kept the runtime-zero test
#     and carried the ref — 2 U rows the link could not resolve). The
#     guard's grounding — the §2A M2-C1 name universe and the W-R/W-W
#     asm-goto splice law — concerns labels, and those are now asked
#     PRECISELY: an arm asm whose goto-labels (AsmStmt.labels) have no
#     reference from OUTSIDE the drop drops; one whose labels a LIVE
#     statement still jumps to refuses.
#   Label/LabelDecl — the kernel's huge-guard idiom (fs/proc/task_mmu.c
#     clear_refs_pte_range: `ptl = pmd_trans_huge_lock(…); if (ptl)
#     { …pmdp_test_and_clear_young(…); out: spin_unlock(ptl); return 0;
#     }` with the closed NULL stub folded at the shipped W20d constprop):
#     the arm DEFINES `out:` and all its `goto out;` users INSIDE itself —
#     the flat refusal carried `pmdp_test_and_clear_young` to the link.
#     PRECISE ANSWER: drop iff every label name the drop DEFINES (Label/
#     LabelDecl/asm-goto sites) has fn_refs(name) == the number of
#     references (Goto/LabelAddr names) the DROP ITSELF contains — every
#     remaining reference dies with the drop. A name any LIVE statement
#     still references refuses (the E2 leg pins the refusal against
#     blcc's OWN posture — the gcc twin cannot even compile that shape:
#     `label used but not defined`).
_FOLD_BARE_DECL = (ast.VarDecl, ast.StructDecl, ast.EnumDecl, ast.TypedefDecl)
#   the W-O bare-decl family, generalized: an UNBRACED declaration arm keeps
#   its names in the enclosing scope for the LIVE region, so the fold may not
#   decide which of its two arms — kept or dropped — owns the declaration.


def label_ref_counts(node) -> dict:
    """M6o (MC 13713): the enclosing function's label-REFERENCE view —
    every name a `goto`, a `&&label`, or an asm-goto labels-section USES,
    counted across the WHOLE function (the drop included: `_fold_unsafe`
    runs `fn_refs(name) > drop's-own-uses` = "a LIVE user exists"). The
    codegen builds it once per `_emit_func` and hands it to the fold
    entries; None (no function view — parse-side, expr-only doors) keeps
    every label/asm shape on the sealed flat refusal. Counting descends
    through `Switch` subtrees (a label used inside a nested switch body
    is still a function-wide user) — unlike the DROP walk above, whose
    Switch skip is about chain labels, not uses."""
    counts = {}
    stack = [node]
    while stack:
        cur = stack.pop()
        if isinstance(cur, (list, tuple)):
            stack.extend(cur)
            continue
        if not isinstance(cur, ast.Node):
            continue
        if isinstance(cur, ast.Goto):
            counts[cur.name] = counts.get(cur.name, 0) + 1
        elif isinstance(cur, ast.LabelAddr):
            counts[cur.name] = counts.get(cur.name, 0) + 1
        elif isinstance(cur, ast.AsmStmt):
            for _l in cur.labels:
                counts[_l] = counts.get(_l, 0) + 1
        for fld in cur.__dataclass_fields__:
            v = getattr(cur, fld, None)
            if v is not None and v is not cur:
                stack.append(v)
    return counts

def _fold_unsafe(node, fn_refs=None) -> bool:
    """True when a subtree the fold would DISCARD carries a shape the fold
    refuses to drop. The walk is a stack over the dataclass fields (the
    sims' retained-stub reach: it must see the asm operand and `({...})`
    positions the statement walkers `stmt_children`/`stmtexprs_in_expr`
    own for OTHER questions, and it must not re-own either one's scope
    law) over the NAMED guard list above. `fn_refs` (M6o): the enclosing
    function's label-REFERENCE count (goto/&&label/asm-goto names), or
    None = no view = the sealed flat refusal for every label/asm shape."""
    if node is None:
        return False
    defined = []          # label names the DROP defines (M6o)
    inside = []           # label names the DROP itself references (M6o)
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
        if isinstance(cur, (ast.Label, ast.LabelDecl, ast.LabelAddr,
                            ast.AsmStmt)):
            if fn_refs is None:
                # The sealed WHG-B posture: no label view, no answer.
                return True
            if isinstance(cur, ast.Label):
                defined.append(cur.name)
            elif isinstance(cur, ast.LabelDecl):
                defined.extend(cur.names)
            elif isinstance(cur, ast.LabelAddr):
                inside.append(cur.name)
            else:                              # AsmStmt
                defined.extend(cur.labels)     # asm-goto jump labels
        elif isinstance(cur, ast.Goto):
            if fn_refs is not None:
                inside.append(cur.name)
        for fld in cur.__dataclass_fields__:
            v = getattr(cur, fld, None)
            if v is not None and v is not cur:
                stack.append(v)
    if fn_refs is not None:
        for nm in set(defined):
            # A name the drop defines that the FUNCTION references more
            # often than the DROP does has a LIVE user outside the arm —
            # the fold may not drop its definition. (fn_refs counts the
            # whole function INCLUDING the drop, so equality is exactly
            # "every user dies with the drop".)
            if fn_refs.get(nm, 0) > inside.count(nm):
                return True
    return False
