# LINES reason: THE function/statement tree walk is ONE seam — the
# retired blcc/codegen.py law rides this class: the walk also binds
# frames, temps and local inits; splitting it further would duplicate
# the walk (§3 concern boundary). The audit row F-03 ships the class
# UNTOUCHED at one home; splitting a class across files is NOT a
# mechanical move (method extraction rides the mixin precedent — w23b
# type_map.py / w23c inliner_mixin.py law).

from __future__ import annotations

import dataclasses
import re

from typing import Dict, List, Optional, Tuple

from blcc import ast
from blcc.data import DataEmitter
from blcc.expr_codegen import REG_ARGS, ExprEmitter, _fp
from blcc.i128 import mem8   # W-B: hi-limb address form (i128.py law)
from blcc.inliner import InlinerMixin   # M4 W-P (MC 12705): THE inline pass
from blcc.types import stmtexprs_in_expr, TypeMap, _roundup8, is_i128, is_unsigned, stmt_children
from blcc.types import (_fold_unsafe, _collect_idents,  # W20 DCE-1: the
                            label_ref_counts)  # M6o: fn-wide label refs
#   dead-arm guard trio MOVED to types.py, the module both blcc.codegen and
#   blcc.expr_codegen import (expr_codegen's own header law forbids it from
#   importing this one) — ONE guard, consulted now by the statement `if`
#   fold AND the conditional-EXPRESSION fold. `_fold_ok` below is this
#   side's only consumer.
from blcc.asmgen import AsmGenMixin
from blcc import predef

from blcc.codegen.cg_tables import _W20D_PURE_BUILTINS, _STORE_OP, _REG, _W20D_MISS
from blcc.codegen.fnstate import _FnState
from blcc.codegen.fold_ok import _fold_ok
from blcc.codegen.tail_reachable import _dead_run_to_marker, _tail_reachable
from blcc.codegen.w20_written import _w20_written
from blcc.codegen.w20_qualified import _w20_qualified
from blcc.codegen.switch_fallback import _SwitchFallback


_RBP_MEM = re.compile(
    r"(-?(?:0x[0-9a-fA-F]+|\d+)(?:[+-](?:0x[0-9a-fA-F]+|\d+))*)\(%rbp\)")
_RBP_TERM = re.compile(r"([+-]?)(0x[0-9a-fA-F]+|\d+)")

# M6q22 DOOR-22 {N-BOOT-CHAIN-FRAME-BLOAT}: the translation units the lead
# ratified on card MC 13775 item (c) (ruling 2026-12-25) for the frame-slot
# reclamation gate.  The recorded boot chain stack-overflowed the 16K task
# stack (frame census: per-TU blcc frame sums 10-45KB over the GCC twins,
# .tmp/m6q22-build/logs/frame-census-face.txt).  Each entry carries one
# ratification; no other TU may join this tuple without a new lead ruling.
# All other TUs, including the timer canary and the xarray/sort unratified
# guards, keep the original inliner frame allocation path byte-for-byte.
_BOOT_CHAIN_FRAME_REUSE_TUS = (
    "lib/rbtree.c",  # item (b): the recorded fault frame rb_insert_color
    "drivers/block/virtio_blk.c",
    "fs/buffer.c",
    "mm/filemap.c",
    "mm/page_alloc.c",
    "block/blk-mq.c",
    "block/blk-core.c",
    "fs/block_dev.c",
    "block/bio.c",
    "block/genhd.c",
    "kernel/workqueue.c",
    "drivers/base/core.c",
    "drivers/base/dd.c",
    "fs/inode.c",
    "fs/kernfs/dir.c",
    "lib/kobject.c",
    "mm/vmalloc.c",
    "arch/x86/kernel/apic/apic.c",
    "arch/x86/kernel/alternative.c",
    "block/blk-mq-sched.c",
    "block/mq-deadline.c",
    "block/partitions/core.c",
    "block/partitions/efi.c",
    "drivers/base/bus.c",
    "drivers/base/cacheinfo.c",
    "drivers/base/driver.c",
    "drivers/virtio/virtio.c",
    "fs/char_dev.c",
    "fs/sysfs/symlink.c",
    "init/main.c",
    "lib/sbitmap.c",
    "lib/vsprintf.c",
    "mm/slob.c",
)


def _emitted_rbp_highwater(lines):
    """Largest negative rbp displacement in the final emitted lines.

    Inline splice exits can move the allocation cursor backwards.  The
    prologue must nevertheless cover slots referenced by earlier inline
    bodies, so size it from the emitted text rather than that cursor alone.
    Signed displacement expressions are included conservatively.
    """
    high = 0
    for line in lines:
        for match in _RBP_MEM.finditer(line):
            expression = match.group(1)
            terms = [(sign, int(digits, 0)) for sign, digits in
                     _RBP_TERM.findall(expression)]
            value = sum(-number if sign == "-" else number
                        for sign, number in terms)
            if value < 0:
                high = max(high, -value)
            if expression.startswith("-") or value < 0:
                for sign, number in terms:
                    if sign == "-":
                        high = max(high, number)
    return high


class Codegen(TypeMap, ExprEmitter, DataEmitter, AsmGenMixin, InlinerMixin):
    def __init__(self, tu: ast.TranslationUnit):
        self.tu = tu
        # M6q21 DOOR-21: the frame-slot reclamation lever is deliberately
        # scope-gated.  M6q22 DOOR-22 widens the SAME gate by the TUs the
        # lead ratified on card MC 13775 items (b) and (c) — see
        # _BOOT_CHAIN_FRAME_REUSE_TUS for the named ratification set.
        # All other TUs, including the timer canary and the xarray/sort
        # unratified guards, keep the original inliner frame allocation
        # path byte-for-byte.
        tu_file = tu.file.replace("\\", "/")
        self._sched_frame_reuse = (
            tu_file.startswith("kernel/sched/") or "/kernel/sched/" in tu_file
            or any(tu_file == tu_rel or tu_file.endswith("/" + tu_rel)
                   for tu_rel in _BOOT_CHAIN_FRAME_REUSE_TUS))
        self.funcs: Dict[str, ast.FuncDecl] = {}
        self.aliases: Dict[str, tuple] = {}   # M4 W2 §6 (MC 12545):
        # alias-name -> (target-name, is_static, decl-node); body-less
        # `alias` declarations never reach self.funcs (the dict holds
        # DEFINITIONS only), so they ride this channel to `.set`.
        self.sigs: Dict[str, Tuple[Tuple[ast.Param, ...], ast.Node]] = {}
        self.globals: Dict[str, ast.VarDecl] = {}
        # §2.7: the va tag is PREDEFINED (the kernel .i streams only carry
        # `typedef __builtin_va_list va_list;` — the struct text does not).
        self.structs: Dict[str, Optional[Tuple[ast.Member, ...]]] = {
            predef.TAG: predef.VA_MEMBERS}
        self.enums: Dict[str, int] = {}
        self._enum_marks: List[Dict[str, Optional[int]]] = []  # W-Q block
        # scopes: one dict per enclosing Compound recording the enum names
        # an inner EnumDecl registered, with their PREVIOUS values (None =
        # absent); the Compound arm REVERTS them on scope exit (q10b law:
        # block enum constants never leak to file scope).
        self.strings: Dict[bytes, str] = {}
        self._str_order: List[Tuple[str, bytes]] = []
        self._label_n = 0
        # M4 W21b (MC 13375) MIXED-REGIME PAIR: counter of the live
        # RUNTIME-REGIME contexts — a runtime pointer +/- evaluation and
        # a POINTER call-arg staging (reads in expr_codegen). >0 means
        # the emitted leg participates in a runtime chain: no link-time
        # absolute (head fold) may surface under it.
        self._runtime_pair = 0
        # §1c (MC 12486): static-local symbol counter — gcc's `name.N`
        # FORM (nm law; the VALUE is a gcc SSA artifact — blcc's own law
        # is declaration order, deterministic per TU).
        self._static_n = 0
        self.static_objs: List[ast.VarDecl] = []
        # M4 W15b (MC 12404.2.214): §1c SIBLING scope groups — per
        # COLLECTING FUNCTION (id(self.fn): one dict per body, the scope
        # the flat static_objs map could not honestly carry — W-AD's
        # ib19/ib30 refusal), plain name → §1c symbol. The emit anchor
        # (`_fold_siblings`) reads exactly the emitting object's group;
        # data._const's static-ctx door binds ONLY through it.
        self._static_sibs: Dict[int, Dict[str, str]] = {}
        self._static_group_of: Dict[str, int] = {}
        # M6k K-3 (card 13665 / MC 12404.28): the same group's DECLARED
        # (sized) TYPES, keyed the same way — the fold-time TYPE view
        # the `_fold_siblings` symbol row never carried (intel_dpll_mgr
        # ARRAY_SIZE(even_dividers) root cause, probes p_k3c/p_k3b: the
        # name bound through W21f, the TYPE raised `'even' undeclared`).
        self._static_sib_ty: Dict[int, Dict[str, object]] = {}
        # M4 W16: §1c static group -> (minted flat label map, _FnState
        # kept alive) — the `&&label`-in-static-initializer bind home.
        self._static_labels: Dict[int, tuple] = {}
        self.fn = _FnState("<none>")
        # M3 §3.10 file-scope binds (asm.h:189 current_stack_pointer): name
        # → (reg, type). NEVER .bss/.data storage (v2 posture) — the name
        # rides the register itself.
        self.regasm_global: Dict[str, tuple] = {}
        self.loops: List[Tuple[str, Optional[str]]] = []
        self._case_lbl: Dict[int, str] = {}
        self._collect()
        # M4 W-P (MC 12705, AM17): the inline call-graph, AFTER collection
        # (it needs the full TU view: candidates, sites, cycles, addr-taken).
        self._inl_init()

    # -- collection pass -------------------------------------------------------

    def _collect(self) -> None:
        # M4 W19 CL-4 (MC 13216): a function's `section` attribute MERGES
        # across its declarations (gcc-11.4 twin law measured: kernel
        # `static void __init ssb_select_mitigation(void);` forward at
        # bugs.c:40 + the bare definition at :2155 — the DEFINITION lands
        # in .init.text; riding the prototype-less definition blcc kept
        # it .text, referencing .init.text:__ssb_select_mitigation — the
        # single modpost residual left by CL-1..CL-3).
        dsec: Dict[str, Tuple[tuple, ...]] = {}
        for d in self.tu.decls:
            if isinstance(d, ast.FuncDecl):
                if d.name in self.sigs and d.body is not None \
                        and d.name in self.funcs:
                    self._err(d, "redefinition of function '{}'".format(d.name),
                              d.name)
                self.sigs[d.name] = (d.params, d.ret_type,
                                  d.variadic)
                if d.alias_of is not None:
                    if d.name in self.aliases:
                        self._err(d, "duplicate 'alias' for '{}'".format(
                                  d.name), d.name)
                    self.aliases[d.name] = (d.alias_of, d.is_static, d,
                                            False)
            elif isinstance(d, ast.VarDecl) and d.alias_of is not None:
                # M6j (MC 12404.27 / card 13633): the OBJECT spelling of
                # the SAME ledger — extern-only (parser law), no storage,
                # `.set` emission below, letters from its own declaration.
                if d.name in self.aliases:
                    self._err(d, "duplicate 'alias' for '{}'".format(
                              d.name), d.name)
                self.aliases[d.name] = (d.alias_of, d.is_static, d, True)
            if isinstance(d, ast.FuncDecl):
                _s = tuple(a for a in getattr(d, "attrs", ())
                           if a[0] == "section")
                if d.body is None:
                    if _s:
                        dsec[d.name] = _s
                else:
                    if _s:
                        self.funcs[d.name] = d
                    else:
                        if d.name in dsec:
                            d = dataclasses.replace(d, attrs=tuple(
                                a for a in getattr(d, "attrs", ())
                                if a[0] != "section") + dsec[d.name])
                        self.funcs[d.name] = d
            elif isinstance(d, ast.VarDecl):
                _sp = d.type
                while isinstance(_sp, ast.Qualified):
                    _sp = _sp.inner
                if isinstance(_sp, ast.FuncType):
                    # M6d {DOOR-3} (card 13538): a declarator that RESOLVED
                    # to a FUNCTION type declares a function, never an
                    # object (C 6.7.6.3p8; gcc MEASURED probes/m6d-t10:
                    # `extern typeof(f) f;` keeps the VALUE decay through
                    # sigs rc0). The ___EXPORT_SYMBOL re-declaration is
                    # therefore NO new entry: the funcs/sigs law rides
                    # UNMOVED and no object emission shadows the function
                    # (registering it would shadow `_ident_ty`'s sigs arm
                    # with a FuncType value — the segfault family). Plain
                    # node test ONLY: a LAZY typeof node is not a FuncType
                    # and rides the deferred posture UNMOVED (the wgF08
                    # family the parser card pinned).
                    continue
                if d.asm_bind is not None:
                    # M3 §3.10: a file-scope register-asm bind is a REG
                    # fact, not an object — no .bss/.data, ever (v2 law
                    # upheld; SCRATCH-class binds LOUD in _asm_file_bind).
                    self._asm_file_bind(d)
                    continue
                if d.name in self.globals:
                    prev = self.globals[d.name]
                    # §2.8: `extern T x;` beside a defining/tentative
                    # decl of the same name is a RE-DECLARATION of one
                    # object, never a second definition.
                    if d.is_extern and d.init is None:
                        continue
                    if prev.is_extern and prev.init is None:
                        d = dataclasses.replace(
                            d, type=self._sized_array_decl(d.type, d.init, d)
                            or d.type)
                        self.globals[d.name] = d
                        continue
                    if (prev.init is None and not prev.is_extern
                            and d.init is not None):
                        # M4 W-AC (MC 12404.2.133 / job 12787): the
                        # TENTATIVE half of the §2.8 one-object rule (the
                        # REDEF-GLOBAL real-wall family — vdso/vma.c:252
                        # `vvar_mapping`, kernel/sched/fair.c:11478
                        # `fair_sched_class`, 17-stream crowd): a
                        # file-scope tentative decl (no init, non-extern)
                        # followed by a DEFINITION is ONE object; the
                        # defining decl replaces it here and the single
                        # `for name in self.globals` walk below emits it
                        # once (rd01/rd02/rd05 measured PAIR; section
                        # attrs ride `d` unchanged). Two DEFINING decls
                        # keep the LOUD (rd03 gcc-LOUD twin); repeated
                        # tentatives stay the NAMED residual (rd04 —
                        # this door opens exactly the measured walls).
                        d = dataclasses.replace(
                            d, type=self._sized_array_decl(d.type, d.init, d)
                            or d.type)
                        self.globals[d.name] = d
                        continue
                    if (prev.init is None and not prev.is_extern
                            and d.init is None and not d.is_extern
                            and prev.is_static and d.is_static):
                        # M4 W15d (MC 12404.2.218 / job 13141): the
                        # INTERNAL half of the §2.8 one-object rule —
                        # C11 6.9.2p2 lets TWO TENTATIVE declarations of
                        # one internal-linkage object stand (net/netlink/
                        # genetlink.c:819 `genl_ctrl`; gcc-11.4 rc0, the
                        # t01 twin measured in tests/test_core_m4w15d.py).
                        # The FIRST row stands — type, attrs and the
                        # zero-init .bss emission UNMOVED (the W-AC i5
                        # bytes; the single `for name in self.globals`
                        # walk emits ONE object, the single-emission leg
                        # pins it). The EXTERNAL pair stays the rd04
                        # NAMED residual (the COMMON-merge law is that
                        # card's separately priced decision — r04); a
                        # tentative AFTER a definition stays LOUD (rd06
                        # twin, r05); the linkage-clash pair already
                        # answers the extern arms above (pair-LOUD with
                        # gcc, measured, r06).
                        continue
                    if (prev.init is not None and not prev.is_extern
                            and d.init is None and not d.is_extern
                            and d.is_static and prev.is_static
                            and self._types_compatible(prev.type, d.type)):
                        # M6k K-6 (card 13665 / MC 12404.28): the W15d
                        # r05 NAMED residual door opens EXACTLY for the
                        # measured hiddev shape (hiddev.c:926 bare
                        # `static struct usb_class_driver hiddev_class;`
                        # after the 865 DEFINITION). THE MEASURED LAW
                        # (gcc 11.4 -std=gnu89 -Os -fno-common, probes
                        # m1.c rc0 SILENT): C11 6.9.2p2's tentative
                        # definition covers EXTERNAL linkage only — a
                        # `static` no-init row after the definition is
                        # a plain RE-DECLARATION, not a second
                        # definition: the FIRST row (the definition)
                        # stands, type/attrs/bytes UNMOVED, the single
                        # globals walk still emits ONE object (e51).
                        # Arms that stay LOUD, each gcc-rc1-measured:
                        # DOUBLE DEFINITION `= {2}` (e52, m3.c), TYPE
                        # CLASH (e53, m4.c — answered through the
                        # shipped compat question before this row).
                        # The EXTERNAL def+tentative row is gcc rc0
                        # (m2.c measured, even -fno-common) but stays
                        # the r05 NAMED residual here: the COMMON-merge
                        # decision is the separately-priced card (r04
                        # precedent). A re-decl of an incomplete-array
                        # def (`static int a[];` after `a[2]`) keeps
                        # the compat-LOUD (gcc rc0 — disclosed
                        # LOUD-DIV, volume 0 at the defconfig face).
                        continue
                    self._err(d, "redefinition of global '{}'".format(d.name),
                              d.name)
                sized = self._sized_array_decl(d.type, d.init, d)
                if sized is not d.type:   # nodes are frozen — carry a copy
                    d = dataclasses.replace(d, type=sized)
                self.globals[d.name] = d
            elif isinstance(d, ast.StructDecl):
                if d.members is not None:
                    if self.structs.get(d.tag) is not None:
                        self._err(d, "redefinition of struct '{}'".format(d.tag),
                                  d.tag)
                    self.structs[d.tag] = d.members
                    if d.attrs:
                        reg = getattr(self, "struct_tag_attrs", None)
                        if reg is None:
                            reg = self.struct_tag_attrs = {}
                        reg[d.tag] = d.attrs        # M42 layout attrs ACT
                elif d.tag not in self.structs:
                    self.structs[d.tag] = None
            elif isinstance(d, ast.EnumDecl):
                for name, value in d.constants:
                    self.enums[name] = value

    # -- labels, temp slots, local slots, emit primitives -------------------------

    def _label(self, what: str) -> str:
        self._label_n += 1
        return ".L{}_{}".format(what, self._label_n)

    # -- M2-C1: the label pre-pass (§2A/§2.5, MC 12460) ----------------------

    @staticmethod
    def _child_stmts(s):
        return stmt_children(s)

    def _collect_labels(self, fd: ast.FuncDecl):
        """Enumerate every C label of the function body and assign the
        deterministic M2-C1 name `.L<fn>_<label>_<k>`. §2.5 keeps the
        FLAT function-wide namespace for plain labels; M4 W-S (MC 12716)
        adds the SCOPED law for `({...})` groups (l01-l13 measured at
        gcc 11.4 -Os, .tmp/m4-ws/out/laws-gcc.txt): a label DEFINED
        inside a group is LOCAL to it — two groups may define the SAME
        name (l13), a root label may share it (l11) — while the group
        itself may NOT define it twice (l12: duplicate LOUD). Group defs
        register in `_se_defs[id(group)]` and ride `_se_run`'s overlay;
        the returned flat map is the root scope. `_lbl_depth` records
        the MIN definition depth per name: §2.4(d) makes a goto/&&label
        from OUTSIDE into a `({...})` a mirror-reject (gcc rejects the
        jump INTO the braced group) — a name whose only defs are deeper
        than the point of use is never silently resolved. Undefined
        targets resolve to LOUD through _label_ref — never a
        silently-fresh name (M2-C4)."""
        kcount: Dict[str, int] = {}        # per name ⇒ globally unique .L
        dups: Dict[object, str] = {}       # (scope, name) ⇒ seen once
        out: Dict[str, str] = {}
        self._se_defs: Dict[int, Dict[str, str]] = {}
        self._se_decls: Dict[int, set] = {}    # M4 W-T: names the group
        # DECLARED via `__label__` — the scoped-USE law keys on these:
        # a use inside a group that DECLARES the name resolves ONLY to
        # the group's own definition (gcc: "label 'h' used but not
        # defined" even when root/outer defines it — g05/g07 LOUD twin,
        # the ONE place is _label_ref below).
        self._se_chain: List[int] = []         # active group scopes
        self._lbl_depth: Dict[str, int] = {}

        def define(s, scope, depth):
            key = (scope, s.name)
            if key in dups:
                self._err(s, "duplicate label '{}' in one function "
                          "(§2.5 — flat function-wide namespace)"
                          .format(s.name), s.name)
            dups[key] = s.name
            k = kcount.get(s.name, 0)
            kcount[s.name] = k + 1
            asm = ".L{}_{}_{}".format(fd.name, s.name, k)
            # M6h (MC 12404.25): the CONCATENATION can collide across
            # functions — `sata_pmp_eh_recover_pmp`:`fail` and
            # `sata_pmp_eh_recover`:`pmp_fail` mint the SAME string
            # (drivers/ata/libata-pmp.o, the GAS "symbol … already
            # defined" wall behind LEVER-1's door; probes labelcoll).
            # ONE TU-level used-set (the M2-C1 determinism holds: a
            # pure function of TU order, label text, occurrence
            # index — k merely bumps PAST a collision). Volume 0
            # before this file: no shipped .s ever renamed — every
            # non-colliding name mints VERBATIM the old string, so
            # the byte-anchor populations are untouched.
            used = getattr(self, "_lbl_used", None)
            if used is None:
                used = self._lbl_used = set()
            while asm in used:
                k += 1
                kcount[s.name] = k + 1
                asm = ".L{}_{}_{}".format(fd.name, s.name, k)
            used.add(asm)
            if scope is None:
                out[s.name] = asm
            else:
                self._se_defs.setdefault(scope, {})[s.name] = asm
            prev = self._lbl_depth.get(s.name)
            self._lbl_depth[s.name] = depth if prev is None \
                else min(prev, depth)

        def walk_value(g, depth):
            """M4 W-U COMMIT-0 (MC 12739, F-G3): a group's VALUE lives
            OUTSIDE its `stmts` — the parser lifts the final expression
            there and leaves an empty statement in its place — so the
            groups riding in a group's VALUE (the nested-`({...})` helper
            shape) were NEVER walked: their `__label__` DECLARATIONS and
            definitions went uncollected, and an uncollected declaration
            is an unenforced scope. That is the real root of the
            innermost-only gap: the use walked outward past a group whose
            scope had never been recorded and bound a definition gcc
            refuses (`shapes/q4.c`: gcc LOUD, tip QUIET). Walk the value
            chain in the groups' OWN scopes, one level deeper each step
            (the depth the emitter's `_se_run` will push)."""
            v = g.value
            if v is None:
                return
            if isinstance(v, ast.StmtExpr):
                walk(v.stmts, depth + 1, id(v))
                walk_value(v, depth + 1)
                return
            for e in stmtexprs_in_expr(v):
                walk(e.stmts, depth + 1, id(e))
                walk_value(e, depth + 1)

        def walk(nodes, depth, scope):
            for s in nodes:                       # document order ⇒ k
                if isinstance(s, ast.LabelDecl) and scope is not None:
                    # M4 W-T: a group's `__label__` DECLARATION scopes
                    # the NAME to the group — record it for _label_ref.
                    self._se_decls.setdefault(scope, set()).update(s.names)
                if isinstance(s, ast.Label):
                    define(s, scope, depth)
                if isinstance(s, ast.StmtExpr):
                    # A group at STATEMENT position (`if (c) ({...})`)
                    # owns a scope too (W-S): children walk under id(s).
                    # W-U: its VALUE chain belongs to the SAME scope
                    # extent (`walk_value`); the expression-field scan
                    # below would walk it at the wrong depth, so a group
                    # owns its value and nothing else does.
                    walk(self._child_stmts(s), depth + 1, id(s))
                    walk_value(s, depth + 1)
                else:
                    walk(self._child_stmts(s), depth, scope)
                    # Labels also live in `({...})` groups that ride an
                    # EXPRESSION (`x = ({ __label__ h; h: (long)&&h; });`):
                    # scan the statement's expression fields for braced
                    # groups and walk their statements one level deeper —
                    # in their OWN scope (§2.4d + W-S scoping).
                    for e in stmtexprs_in_expr(s):
                        walk(e.stmts, depth + 1, id(e))
                        walk_value(e, depth + 1)
        walk(self._child_stmts(fd.body), 0, None)
        return out

    # -- §2.4 statement-expression emission (M2-C5 leg 1) --------------------

    def _se_run(self, n, with_value: bool, as_addr: bool = False,
                discard_value: bool = False) -> None:
        """Emit a `({...})`: its statements execute at this point (all
        values live in %rax at statement boundaries, §3 ⇒ the final
        expression's value simply lands in %rax). Names declared inside
        the braced group DIE at `})` (§2.4a) — locals map snapshot; the
        frame slots they used stay allocated, which is harmless.
        Nesting depth guards the §2.4d jump-INTO reject.

        M4 W-U COMMIT-1 (MC 12739) `as_addr`: the SAME scope law answering
        the ADDRESS of the final expression — gcc's stmt-expr-as-lvalue
        law, where the group ALIASES the object its final names (no temp
        materialization). The slot snapshot above is the corruption seam:
        names die at `})` but the SLOTS live on, which is exactly what
        makes the address good for the enclosing copy/store (the W-U
        lifetime run-pairs and the 4 plant-RED guard shapes measure that
        claim; a slot reused before the copy lands is the plant)."""
        saved = dict(self.fn.locals)
        saved_lbl = self.fn_labels
        se = self._se_defs.get(id(n))
        if se:                                    # W-S scope overlay: the
            self.fn_labels = dict(saved_lbl)      # group's defs shadow
            self.fn_labels.update(se)             # outward (innermost-
        self._se_depth += 1                       # wins, l11 measured)
        self._se_chain.append(id(n))              # M4 W-T: active scope
        try:                                      # stack for the USE law
            for st in n.stmts:
                self._stmt(st)
            if as_addr:
                if n.value is None:
                    self._err(n, "void value not ignored as it ought to be "
                              "(§2.4c)", "statement expression")
                self._emit_addr(n.value)
            elif with_value:
                if discard_value and self._se_void_value(n.value):
                    # M4 W11 (MC 12404.2.195): the lifted tail is VOID
                    # (judged HERE — the group's own locals are alive,
                    # the wait_event `__ret` spine proves the scope law)
                    # and the caller drops the value — arm the shipped
                    # one-level discard so the tail emits as the
                    # statement gcc runs (see `_ex_stmtexpr`).
                    self._discarding = True
                self._emit_expr(n.value)
        finally:
            self._se_chain.pop()
            self._se_depth -= 1
            self.fn_labels = saved_lbl
            self.fn.locals = saved

    def _ex_generic(self, n) -> None:
        # §2.6d selection rules live in TypeMap.generic_select (shared by
        # _ty(Generic)); codegen emits ONLY the chosen arm — untaken arms
        # are never analyzed (§2.6d call-arms leg: ran_nosel stays 0).
        self._emit_expr(self.generic_select(n)[1])

    def _ex_stmtexpr(self, n) -> None:
        # §2.4(c): `({;})` is void — legal as a statement, and here it is
        # used AS A VALUE: gcc's "void value not ignored as it ought to
        # be" is the wall (never a silent 0).
        if n.value is None:
            if self._discarded_parent:
                # M4 W-V COMMIT-V (MC 12747, law rows e19/e23): THIS
                # use's value is DISCARDED — gcc runs the group for its
                # effects and owes no value. The context exists only
                # where a value is provably dropped (see the ONE
                # one-level law at `_emit_expr`); the ASSIGN-RHS,
                # CALL-ARG and BINARY-OPERAND postures of risk seam 3
                # never open it, so they keep the wall below / the tip
                # posture exactly as measured (e20-e22 untouched).
                self._se_run(n, False)
                return
            self._err(n, "void value not ignored as it ought to be (§2.4c)",
                      "statement expression")
        if self._discarded_parent:
            # M4 W11 COMMIT-1 (MC 12404.2.195) — the group's lifted tail
            # may itself be VOID: a nested void group (`({ ({…do{}while(0);}); });`
            # — the percpu/__IP6_*_STATS spine) or a void-typed expression
            # (the `?:`-with-void-arm tail of iterate_and_advance/copyout).
            # The parse-side tail law (gnu89, gcc parity — max_t rides it)
            # keeps the tail in the VALUE slot; gcc's group is then VOID
            # and a caller that DROPS the value runs the tail as a
            # statement. The VOIDNESS is judged inside `_se_run` AFTER the
            # group's statements RAN (scope law: wait_event_timeout's
            # `__ret` tail is undeclared before its own body — the first
            # eager-typed attempt REGRESSED that stream, NAMED) — and a
            # nested group answers STRUCTURALLY (value is None) without
            # typing through dead scopes; every non-void posture keeps
            # the shipped value door untouched. Keyed on the ONE W-V
            # discard view — the arm-inheritance posture W-V e19 ships
            # for conditional arms. The value DOORS are untouched:
            # without the discard context the tail still rides the wall
            # above / the §1c home (WAQ e20-e22 both-REFUSE rows UNMOVED,
            # t19 stays LOOSE).
            self._se_run(n, True, discard_value=True)
            return
        self._se_run(n, True)

    def _se_void_value(self, v) -> bool:
        """M4 W11 (MC 12404.2.195): may a group's lifted tail emit as a
        DISCARDED statement? Called from `_se_run` with the group's scope
        ALIVE (the wait_event `__ret` spine proves the scope law — the
        first eager-typed attempt REGRESSED that stream, NAMED). A group
        tail DELEGATES: it answers at its OWN use-home one hop down (the
        inner `value is None` law / its own recursion), so no scope is
        ever typed while inert; any other tail answers through the
        SHIPPED type views (`_cond_ty` — W-AQ — call return types, casts)
        decayed to the same `void` key the `_ex_cond` home uses. The
        answer only ever ARMS the shipped one-level discard — a value a
        caller provably drops cannot be corrupted by the arm; non-void
        tails land on the identical shipped emission."""
        if isinstance(v, ast.StmtExpr):
            return True
        ty = self._decay(self._ty(v))
        return isinstance(ty, ast.BuiltinType) and ty.name == "void"

    def _label_ref(self, at, name: str) -> str:
        # M4 W-U COMMIT-0 (MC 12739, F-G3): the USE law is a SCOPE WALK,
        # not an innermost-only test. The SCOPING group of a use is the
        # INNERMOST ACTIVE group that DECLARES the name (rows q1/q4/q6
        # measured at gcc 11.4 -Os REC, .tmp/m4-wu/shapes/); the use
        # resolves ONLY to that group's own DEFINITION, and a declaring
        # group WITHOUT its definition LOUDs (gcc: "label 'h' used but
        # not defined"). The W-T twin keyed on `_se_chain[-1]` alone, so
        # a use NESTED UNDER the declaring group walked past the scope
        # and resolved outward to a root/outer definition gcc refuses —
        # the QUIET-today divergence named by that row set. No active
        # group declares the name ⇒ the outward walk through fn_labels
        # is UNCHANGED (wt0d + own q3r pair legs); §2.4d jump-INTO law
        # UNTOUCHED. This REPLACES the single-group arm: one mechanism,
        # the one classifying place (goto AND &&label route through it).
        lbl = None
        scoped = False
        for g in reversed(self._se_chain):
            if name in self._se_decls.get(g, ()):
                scoped = True
                lbl = self._se_defs.get(g, {}).get(name)
                if lbl is None:
                    self._err(at, "label '{}' used but not defined (§2.5 — "
                              "declared __label__ in the statement expression, "
                              "no definition IN the group; gcc LOUD twin)".format(
                                  name), name)
                break
        if not scoped:
            lbl = self.fn_labels.get(name)
            if lbl is None:
                self._err(at, "label '{}' used but not defined (§2.5)".format(
                    name), name)
        if self._lbl_depth.get(name, 0) > self._se_depth:
            self._err(at, "jump INTO a statement-expression is rejected "
                      "(§2.4d — mirror of the gcc error)", name)
        return lbl

    def _t(self) -> str:
        self.fn.temp_top += 1
        self.fn.temp_high = max(self.fn.temp_high, self.fn.temp_top)
        return "{}(%rsp)".format(8 * self.fn.temp_top)

    def _unt(self, k: int = 1) -> None:
        self.fn.temp_top -= k

    def _slot(self, ty: ast.Node, at) -> int:
        # arrays keep their FULL size here (§4) — only _load/_ty/_store decay;
        # an unsized array (parameter) already sizes to 8 in _size().
        sz = _roundup8(max(self._size(ty, at), 8))
        if is_i128(self._decay(ty)) and self.fn.frame % 16:
            # W-B (MC 12596, al.c measured): a 16-byte object's frame slot
            # is 16-byte ALIGNED — bump the running frame to a 16 boundary
            # first (the slot base is rbp-frame, so frame %16==0 ⇒ the
            # object address is 16-aligned, exactly gcc's -O0 law).
            self.fn.frame += 8
        self.fn.frame += sz
        return -self.fn.frame

    def _e(self, line: str) -> None:
        self.fn.lines.append("    " + line)

    def _imm(self, v: int) -> None:
        if -2 ** 31 <= v < 2 ** 31:
            self._e("movq ${}, %rax".format(v))
        else:
            self._e("movabsq ${}, %rax".format(v))

    def _load(self, ty: ast.Node, mem: str, at=None) -> None:
        # M4 W-B (MC 12596): a 128-bit "content load" IS the VALUE LAW —
        # the value is the 16-byte OBJECT, so %rax carries its ADDRESS
        # (the aggregate idiom, §4). A deref `(%rax)` already IS the
        # address; named storage leaqs it. No consumer ever pair-loads
        # implicitly: bits move only through blcc/i128.py's measured arms.
        if is_i128(self._decay(ty)):
            if mem != "(%rax)":
                self._e("leaq {}, %rax".format(mem))
            return
        sz = self._size(self._decay(ty), at)
        uns = is_unsigned(ty) and sz < 8
        if sz == 0:
            # M4 W-S (MC 12716): the EMPTY struct (`typedef struct { }
            # arch_spinlock_t`, spinlock_types_up.h:25) has NO CONTENT:
            # gcc -Os copies zero bytes and leaves the register
            # undefined; the value is UNOBSERVABLE (an object with no
            # member has nothing to read — identity rides ADDRESSES,
            # which the slot/lea paths never load). blcc answers the
            # determinate 0 (measured posture pairs: rc0 rows s14/s15
            # of the W-S law table, .tmp/m4-ws/out/laws-gcc.txt).
            self._e("movq $0, %rax")
            return
        if sz == 1:
            self._e("movzbq {}, %rax".format(mem) if uns
                    else "movsbq {}, %rax".format(mem))
        elif sz == 2:
            self._e("movzwq {}, %rax".format(mem) if uns
                    else "movswq {}, %rax".format(mem))
        elif sz == 4:
            self._e("movl {}, %eax".format(mem))     # 32-bit op per §4
            if not uns:
                self._e("movslq %eax, %rax")         # re-intern negatives
        elif sz == 8:
            self._e("movq {}, %rax".format(mem))
        else:
            self._err(at or self.tu, "cannot load a {}-byte value (§4)".format(sz),
                      "load")

    def _store(self, ty: ast.Node, mem: str, src: str = "a", at=None) -> None:
        # W-B (MC 12596): storing a 128-bit value = PAIR COPY from the
        # value's ADDRESS (the value law): the source register carries a
        # 16-byte object, movq by movq — the measured gcc spill is two
        # 8-byte moves (al.c: `movq %rax,-16(%rbp)` / `movq $0,-8(%rbp)`).
        if is_i128(self._decay(ty)):
            sr, tr = _REG[8][src], ("%rcx" if src == "a" else "%rax")
            self._e("movq ({}), {}".format(sr, tr))
            self._e("movq {}, {}".format(tr, mem))
            self._e("movq 8({}), {}".format(sr, tr))
            self._e("movq {}, {}".format(tr, mem8(mem)))
            return
        sz = self._size(self._decay(ty), at)
        if sz == 0:
            # W-S (MC 12716): storing a zero-size object writes ZERO
            # BYTES (gcc -Os: empty-struct assignment copies nothing,
            # measured rc0 s15). The two objects keep their OWN
            # addresses (identity law, s06/s11b legs).
            return
        if sz not in _STORE_OP:
            self._err(at or self.tu, "'struct assignment' is not in the subset "
                      "(§5) — assign member by member", "store")
        # M4 W2 COMMIT-0 (MC 12545): _Bool assignment NORMALIZES to 0/1 —
        # the oracle emits `test{b,w,l,q}; setne <byte>` at -Os (measured,
        # ab2.s): every store to a _Bool object, whatever the source width,
        # lands as the byte 0 or 1. ONE mechanism: the single _store every
        # assignment, decl-init and member-store already rides.
        un = self._untype(ty)
        if isinstance(un, ast.BuiltinType) and un.name == "_Bool":
            r64, r8 = _REG[8][src], _REG[1][src]
            self._e("testq {}, {}".format(r64, r64))
            self._e("setne {}".format(r8))
        self._e("{} {}, {}".format(_STORE_OP[sz], _REG[sz][src], mem))

    def _str_label(self, s: str) -> str:
        raw = s.encode("utf-8", "surrogateescape")
        lab = self.strings.get(raw)
        if lab is None:
            lab = ".LC{}".format(len(self._str_order))
            self.strings[raw] = lab
            self._str_order.append((lab, raw))
        return lab

    # -- public entry ----------------------------------------------------------------

    def compile(self) -> str:
        out: List[str] = ["    .text"]
        # M4 W2.5 (MC 12557): section-placement first-mention bookkeeping
        # (measured gcc form: flags at first mention of a name, plain
        # mentions after; functions carry "ax",@progbits).
        self._sec_seen: set = set()
        # M4 W20b D3c: per-function blocks are COLLECTED, not appended —
        # the DEAD-STATIC-FUNCTION LAW runs once the whole TU text (data
        # included) is assembled, then the survivors go back in DECLARATION
        # ORDER at their shipped place. (blocks = (name, fd, lines) tuples)
        fnblocks: List = []
        for name in self.funcs:
            if name in self._inl_discard:
                # M4 W-P (MC 12705): fully-spliced static inline — the
                # standalone `_emit_func` copy is REPLACED (gcc -Os rows
                # i03/i05/i08: no symbol survives in its .s).
                continue
            fd = self.funcs[name]
            # M4 W-AI (MC 12404.2.153 / card 12846): the THIRD imm
            # context rides the emit decision — while THIS zero-site
            # copy's body materializes, an `'i'`-class fold that fails
            # and references one of its OWN params has no caller that
            # ever decided the operand: `_asm_fold` answers the deferral
            # sentinel and `_asm_opnd` materializes the placeholder imm.
            # Every OTHER emit runs with the flag cleared — the splice
            # imm-map and the global-init closure keep their contexts
            # UNTOUCHED (S5). SUPERSEDED-IN-PLACE at M4b K1a (MC 12912):
            # the W-Q "zero-site copy KEEPS its symbol" law this hunk
            # rode is REPLACED by the live-closure suppression in
            # inliner._inl_analyze — an ordinary defer-set member now
            # reaches this loop never (it is in `_inl_discard` too), so
            # the sentinel context answers only the `used`-forced zero-
            # site copies (gcc -Os forces those; own-hands nm probe) and
            # copies emitted by OTHER doors. The door stays BUILT: the
            # 13 W-AI corpus streams stay rc0 because the wall-bearing
            # body is now never compiled at all (m4wai1/m4wai2 legs
            # RETARGETED BY VALUE to that truth; the LOUD faces survive
            # at the `used`-forced spelling, tests/test_core_m4wav1).
            _ai_saved = getattr(self, "_inl_defer_fd", None)
            self._inl_defer_fd = (
                {p.name for p in fd.params if getattr(p, "name", "")}
                if name in getattr(self, "_inl_defer", ()) else None)
            self._wak_fd = fd                  # M4 W-AK BP (MC 12404.2.156):
            lines = self._emit_func(fd)        #   the deferred bcp fold's
            self._wak_fd = None                #   function view (write-walk)
            self._inl_defer_fd = _ai_saved
            if fd.inline_kind == "extern-inline":
                # §2.8 gnu89: `extern inline` is an INLINE-ONLY
                # definition — the body is still COMPILED (every codegen
                # check fires on it) but NO symbol is emitted, and no
                # static companion exists.
                continue
            fsec = next((v for k, v in getattr(fd, "attrs", ())
                         if k == "section"), None)
            block: List[str] = []
            if fsec:
                if fsec in self._sec_seen:
                    block.append("    .section {}".format(fsec))
                else:
                    block.append('    .section {},"ax",@progbits'.format(fsec))
                    self._sec_seen.add(fsec)
            block.extend(lines)
            if fsec:
                block.append("    .text")   # the NEXT fn is not misplaced
            fnblocks.append((name, fd, block))
        # M6j: OBJECT storage homes for the alias target law (a name
        # with storage in THIS TU — extern refs never join).
        obj_defs = {d.name for d in self.tu.decls
                    if isinstance(d, ast.VarDecl) and not d.is_extern
                    and d.alias_of is None}
        for name in self.aliases:
            # §6 nm-corner (M4 W2, MC 12545), MEASURED gcc form: the
            # alias symbol is a `.set` — never a second body. Linkage
            # letters follow EACH symbol's own declaration (static alias
            # = local `t`, external = `.globl` + `T`). gcc rc1-twins
            # when the target has no definition in this TU — LOUD here.
            # M6j (card 13633): the OBJECT form rides the SAME loop and
            # the SAME sentences; the target law reads the OBJECT
            # storage homes instead of self.funcs (measured gcc:
            # "'x' aliased to undefined symbol", probes p_alias3).
            tgt, is_static, node, is_obj = self.aliases[name]
            if tgt not in (obj_defs if is_obj else self.funcs):
                self._err(node, "alias target '{}' declared but not "
                          "defined in this TU (§6 twin of the gcc "
                          "error)".format(tgt), name)
            if name in (obj_defs if is_obj else self.funcs):
                self._err(node, "'{}' cannot be both a definition and "
                          "an 'alias'".format(name), name)
            if not is_static:
                # M4 W-LINK-1 (MC 13198): a `weak` alias binds WEAK —
                # the measured gcc form is `.weak alias` + `.set`
                # (blake2s-generic's `__weak __alias(...)` shape); the
                # §6 law stands: letters follow EACH symbol's own
                # declaration, the alias rides `.set`, never a body.
                if any(_k == "weak" for _k, _a in
                       getattr(node, "attrs", ())):
                    out.append("    .weak {}".format(name))
                else:
                    out.append("    .globl {}".format(name))
            out.append("    .set {},{}".format(name, tgt))
        # M4 W-N COMMIT-3 (MC 12687): file-scope asm blocks — VERBATIM
        # text inside #APP/#NO_APP, declaration order, after the
        # function blocks and before the data sections. NAMED placement
        # divergence (gcc interleaves at source position in its
        # functions/data mix); the #APP BODY BYTES are byte-parity law
        # and the kernel families here (.weak/.set/.section directives)
        # are section-order-independent — pinned by the alias run-pair.
        for d in self.tu.decls:
            if isinstance(d, ast.TopAsm):
                out.append("#APP")
                for ln in d.text.split("\n"):
                    out.append("\t" + ln.lstrip())
                out.append("#NO_APP")
        out.append("    .section .rodata")
        for lab, raw in self._str_order:
            out.append("{}:".format(lab))
            out.append("    .byte {}".format(
                ",".join(str(b) for b in raw) + ",0"))
        data: List = []                # (name, lines) per object
        rodata: List = []
        bss: List = []
        # M4 W2.5 (MC 12557): objects carrying `section("name")` ride
        # their OWN blocks in declaration order; the directive is emitted
        # per object (measured gcc form: flags at FIRST mention, plain
        # mentions after). Names/letters/flags follow §6; the intra-block
        # ORDER law stays blcc's own (declaration order — the gcc reverse
        # block is the NAMED shape-divergence row, test-pinned).
        cust: List = []               # (name, sec, flags, lines) per obj
        datablocks: List = []         # (name, vd, lines) — the law's view
        for name in self.globals:
            vd = self.globals[name]
            if vd.is_extern and vd.init is None:
                continue          # §2.8: a re-decl is not an emission
            section, lines = self._emit_global(vd)
            # M4 W20d THE SYMTYPE LAW: an object DEFINITION carries
            # `.type name,@object` (gcc twin). See the function-home law
            # for the measured sorttable consequence.
            lines = ["    .type {},@object".format(name)] + lines
            if not vd.is_static:
                # §2.8 nm parity: an external object binds GLOBAL (D/B).
                # M4 W-LINK-1 (MC 13198): a `weak` object definition
                # binds WEAK (V for initialized data, measured gcc twin)
                # — `.weak name`, no `.globl`; same fold law as the
                # function home.
                if any(_k == "weak" for _k, _a in
                       getattr(vd, "attrs", ())):
                    lines = ["    .weak {}".format(name)] + lines
                else:
                    lines = ["    .globl {}".format(name)] + lines
            datablocks.append((name, vd, lines))
            if isinstance(section, tuple) and section[0] == "sec":
                cust.append((name, section[1], section[2], lines))
                continue
            (bss if section == "bss" else
             data if section == "data" else rodata).append((name, lines))
        for vd in self.static_objs:
            # §1c (MC 12486): function-scope `static` locals bind to
            # TU-level storage with file-scope's .rodata/.bss/.data law
            # (zero -> .bss, const -> .rodata (§6 parity, M4 W2), other
            # -> .data; init never re-runs) and LOCAL nm binding —
            # vd.is_static suppresses the .globl.
            # M4 W-AD (MC 12801): the fold emit-scope anchor — while
            # THIS object's initializer folds, its own name is the §1c
            # symbol (data._static_self_root reads exactly this
            # attribute); cleared once the object's bytes are out.
            self._fold_static = vd
            self._fold_siblings = self._static_sibs.get(
                self._static_group_of.get(vd.name))
            # M6k K-3: the TYPE half of the same group view (guarded by
            # `_fold_static` below — file-scope folds never see it).
            self._fold_sib_tys = self._static_sib_ty.get(
                self._static_group_of.get(vd.name))
            # M4 W16: the SAME group anchor answers `&&label` folds — the
            # object's initializer binds label names ONLY through its
            # owning function's minted map (None outside a group = the
            # shipped §4 LOUD, which is also gcc's "label used in outer
            # scope" error twin for a file-scope &&label).
            _sl = self._static_labels.get(
                self._static_group_of.get(vd.name))
            self._fold_labels = _sl[0] if _sl else None
            try:
                section, lines = self._emit_global(vd, "static")
                lines = ["    .type {},@object".format(vd.name)] + lines
            finally:
                self._fold_static = None
                self._fold_siblings = None
                self._fold_sib_tys = None
                self._fold_labels = None
            datablocks.append((vd.name, vd, lines))
            if isinstance(section, tuple) and section[0] == "sec":
                cust.append((vd.name, section[1], section[2], lines))
                continue
            (bss if section == "bss" else
             data if section == "data" else rodata).append((vd.name, lines))
        # M4 W20c D-B (MC 12404.2.232 / card 13272): the dead-static law
        # runs ONE fixpoint over FUNCTION blocks AND DATA blocks — the
        # tty_ldisc table chain dies only when the last text that NAMES
        # it dies, and a live table revives the statics it points at (the
        # same text proof, one question: "who still NAMES you").
        #   M6o D-B (MC 13713): the proof text gains the §1-row-11
        # ANONYMOUS compound literals. The hoisted `&(struct T){…}` file
        # objects (`_blcc_clit_N`) were EMITTED AFTER the fixpoint, so a
        # static function named ONLY inside such an initializer died to
        # the law and the literal's `.quad` then named a corpse — a
        # SELF-INFLICTED undefined (measured: net/ipv6/addrconf_core.c
        # `const struct ipv6_stub *ipv6_stub = &(struct ipv6_stub){
        # .ipv6_dst_lookup_flow = eafnosupport_… }` — 10 U rows the gcc
        # twin does not carry). The fix is the SAME question, asked
        # earlier: the anon text is part of "who still NAMES you" — it
        # rides the fixpoint's tail text (no second liveness model; the
        # emission below is UNMOVED and the anons themselves stay
        # always-emitted, exactly the shipped posture).
        _clit_text = "\n".join(
            l for (_lab, _lit) in getattr(self, "_clit_anons", ())
            for l in self._emit_anon(_lab, _lit))
        fnsurv, datalive = self._live_blocks(fnblocks, datablocks,
                                             "\n".join(out) + "\n"
                                             + _clit_text)
        keep = {n for (n, _vd, _l) in datalive}
        # M4 W20c FIX (the io_delay.o march face): a custom-section FLAGS
        # directive must ride the first EMITTED block of that section.
        # `_sec_seen` is COMPILE-time state — a function that is compiled
        # and then DROPPED by the fixpoint still marked its section
        # “seen”, so the first SURVIVING block emitted the bare directive
        # and gas gave the never-flagged section NO SHF_ALLOC (measured:
        # io_delay.o `.init.text` non-allocatable, vmlinux link “bad
        # value”). The assembly-time set below answers that question
        # instead: a surviving block’s bare `.section X` is upgraded to
        # the flagged form iff X has not been emitted yet.
        body: List[str] = []
        _asm_done: set = set()
        for blk in fnsurv:
            if blk and blk[0].lstrip().startswith(".section "):
                _d = blk[0].lstrip()[len(".section "):].strip()
                if "," in _d:
                    _asm_done.add(_d.split(",")[0])
                elif _d not in _asm_done:
                    blk = ['    .section {},"ax",@progbits'.format(_d)
                           ] + list(blk[1:])
                    _asm_done.add(_d)
            body.extend(blk)
        for (n, l) in rodata:
            if n in keep:
                out.extend(l)
        out.append("    .data")
        for (n, l) in data:
            if n in keep:
                out.extend(l)
        for lab, lit in getattr(self, "_clit_anons", []):
            # §1 row 11: file-scope compound literals are unnamed STATIC
            # objects; their address constants rode the ('lab', …) walks.
            out.extend(self._emit_anon(lab, lit))
        for (n, sec_, flags, slines) in cust:
            if n not in keep:
                continue
            if sec_ in _asm_done:
                out.append("    .section {}".format(sec_))
            else:
                out.append('    .section {},"{}"'.format(sec_, flags))
                _asm_done.add(sec_)
            out.extend(slines)
        out.append("    .bss")
        for (n, l) in bss:
            if n in keep:
                out.extend(l)
        out[1:1] = body
        # M6o D-A (MC 13713 / card 13713): THE WEAK-DECL BINDING RIDES
        # THE REFS — W-LINK-1 shipped the DEFINITION side (`.weak name`
        # on a weak definition, parser capture at parser_core); the
        # other side of the kernel's override model is the REFERENCE:
        # `extern const unsigned long kallsyms_addresses[] __weak;`
        # (kernel/kallsyms.c:34, the eight-array family whose real
        # definitions live in the NOT-BUILT generated .s) — gcc's
        # measured answer for a weak-declared symbol this TU REFERENCES
        # but does not define is a file-scope `.weak name` with NO
        # `.globl` (own-hands probe $S/red/w2: nm letter `w`, the link
        # silently resolves it to 0; an UNREFERENCED weak decl gets no
        # directive at all — the twin emits nothing). blcc at base
        # emitted a strong `U`: the same not-built definition that the
        # override model makes legal became a link FAIL (the m6n
        # defconfig census's 8-row kallsyms class). One question, the
        # shipped text: does the FINAL TU text name the weak-declared
        # name (string literal CONTENTS never name — quoted runs are
        # stripped before the word scan, the W20b fixpoint's own
        # token discipline)? Emit at the tail — the measured gcc
        # placement — for every weak-declared, TU-UNDEFINED,
        # TEXT-REFERENCED name, declaration order, once.
        _wk_defined = set(self.funcs)
        _wk_defined |= {d.name for d in self.tu.decls
                       if isinstance(d, ast.VarDecl) and not d.is_extern
                       and d.alias_of is None}
        _wk_seen: List[str] = []
        for d in self.tu.decls:
            if isinstance(d, (ast.FuncDecl, ast.VarDecl)) \
                    and any(_k == "weak"
                            for _k, _a in getattr(d, "attrs", ())) \
                    and d.name not in _wk_defined \
                    and d.name not in self.aliases \
                    and d.name not in _wk_seen:
                _wk_seen.append(d.name)
        if _wk_seen:
            _wk_txt = re.sub(r'"[^"]*"', '""', "\n".join(out))
            for _w in _wk_seen:
                if re.search(r"(?<![\w.$])" + re.escape(_w) + r"(?![\w$])",
                             _wk_txt):
                    out.append("    .weak {}".format(_w))
        return "\n".join(out) + "\n"

    def _live_blocks(self, fnblocks, datablocks, tailtext):
        """M4 W20b D3c DEAD-STATIC-FUNCTION LAW (MC 12404.2.231 / card
        13255), EXTENDED at M4 W20c D-B (MC 12404.2.232 / card 13272)
        over DATA BLOCKS: a TU-STATIC definition whose NAME nothing else
        in the emitted TU text ever says is NOT EMITTED — function
        blocks and data blocks through ONE fixpoint, never a second
        model. gcc -Os ships exactly this posture: the mm/memory.c row
        measured at W20 (`wp_huge_pmd`'s body carried
        `do_huge_pmd_wp_page` to the link while the twin System.map
        carries no row) and the tty_ldisc row measured now —
        `tty_table -> tty_dir_table -> tty_root_table` and the
        `SYSCTL_ZERO/SYSCTL_ONE` pointers into the never-defined
        `sysctl_vals` die as ONE chain the moment the last text naming
        the root (a spliced empty-body call) stops saying it, exactly as
        the gcc -Os twin drops them; an unreferenced `legacy_devtmp`
        dies standalone. WHY A POST-PASS: `inliner._inl_analyze` answers
        "is this static CALLED" on the SOURCE AST, before emission;
        sites the shipped folds and the W20c discard door delete during
        emission are invisible to it, and re-running it post-emission
        would be a SECOND call graph beside the first. This pass asks
        the question the SOURCE walk CANNOT: after everything is out,
        who still NAMES you — over the TEXT every caller's emitted
        bytes, every `.quad` data reference, every alias `.set`, every
        file-scope `#APP` block actually produced.
          · ROOTS (always kept, both kinds): non-static symbols (the
            linker owes them); definitions with a liveness-bearing
            attribute surface — `weak` (may be overridden, may
            override), `used` (the attribute IS a reference), `alias`,
            `constructor`/`destructor` (functions); and asm-bound
            definitions. `section` is NOT a root for EITHER kind: the
            oracle's posture (measured — W20b's ioremap.o function row
            and the W20c `section(".mys")` data row) is that a SECTION
            IS PLACEMENT, NOT LIVENESS; what the LINKER SCRIPT pulls by
            name (initcalls, .refcards) rides a DATA table whose
            emitted `.quad name` bytes revive it through the scan — the
            text proof, not the attribute, carries the linker's reach.
          · A candidate survives when its WHOLE-WORD name appears in
            the live text (word-boundary match: `pmd_none` never
            matches inside `pmd_none_or_trans_huge_or_clear_dirty`,
            and `_` is a word character so minted `.Lep_<fn>.N` stems
            cannot answer for a name either), then the pass RE-SCANS
            with it live (a live block naming a dead one revives it —
            fixpoint, so 2-deep chains go too; a candidate's OWN text
            never answers for it, and a pair of candidates that only
            name EACH OTHER die together, exactly dead).
          · STATIC-LOCAL DATA of a dropped function KEEPS its emission
            (§1c file-scope storage law untouched) — over-keep, never
            under-keep: this pass may only DELETE bytes its own text
            proof says nothing reads; every doubt keeps the block.
        """
        import re as _re
        froots, fcands, droots, dcands = [], [], [], []
        for it in fnblocks:
            name, fd = it[0], it[1]
            attrs = {k for k, _v in getattr(fd, "attrs", ())}
            if (not getattr(fd, "is_static", False)
                    or getattr(fd, "asm_bind", None)
                    or attrs & {"weak", "used", "alias",
                               "constructor", "destructor"}):
                froots.append(it)
            else:
                fcands.append(it)
        for it in datablocks:
            name, vd = it[0], it[1]
            attrs = {k for k, _v in getattr(vd, "attrs", ())
                     if vd is not None}
            if (vd is None or not getattr(vd, "is_static", False)
                    or getattr(vd, "asm_bind", None)
                    or attrs & {"weak", "used", "alias"}):
                droots.append(it)
            else:
                dcands.append(it)
        live = {it[0] for it in froots} | {it[0] for it in droots}
        texts = [tailtext] + ["\n".join(it[2])
                              for it in froots] + ["\n".join(it[2])
                                                   for it in droots]
        cands = [(it, "f") for it in fcands] + [(it, "d")
                                                for it in dcands]
        while cands:
            revived = []
            for it, kind in cands:
                rx = _re.compile(r"\b" + _re.escape(it[0]) + r"\b")
                if any(rx.search(t) for t in texts):
                    revived.append((it, kind))
            if not revived:
                break
            for it, kind in revived:
                live.add(it[0])
                texts.append("\n".join(it[2]))
            cands = [(it, kind) for (it, kind) in cands
                     if it[0] not in live]
        return ([blk for name, fd, blk in fnblocks if name in live],
                [it for it in datablocks if it[0] in live])

    # -- global data (§4: 0 -> .bss, non-zero -> .data) ----------------------------------

    def _emit_func(self, fd: ast.FuncDecl):
        self.fn = fn = _FnState(fd.name)
        # M6o D-E (MC 13713): the function's label-REFERENCE view, built
        # ONCE per function before any fold can run (every fold entry
        # consults it: dead-arm drop + the two while/for body laws + the
        # Cond arm). SPLICED bodies run inside the CALLER's _emit_func —
        # the clone's statements are the caller's, the caller's counts
        # are the right ones (W-P splice law). None elsewhere (parse-side
        # doors, expr-only hosts) = the sealed WHG-B flat refusal.
        self._fn_lref = label_ref_counts(fd.body) if fd.body else {}
        # M4 W19 CL-2 (MC 13216): the function's OWN section, known to
        # the body emitter — the L9 section belt restores THIS (never a
        # hardcoded `.text`, which stranded the tail of a section-
        # attributed function into `.text` after its first asm statement
        # — the dominant modpost TEXT_TO_ANY_INIT class; gcc never
        # leaves the function's section mid-body).
        fn.section = next((v for k, v in getattr(fd, "attrs", ())
                           if k == "section"), None)
        # §2A M2-C1 (VERBATIM contract): "On collecting a function body, a
        # pre-pass enumerates every C label (nested-block labels included —
        # C label scope is the whole function) and assigns each a
        # deterministic asm name (suggested `.L<fn>_<label>_<k>`, k =
        # duplicate-disambiguator), as a pure function of (function, label
        # text, occurrence index) — the goto-site `%l` substitution must
        # know the name at the asm statement, before emission reaches the
        # label". M2-C2: it runs BEFORE any statement of the function is
        # emitted (every kernel goto is forward); the name never changes.
        # M2-C4: M3's `asm goto (… : : : : L)` label operands MUST resolve
        # through THIS map (self.fn_labels), by C identifier text.
        self.fn_labels = self._collect_labels(fd)
        # M4 W16: keep the MINTED flat label map (M2-C1 names) reachable
        # per §1c static group so a function-scope `static` initializer
        # folding a `&&label` (the BPF jumptable family) binds the SAME
        # symbol the body emits — never a fresh name (M2-C4 law). The
        # value tuple HOLDS the _FnState: the group key is id(self.fn),
        # so keeping the instance alive makes every grp id permanent
        # (the W-AD ib19/ib30 "never reuse a group" posture completed,
        # not a new mechanism).
        self._static_labels[id(self.fn)] = (self.fn_labels, self.fn)
        self._se_depth = 0        # statement-expression nesting (§2.4d)
        # M6j (MC 12404.27 / card 13633): THE VARIADIC >6-NAMED LAW
        # SHIPS — the W-L comment named its retirement condition ("retires
        # with the va law") and this wave pays it: named args 7+ ride the
        # W-L incoming-area read-back (the ONE prologue spill loop,
        # UNMOVED), and va_start(ap, LAST-NAMED) answers gp_offset
        # min(8*named,48) with the overflow area at 16+8*max(named-6,0)
        # (%rbp) — measured gcc 11.4 run-pair, probes/p_v6a (exit 118
        # both engines). The W-L LOUD-DIV twin test was RENAMED _SHIPS_
        # FLIPPED (rename, never delete). Volume: 3 defconfig files
        # (drm_plane.o, ext4/super.o, nf_log.o).
        # M4 W-M (MC 12670): the §5 RETURN wall is the measured size-class
        # law now (≤8 RAX / 9-16 RAX:RDX / >16 hidden pointer — the table
        # in tests/test_core_m4wm2.py); an fp-bearing struct is the
        # SSE-class LOUD-DIV (kernel -mno-sse: MEMORY-by-class anyway,
        # 706-stream volume 0, twin pinned).
        self._sret = None
        self._hidden = None
        if isinstance(self._decay(fd.ret_type), ast.StructType):
            if self._struct_has_fp(self._decay(fd.ret_type)):
                self._err(fd, "an SSE-class 'struct' returned by value "
                          "(float/double member) is not in the GP-only "
                          "subset (§1 row 14)", fd.name, "asm")
        # M4 W-B (MC 12596): 128-bit BY-VALUE params/returns are the
        # System V GPR-PAIR ABI (rdi:rsi, rax:rdx) — measured gcc rc 0,
        # blcc LOUD §6 twin (staging is one 8-byte value per arg slot);
        # the 706-stream census carries 0 such sites. LEDGER row ships.
        if is_i128(self._decay(fd.ret_type)):
            self._err(fd, "a 128-bit value returned by value is not in "
                      "the subset (§6 — GPR-PAIR return; LOUD-DIV twin)",
                      fd.name, "asm")
        for _p in fd.params:
            if is_i128(self._decay(_p.type)):
                self._err(fd, "a 128-bit value passed as a parameter is "
                          "not in the subset (§6 — GPR-PAIR passing)",
                          fd.name, "asm")
        fn.epilogue = self._label("ep_" + fd.name)
        self._fn_ret = self._untype(fd.ret_type)
        self._fn_variadic = fd.variadic
        # M4 W-M (MC 12670): struct-by-value RETURN state — the size
        # class decides whether %rdi is a HIDDEN POINTER slot consumed
        # BEFORE the named params (the measured mem17 law: the GP ladder
        # shifts by one — args 1..5 ride rsi..r9, arg 6+ hit the stack
        # one slot earlier). Set AFTER untype: the ret type may ride a
        # TypeRef.
        self._sret = (self._fn_ret if isinstance(
            self._decay(self._fn_ret), ast.StructType) else None)
        self._sret_sz = self._size(self._sret, fd) if self._sret else 0
        fn.var_save = None
        if fd.variadic:
            # §2.7: the register-save area — six 8-byte slots at the TOP
            # of the frame (first bump ⇒ rbp-48..rbp-8), spilled in the
            # prologue before any statement touches the arg registers.
            fn.frame += 48
            fn.var_save = -fn.frame
        else:
            fn.var_save = None
        self._hidden = None
        if self._sret is not None and self._sret_sz > 16:
            # MEMORY class: an 8-byte slot for the hidden pointer,
            # reserved FIRST (lowest slot) and spilled at the head of
            # fn.lines — before any param spill or body statement can
            # clobber %rdi (measured: `movq %rdi,%r12` at the door).
            fn.frame += 8
            self._hidden = -fn.frame
            fn.lines.append("    movq %rdi, {}(%rbp)".format(self._hidden))
        hs = 1 if self._hidden is not None else 0
        # M4 W-M COMMIT-4 (MC 12670): ONE GP ladder for ALL params —
        # the by-value size law (measure-byval bp2_p* arrivals): a
        # scalar or an INTEGER ≤8 consumes ONE GP, an INTEGER PAIR
        # (9..16) consumes TWO (LOW half first, adjacent slots, low at
        # the base — the bp2 anchor law); the first GP EXHAUSTED moves
        # every LATER param (and the pair's second word) into the
        # incoming stack area at 16(%rbp)+8i — the W-L read-back law,
        # the same ladder scalars ride. MEMORY class (>16), fp-member
        # structs (SSE class) and unions keep the §5 LOUD wall — the
        # named twins with the measured gcc behaviour in the leg
        # docstring (0 corpus volume for the multi-participant stack
        # law; shipping it blind is the silent-ABI class this wave
        # exists to kill).
        gp, ss, stacked = hs, 0, False
        for i, p in enumerate(fd.params):
            pty = self._decay(p.type)
            # M4 W-X (MC 12756) door-widen, l21 MEASURED: the §5 by-value
            # door UNWRAPS a top-level qualifier (gcc folds `const struct
            # S14 s` identically to `struct S14 s`); the fp spine stays
            # LOUD — the _fp check below runs POST-unwrap, so a
            # `volatile double` param answers the §1-row-14 DEFERDED
            # sentence, never an fp arm (l22 twin pinned).
            if isinstance(pty, ast.Qualified):
                pty = pty.inner
            if _fp(pty):
                self._err(fd, "'float'/'double' parameter is DEFERRED — "
                          "storage only (§1 row 14; System V passes FP in "
                          "%xmm regs)", p.name or fd.name, "asm")
            wsz = 1
            if isinstance(pty, ast.StructType):
                psz = self._size(pty, p)
                # M4 W18 D1 callee twin (MC 12404.2.225): the union
                # exclusion retires — the INTEGER-class union rides the
                # SHIPPED incoming-word law (one GP ≤8, the pair 9..16,
                # the W-X MEMORY stack words >16, the align>8 KEEP-LOUD
                # riding through) — the spill-to-slot copy is bytes, the
                # symmetric twin of the caller arm (run-pair receipts
                # v01..v05). fp unions keep this sentence VERBATIM via
                # the member-walking `_struct_has_fp`.
                if self._struct_has_fp(pty):
                    self._err(fd, "'struct' passed by value is 'struct "
                              "assignment' (§5) — pass a pointer",
                              p.name or fd.name, "asm")
                if psz > 16:
                    # M4 W-X THE MEMORY LAW, callee twin (MC 12756;
                    # measured battery m4-wx-sims.md §1, DIVERGE=0): the
                    # arg occupies ceil(psz/8) incoming words at
                    # 16(%rbp)+8*ss, copied WORD-WISE into the param's
                    # frame slot (blcc's spill-to-slot value-equal form,
                    # the W-L precedent), tail bytes byte-exact (l04/
                    # l16); it consumes NO GP and flips NO `stacked`
                    # boundary — later scalars still ride the ladder
                    # (l02/l03), while ss keeps counting incoming words
                    # so a LATER stacked scalar reads the slot AFTER the
                    # struct's words (l08, symmetric with the caller's
                    # push order). KEEP-LOUD: >8 alignment (l09).
                    if self._align(pty, fd) > 8:
                        self._err(fd, "'struct' parameter needs 16-byte "
                                  "stack alignment — not modelled "
                                  "(W-X KEEP-law)", p.name or fd.name,
                                  "asm")
                    off = self._slot(p.type, fd)
                    if p.name:
                        fn.locals[p.name] = (off, pty, p.type, "param")
                    full, tail = psz // 8, psz % 8
                    for w_i in range(full):
                        fn.lines.append("    movq {}(%rbp), %rax".format(
                            16 + 8 * (ss + w_i)))
                        fn.lines.append("    movq %rax, {}(%rbp)".format(
                            off + 8 * w_i))
                    for b_i in range(tail):
                        # tail bytes continue AFTER this struct's full
                        # words AT ITS OWN ss (the sim stub's ss=0
                        # simplification never saw ss>0 with a tail;
                        # l10+l11 generalize: word k of the incoming
                        # area is 16+8k, always ss-relative).
                        fn.lines.append("    movzbq {}(%rbp), %rax".format(
                            16 + 8 * (ss + full) + b_i))
                        fn.lines.append("    movb %al, {}(%rbp)".format(
                            off + full * 8 + b_i))
                    ss += full + (1 if tail else 0)
                    continue
                wsz = 2 if psz > 8 else 1
            off = self._slot(p.type, fd)
            if p.name:
                fn.locals[p.name] = (off, pty, p.type, "param")
            # M4 W-L (MC 12665): params 7+ arrive in 8-byte STACK slots —
            # the incoming area is 16(%rbp), 24(%rbp), … ascending (the
            # measured -Os read-back law; blcc's rbp-frame form of the
            # leaf `8(%rsp)` answer). ONE spill loop, only the SOURCE
            # differs — blcc keeps its uniform spill-to-slot (probe m14:
            # the oracle reads the incoming slot in place; value-equal,
            # run-pair pinned).
            # M4 W-M: the hidden pointer starts the ladder at GP slot
            # 1 (rsi..r9); a pair param consumes slots gp and gp+1
            # (LOW half first, adjacent — the bp2 anchor law). A pair
            # whose second word would pass the GP door takes BOTH
            # words on the stack (SysV no-split, W-L §5 measured).
            # mem→mem is illegal — the read-back rides %rax, blcc's
            # scratch (nothing lives in it in a prologue).
            if not stacked and gp + wsz <= 6:
                fn.lines.append("    movq {}, {}(%rbp)".format(
                    REG_ARGS[gp], off))
                if wsz == 2:
                    fn.lines.append("    movq {}, {}(%rbp)".format(
                        REG_ARGS[gp + 1], off + 8))
            else:
                # THE NO-SPLIT LAW, both halves: a pair that would
                # STRADDLE the GP door takes BOTH words on the stack,
                # and once ANY param is stacked every LATER one
                # stacks too (the caller's push block starts at the
                # same physical slot — symmetric by construction).
                stacked = True
                fn.lines.append("    movq {}(%rbp), %rax".format(
                    16 + 8 * ss))
                fn.lines.append("    movq %rax, {}(%rbp)".format(off))
                if wsz == 2:
                    fn.lines.append("    movq {}(%rbp), %rax".format(
                        16 + 8 * (ss + 1)))
                    fn.lines.append("    movq %rax, {}(%rbp)".format(
                        off + 8))
                ss += wsz
            gp += wsz
        self.loops = []
        self._case_lbl = {}
        # M4 W20 DCE-1 ROOT-3: the constprop map is LIVE for exactly the
        # minutes the emitter stands inside this body, and inert everywhere
        # else — a stale entry answering a global-initializer fold after the
        # function is exactly the corruption class the W19 CL-6 law refuses
        # to risk, so it is dropped the moment the body is done.
        self._const_loc = self._w20_open_map(fd)
        self._stmt(fd.body)
        self._const_loc = None
        self._e("movq $0, %rax")
        fn.lines.append("{}:".format(fn.epilogue))
        fn.lines += ["    movq %rbp, %rsp", "    popq %rbp", "    ret"]
        # temps live at 8,16,...(%rsp); +8 keeps the top temp strictly below
        # the lowest local slot, then round up to the §6 16-byte ABI frame.
        # Splice exits may reclaim the cursor, but no earlier emitted rbp
        # reference may fall outside the final allocation (M6q21 DOOR-21).
        # The rsp temporaries occupy the bottom of that same frame: reserve
        # their complete area above the highest referenced rbp slot too.
        referenced = _emitted_rbp_highwater(fn.lines)
        if fn.var_save is not None:
            referenced = max(referenced, -fn.var_save)
        temp_area = 8 * (fn.temp_high + 1)
        frame = max(
            (fn.frame + temp_area + 15) & ~15,
            (referenced + temp_area + 15) & ~15)
        head = ["{}:".format(fd.name),
                "    pushq %rbp",
                "    movq %rsp, %rbp"]
        # M4 W20d THE SYMTYPE LAW (MC 12404.2.233 / card 13328): every
        # function DEFINITION carries `.type name,@function` — the gcc-
        # emitted form (measured twin: all 44 symbols of a probe TU typed).
        # Before W20d blcc's symtab was ALL-NOTYPE: nm letters matched
        # (T/B/U derive from BINDING+SECTION, not st_type), so no shipped
        # gate saw it — but the FIRST march to reach SORTTAB found
        # scripts/sorttable's symtab walk (an `sym < sym + SIZE` loop that
        # only ever terminates by BREAKing on an STT_OBJECT name match)
        # running off the table end into .strtab and memwalking off the
        # mapping: rc139 "Failed to sort kernel tables" at the LAST march
        # step. A NOTYPE definition was a latent wrong-ELF bug from the
        # first commit; reaching sorttable exposed it. Statics typed too
        # (gcc types them; the twin .o shape is the law).
        head.insert(1, "    .type {},@function".format(fd.name))
        if not fd.is_static:
            # §2.8 nm: external definitions bind GLOBAL text (T); static
            # (and static-inline) stay local (t).
            # M4 W-LINK-1 (MC 13198): a `weak` definition binds WEAK text
            # (W) — the measured gcc form is `.weak name` with NO
            # `.globl` (the weak mark carries the global binding). The
            # strong twin then MERGES at link (WHG-B fold law — the
            # kernel override model the final vmlinux link rides); a T
            # emission made the pair a fatal duplicate (the W17 census
            # WEAK-LOSS class). A static with `weak` has ZERO in-universe
            # sites (5.10 measured; gcc's own twin is rc1 "weak
            # declaration must be public") — the mark stays inert there,
            # never a new refusal.
            if any(_k == "weak" for _k, _a in getattr(fd, "attrs", ())):
                head.insert(0, "    .weak {}".format(fd.name))
            else:
                head.insert(0, "    .globl {}".format(fd.name))
        if frame:
            head.append("    subq ${}, %rsp".format(frame))
        if fn.var_save is not None:
            # §2.7 callee side: spill the six GP arg registers.
            for i, reg in enumerate(("rdi", "rsi", "rdx", "rcx", "r8",
                                     "r9")):
                head.append("    movq %{}, {}(%rbp)".format(
                    reg, fn.var_save + 8 * i))
        return head + fn.lines

    # -- statements --------------------------------------------------------------------------

    def _stmt_seq(self, stmts) -> None:
        # M4 W19 CL-6 (MC 13216): THE UNREACHABLE-TAIL LAW — after a
        # statement that transfers control unconditionally (`return`,
        # `goto`), the REST of the sequence is unreachable and gcc emits
        # NOTHING for it (the kernel gate idiom `if (!sev_active())
        # return;` + `if (!IS_ENABLED(CONFIG_EFI)) return;` folds its
        # first arm to a bare return and the whole efi_mem_type/… tail
        # — with its references to externs defined in NOT-BUILT units —
        # never reaches the object; blcc emitting the tail carried them
        # to a link FAIL the gcc twin cannot produce). Conservative
        # guards, named: a tail holding ANY `Label:` statement (a goto
        # can re-enter it) or ANY `&&label` address (the computed-goto
        # target) keeps the shipped straight-line emission UNMOVED.
        stmts = list(stmts)
        for i, s in enumerate(stmts):
            self._w20_pre(s)
            self._stmt(s)
            self._w20_post(s)
            if self._ends_unconditional(s):
                tail = stmts[i + 1:]
                if not _tail_reachable(tail):
                    return
                # M6o D-C2 (MC 13713): the refusal above is blunt — a
                # later case MARKER must keep its chain-label, but the
                # statements BEFORE the first marker sit behind the
                # transfer that just fired: no chain jumps into them and
                # no fallthrough crosses it. The dead run to the marker
                # emits NOTHING (measured twin: the mesh arms of net/
                # mac80211/{rx,iface}.c drop `mesh_work`/`mesh_action_
                # is_path_sel` while the chain survives); a surface
                # anywhere in that run keeps the shipped UNMOVED answer
                # (`_dead_run_to_marker`, tail_reachable.py).
                cut = _dead_run_to_marker(tail)
                if cut:
                    del stmts[i + 1:i + 1 + cut]

    # ---------------------------------- M4 W20 DCE-1 ROOT-3: constprop --
    # CONSTPROP THROUGH AN OPEN BODY (MC 12404.2.230 / card 13247). THE
    # WALL: mm/truncate.c:77 `dax = dax_mapping(mapping);` — with
    # CONFIG_FS_DAX=n the callee is the CLOSED stub `return false;`, which
    # W19 CL-5 already folds at the CALL SITE: the value 0 lands in the
    # local's slot and is then READ by `if (unlikely(dax))` at :94, whose
    # reference to `dax_delete_mapping_entry` (no built unit defines it)
    # survived to the vmlinux link. The oracle propagates the value across
    # the store; blcc answered the fold engine the CALL but not the local
    # holding its result. Same door, arch/x86/kernel/fpu/signal.c:170/292
    # `ia32_fxstate &= (IS_ENABLED(…)||IS_ENABLED(…));` — with both configs
    # off the right side IS 0, and `x & 0` IS 0 whatever x is (ROOT-2), so
    # `ia32_fxstate` becomes 0 and `if (!ia32_fxstate)` at :332 decides.
    #
    # THE LAW, at the ONE fold entry (`_fold_const`'s Ident arm, the same
    # seam W-R row i16 rides for a SPLICED param): the emission walks the
    # statements IN ORDER, so a per-function last-write map is exactly the
    # state the emitter is standing in. SOUNDNESS SURFACE, all of it
    # conservative — the shipped emission rides wherever it refuses:
    #   · a name whose ADDRESS is taken anywhere in the function (`&x`,
    #     which is also what `va_start` expands to) is NEVER tracked;
    #   · a `volatile`-qualified or `register asm(...)` declaration, a
    #     function-scope `static` and an `extern` re-declaration are NEVER
    #     tracked (the value can change outside the emitter's view);
    #   · a function whose body carries ANY re-entry surface (goto,
    #     computed goto, label, `&&label`, inline asm) is NEVER tracked —
    #     the emitter does not walk every path a label can re-enter, and an
    #     asm statement writes memory the emitter cannot see;
    #   · ONLY locals (`fn.locals`), never a global or a static: their
    #     identity is the frame slot the emitter itself owns;
    #   · EVERY write in a statement drops that name's recorded value —
    #     checked BEFORE the statement is emitted (a loop body's write must
    #     not be folded with the pre-loop value on the next iteration, the
    #     classic back-edge trap) AND after it (the straight-line write
    #     itself), so the recorded value is only ever the one the emitter
    #     just wrote;
    #   · a recorded value is the value AS STORED: re-interned through the
    #     local's declared width and signedness, the same `_wrapw` the store
    #     itself uses; a type whose width the emitter cannot answer refuses.
    # A compound `x op= v` records through the SAME entry, by folding
    # `x op v` as the binary node it means — so `x &= 0` answers 0 via the
    # AND-WITH-ZERO identity (ROOT-2) without ever asking what x holds.
    # No second oracle: every value below is `_asm_const`'s answer, which IS
    # `_fold_const` (the WHG-B dead-branch fold's own entry).

    _W20_REENTRY = (ast.Goto, ast.ComputedGoto, ast.Label, ast.LabelDecl,
                    ast.LabelAddr)

    # M4 W20b D1a (MC 12404.2.231 / card 13255): `ast.AsmStmt` LEFT the
    # whole-body refusal list, and the SOUNDNESS IT CARRIED moved to the
    # name list, where it belongs. COMMIT-1b (96ce726) dropped the bar
    # WHOLE and measured what that priced: 16 named march REDs, the
    # `ri` immediate-range class (D2's door — banked at .tmp/evidence/
    # m4-w20/march-tip3-reds.txt); COMMIT-1c reinstated the bar. W20b
    # re-opens the door at the guard that makes it sound:
    #   · `asm goto` (the `goto_`/`labels` surface) STILL refuses the
    #     body — that is a re-entry surface, the list above owns it;
    #   · an asm that NAMES a local in its operands (any direction, any
    #     class — conservative, no constraint parse here) puts that name
    #     on the never-track list beside `&x`: the map answers only
    #     locals nothing outside the emitter can reach, and an `"+m"`
    #     operand reaches the slot without spelling `&`;
    #   · an asm that names NOTHING — the bare `asm volatile("" :::
    #     "memory")` compiler barrier the kernel barriers are spelled
    #     with — holds no object the emitter's own never-address-taken
    #     local can hide in, so it no longer refuses the whole body.
    # That is exactly the mm/truncate.c shape the W20 verdict priced:
    # `dax = dax_mapping(mapping)` (a CLOSED stub call, CL-5 folds it)
    # plus the barrier asm the spliced `xa_lock_irq` carries — the fold
    # the oracle runs, at the ONE entry, with the emitter's own facts.

    def _w20_body_facts(self, body):
        """(refuses_tracking, never_track_names) for a body: the re-entry
        surface and the address-taken/qualified/declared-static names."""
        off = set()
        refusal = {"no": False}

        def walk(n):
            if isinstance(n, (list, tuple)):
                for x in n:
                    walk(x)
                return
            if not isinstance(n, ast.Node):
                return
            if isinstance(n, self._W20_REENTRY):
                refusal["no"] = True
                return
            if isinstance(n, ast.AsmStmt):
                if n.goto_ or n.labels:
                    refusal["no"] = True        # asm goto: re-entry
                    return
                for o in tuple(n.outs) + tuple(n.ins):
                    _collect_idents(o, off)     # the asm NAMES it
                return
            if isinstance(n, ast.Unary) and n.op == "*" \
                    and isinstance(n.operand, ast.Unary) \
                    and n.operand.op == "&" \
                    and isinstance(n.operand.operand, ast.Ident):
                # M6o {DOOR-14} C-3 (MC 13713): the SET_PTR idiom `*(&x) = v`
                # — `spinlock_t *__ptl = pte_lockptr(...); *(&ptl) = __ptl;`
                # in the pte_offset_map_lock macros (fs/proc/task_mmu.c
                # clear_refs_pte_range). The address `&x` is formed and
                # IMMEDIATELY dereferenced: it never lands in storage, never
                # reaches a call, never aliases — gcc treats `*(&x)` as the
                # plain object `x`. It is therefore NOT an address escape and
                # must NOT blacklist x from the const map: that is what kept
                # `ptl = pmd_trans_huge_lock(…)`→NULL from answering the
                # `if (ptl)` guard EARLIER in the body (the guard runs before
                # any address is even formed). This mirrors the write-forget
                # law that already treats `&x` as a write (`_w20_written`,
                # UNMOVED) — the map forgets x at THIS statement, so a later
                # read never sees the stale constant; only the pre-guard read
                # folds. A genuine escape elsewhere (`f(&x)`, `p = &x`) is a
                # SEPARATE `&x` occurrence and still lands on the never-track
                # list below (the refusal is UNMOVED for every real escape).
                return
            if isinstance(n, ast.Unary) and n.op == "&" \
                    and isinstance(n.operand, ast.Ident):
                off.add(n.operand.name)
            if isinstance(n, ast.VarDecl) and (
                    n.is_static or n.is_extern or n.asm_bind
                    or _w20_qualified(n.type, "volatile")
                    or _w20_qualified(n.type, "restrict")):
                off.add(n.name)
            for f in n.__dataclass_fields__:
                v = getattr(n, f, None)
                if v is not None and v is not n:
                    walk(v)
        walk(body)
        return refusal["no"], off

    def _w20_open_map(self, fd):
        """The live last-write map for THIS function's body emission, or
        None when the function refuses tracking. Sets `_const_loc_off`."""
        refuses, off = self._w20_body_facts(getattr(fd, "body", None))
        self._const_loc_off = frozenset(off)
        self._w20d_labels = None
        self._w20d_bw = {}               # W21c {FIX-7}: backward-edge spans
        self._w20d_joins = {}
        self._w20d_joined = set()
        self._w20d_facts = None
        if not refuses:
            return {}
        # M4 W20d D-E1 (MC 12404.2.233 / card 13328): THE MAP SURVIVES A
        # FORWARD GOTO. The re-entry refusal is priced at the edge that
        # matters: a `goto L` whose site runs BEFORE `L` in emission order
        # only JOINS the linear flow — it carries a map snapshot forward,
        # it never re-enters recorded territory. Such a body keeps the map
        # live and JOINS at the label (`_w20d_join`): a name keeps its
        # recorded value at `L` only when EVERY entry edge (the textual
        # fall-through and every snapshot taken at a forward `goto L`)
        # records the SAME value; disagreement forgets. The shipped refusal
        # stays UNMOVED for every other re-entry shape — a BACKWARD goto
        # (recorded region re-entered), a computed goto, a label address,
        # an asm-goto, a `__label__` decl, a duplicate or unresolved label.
        # The homes this prices are the link's: `__fpu__restore_sig`
        # (arch/x86/kernel/fpu/signal.c `goto out`) and
        # `copy_fpstate_to_sigframe` (`goto done`) — the map was OFF there
        # and the `envp`/`ia32_fxstate` chain that closes `convert_to_fxsr`
        # never opened. gcc -Os keeps exactly this posture (its twin clones
        # fold the chain through the same forward join).
        survey = self._w20d_survey(getattr(fd, "body", None))
        if survey is None:
            return None
        self._w20d_labels = survey
        self._w20d_joins = {}
        return {}

    # ---- M4 W20d D-E1: the forward-goto join machinery -------------------
    def _w20d_survey(self, body):
        """The GOTO survey. Returns {label: (seq, forward-goto-count)}
        when the body's ONLY re-entry surface is plain `Label`/`Goto`
        pairs; returns None (keep the shipped whole-function refusal) for
        a computed goto, a label address, a `__label__` decl, an asm-goto
        or a duplicate/unresolved label. The two directions of a goto are
        NOT symmetric and only one needs bookkeeping: a FORWARD `goto L`
        SKIPS the records between its site and `L`, so it is counted and
        `L` joins its snapshots; a BACKWARD `goto L` re-EXECUTES every
        record between `L` and the jump — a re-executed foldable store
        re-establishes the SAME value it was folded from, and any write
        the region could conditionally perform already died at the
        shipped pre-forget law (`_w20_pre` clears every name a subtree
        writes, the W20b flow law, UNMOVED). A backward goto therefore
        rides WITHOUT a snapshot; the home is `copy_fpstate_to_sigframe`
        (arch/x86/kernel/fpu/signal.c `retry:`/`goto retry;` — a region
        that writes no recorded name, over an `ia32_fxstate &= (0 || 0)`
        that the gcc twin constant-propagated away along with the whole
        `save_fsave_header` statement).
        M4 W21c {FIX-7} (MC 12404 / card 13375) CLOSES THE HOLE in that
        claim: a region write is NOT bound to the loop/conditional
        constructs the pre-forget law sees — `memblock_add_range()`
        (mm/memblock.c:573, the boot-13 panic `Cannot find place for new
        RAMDISK`) re-enters its counting loop through
        `insert = true; goto repeat;` with the `insert = 1` store OUTSIDE
        any construct the shipped law clears, so `int insert = 0;` stayed
        recorded, the loop body's `if (insert) insert_region(...)` folded
        to if(0) and the call was DROPPED from the only body the second
        round runs. Bookkeeping, not refusal: for every backward edge the
        survey collects the names its [label, goto] region writes and the
        LABEL HEAD forgets them (a backward edge is a loop back-edge; the
        label is its head; `_w20_bw_forget` is the same pop the pre-forget
        law performs, moved to the edge the pre-forget walk cannot see).
        Regions that write no recorded name ride exactly as before — the
        `copy_fpstate_to_sigframe` home is UNMOVED."""
        seq = [0]
        labels, gotos = {}, []
        seen = []                        # (seq, node): the span bookkeeping
        bad = [False]
        self._w20d_bw = {}               # W21c {FIX-7}: see the law above

        def walk(n):
            if isinstance(n, (list, tuple)):
                for x in n:
                    walk(x)
                return
            if not isinstance(n, ast.Node):
                return
            seq[0] += 1
            seen.append((seq[0], n))
            if isinstance(n, (ast.ComputedGoto, ast.LabelAddr,
                              ast.LabelDecl)):
                bad[0] = True
                return
            if isinstance(n, ast.AsmStmt) and (n.goto_ or n.labels):
                bad[0] = True
                return
            if isinstance(n, ast.Label):
                if n.name in labels:
                    bad[0] = True
                labels[n.name] = seq[0]
            elif isinstance(n, ast.Goto):
                gotos.append((n.name, seq[0]))
            for f in n.__dataclass_fields__:
                v = getattr(n, f, None)
                if v is not None and v is not n:
                    walk(v)
        walk(body)
        if bad[0] or not labels:
            return None
        table = {k: (v, 0) for k, v in labels.items()}
        for name, at in gotos:
            if name not in labels:
                return None                      # unresolved goto
            if labels[name] > at:
                s, c = table[name]
                table[name] = (s, c + 1)         # FORWARD edge: joins
                continue
            span = self._w20d_bw.setdefault(name, set())
            for s, n in seen:                    # W21c {FIX-7} backward
                if labels[name] < s <= at:       # region: what it writes
                    span |= _w20_written(n)
        self._w20d_bw = {k: frozenset(v) for k, v in self._w20d_bw.items()
                         if v}
        return table

    def _w20d_snapshot(self, name) -> None:
        """At a FORWARD `goto L`: carry the live map as an ENTRY EDGE of
        `L`. Forwardness is emission ORDER and that order is the whole
        check: a goto whose label already EMITTED (its join has already
        consumed the earlier snapshots) is the re-executing backward
        edge — its entry finds no open join and carries nothing."""
        table = getattr(self, "_w20d_labels", None)
        m = getattr(self, "_const_loc", None)
        if table is None or m is None or name not in table:
            return
        if name in self._w20d_joined:
            # the label (and its join) already EMITTED: this is the
            # re-executing BACKWARD edge of the survey law — it carries
            # nothing.
            return
        self._w20d_joins.setdefault(name, []).append(dict(m))

    def _w20d_join(self, name) -> None:
        """At label `L`: a recorded value survives only where EVERY entry
        edge into `L` — the fall-through and each forward goto snapshot —
        carries the same value; any edge without the record forgets it."""
        table = getattr(self, "_w20d_labels", None)
        if table is None:
            return
        joins = self._w20d_joins.pop(name, None)
        self._w20d_joined.add(name)
        m = getattr(self, "_const_loc", None)
        if not joins or m is None:
            return
        for k in list(m):
            if any(j.get(k, _W20D_MISS) != m[k] for j in joins):
                del m[k]

    def _w20d_bw_forget(self, name) -> None:
        """M4 W21c {FIX-7}: at the head of a BACKWARD-goto region, forget
        every name the region writes. A backward edge is a loop back-edge
        and the label is its head: the pre-forget law performs the same
        pop for what a construct's subtree writes, but `insert = true;
        goto repeat;` (mm/memblock.c:573 — the boot-13 panic) writes from
        a plain statement the construct walk never sees, and the already
        -emitted body would otherwise keep a fold the second round makes
        false. Names the region never writes ride UNMOVED (the shipped
        `copy_fpstate_to_sigframe` posture)."""
        m = getattr(self, "_const_loc", None)
        if m is None:
            return
        for nm in getattr(self, "_w20d_bw", {}).get(name, ()):
            m.pop(nm, None)

    # ---- M4 W20d D-E2: the short-circuit GUARD FACT --------------------
    _W20D_GUARD_CAP = 192            # the cpufeature word-mask chains

    def _w20d_guard_ok(self, name):
        """May this zero-argument TU static be RE-EVALUED at any point the
        guard fact rides, with the same answer? The shipped effect walk
        rides with two guard-only widenings (this is the ONE walk): asm
        that reads the instruction stream and writes only locals (the
        cpufeature ALTERNATIVE / variable_test_bit shapes), and the
        compile-time builtin folds the chain is spelled from. Every
        CATEGORY refusal (non-local write, volatile, opaque call,
        indirect, escape) is UNMOVED — doubt keeps the call."""
        fd = self.funcs.get(name)
        if (fd is None or getattr(fd, "body", None) is None
                or not getattr(fd, "is_static", False)
                or getattr(fd, "asm_bind", None)
                or (getattr(fd, "params", None) or [])):
            return False
        if any(k in ("weak", "used") for k, _v in getattr(fd, "attrs", ())
               or ()):
            return False
        return self._w20c_ef(fd.body, self._w20c_frame(fd), frozenset({name}),
                             0, 0, asm_ok=True, cap=self._W20D_GUARD_CAP)

    def _w20d_boolval(self, fd, seen, depth):
        """The fact answers the fold with 0/1 — only sound when the callee
        provably returns truth values: a bool return, a 0/1 literal, a
        `& 1` mask, or a local written only by 0/1 literals (the
        `int r = 0; … r = 1; return r;` cpufeature shape)."""
        if depth > 3 or fd is None or fd.name in seen or fd.body is None:
            return False
        rt = getattr(fd, "ret_type", None)
        hops = 0
        while isinstance(rt, ast.Qualified) and hops < 4:
            rt = rt.inner
            hops += 1
        if isinstance(rt, ast.BuiltinType) and rt.name in ("bool", "_Bool"):
            return True
        rets, writes = [], {}
        def hunt(n):
            if isinstance(n, (list, tuple)):
                for x in n:
                    hunt(x)
                return
            if not dataclasses.is_dataclass(n) or isinstance(n, type):
                return
            t = type(n).__name__
            if t == "Return":
                rets.append(n)
            elif t in ("Assign", "AssignOp") and isinstance(n.target, ast.Ident):
                writes.setdefault(n.target.name, []).append(
                    (n, n.value if t == "Assign" else None))
            elif t == "VarDecl":
                writes.setdefault(n.name, []).append((n, n.init))
            for f in dataclasses.fields(n):
                v = getattr(n, f.name, None)
                if v is not None and not isinstance(v, (str, int, bool)):
                    hunt(v)
        hunt(fd.body)
        if not rets:
            return False
        return all(self._w20d_bv_expr(r.value, writes, seen | {fd.name},
                                      depth + 1)
                   for r in rets)

    def _w20d_bv_expr(self, e, writes, seen, depth):
        if e is None:
            return False
        while isinstance(e, ast.Cast):
            e = e.operand
        if isinstance(e, ast.IntLit):
            return e.value in (0, 1)
        if isinstance(e, ast.Binary) and e.op == "&":
            if (isinstance(e.left, ast.IntLit) and e.left.value == 1) or \
                    (isinstance(e.right, ast.IntLit) and e.right.value == 1):
                return True
        if isinstance(e, ast.Ident):
            ws = writes.get(e.name)
            if not ws:
                return False
            for node_, val in ws:
                if val is None:
                    return False
                # `writes` stored the WRITTEN expression itself (VarDecl
                # init / Assign value); an AssignOp stored None above.
                if not isinstance(node_, (ast.VarDecl, ast.Assign)):
                    return False
                if not self._w20d_bv_expr(val, writes, seen, depth):
                    return False
            return True
        if isinstance(e, ast.Call) and isinstance(e.callee, ast.Ident):
            fd = self.funcs.get(e.callee.name)
            if fd is None or fd.name in seen:
                return False
            return self._w20d_boolval(fd, seen, depth)
        return False

    def _w20d_guard_fact(self, cond, want=1):
        """Decompose a short-circuit operand of KNOWN truth `want` into
        facts: a zero-argument guard call `g()` bound under a truth path
        carries the value the test showed. `!` flips; `&&`-true and
        `||`-false paths know BOTH operands; the one-sided `||`-true /
        `&&`-false paths attribute only past a FOLDED partner (the map's
        own answer is the proof the partner cannot have decided).
        Conflicting bindings drop the name. Everything that is not a
        guard call contributes nothing."""
        facts = {}
        def put(name, val):
            if name in facts and facts[name] != val:
                facts[name] = None
            else:
                facts.setdefault(name, val)
        def derive(n, w):
            while isinstance(n, ast.Cast):
                n = n.operand
            neg = w
            if isinstance(n, ast.Unary) and n.op == "!":
                neg = 1 - neg
                n = n.operand
                while isinstance(n, ast.Cast):
                    n = n.operand
            if isinstance(n, ast.Binary) and n.op in ("&&", "||"):
                lf = self._asm_const(n.left)
                if n.op == "&&":
                    if neg == 1:
                        derive(n.left, 1)
                        derive(n.right, 1)
                    elif lf is not None and lf != 0:
                        derive(n.right, 0)
                else:
                    if neg == 0:
                        derive(n.left, 0)
                        derive(n.right, 0)
                    elif lf is not None and lf == 0:
                        derive(n.right, 1)
                return
            if isinstance(n, ast.Call) and isinstance(n.callee, ast.Ident) \
                    and not (n.args or ()):
                name = n.callee.name
                fd = self.funcs.get(name)
                if fd is None or fd.name in self._w20d_seen_facts:
                    return
                if not (self._w20d_guard_ok(name)
                        and self._w20d_boolval(fd, frozenset(), 0)):
                    return
                put(name, neg)
                return
            return
        self._w20d_seen_facts = frozenset()
        derive(cond, want)
        facts.pop(None, None)
        return {k: v for k, v in facts.items() if v is not None}

    def _w20d_kill(self):
        self._w20d_facts = None

    def _w20_pre(self, s) -> None:
        """Before a statement runs: forget every name it writes (the back-
        edge guard: a loop body's write must not be folded with the value
        recorded before the loop)."""
        m = getattr(self, "_const_loc", None)
        if m is None:
            return
        for nm in _w20_written(self._w20_deadarm_view(s)):
            m.pop(nm, None)

    def _w20_deadarm_view(self, s):
        """M4 W20c D-A1 (MC 12404.2.232 / card 13272): THE FORGET READS
        THE STATEMENT AS THE FOLD WILL RUN IT. An `if` whose condition
        folds at the ONE dead-branch entry (`_asm_const` + `_fold_ok` —
        the SAME gate the emitter's dead-arm drop runs, no second oracle)
        executes only its SURVIVING arm, so a write buried in the arm the
        fold deletes (`envp = &env` in the dead else of
        arch/x86/kernel/fpu/signal.c:394) must NOT erase the recorded
        value the surviving path carries. A fold that REFUSES returns the
        WHOLE statement — the shipped forget rides UNMOVED (and the
        `do { } while (0)`/loop shapes never enter this door)."""
        if isinstance(s, ast.If):
            k = self._asm_const(s.cond)
            if k is not None and _fold_ok(s, k, getattr(self, "_fn_lref", None)):
                keep = s.then if k != 0 else s.orelse
                return keep if keep is not None else s.cond
        return s

    def _w20c_nullconst(self, n) -> bool:
        """M4 W20c D-A1 (MC 12404.2.232): the NULL POINTER CONSTANT is
        the literal 0 — a CAST TO A (void) POINTER whose operand is `0`
        (or a chain of such casts: the `((void *)0)` NULL spelling and
        the `__force` wrappers) writes the value 0 at EVERY width, so
        the map may record it. Every other cast keeps the W20b
        sound-narrowing refusal: its answer depends on a width only the
        EMITTER owns. STRICTLY STRUCTURAL by law (measured at the march:
        a `_untype`/`_ty` look at `n.type` resolves `typeof(EXPR)` cast
        targets, and a `typeof(_i)` inside an array_index_nospec
        statement expression is exactly the shape whose IDENT the map
        walk must NEVER ask about): type nodes are peeled through
        `.inner` wrappers only, no resolution, no sema. A typedef'd or
        typeof'd cast target simply misses this matcher and keeps the
        shipped refusal — over-keep, never under."""
        if not isinstance(n, ast.Cast) or n.type is None:
            return False
        ty = n.type
        hops = 0
        while not isinstance(ty, ast.PtrType) and hops < 8:
            inner = getattr(ty, "inner", None)
            if inner is None or inner is ty:
                return False
            ty = inner
            hops += 1
        if not isinstance(ty, ast.PtrType):
            return False
        pt = ty.inner
        hops = 0
        while not isinstance(pt, ast.BuiltinType) and hops < 8:
            inner = getattr(pt, "inner", None)
            if inner is None or inner is pt:
                return False
            pt = inner
            hops += 1
        if not (isinstance(pt, ast.BuiltinType) and pt.name == "void"):
            return False
        o = n.operand
        while isinstance(o, ast.Cast):
            if not self._w20c_nullconst(o):
                return False
            o = o.operand
        return isinstance(o, ast.IntLit) and o.value == 0

    def _w20c_frame(self, fd, caller=False):
        """Name→declared-type frame for the effect-free walk: a callee's
        own params and nested declarations; for CALLER-side arguments the
        live frame slots of the function being emitted (types known from
        the emitter's own locals)."""
        frame = {}
        if caller:
            for k, ent in getattr(self.fn, "locals", {}).items():
                if len(ent) > 2:
                    frame[k] = ent[2]
            return frame
        for p in getattr(fd, "params", ()) or ():
            if getattr(p, "name", None):
                frame[p.name] = getattr(p, "type", None)
        def collect(n):
            if isinstance(n, (list, tuple)):
                for x in n:
                    collect(x)
                return
            if dataclasses.is_dataclass(n) and not isinstance(n, type):
                if isinstance(n, ast.VarDecl) and n.name:
                    frame[n.name] = getattr(n, "type", None)
                for f in dataclasses.fields(n):
                    collect(getattr(n, f.name, None))
        collect(fd.body)
        return frame

    def _w20c_ef(self, node, frame, seen, depth, se=0, asm_ok=False,
                 cap=12):
        """THE EFFECT-FREE walk (M4 W20c D-A2; the question this answers —
        "does evaluating this touch anything the world can observe?" — is
        NOT `_fold_pure`'s "is this a constant?", so it is its own walk,
        one home). Effect: any asm or label address; any write that is
        not to a bare (or indexed) local of THIS frame; a call that is
        not into a TU-static body this same walk clears (cycles and
        depth > 7 refuse, as the shipped purity laws do); a
        volatile-qualified object named or typed anywhere in the
        subtree; a `return`/`goto` that ESCAPES a statement expression
        (the `se` depth — per_cpu_ptr's `({ (void)(cpu); (ptr); })`
        spine is walked AS its own statements, and the callee's OWN
        returns/gotos are the skipped call simply not happening).
        Everything else — pure reads, address arithmetic, closed-form
        `?:`, self-contained `goto` — reads the world and writes
        nothing back. M4 W20d D-E3 (MC 12404.2.233 / card 13328): the
        DEPTH is a recursion BUDGET, not a semantic refusal, and it was
        priced one nest short of the verbatim `per_cpu` __vpp_verify
        spine (`arch/x86/kernel/cpu/cacheinfo.c:889` step clause, the
        `cpu_llc_shared_map` link refs: Return>Deref>StmtExpr>StmtExpr>
        DoWhile>Compound>VarDecl...); the budget moves 7 -> 12. And a
        `__typeof__` operand is NEVER EVALUATED (§1 row 6c verbatim:
        "Operand NOT evaluated (only typed)") — TypeOf answers effect-free
        as its own arm, exactly the reason `sizeof` never runs its operand.
        Every CATEGORY refusal (the t06 void-call, volatile, asm,
        indirect, non-local write, escape) is UNMOVED — this piece widens
        the BUDGET and types the leaf, nothing else."""
        if depth > cap:
            return False
        if isinstance(node, (list, tuple)):
            return all(self._w20c_ef(x, frame, seen, depth + 1, se, asm_ok, cap)
                       for x in node)
        if not dataclasses.is_dataclass(node) or isinstance(node, type):
            return True
        tname = type(node).__name__
        if tname == "TypeOf":
            return True                          # operand NOT evaluated
        if tname in ("LabelAddr", "ComputedGoto"):
            return False
        if tname == "AsmStmt":
            # M4 W20d D-E2 (MC 12404.2.233 / card 13328): the GUARD
            # walk (asm_ok) may cross asm that READS through the
            # instruction stream — the cpufeature ALTERNATIVE bytes,
            # variable_test_bit's `btl` — and writes only LOCALS
            # (output operands land in this frame). A memory clobber
            # or a write the caller can see refuses, exactly as at
            # base. The shipped effect-walk (asm_ok=False) still
            # counts EVERY asm as an effect — the D-A2 door posture
            # is UNMOVED.
            if not asm_ok:
                return False
            if any("memory" in str(getattr(c, "expr", c))
                   for c in (node.clobbers or ())):
                return False
            for o in (node.outs or ()):
                if not self._w20c_local_write(o.expr, frame):
                    return False
            return all(self._w20c_ef(getattr(o, "expr", None), frame,
                                     seen, depth + 1, se + 1, asm_ok,
                                     cap)
                       for o in (node.ins or ()))
        if tname in ("Return", "Goto"):
            # A `return`/`goto` INSIDE a statement expression jumps out
            # of the enclosing evaluation — dropping it is not invisible.
            # At function level (se == 0) the callee's own returns and
            # self-contained gotos ride: the skipped call simply does
            # not happen. Arguments are walked with se >= 1 (a caller
            # expression that returns is control flow of the CALLER).
            if se:
                return False
            if tname == "Return":
                return self._w20c_ef(node.value, frame, seen, depth + 1, se,
                            asm_ok, cap)
            return True
        if tname == "StmtExpr":
            # the per_cpu_ptr/`(void)(cpu)` spine: a statement expression
            # is effect-free when its OWN statements are, and as long as
            # none of them ESCAPES the enclosing evaluation.
            def escapes(x):
                if isinstance(x, (list, tuple)):
                    return any(escapes(y) for y in x)
                if not dataclasses.is_dataclass(x) or isinstance(x, type):
                    return False
                if type(x).__name__ in ("Return", "Goto", "ComputedGoto"):
                    return True
                return any(escapes(getattr(x, f.name, None))
                           for f in dataclasses.fields(x))
            if escapes(node):
                return False
            return all(self._w20c_ef(getattr(node, f.name, None), frame,
                                     seen, depth + 1, se + 1,
                                     asm_ok, cap)
                       for f in dataclasses.fields(node))
        if tname == "Ident":
            ty = frame.get(node.name,
                           getattr(self.globals.get(node.name), "type",
                                   None))
            return not _w20_qualified(ty, "volatile")
        if tname in ("Assign", "AssignOp"):
            tgt, val = node.target, node.value
            if not self._w20c_local_write(tgt, frame):
                return False
            return self._w20c_ef(val, frame, seen, depth + 1, se, asm_ok, cap)
        if tname == "IncDec":
            if not self._w20c_local_write(node.operand, frame):
                return False
            return True
        if tname == "Call":
            callee = node.callee
            if not isinstance(callee, ast.Ident):
                return False                       # indirect: unknown
            if callee.name == "__builtin_constant_p":
                # M4 W20d D-E3 (narrowed after the plain-suite run
                # measured a BUILTINS-wide passthrough deleting `_sys_write`
                # and every printf it carried): the CONSTANT PREDICATE
                # evaluates NOTHING — the operand is typed, never run —
                # so its effect set is empty BY THE PREDICATE'S OWN LAW.
                return True
            if callee.name.startswith("__builtin_") and \
                    callee.name in _W20D_PURE_BUILTINS:
                # Pure VALUE builtins: they evaluate their operands and
                # write NOTHING; the operands are walked, so an argument
                # with an effect still refuses. Memory and I/O builtins
                # (`__builtin_memcpy`, …) are NOT in the set — deleting a
                # discarded value would delete the store, and that is
                # the base posture kept.
                return all(self._w20c_ef(a, frame, seen, depth + 1,
                                         se + 1, asm_ok, cap)
                           for a in (node.args or ()))
            fd = self.funcs.get(callee.name)
            if fd is None or fd.body is None or not fd.is_static \
                    or getattr(fd, "asm_bind", None):
                return False
            if any(k in ("weak", "used")
                   for k, _v in getattr(fd, "attrs", ())):
                return False
            # M4 W20c (the t06 NEGATIVE, MC 12404.2.163 §2.4c law): a
            # VOID-TYPED call reached anywhere inside a walkable subtree
            # is a shape whose legality the §2.4c USE-HOME owns — the
            # door may never delete the path TO that use-home, or blcc
            # would silently accept a program the oracle REFUSES. Any
            # void call met by this VALUE-side walk (the door's own
            # statement call never passes through here) closes the door
            # and the shipped LOUD answers, exactly as at base.
            ft = self.sigs.get(callee.name)
            ret = ft[1] if isinstance(ft, tuple) and len(ft) > 1 \
                else getattr(ft, "ret", None)
            params = (ft[0] if isinstance(ft, tuple) and ft
                      else getattr(ft, "params", ()) or ())
            rt = ret
            hops = 0
            while isinstance(rt, ast.Qualified) and hops < 4:
                rt = rt.inner
                hops += 1
            if isinstance(rt, ast.BuiltinType) and rt.name == "void":
                return False
            # M4 W20c (the b16 NEGATIVE of W-BA1, MC 12811): a BY-VALUE
            # AGGREGATE parameter (struct/union/array) is a pass whose
            # COPY is a materialization the oracle may keep as a real
            # call at -Os (measured twin: b16 keeps `v16` PRESENT). The
            # door answers for scalar and pointer args ONLY; anything it
            # cannot name as one closes the door (over-keep, never
            # under).
            for p in params:
                p = getattr(p, "type", p)
                seen_ty = set()
                while p is not None and id(p) not in seen_ty:
                    seen_ty.add(id(p))
                    if isinstance(p, (ast.StructType, ast.ArrayType)):
                        return False
                    if isinstance(p, (ast.BuiltinType, ast.PtrType)):
                        break
                    p = getattr(p, "inner", None)
                else:
                    return False                   # unknown arg shape
            if callee.name in seen:
                return False
            if not all(self._w20c_ef(a, frame, seen, depth + 1, se + 1, asm_ok, cap)
                       for a in (node.args or ())):
                return False
            return self._w20c_ef(fd.body, self._w20c_frame(fd),
                                 seen | {callee.name}, depth + 1, 0,
                                 asm_ok, cap)
        ty = getattr(node, "type", None)
        if ty is not None and _w20_qualified(ty, "volatile"):
            return False
        for f in dataclasses.fields(node):
            v = getattr(node, f.name, None)
            if isinstance(v, (list, tuple)):
                if not all(self._w20c_ef(x, frame, seen, depth + 1, se, asm_ok, cap)
                           for x in v if dataclasses.is_dataclass(x)
                           and not isinstance(x, type)):
                    return False
            elif dataclasses.is_dataclass(v) and not isinstance(v, type):
                if not self._w20c_ef(v, frame, seen, depth + 1, se):
                    return False
        return True

    def _w20c_local_write(self, tgt, frame):
        """A write is invisible to the world ONLY when it lands in this
        frame's own slot: `x`, `x[i]` over a LOCAL ARRAY. `p->f`, `*p`,
        `p[i]` and anything rooted outside the frame are writes the
        caller can observe — measured at the wj4 mini-kernel: `d[1] = …`
        where `d` is a POINTER parameter is exactly such a write, and
        reading it as “local because the name is a parameter” ate the
        corpus sigor() call (measured). A row access past the first row
        (`d[i][j]`) escapes too."""
        root = tgt
        indexed = False
        while isinstance(root, ast.Index):
            if not self._w20c_ef(root.index, frame, frozenset(), 6):
                return False
            if indexed and not isinstance(root.base, ast.Ident):
                return False                   # past the row: caller mem
            indexed = True
            root = root.base
        if isinstance(root, ast.Select) or (isinstance(root, ast.Unary)
                                            and root.op == "*"):
            return False
        if not (isinstance(root, ast.Ident) and root.name in frame):
            return False
        if indexed:
            ty = frame.get(root.name)
            hops = 0
            while ty is not None and not isinstance(
                    ty, (ast.ArrayType, ast.PtrType, ast.BuiltinType)) \
                    and hops < 4:
                inner = getattr(ty, "inner", None)
                if inner is None or inner is ty:
                    break
                ty = inner
                hops += 1
            return isinstance(ty, ast.ArrayType)   # pointer ESCAPES
        return True

    def _w20c_discard_call(self, name, call) -> bool:
        """M4 W20c D-A2 (MC 12404.2.232 / card 13272): DISCARDED
        EVALUATION THAT TOUCHES NOTHING DOES NOT RUN. The oracle -Os
        never materializes `for_each_cpu`'s step clause
        `(cpu)++, (void)cpu_llc_shared_mask(cpu)` — the discarded
        per-cpu read of arch/x86/kernel/cpu/cacheinfo.c:889 is C's own
        invisible evaluation, and the same door retires an empty-body
        static call used as a statement (drivers/tty/tty_ldisc.c:886's
        `register_sysctl_table(tty_root_table);`). The door opens ONLY
        where the shipped W-V discard context says the value is DROPPED
        (`_discarded_parent`: statement tail, comma left, void cast,
        discarded conditional arm — NEVER a call argument, assign RHS or
        binary operand, W-V risk seam 3 UNMOVED), ONLY for a call to a
        TU-STATIC body the effect-free walk clears, and ONLY over
        arguments that are themselves effect-free. Doubt of any kind
        answers False: the shipped emission rides (over-keep)."""
        fd = self.funcs.get(name)
        if fd is None or fd.body is None \
                or getattr(fd, "asm_bind", None):
            return False
        if any(k in ("weak", "used")
               for k, _v in getattr(fd, "attrs", ())):
            return False
        # M4 W20c (the march face, MC 12404.2.232): the door answers for
        # a TU-DEFINED body, NOT only a TU-STATIC one — a STRONG global
        # definition is the same promise: the linker resolves EVERY
        # caller of this symbol to THIS body (a second definition aborts
        # the link), so deleting one value-dead call cannot misroute
        # anyone, and the symbol itself still rides the fixpoint's
        # non-static root (nm agrees with the twin, which deletes the
        # `apply_retpolines/apply_returns` stub CALLS at
        # arch/x86/kernel/alternative.c:1296 and still EMITS the
        # symbols). weak/used/alias/asm-bound definitions refuse: their
        # symbol, not their text, may be the contract.
        # M4 W20c NEGATIVE pin (b16 W-BA1, re-measured): a BY-VALUE
        # AGGREGATE parameter's copy is a materialization the oracle may
        # keep as a real call (b16: twin keeps `v16` PRESENT). The door
        # answers for scalar and pointer args only. VOID-RETURNING top
        # calls ARE answerable — the march face measured the oracle
        # deleting the void stub calls `apply_retpolines/apply_returns`
        # (arch/x86/kernel/alternative.c:1296, CONFIG_RETPOLINE=n) whose
        # SYMBOL it still EMITS (external linkage; the fixpoint roots
        # non-static definitions, so nm agrees) — but the §2.4c use-home
        # law still binds EVERYWHERE INSIDE: a void-typed call met by
        # the VALUE-side walk (`_w20c_ef`, the t06 shape) closes the
        # door, because deleting the path to such a use-home would make
        # blcc silently accept a program the oracle REFUSES.
        ft = self.sigs.get(name)
        params = (ft[0] if isinstance(ft, tuple) and ft
                  else getattr(ft, "params", ()) or ())
        for p in params:
            p = getattr(p, "type", p)
            seen_ty = set()
            while p is not None and id(p) not in seen_ty:
                seen_ty.add(id(p))
                if isinstance(p, (ast.StructType, ast.ArrayType)):
                    return False
                if isinstance(p, (ast.BuiltinType, ast.PtrType)):
                    break
                p = getattr(p, "inner", None)
            else:
                return False                       # unknown arg shape
        frame = self._w20c_frame(None, caller=True)
        if not all(self._w20c_ef(a, frame, frozenset(), 0, 1)
                   for a in (call.args or ())):
            return False
        return self._w20c_ef(fd.body, self._w20c_frame(fd),
                             frozenset({name}), 0, 0)

    def _w20_post(self, s) -> None:
        """After a statement runs: record the value it just stored, when the
        statement is ONE plain store of an expression the fold answers."""
        m = getattr(self, "_const_loc", None)
        if m is None:
            return
        if isinstance(s, (ast.If, ast.While, ast.DoWhile, ast.For,
                          ast.Switch)):
            # M4 W20d D-F (MC 12404.2.233 / card 13328): THE POST-FORGET
            # LAW — when a CONDITIONAL construct runs (its control did
            # not fold, so a test is emitted), the map re-derives from
            # NOTHING the branches established: an `if` arm that stored
            # a constant ran only on the taken path, a loop body ran an
            # unknown number of times — the walk re-reads those names as
            # the runtime does, NEVER as the last arm's text. The
            # pre-forget law (`_w20_pre`, W20b) clears the same name set
            # BEFORE the construct runs; this clears it AFTER, closing
            # the fall-through direction the pre-clear cannot see:
            # `if (size < len) { len = -ERANGE; goto out; } memcpy(…,
            # len)` (fs/xattr.c:315 — the recorded -34 reaching the mem
            # size fold was the march's one RED row). A FOLDED `if` is
            # NOT conditional any more: its surviving arm is
            # straight-line and its records ride — that is the shipped
            # W20c D-A1 dead-arm law, UNMOVED (the `envp` chain closes
            # through it). Loops and switches always carry a test here:
            # a switch is a conditional construct whatever its arms do
            # with `break`, and no folded dispatch reaches this row
            # with live records that the join could re-bless.
            if isinstance(s, ast.If):
                k = self._asm_const(s.cond)
                if k is not None and _fold_ok(s, k, getattr(self, "_fn_lref", None)):
                    return
            for nm in _w20_written(s):
                m.pop(nm, None)
            return
        rec = val = None
        if isinstance(s, ast.ExprStmt):
            e = s.expr
            if isinstance(e, ast.Assign) and isinstance(e.target, ast.Ident):
                # W20b SOUND NARROWING (MC 13255, ty-cast run-pair RED
                # receipt): the map records ONLY a store of a LITERAL or
                # a CLOSED-CONSTANT CALL/identity result it can re-derive
                # — NOT the result of a fold through a CONVERSION: the
                # shipped cast fold returns the operand UNWRAPPED across
                # narrowing widths (its WHG-B width law covers Binary;
                # plain casts are i128-only here, types.py `Cast` arm),
                # so `char v = 250; x = (unsigned char)v;` must NOT
                # record `x` at all — the emitted conversion is correct,
                # the recorded constant would not be. The dax/truncate
                # homes this map exists for store a CLOSED STUB CALL
                # (`dax = dax_mapping(mapping)` -> 0), which this shape
                # still records.
                rec, val = e.target.name, self._w20_recordable(e.value)
            elif isinstance(e, ast.AssignOp) \
                    and isinstance(e.target, ast.Ident):
                # the binary node the compound assignment MEANS, folded at
                # the ONE entry (so `x &= 0` answers through ROOT-2)
                rec = e.target.name
                val = self._w20_recordable(ast.Binary(
                    s.file, s.line, s.col, e.op[:-1],
                    e.target, e.value))
        elif isinstance(s, ast.VarDecl) and s.init is not None \
                and not s.is_static and not s.is_extern:
            rec, val = s.name, self._w20_recordable(s.init)
        if rec is None or val is None or not isinstance(val, int):
            return
        if rec in getattr(self, "_const_loc_off", frozenset()):
            return
        ent = self.fn.locals.get(rec)
        if ent is None or len(ent) < 3 or ent[2] is None:
            return                      # locals ONLY, type must be known
        try:
            w = 8 * self._size(self._decay(ent[2]), s)
        except DiagError:
            return                      # unknown width: the shipped route
        m[rec] = self._wrapw(val, w, not is_unsigned(ent[2]))


    def _w20_recordable(self, node):
        """The W20b SOUND-NARROWED record value: the fold's answer, but
        ONLY for a subtree that never passes through a CONVERSION (the
        shipped cast fold returns narrowing casts UNWRAPPED — see the
        `_w20_post` row; a recorded constant must be the value the store
        WRITES, and through a cast only the EMITTER knows that width).
        Literals, closed-stub-call results, and pure arithmetic on map
        values record; casts refuse."""
        def conv(n):
            if isinstance(n, ast.Cast):
                # M4 W20c D-A1 (MC 12404.2.232 / card 13272): THE NULL
                # POINTER CONSTANT IS THE LITERAL 0 — `envp = NULL`
                # (`((void *)0)`, arch/x86/kernel/fpu/signal.c:282) writes
                # 0 at EVERY width, so the recorded constant cannot lie
                # the way a NARROWING cast does (the run above: the
                # ty-cast pair stays refused — casts whose operand is not
                # a conv-free zero keep the W20b refusal UNMOVED).
                if self._w20c_nullconst(n):
                    return False
                return True
            if dataclasses.is_dataclass(n) and not isinstance(n, type):
                for fl in dataclasses.fields(n):
                    v = getattr(n, fl.name)
                    if isinstance(v, (list, tuple)):
                        if any(conv(x) for x in v
                               if dataclasses.is_dataclass(x)
                               and not isinstance(x, type)):
                            return True
                    elif dataclasses.is_dataclass(v) \
                            and not isinstance(v, type) and conv(v):
                        return True
            return False
        if conv(node):
            return None
        return self._asm_const(node)

    def _ends_unconditional(self, s) -> bool:
        """CL-6 predicate (emission-decoupled, so no stale state): does
        this statement, AS THE FOLD WILL RUN IT, end with an unconditional
        transfer? `return`/`goto` syntactically; a FOLDED `if` (the same
        `_asm_const` + `_fold_ok` entry the shipped dead-branch fold uses
        — no second oracle) answers through its surviving arm; everything
        else answers False (the shipped fallthrough rides). A Compound
        answers through its LAST statement only — conservative, named."""
        if isinstance(s, (ast.Return, ast.Goto)):
            return True
        if isinstance(s, (ast.Case, ast.CaseRange, ast.Default)):
            # M6o D-C2 (MC 13713): the unbraced `case X: stmt;` shape
            # hangs the arm INSIDE the marker node (the parser wraps only
            # the first statement — `_arm_terminates` walks the very same
            # shape from the other side). The marker emits its chain
            # label and then its arm; the arm’s unconditionality IS the
            # statement’s (mesh: `case WLAN_CATEGORY_MESH_ACTION: if
            # (!ieee80211_vif_is_mesh(…)) break; …` in net/mac80211/
            # rx.c:173673, iface.c:1485/1506). The tail after the marker
            # is dead by CL-6 exactly as after a bare statement — and
            # the CL-7 refusal rides UNMOVED: `_tail_reachable` keeps any
            # tail holding a later MARKER, and the M6o dead-run prefix
            # (`_dead_run_to_marker`) only ever drops the surface-free
            # run BEFORE the next marker (measured twin: mesh_work/
            # mesh_action_is_path_sel relocations die; the chain’s `je`
            # survives — c2/c4 legs).
            return s.stmt is not None and self._ends_unconditional(s.stmt)
        # M6o D-C (MC 13713): THE BREAK/CONTINUE TAIL LAW — CL-6's tail
        # law counted return/goto; in a loop/switch the `break` leaves
        # the sequence with the SAME unconditionality (it jumps to the
        # shipped end label — measured here in `_stmt`: jmp
        # self.loops[-1][0]), and the kernel's guard idiom is exactly
        # this shape: `if (!ieee80211_vif_is_mesh(&sdata->vif)) break;`
        # with the closed stub folded to 0 (net/mac80211/{rx,iface}.c)
        # and the trace_assign_type IF_ASSIGN chain (kernel/trace/
        # trace.h) — the matched arm's `break` leaves the do-while, the
        # tail (`mesh_action_is_path_sel(…)`, `__ftrace_bad_type();`)
        # is dead, and the gcc twin emits NOTHING for it (own-hands
        # twins). blcc at base folded the guard (the stub/compatible_p
        # answers ALREADY land) and then EMITTED THE TAIL: the wall was
        # this predicate, not the fold. Context guards mirror the
        # shipped emission (`break` outside a loop/switch and
        # `continue` outside a loop are the §4 LOUD errors — the
        # predicate answers False for them, the emission's LOUD
        # speaks). The rest of the CL-6 law rides UNMOVED: a tail
        # holding a Label, `&&label`, or a later case MARKER stays
        # UNMOVED (`_tail_reachable`, CL-7).
        if isinstance(s, ast.Break):
            return bool(self.loops)
        if isinstance(s, ast.Continue):
            return bool(self.loops) and self.loops[-1][1] is not None
        if isinstance(s, ast.Compound):
            return bool(s.body) and self._ends_unconditional(s.body[-1])
        if isinstance(s, ast.If):
            k = self._asm_const(s.cond)
            if k is None or not _fold_ok(s, k, getattr(self, "_fn_lref", None)):
                return False
            arm = s.then if k != 0 else s.orelse
            return arm is not None and self._ends_unconditional(arm)
        return False

    def _stmt(self, n: ast.Node) -> None:
        if isinstance(n, ast.Compound):
            saved = dict(self.fn.locals)
            mark = {}                      # W-Q: enum names registered in
            self._enum_marks.append(mark)  # this block (restore on exit)
            self._stmt_seq(n.body)
            self._enum_marks.pop()
            for nm, old in mark.items():   # RESTORE (q10b: constants are
                if old is None:            # block-scoped, gcc rc1 outside)
                    del self.enums[nm]
                else:
                    self.enums[nm] = old
            self.fn.locals = saved
        elif isinstance(n, ast.ExprStmt):
            if (isinstance(n.expr, ast.Call)
                    and isinstance(n.expr.callee, ast.Ident)
                    and n.expr.callee.name in self._inl_map):
                # M4 W-P (MC 12705): the covered call site — body spliced
                # here by the SAME emitter; `_stage_call`+call is REPLACED.
                # M4 W20c D-A2 (MC 12404.2.232 / card 13272): a call in
                # STATEMENT position has its value discarded BY POSITION,
                # so the W20c door answers HERE too — this is the home of
                # `register_sysctl_table(tty_root_table);`, whose copy-in
                # `leaq tty_root_table(%rip)` was the ONLY text naming the
                # tty table chain (the twin's tty_ldisc.s carries no
                # sysctl/`tty_table` reference at all).
                if not self._w20c_discard_call(n.expr.callee.name, n.expr):
                    self._splice_call(n.expr)
                return
            if isinstance(n.expr, ast.StmtExpr) and n.expr.value is None:
                # §2.4(c): a void `({…;})` is legal in STATEMENT position.
                self._se_run(n.expr, False)
            elif n.expr is not None:
                # M4 W-V COMMIT-V: the statement DROPS the value — the
                # discard context opens here and at the comma LHS, and
                # NOWHERE else (risk seam 3: e20-e22 stay out).
                self._discarding = True
                self._emit_expr(n.expr)
        elif isinstance(n, ast.If):
            # M4 WHG-B COMMIT-1 (MC 12765): THE DEAD-BRANCH FOLD — a control
            # that folds at the ONE fold-entry law (`_asm_const`, the SAME
            # home the W-O constant-switch dispatch ships on, LEDGER W-O
            # COMMIT-2) keeps the TAKEN arm on the shipped emitter and
            # DISCARDS the other arm ENTIRELY: no test, no body, no symbol
            # reference. Measured gcc -Os REC posture, fold-law table rows
            # f01-f04/f09-f12/f15-f19 (.tmp/evidence/whgb-sims.md §DoD-3):
            # a dead call, write, volatile read, extern-address and
            # compiletime_assert name all emit NOTHING, so the reference
            # vanishes WITH the branch — the 385-name compiletime_assert and
            # 4-name fortify link-blocking classes ride out with it. NO
            # second fold entry: the sizeof-chain, enum, `&&/||` and folded-
            # `?:` spellings all answer at this one entry, and the parse-side
            # §2.11 `__builtin_constant_p` table already lands its 0/1 here.
            # CONSERVATIVE fallbacks (NAMED, the shipped posture rides — the
            # W-O `_SwitchFallback`/bare-decl family mirrored): see `_fold_ok`.
            k = self._asm_const(n.cond)
            if k is not None and _fold_ok(n, k, getattr(self, "_fn_lref", None)):
                keep = n.then if k != 0 else n.orelse
                if keep is not None:
                    self._stmt(keep)
                return
            l_else, l_end = self._label("else"), self._label("endif")
            self._emit_expr(n.cond)
            self._truth(n.cond)
            self._e("je {}".format(l_else))
            self._stmt(n.then)
            self._e("jmp {}".format(l_end))
            self.fn.lines.append("{}:".format(l_else))
            if n.orelse is not None:
                self._stmt(n.orelse)
            self.fn.lines.append("{}:".format(l_end))
        elif isinstance(n, ast.While):
            # M4 WHG-B COMMIT-1: `while (0) body` — gcc emits NOTHING (row
            # f17). ONLY the FALSE-folded control folds; a TRUE one is an
            # infinite loop, and a `do … while (0)` body runs ONCE — neither
            # is reachable here (named limit, pinned).
            k = self._asm_const(n.cond)
            if k is not None and k == 0 and not _fold_unsafe(n.body, getattr(self, "_fn_lref", None)):
                return
            l_top, l_end = self._label("while"), self._label("endwhile")
            self.fn.lines.append("{}:".format(l_top))
            self._emit_expr(n.cond)
            self._truth(n.cond)
            self._e("je {}".format(l_end))
            self.loops.append((l_end, l_top))
            self._stmt(n.body)
            self.loops.pop()
            self._e("jmp {}".format(l_top))
            self.fn.lines.append("{}:".format(l_end))
        elif isinstance(n, ast.DoWhile):
            l_top, l_cond = self._label("do"), self._label("docond")
            l_end = self._label("enddo")
            self.fn.lines.append("{}:".format(l_top))
            self.loops.append((l_end, l_cond))
            self._stmt(n.body)
            self.loops.pop()
            self.fn.lines.append("{}:".format(l_cond))
            self._emit_expr(n.cond)
            self._truth(n.cond)
            self._e("jne {}".format(l_top))
            self.fn.lines.append("{}:".format(l_end))
        elif isinstance(n, ast.For):
            # M4 WHG-B COMMIT-1: `for (; 0;) body` with NO init clause —
            # gcc emits NOTHING (row f18). An init/step clause carries
            # side effects, so the shipped emitter keeps it (conservative,
            # named): the fold never eats a loop's own evaluation.
            if n.init is None and n.cond is not None:
                k = self._asm_const(n.cond)
                if k is not None and k == 0 and not _fold_unsafe(n.body, getattr(self, "_fn_lref", None)):
                    return
            self._stmt_for(n)
        elif isinstance(n, ast.Return):
            if self._sret is not None:
                # M4 W-M (MC 12670): THE RETURN DOOR — one place, the
                # measured size class. Source-address law (W-H): the
                # value expression answers with its ADDRESS, the door
                # moves bytes per class: ≤8 → %rax; 9-16 → %rax (bytes
                # 0..7) + %rdx (8..15); >16 → block copy onto the
                # hidden pointer, %rax = that pointer (the measured
                # `movq %rdi,%rax` tail — callers may read it).
                if n.value is None:
                    self._err(n, "return with no value in a "
                              "struct-returning function (§4)", "return")
                self._emit_addr(n.value)
                sz = self._sret_sz
                if sz <= 8:
                    self._e("movq (%rax), %rax")
                elif sz <= 16:
                    self._e("movq (%rax), %rcx")
                    self._e("movq 8(%rax), %rdx")
                    self._e("movq %rcx, %rax")
                else:
                    self._e("movq %rax, %rsi")
                    self._e("movq {}(%rbp), %rdi".format(self._hidden))
                    self._copy_block(sz, n)
                    self._e("movq {}(%rbp), %rax".format(self._hidden))
                # the ONE jmp to the epilogue is the shared Return tail
                # below — the door only computes the result.
            elif n.value is not None:
                self._fp_guard(self._ty(n.value), self._fn_ret, n)
                self._emit_expr(n.value)
                self._convert(self._fn_ret)   # §2.2: result wraps to fn type
            else:
                self._e("movq $0, %rax")
            self._e("jmp {}".format(self.fn.epilogue))
        elif isinstance(n, ast.Break):
            if not self.loops:
                self._err(n, "'break' outside a loop or switch (§4)", "break")
            self._e("jmp {}".format(self.loops[-1][0]))
        elif isinstance(n, ast.Continue):
            if not self.loops or self.loops[-1][1] is None:
                self._err(n, "'continue' outside a loop (§4)", "continue")
            self._e("jmp {}".format(self.loops[-1][1]))
        elif isinstance(n, ast.Switch):
            self._stmt_switch(n)
        elif isinstance(n, (ast.Case, ast.Default, ast.CaseRange)):
            self.fn.lines.append("{}:".format(self._case_lbl[id(n)]))
            if n.stmt is not None:
                self._stmt(n.stmt)
        elif isinstance(n, ast.Label):
            # §2A M2-C3: the M2-C1 name, emitted at column 0 at the first
            # byte of its labeled statement, exactly once.
            self._w20d_join(n.name)      # M4 W20d D-E1 entry-edge join
            self._w20d_bw_forget(n.name)  # M4 W21c {FIX-7}: back-edge head
            self.fn.lines.append("{}:".format(self._label_ref(n, n.name)))
            self._stmt(n.stmt)
        elif isinstance(n, ast.Goto):
            self._w20d_snapshot(n.name)  # M4 W20d D-E1: forward edge
            self._e("jmp {}".format(self._label_ref(n, n.name)))
        elif isinstance(n, ast.ComputedGoto):
            # M4 W16 (row 4c CLOSED): the value lands in %rax through the
            # ONE shipped expression emitter (the table load is the
            # shipped .quad-addressed pointer read); the indirect jump is
            # the SAME `*%reg` posture the shipped fn-ptr call already
            # uses (`call *%r10`). NO label-name resolution — the target
            # is a VALUE; an undefined/void target is the expression
            # layer's own LOUD.
            self._emit_expr(n.target)
            self._e("jmp *%rax")
        elif isinstance(n, ast.LabelDecl):
            pass                     # §1 row 4d: names only, no emission
        elif isinstance(n, ast.VarDecl):
            self._stmt_vardecl(n)
        elif isinstance(n, ast.AsmStmt):
            # M4 W20d D-E2 positional kill: a
            # statement-level asm could write the
            # guard's reads; the fact dies where it
            # runs (a GUARD callee's own asm passed
            # the `_w20d_guard_ok` bar inside the
            # walk — this is emission, not walking).
            self._w20d_facts = None
            self._stmt_asm(n)           # M3 §3: the whole inline-asm law
        elif isinstance(n, ast.EnumDecl):
            # M4 W-Q (MC 12712): a block-scope enum REGISTERS its
            # constants (parse had them scope-correct already; this is
            # codegen's own flat fold table) and the enclosing Compound
            # RESTORES them on scope exit — measured law q10/q10b (gcc
            # rc1 for a block constant used outside). Registration
            # order = emission order, so the value an expression sees is
            # the innermost declaration in effect (q05 twin for enums).
            mark = self._enum_marks[-1] if self._enum_marks else None
            for name, value in n.constants:
                if mark is not None and name not in mark:
                    mark[name] = self.enums.get(name)
                self.enums[name] = value
        elif isinstance(n, ast.StructDecl):
            # M4 W-Q (MC 12712): THE §4 WALL LIFTS. A block-scope struct/
            # union DEFINITION is a layout fact, not text: register it
            # and emit nothing. The layout table is keyed by TYPE
            # IDENTITY (minted `name#blk@file:line#n` for block tags —
            # parser._tag_define), so ONE tag name can carry TWO live
            # layouts in one TU (b01/b13/b15 corruption guards) and no
            # outer layout is ever overwritten. The completion/
            # redefinition law already fired at the parse seam.
            if n.members is not None:
                if self.structs.get(n.tag) is n.members:
                    pass             # SAME node re-emitted (a W-P splice
                    # re-runs the callee body per site — the identical
                    # layout fact, not a redefinition)
                elif self.structs.get(n.tag) is not None:
                    self._err(n, "redefinition of struct '{}'".format(n.tag),
                              n.tag)
                self.structs[n.tag] = n.members
                if n.attrs:
                    reg = getattr(self, "struct_tag_attrs", None)
                    if reg is None:
                        reg = self.struct_tag_attrs = {}
                    reg[n.tag] = n.attrs
            elif n.tag not in self.structs:
                self.structs[n.tag] = None
        elif isinstance(n, ast.TypedefDecl):
            pass                     # M4 W-Q (MC 12712): a block typedef
            # names a TYPE only — parse landed it in the scope stack
            # (restore on pop), codegen emits nothing (file scope always
            # ignored this node in _collect; tip LOUDed the BLOCK arm
            # as the pre-existing "cannot emit statement" — q11).
        elif isinstance(n, ast.FuncDecl):
            # M4 W-H (MC 12645): a block-scope function DECLARATION
            # registers the CALL SIGNATURE and emits nothing — the
            # parse pass already landed the name in scope; a
            # declaration defines no body. This is the kernel's `do {
            # extern void __compiletime_assert_NN(void)
            # __attribute__((__error__("..."))); ... } while (0)` in
            # EVERY __cmp/max signedness check (measured at tip:
            # `cannot emit statement` — the false-LOUD the 406-stream
            # jiffies class died on second; the call-site lookup rides
            # the same self.sigs the file-scope prototypes fill, ONE
            # mechanism). A block-scope DEFINITION never reaches _stmt:
            # the parse arm rejects it above.
            self.sigs[n.name] = (n.params, n.ret_type, n.variadic)
        else:
            self._err(n, "cannot emit statement", self._what(n))

    def _stmt_for(self, n: ast.For) -> None:
        saved = dict(self.fn.locals)
        if isinstance(n.init, ast.VarDecl):
            self._stmt_vardecl(n.init)
        elif isinstance(n.init, ast.ExprStmt) and n.init.expr is not None:
            # M4 W11 COMMIT-1c (MC 12404.2.195): for-INIT and for-STEP are
            # expression STATEMENTS by grammar — their values are dropped
            # unconditionally (§6.8.5.3: "the expression is evaluated… for
            # its side effects"), so the discard view arms here exactly as
            # at the statement dispatch. This is the level lib/iov_iter's
            # `for_each_bvec` step needs: the inlined `bvec_iter_advance`
            # clone ends in a `__builtin_choose_expr` ternary with VOID
            # arms, at the step slot (:619:1428, the NAMED volume-1 §1c
            # over-refusal). The loop CONDITIONS (n.cond) and switch
            # control are value-USED — they stay un-armed, and a void
            # control keeps the §1c wall at both ends.
            self._discarding = True
            self._emit_expr(n.init.expr)
        l_top, l_step, l_end = (self._label("for"), self._label("fostep"),
                                self._label("endfor"))
        self.fn.lines.append("{}:".format(l_top))
        if n.cond is not None:
            self._emit_expr(n.cond)
            self._truth(n.cond)
            self._e("je {}".format(l_end))
        self.loops.append((l_end, l_step))
        self._stmt(n.body)
        self.loops.pop()
        self.fn.lines.append("{}:".format(l_step))
        if n.step is not None:
            self._discarding = True     # W11 COMMIT-1c: step value dies
            self._emit_expr(n.step)     # by grammar (see _stmt_for init)
        self._e("jmp {}".format(l_top))
        self.fn.lines.append("{}:".format(l_end))
        self.fn.locals = saved

    def _stmt_vardecl(self, vd: ast.VarDecl) -> None:
        if vd.asm_bind is not None:
            self._asm_local_bind(vd)    # M3 §3.10: shadow-slot bind model
            return
        if vd.is_static:
            # §1c AMENDMENT v4.2 (MC 12486): a function-scope `static`
            # local gets NO frame slot and NO runtime initialization —
            # the data layer (§4 _const/_bytes_of, same constant law as
            # file scope, LOUD below anything else) carries it as a
            # LOCAL-binding `name.N` object; the name resolves %rip-
            # relative and shadows the same-name global (both gcc laws,
            # w4/w5/w10 measured).
            ty = self._sized_array_decl(self._untype(vd.type), vd.init, vd)
            sym = "{}.{}".format(vd.name, self._static_n)
            self._static_n += 1
            self.fn.statics[vd.name] = (sym, ty, vd.init, vd.type)
            grp = id(self.fn)
            self._static_group_of[sym] = grp
            self._static_sibs.setdefault(grp, {})[vd.name] = sym
            self._static_sib_ty.setdefault(grp, {})[vd.name] = ty
            # M4 W19 CL-1 (MC 13216): the rebuild RIDE-S the declarator's
            # attrs — a block-scope `static T x __section(".init.data")`
            # (kernel __quirk/int3_exception_nb/__warned-once shapes) is
            # PLACEMENT LAW at every scope; dropping them stranded the
            # object in .data/.bss against .init.* references (modpost
            # DATA_TO_ANY_INIT; the gcc twin keeps the named section).
            self.static_objs.append(ast.VarDecl(vd.file, vd.line, vd.col,
                                                sym, ty, vd.init, True,
                                                attrs=vd.attrs,
                                                asm_bind=vd.asm_bind))
            return
        # §4: a local `T a[]` gets its size FROM ITS INITIALIZER here — slot,
        # locals entry, sizeof and decay all see the sized type downstream
        # (the node is frozen, so the sized type travels in the local ty).
        ty = self._sized_array_decl(self._untype(vd.type), vd.init, vd)
        # M4 W2.5 (MC 12557): an auto `aligned(N)` local (N ≤ 16 — the
        # parser LOUDs above 16, gcc-realigned frames being the named
        # LOUD-DIV twin) RAISES the slot: the frame base is 16-ABI at
        # every call (§6), so rounding the running frame to N lands the
        # address on N (measured run-pair: &x % 16 == 0).
        for _nm, _a in getattr(vd, "attrs", ()):
            if _nm == "aligned":
                al = 16 if _a is None else self._fold_ice(_a, vd)
                if al and al > 8:
                    r8 = _roundup8(max(self._size(ty, vd), 8))
                    self.fn.frame = ((_roundup8(self.fn.frame) + al - 1)
                                     // al) * al - r8
        off = self._slot(ty, vd)
        # bind the ORIGINAL type: _ex_ident needs sized-arrayness to decay to
        # leaq; pointer behaviour everywhere else comes from _decay in _ty.
        # M4 W-AB COMMIT-0 (MC 12783): slot 2 carries the RAW declared
        # type (qualifiers INTACT) for the const-store door.
        self.fn.locals[vd.name] = (off, ty, vd.type)
        if vd.init is None:
            return
        if isinstance(vd.init, ast.InitList):
            self._init_local(off, ty, vd.init, vd)
            return
        if isinstance(vd.init, ast.StrLit) and isinstance(ty, ast.ArrayType):
            raw = vd.init.value.encode("utf-8", "surrogateescape") + b"\0"
            n = 0 if ty.size is None else self._arrlen(ty, vd)
            if len(raw) > n:
                self._err(vd.init, "string initializer longer than char[{}] (§4)"
                          .format(n), "initializer")
            for i, b in enumerate(raw):
                self._e("movq ${}, %rax".format(b))
                self._e("movb %al, {}(%rbp)".format(off + i))
            return
        if isinstance(ty, ast.ArrayType):
            self._err(vd, "array initializer must be a brace list or string "
                      "literal (§4)", self._what(vd.init))
        if isinstance(ty, ast.StructType):
            # M4 W-H COMMIT-2 (MC 12645): copy INIT `struct S w = gs;`
            # is the SAME measured block copy as `w = gs;` — the tip's
            # 8-byte case worked by ACCIDENT (one movq through _store)
            # and 12 bytes died `cannot load a 12-byte value (§4)`;
            # both shapes are gone, ONE mechanism with the assignment
            # (source-ADDRESS law in, shipped size law through the
            # slot). The data layer never reaches this arm for
            # file-scope/static objects: a non-constant static
            # initializer is LOUD there FIRST (the constant law; a
            # `static struct S w = gs;` is gcc rc1 too, measured).
            self._emit_addr(vd.init)
            t = self._t()
            self._e("movq %rax, {}".format(t))
            self._e("leaq {}(%rbp), %rax".format(off))
            self._e("movq %rax, %rdi")
            self._e("movq {}, %rsi".format(t))
            self._copy_block(self._size(ty, vd), vd)
            self._unt()
            return
        self._fp_guard(self._ty(vd.init), ty, vd)
        if is_i128(self._decay(ty)):
            # W-B value law: the initializer rides the PAIR law (a scalar
            # WIDENS through the measured sext/zext pair; a 128 source is
            # already an address) — the raw 64-bit emit must never reach
            # _store's pair copy, whose source register is an ADDRESS.
            k = self._i128_value(vd.init)
            base = "{}(%rbp)".format(off)
            self._e("movq %rax, %rcx")
            self._e("movq (%rcx), %rdx")
            self._e("movq %rdx, {}".format(base))
            self._e("movq 8(%rcx), %rdx")
            self._e("movq %rdx, {}".format(mem8(base)))
            self._unt(k)
            return
        self._emit_expr(vd.init)
        self._store(self._decay(ty), "{}(%rbp)".format(off), at=vd)

    def _init_local(self, off: int, ty: ast.Node, init: ast.InitList, at) -> None:
        if isinstance(ty, ast.ArrayType):
            # ONE brace-elision walk for both writers: the plan is the same
            # §6.7.9 stream blcc.data emits global bytes from (DA-c3 P0-2);
            # here each leaf becomes a frame store, each 'zero' run a memset.
            plan, used = self._fill_plan(ty, init.items, at)
            cap_note = (self._arrlen(ty, at) if ty.size is not None
                        else len(init.items))
            if isinstance(ty.inner, ast.ArrayType) and init.items and \
                    not all(self._whole_elem(ty.inner, it) for it in init.items):
                cap_note = cap_note * self._leaf_cap(ty.inner, at)
            if used < len(init.items):
                self._err(at, "too many initializers for {} elements (§4)"
                          .format(cap_note), "initializer")
            for mode, o, a, b in plan:
                if mode == "zero":
                    self._zero_local(off + o, a)
                else:
                    self._init_item(off + o, a, b, at)
        elif isinstance(ty, ast.StructType):
            slots = self._struct_layout(ty, at)[2]
            if len(init.items) > len(slots):
                self._err(at, "too many struct initializers (§4)", "initializer")
            placed = 0
            if ty.is_union:
                # union slots OVERLAP (all at 0): the sequential gap walk
                # below cannot express "rest of the storage is zero" —
                # zero-first, then apply only the designated member
                # (§1 row 10; the T+9 legs pin gcc's byte picture).
                self._zero_local(off, self._size(ty, at))
                for i, (sname, sty, mo, ssz, bfx) in enumerate(slots):
                    if i < len(init.items) and \
                            not isinstance(init.items[i], ast.ZeroFill):
                        if bfx is not None:
                            # M4 W-W COMMIT-1 (MC 12753) local UNION
                            # twin: the union init touches ONLY the
                            # designated member; the value lands at bit 0
                            # of the zeroed extent, masked to w bits
                            # (measured copy law, row l11). KEEP-laws
                            # unchanged:
                            if bfx == ("fam",):
                                self._err(at, "a flexible array member "
                                          "initializer is not in the "
                                          "subset (§5 — §1 row 13)", "{")
                            if self._attr_packed(ty):
                                self._err(at, "packed bitfield member "
                                          "initializer is not in the "
                                          "subset (W-F unit-window law "
                                          "stays LOUD)", "packed")
                            if bfx[3] not in self._BF_UNS:
                                self._err(at, "bitfield unit type '{}' "
                                          "has no extraction model (§1 "
                                          "row 12 LOUD twin)".format(
                                              bfx[3]), "bitfield")
                            self._init_bf_local(off, bfx,
                                                init.items[i], at)
                            continue
                        self._init_item(off + mo, sty, init.items[i], at)
                return
            supplied_bf = [
                (i, s[4]) for i, s in enumerate(slots)
                if i < len(init.items)
                and not isinstance(init.items[i], ast.ZeroFill)
                and s[4] is not None and s[4] != ("fam",)]
            if supplied_bf:
                # M4 W-W COMMIT-1 (MC 12753): a SUPPLIED bitfield slot is
                # LEGAL (law W). Copy law = the shipped `_bf_store`
                # (M2 W-C / M4 W2), measured at the sims' 18-row table:
                # _Bool NORMALIZES to 0/1 first, the value truncates to
                # its LOW w BITS (mod 2^w — signedness does NOT change
                # the stored bits), neighbours keep their bits (RMW).
                # gcc's excess-width posture is a WARNING over a
                # truncated object (the -Woverflow row); blcc matches the
                # OBJECT — warning parity is not claimed (sims §7-4).
                # KEEP-laws first, sentences unchanged:
                for i, s in enumerate(slots):
                    if i < len(init.items) and \
                            not isinstance(init.items[i], ast.ZeroFill) \
                            and s[4] == ("fam",):
                        self._err(at, "a flexible array member initializer "
                                  "is not in the subset (§5 — §1 row 13)",
                                  "{")
                # M4 W-AH COMMIT-WFW (MC 12404.2.150): the LOCAL packed
                # STRUCT LOUD opens too — the shipped `_init_bf_local`/
                # `_bf_store` copy law lands the value (sims card 12838:
                # the local path measured byte-correct; the volatile-
                # sourced probe defeats the const-fold and PAIRS). The
                # codegen UNION twin at the same home stays LOUD —
                # NAMED honest refusal, volume 0 in this corpus.
                for _, d in supplied_bf:
                    if d[3] not in self._BF_UNS:
                        self._err(at, "bitfield unit type '{}' has no "
                                  "extraction model (§1 row 12 LOUD "
                                  "twin)".format(d[3]), "bitfield")
                # gcc §6.7.9: unsupplied members are ZERO — zero the
                # whole object first, then land every supplied member in
                # initializer order (designators already resolved;
                # repeats are LAST-WINS by walk order, row l18).
                self._zero_local(off, self._size(ty, at))
                for i, (sname, sty, mo, ssz, bfx) in enumerate(slots):
                    if not (i < len(init.items)
                            and not isinstance(init.items[i],
                                               ast.ZeroFill)):
                        continue
                    if bfx is not None:
                        self._init_bf_local(off, bfx, init.items[i], at)
                    else:
                        self._init_item(off + mo, sty, init.items[i], at)
                return
            for i, (sname, sty, mo, ssz, bfx) in enumerate(slots):
                if placed < mo:
                    self._zero_local(off + placed, mo - placed)
                has = (i < len(init.items)
                       and not isinstance(init.items[i], ast.ZeroFill))
                if has:
                    self._init_item(off + mo, sty, init.items[i], at)
                else:
                    self._zero_local(off + mo, ssz)
                placed = mo + ssz
        else:
            # M4 W-AC (MC 12404.2.133): the LOCAL brace-scalar door — the
            # SAME collapse law as the DATA door, ONE home
            # (`DataEmitter._scalar_brace`); what is still an InitList
            # (empty `{ }`, designated `{ .x = 0 }`) keeps the shipped
            # §4 LOUD; the value then rides the shipped `_init_item`
            # path (bs01-05/bs08/bs12/bs13/bs15 pin this door).
            init = self._scalar_brace(init)
            if isinstance(init, ast.InitList):
                self._err(at, "brace initializer for a scalar local (§4)",
                          "{")
            self._init_item(off, ty, init, at)

    def _zero_local(self, off: int, nbytes: int) -> None:
        """Zero a frame span: partial initializers must leave ZERO in the
        untouched slots (C §6.7.9), never stale frame garbage. rep stosb so
        the emission stays constant-size however large the tail is."""
        if nbytes <= 0:
            return
        self._e("movq ${}, %rcx".format(nbytes))
        self._e("leaq {}(%rbp), %rdi".format(off))
        self._e("xorl %eax, %eax")
        self._e("cld")
        self._e("rep stosb")

    def _init_bf_local(self, off: int, d, item, at) -> None:
        """M4 W-W COMMIT-1 (MC 12753): land a supplied bitfield
        INITIALIZER value into a local. Copy law measured and already
        shipped for plain assignment (`_bf_store`): _Bool NORMALIZES to
        0/1 first (M4 W2), the value truncates to the low w bits
        (mod 2^w — THE seam: truncation AT STORE, never at read), rides
        `bit` inside the unit, and the read-modify-write keeps the
        neighbours. The unit is already zero here (the caller's
        zero-first), so the RMW keeps zeros."""
        boff, bit, w, un = d
        unit_bt = ast.BuiltinType(at.file, at.line, at.col, un)
        uns_bt = ast.BuiltinType(at.file, at.line, at.col,
                                 self._BF_UNS[un])
        self._fp_guard(self._ty(item), unit_bt, at)
        self._emit_expr(item)                     # rax = the value
        if un == "_Bool":
            self._convert(unit_bt, at)            # measured 0/1 law
        left = 64 - w
        if left:
            self._e("shlq ${}, %rax".format(left))
            self._e("shrq ${}, %rax".format(left))   # low w bits, zero
        if bit:
            self._e("shlq ${}, %rax".format(bit))
        self._e("movq %rax, %rcx")
        self._load(uns_bt, "{}(%rbp)".format(off + boff), at=at)
        keep = ~(((1 << w) - 1) << bit) & 0xFFFFFFFFFFFFFFFF
        if keep >= 1 << 63:
            keep -= 1 << 64
        if -2 ** 31 <= keep < 2 ** 31:
            self._e("andq ${}, %rax".format(keep))
        else:
            self._e("movabsq ${}, %rsi".format(keep))
            self._e("andq %rsi, %rax")
        self._e("orq %rcx, %rax")
        self._store(uns_bt, "{}(%rbp)".format(off + boff), at=at)

    def _init_item(self, off: int, ty: ast.Node, item, at) -> None:
        if isinstance(item, ast.ZeroFill):
            return          # normalization padding: the span is already zero
        if isinstance(item, ast.InitList):
            self._init_local(off, ty, item, at)
            return
        if isinstance(item, ast.StrLit) and isinstance(ty, ast.ArrayType):
            raw = item.value.encode("utf-8", "surrogateescape") + b"\0"
            n = 0 if ty.size is None else self._arrlen(ty, at)
            if len(raw) > n:
                self._err(item, "string initializer longer than char[{}] (§4)"
                          .format(n), "initializer")
            for i, byte in enumerate(raw):
                self._e("movq ${}, %rax".format(byte))
                self._e("movb %al, {}(%rbp)".format(off + i))
            return
        if isinstance(ty, ast.StructType) and self._size(ty, at) > 8:
            # M4 W12 {LOAD-16} (MC 12404 / card 13052): the aggregate INIT
            # element of the widths the §4 LOAD TABLE CANNOT ANSWER (sz>8 —
            # the table's rows end at 8 bytes) rides the SHIPPED assign-copy
            # family (`_assign_copy`, W-H COMMIT-2 MC 12645): the source is
            # an ADDRESS (`_emit_addr`: ident/member/deref/index/
            # compound-literal; a struct-call return rides the shipped W-M
            # call-temp), the destination is the slot, and the bytes move
            # through the ONE block-copy home `_copy_block` (chunked GPR
            # ≤ 16, `rep movsb` beyond, ZERO libcalls — the width law is
            # ITS, no table forked here). The old posture evaluated the
            # element as a VALUE, so
            # `struct frag_v6_compare_key key = { .saddr = hdr->saddr, … }`
            # (net/ipv6/reassembly.c:88:16, the W11-NAMED W12 wall) died
            # `cannot load a 16-byte value (§4)`. THE GATE IS THE WALL:
            # sz ≤ 8 keeps the SHIPPED value-door path UNMOVED — every
            # object that compiled at base compiles BYTE-IDENTICAL
            # (the zero-engine blast law, brief law "prior entries
            # drift=0"; the first-try gate sz>0 was measured moving 5
            # accepted objects — drivers_input_input/drivers_tty_vt_keyboard/
            # fs_kernfs_dir/fs_sysfs_file/fs_sysfs_group — NAMED, tightened
            # to the dead widths before ship).
            self._emit_addr(item)
            self._e("leaq {}(%rbp), %rdi".format(off))
            self._e("movq %rax, %rsi")
            self._copy_block(self._size(ty, at), at)
            return
        self._emit_expr(item)
        self._store(ty, "{}(%rbp)".format(off), at=at)

    # -- switch: compare chain (§4) ------------------------------------------------------------

    def _stmt_switch(self, sw: ast.Switch) -> None:
        l_end = self._label("swend")
        order: List[Tuple[ast.Node, str]] = []
        default: List[str] = []
        self._collect_cases(list(sw.body), order, default)
        outer_continue = self.loops[-1][1] if self.loops else None
        self.loops.append((l_end, outer_continue))
        if is_i128(self._decay(self._ty(sw.control))):
            # LOUD twin (measured gcc rc 0): a 128-bit switch control
            # needs pair compares against the case chain; the §5 switch
            # universe compares 64-bit tags. Corpus volume 0.
            self._err(sw.control, "a 128-bit 'switch' control value is not "
                      "in the subset (§5)", "switch")
        # M4 W-O COMMIT-2 (MC 12690) — CONSTANT-SWITCH DISPATCH (R4: the
        # cmpxchg width family, the 18-stream as-die census
        # .tmp/m4-wo/out/rc3-census.json). A control that FOLDS at the
        # fold-entry law (`switch (sizeof(*p))` — the kernel's
        # __always_inline helpers; gcc folds and emits the MATCHING ARM
        # ONLY, measured even at -O0: probes sw1/r4b at REC) with plain
        # arms skips the pure folded control evaluation and every
        # EARLIER arm; C fall-through from the match keeps every LATER
        # arm (cascade). The dead arms' texts (`cmpxchgb %edx` on a
        # 4-byte object — `%edx' not allowed with cmpxchgb'`, the exact
        # 16-stream as-death) never reach `as`, exactly as in gcc's .s.
        # CONSERVATIVE fallbacks (NAMED, chain emission unchanged):
        # markers nested under if/loop bodies (reachable only through a
        # skipped test — volume 0), and a BARE (unbraced) VarDecl in a
        # SKIPPED arm (the name stays in function scope for the live
        # region). Non-folding control: the shipped chain, byte-identical
        # (runtime leg pinned both directions).
        konst = self._asm_const(sw.control)
        if konst is not None:
            marks = []
            try:
                self._switch_marks(list(sw.body), marks)
            except _SwitchFallback:
                marks = None
            if marks is not None:
                sel = None
                for i, (kind, node) in enumerate(marks):
                    if (kind == "case" and node.value == konst) or \
                            (kind == "range" and node.lo <= konst
                             <= node.hi):
                        sel = i
                        break
                if sel is None:
                    sel = next((i for i, (kind, nd) in enumerate(marks)
                                if kind == "def"), None)
                if not self._switch_bare_decl(marks, sel):
                    self._switch_const(list(sw.body), marks, sel, l_end)
                    self.loops.pop()
                    self.fn.lines.append("{}:".format(l_end))
                    return
        self._emit_expr(sw.control)
        for node, lab in order:
            if isinstance(node, ast.CaseRange):
                # §1 row 4b: `case lo ... hi:` — INCLUSIVE range, both-sided
                # signed compare (values that fell here matched no earlier
                # arm; the chain order is source order = C semantics for
                # the (disjoint) sets gcc accepts — overlaps are a parse
                # error, §2.5).
                skip = self._label("rgskip")
                for bound, cc in ((node.lo, "jl"), (node.hi, "jle")):
                    if -2 ** 31 <= bound < 2 ** 31:
                        self._e("cmpq ${}, %rax".format(bound))
                    else:
                        self._e("movabsq ${}, %rcx".format(bound))
                        self._e("cmpq %rcx, %rax")
                    self._e("{} {}".format(cc, skip if cc == "jl" else lab))
                self.fn.lines.append("{}:".format(skip))
                continue
            v = node.value
            if -2 ** 31 <= v < 2 ** 31:
                self._e("cmpq ${}, %rax".format(v))
            else:
                self._e("movabsq ${}, %rcx".format(v))
                self._e("cmpq %rcx, %rax")
            self._e("je {}".format(lab))
        self._e("jmp {}".format(default[0]) if default else "jmp {}".format(l_end))
        self._stmt_seq(sw.body)
        self.loops.pop()
        self.fn.lines.append("{}:".format(l_end))

    def _switch_marks(self, stmts, marks) -> None:
        """Flatten the case/default markers in SOURCE order, mirroring
        _collect_cases. A marker nested under an If/While/DoWhile/For
        body raises _SwitchFallback — the constant dispatch falls back to
        the shipped compare chain (volume 0, named)."""
        for s in stmts:
            if isinstance(s, ast.Case):
                marks.append(("case", s))
                if s.stmt is not None:
                    self._switch_marks([s.stmt], marks)
            elif isinstance(s, ast.CaseRange):
                marks.append(("range", s))
                if s.stmt is not None:
                    self._switch_marks([s.stmt], marks)
            elif isinstance(s, ast.Default):
                marks.append(("def", s))
                if s.stmt is not None:
                    self._switch_marks([s.stmt], marks)
            elif isinstance(s, ast.Compound):
                self._switch_marks(s.body, marks)
            elif isinstance(s, ast.Label):
                if s.stmt is not None:
                    self._switch_marks([s.stmt], marks)
            elif isinstance(s, ast.If):
                pre = len(marks)
                self._switch_marks([s.then], marks)
                if s.orelse is not None:
                    self._switch_marks([s.orelse], marks)
                if len(marks) > pre:
                    raise _SwitchFallback()
            elif isinstance(s, (ast.While, ast.DoWhile, ast.For)):
                pre = len(marks)
                self._switch_marks([s.body], marks)
                if len(marks) > pre:
                    raise _SwitchFallback()

    def _arm_terminates(self, node) -> bool:
        """Does the TAIL of this case arm provably NOT fall through?
        break/return/goto yes; a Compound yes when its LAST statement
        does; anything else (fall-through expressions, if-without-else,
        loops, ...) is undetermined -> False (keep the cascade).

        M4 W-P (MC 12705, gate F-5) THE TAIL-WALK LAW: the caller passes
        the arm's LAST executed statement, found by walking the arm
        region in execution order — the `case X: body; break;` UNBRACED
        shape hangs the `break` as a SIBLING of the Case node (the
        parser wraps only the first statement), so reading only
        `Case.stmt` missed a terminating tail and the W-O dispatch kept
        the LATER dead arms (gate: reverse-order cmpxchg as-died where
        gcc folds — probe f5_a: tip `'%edx' not allowed with
        cmpxchgb'` rc3 vs gcc rc0). _switch_const feeds this predicate
        the region's last visited statement; the predicate itself and
        its conservative undetermined side are UNCHANGED."""
        if node is None:
            return False
        if isinstance(node, (ast.Break, ast.Return, ast.Goto)):
            return True
        if isinstance(node, ast.Compound):
            return (bool(node.body)
                    and self._arm_terminates(node.body[-1]))
        if isinstance(node, ast.Label):
            return self._arm_terminates(node.stmt)
        return False

    def _switch_bare_decl(self, marks, sel):
        """Fallback test: a SKIPPED arm (index before the selection)
        whose statement is a BARE VarDecl keeps its name in
        function-visible scope — a live reference could dangle. A braced
        (Compound) arm decl is scope-closed: dispatch stays (the kernel
        arms are all braced compounds)."""
        for i, (kind, node) in enumerate(marks):
            if sel is not None and i < sel:
                if isinstance(node.stmt, ast.VarDecl):
                    return True
        return False

    def _switch_const(self, stmts, marks, sel, l_end) -> None:
        """Emit the constant-dispatched body in ONE walk: the statements
        before the first marker, then (at the first marker) a forward
        jmp to the matched label — or the switch end when nothing
        matches — then the matched arm and every LATER arm verbatim
        through the shipped statement pipeline (fall-through cascade).
        Earlier arms are skipped LABEL AND BODY; their texts never
        reach `as`, exactly as in gcc's folded .s. Case labels exist
        already — _collect_cases ran before this dispatch."""
        # A matched arm whose TAIL TERMINATES (break/return/goto) makes
        # every LATER arm unreachable — gcc's folded switch prints ONLY
        # the matching arm then (measured, probe sw1 at REC — even at
        # -O0). A fall-through match keeps the cascade (C semantics;
        # the cascade leg pairs it). Undetermined tails (if-without-
        # else, loops) keep the cascade: conservative, never silent.
        # M4 W-P (MC 12705, gate F-5): the TAIL is the arm REGION's last
        # executed statement, not just `Case.stmt` — the UNBRACED
        # `case X: body; break;` shape hangs the break beside the Case
        # node, and the W-O single-statement read kept the later dead
        # arms (f5_a as-death where gcc folds). The decision is DEFERRED
        # to the first marker after the match (or walk end): every
        # statement the walk visits in the region updates the tail, in
        # execution order (nested compounds recurse before their outer
        # siblings — visit order IS fall-through order).
        emit_later = [True]                # None = decision pending
        tail = [None]
        past = [False]
        # M4b W5 (card 12957 / MC 12404.2.181): markers are indexed by
        # IDENTITY, not by a walk-VISIT counter. The parser NESTS a
        # stacked label group (`case 1: case 2: case 4: body;` is
        # Case(1).stmt=Case(2), Case(2).stmt=Case(4)) and the dead-arm
        # `continue` below skips the whole chain — a visit counter then
        # desyncs every later `i` from the flattened `marks` order the
        # dispatch selected `sel` in, and when the SELECTED arm lives
        # inside a skipped chain its minted label was never DEFINED
        # while the forward `jmp` already named it: the census face is
        # drivers_block_virtio_blk's twelve folded switches (`.Lcase_*`
        # ×11 + `.Ldeflt_633` + `.Lcase_723` — UNLINKABLE-under-any-
        # universe, m4-way-sims.md §3: `.L` names defined = 0 in
        # census-630/lab-746/System.map, a stub cannot export them, the
        # whole-census bundle link returns rc=1 naming 12/12). The
        # matched arm BODY vanished with the label — a miscompile whose
        # symptom was the dangling reloc. WHG-B class-C law extended to
        # THIS drop path: every minted label is DEFINED-or-NEVER-
        # REFERENCED at the end of the dispatch, never a third state.
        mid = {id(nd): i for i, (_k, nd) in enumerate(marks)}
        jmped = [False]

        def dead_markers(seq):
            """A dead arm stays dead — its BODY and its OWN label
            unreferenced — but its marker CHAIN is still there: the
            selected arm may be inside it. Descend the nesting (marker
            stmts, compounds, labels), and walk any marker found (a
            nested marker's fall-in reaches it ONLY through its label,
            so the label must be defined when referenced)."""
            for s2 in seq:
                if isinstance(s2, (ast.Case, ast.CaseRange, ast.Default)):
                    walk([s2])
                elif isinstance(s2, ast.Compound):
                    dead_markers(s2.body)
                elif isinstance(s2, ast.Label) and s2.stmt is not None:
                    dead_markers([s2.stmt])

        def walk(seq):
            for s in seq:
                if isinstance(s, (ast.Case, ast.CaseRange, ast.Default)):
                    i = mid[id(s)]
                    if not jmped[0]:
                        jmped[0] = True
                        tgt = l_end if sel is None else \
                            self._case_lbl[id(marks[sel][1])]
                        self._e("jmp {}".format(tgt))
                    if sel is None or i < sel:
                        if sel is not None and s.stmt is not None:
                            dead_markers([s.stmt])
                        continue           # dead arm: label AND body
                    if i == sel:
                        past[0] = True
                        emit_later[0] = None   # the tail walk decides
                    elif emit_later[0] is None:
                        emit_later[0] = not self._arm_terminates(
                            tail[0])
                        if not emit_later[0]:
                            continue       # unreachable past a
                            # terminating match (gcc's folded .s prints
                            # the match ONLY)
                    elif not emit_later[0]:
                        continue           # decided: later arms stay dead
                    self.fn.lines.append(
                        "{}:".format(self._case_lbl[id(s)]))
                    if s.stmt is not None:
                        walk([s.stmt])
                    continue
                if past[0] and emit_later[0] is None:
                    tail[0] = s            # region tail, execution order
                if isinstance(s, ast.Compound):
                    saved = dict(self.fn.locals)
                    walk(s.body)
                    self.fn.locals = saved
                    continue
                if isinstance(s, ast.Label):
                    self.fn.lines.append("{}:".format(
                        self._label_ref(s, s.name)))
                    if s.stmt is not None:
                        walk([s.stmt])
                    continue
                self._stmt(s)

        walk(stmts)
        if not jmped[0]:                   # empty switch body
            self._e("jmp {}".format(l_end))

    def _collect_cases(self, stmts, order, default) -> None:
        for s in stmts:
            if isinstance(s, ast.Case):
                lab = self._label("case")
                self._case_lbl[id(s)] = lab
                order.append((s, lab))
                if s.stmt is not None:
                    self._collect_cases([s.stmt], order, default)
            elif isinstance(s, ast.CaseRange):
                lab = self._label("rng")
                self._case_lbl[id(s)] = lab
                order.append((s, lab))
                if s.stmt is not None:
                    self._collect_cases([s.stmt], order, default)
            elif isinstance(s, ast.Default):
                if default:
                    self._err(s, "'default' appears more than once in one "
                              "switch (§4)", "default")
                lab = self._label("deflt")
                self._case_lbl[id(s)] = lab
                default.append(lab)
                if s.stmt is not None:
                    self._collect_cases([s.stmt], order, default)
            elif isinstance(s, ast.Compound):
                self._collect_cases(s.body, order, default)
            elif isinstance(s, ast.Label):
                # label-on-case (`lab3: case 3:` §2.5): the label is
                # transparent to case collection — the case still heads the
                # switch, goto lab3 still lands there.
                if s.stmt is not None:
                    self._collect_cases([s.stmt], order, default)
            elif isinstance(s, ast.If):
                self._collect_cases([s.then], order, default)
                if s.orelse is not None:
                    self._collect_cases([s.orelse], order, default)
            elif isinstance(s, (ast.While, ast.DoWhile, ast.For)):
                self._collect_cases([s.body], order, default)

def compile_tu(tu: ast.TranslationUnit) -> str:
    """Translation unit -> module asm text (runtime blob is the driver's
    prefix; §3: runtime.py feeds codegen, codegen never imports it back)."""
    return Codegen(tu).compile()
