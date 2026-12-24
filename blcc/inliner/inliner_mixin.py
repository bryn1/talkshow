# LINES reason: THE inline pass is ONE seam (W-P/W-R/W-S doctrine: no
# second pipeline); label-law helpers live in blcc/inlclone.py. The
# audit row F-02 ships the InlinerMixin class UNTOUCHED at one home;
# splitting a class across files is NOT a mechanical move (out of scope
# for W23c CLEAN-2 — method extraction rides the mixin precedent).

from __future__ import annotations

from blcc import ast
from blcc.asmsub import _AI_DEFERRED   # M6f: DEFERRED is not a constant
from blcc.expr_codegen import _fp
from blcc.inlclone import inl_clone, _inl_group_defs
from blcc.types import is_i128
from blcc.inliner._exprs_of import _exprs_of
from blcc.inliner._g_addr import _g_addr
from blcc.inliner._g_asm_tokens import _g_asm_tokens
from blcc.inliner._g_calls import _g_calls
from blcc.inliner._inl_goto_names import _inl_goto_names
from blcc.inliner._stmts_of import _stmts_of
from blcc.inliner._writes_ident import _writes_ident
from blcc.inliner.inl_tables import _ASM_ID

class InlinerMixin:
    """Call-graph analysis at `_collect` time + the splice at `_stmt`."""

    def _inl_init(self):
        self._inl_map = {}          # callee name -> fd (sites to splice)
        self._inl_discard = set()   # names whose standalone copy is gone
        self._inl_defer = set()     # M4 W-AI (MC 12404.2.153): the DEFER
                                    # SET (S1) — at K1a (MC 12912) its law
                                    # extends: static inlines with NO LIVE
                                    # reference; every member EXCEPT a
                                    # `used`-marked one (gcc forces its
                                    # copy) is ALSO discarded (no emit)
        self._inl_imm_off = {}      # fd name -> slot-only param names
        self._inl_imm = {}          # ACTIVE imm map during a splice body
        self._inl_goto = {}         # fd name -> asm-goto body-label names
        self._inl_scoped = {}       # fd name -> ({seq: [(name, depth)]},
                                    #                    {id(group): seq})
        self._inl_analyze()

    # ---------------------------------------------------------- analysis --

    def _inl_analyze(self):
        cands = {n: fd for n, fd in self.funcs.items()
                 if fd.is_static and fd.inline_kind == "static-inline"
                 and fd.body is not None and not fd.variadic}
        alias_tgt = {t for t, _s, _n, _o in self.aliases.values()}
        for n, fd in list(cands.items()):
            why = self._inl_universe(fd)
            if why:
                del cands[n]
        # call cycles (direct or mutual) stay the CALL law.
        calls = {n: self._inl_calls(fd.body) for n, fd in cands.items()}
        for n in list(cands):
            seen, stack, cyc = set(), list(calls.get(n, ())), False
            while stack:
                c = stack.pop()
                if c == n:
                    cyc = True
                    break
                if c in seen:
                    continue
                seen.add(c)
                stack.extend(calls.get(c, ()))
            if cyc:
                del cands[n]
        taken = set()
        for fd in self.funcs.values():
            if fd.body is not None:
                taken |= self._inl_addr_names(fd.body)
        for vd in self.globals.values():
            if vd.init is not None:
                taken |= self._inl_addr_names(vd.init)
        sites = {}
        for fd in self.funcs.values():
            if fd.body is not None:
                self._inl_sites(fd.body, sites)
        for n, fd in cands.items():
            if n in alias_tgt or n in taken:
                continue
            if not sites.get(n):
                self._inl_defer.add(n)         # M4 W-AI: NO expansion
                continue                       # context ever — defer face
                                               # W-R: VALUE sites cover too
            self._inl_map[n] = fd
            self._inl_discard.add(n)
            gl = _inl_goto_names(fd.body)
            if gl:
                self._inl_goto[n] = gl
        # M4b K1a (MC 12912 / card 12912), EXTENDED at M4b W5 (card 12957
        # / MC 12404.2.181): THE EMISSION FACE OF THE DEFER LAW, now over
        # EVERY static spelling. A file-scope function DEFINITION that
        # NOTHING LIVE references — of ANY spelling (`static`, `static
        # inline`, either gnu89 attribute spelling; the K1a wave named
        # the plain-`static` family "K1b, LAST wave" — this commit IS
        # that last wave, SAME law SAME set, not a mechanism beside it)
        # — emits no standalone copy (gcc -Os; wau_cause K1b 47 + K1c
        # over 21 streams is this family's F4 face). "LIVE" is the
        # call-graph closure from the always-emitted roots — NOT the
        # syntactic zero-site test: a call site inside an already-dead
        # copy is itself dead (the chain-uncalled shape; gcc's DCE drops
        # the whole chain), while a copy with one live caller, one
        # address-taken use anywhere (bodies AND global initializers —
        # the shipped `taken` walk), an alias target, a `used` mark
        # (gcc -Os forces the copy — own-hands nm probe), or — new at
        # W5, the SIM-A over-keep face (m4-way-sims.md §2.3, census-paid
        # safe-direction law) — one identifier TOKEN inside an asm
        # template or file-scope asm string (a name appearing in a
        # string KEEPS; the law over-keeps, never over-drops by silence)
        # stays TODAY'S posture untouched. The WEAK spelling is inert at
        # internal linkage (nothing external binds a `static`) and the
        # parser captures only `used` (parser.py:1454), so the over-keep
        # root set is exactly used + address-taken + alias-target +
        # asm-string — named in the battery docstring, not invented.
        # Universe (spliceability), variadic-ness and every
        # `_inl_universe` guard stay SPLICE law — emission never
        # consulted them and does not start here: an unspliced dead copy
        # dangles exactly as loudly as a spliced one, so the suppression
        # is universe-independent.
        sid = {n for n, fd in self.funcs.items()
               if fd.is_static and fd.body is not None
               and fd.inline_kind != "extern-inline"
               and getattr(fd, "alias_of", None) is None
               # `used` forces emission at gcc -Os (measured own hands,
               # MC 12912) — a used-marked copy is LIVE BY DECLARATION,
               # outside the closure (the parser CAPTURES the marker into
               # fd.attrs; every other consumer name-filters it away):
               and not any(k == "used" for k, _v in
                           getattr(fd, "attrs", ()))}
        edges = {n: _g_calls(fd.body) for n, fd in self.funcs.items()
                 if fd.body is not None}
        taken_all = set()
        for n0, fd in self.funcs.items():
            if fd.body is not None:
                taken_all |= _g_addr(fd.body,
                                     shadow={p.name for p in
                                             (fd.params or ())
                                             if getattr(p, "name", None)})
        for vd in self.globals.values():
            if vd.init is not None:
                taken_all |= _g_addr(vd.init)
        live = set(self.funcs) - sid           # every other definition is
        stack = list(live)                     # emitted, hence live
        for n in (taken_all | alias_tgt) & sid:  # address-taken / alias-
            if n not in live:                # target copies are live
                live.add(n)
                stack.append(n)
        while stack:
            for c in edges.get(stack.pop(), ()):
                if c not in live:
                    live.add(c)
                    stack.append(c)
        # The asm-string face is a FIXED POINT over the LIVE set: a name
        # inside an asm template/reference keeps its copy only when the
        # template's body is ITSELF live (a dead copy's asm text never
        # reaches `as`, so a string there references nothing), and the
        # file-scope TopAsm strings are always-live roots (they emit
        # unconditionally). Self-mentions in a dead copy's own template
        # therefore CANNOT bootstrap liveness — measured own hands at
        # this very commit: a flat whole-template token scan kept the
        # header helpers `outw/inw/outl/inl/ds/fs/gs` alive through
        # their own mnemonics and `%gs`-style register tokens and EMITTED
        # them in 588/630 streams (gcc drops all of them — that is the
        # K1b mass this wave RETIRES, inverted). Only the reference
        # forms gas can actually bind to a symbol are scanned: `call
        # sym`/`jmp sym` (+ the jcc family) operands in body templates,
        # and the whole token set of file-scope asm (`.globl/.set/.quad`
        # addressing lives there). Mnemonics and registers never bind
        # (zero relocs ever name them — measured) and never seed.
        while True:
            keep = set()
            for n0, fd in self.funcs.items():
                if n0 in live and fd.body is not None:
                    keep |= _g_asm_tokens(fd.body)
            for d in getattr(self.tu, "decls", ()):
                if isinstance(d, ast.TopAsm):
                    keep.update(_ASM_ID.findall(d.text or ""))
            newly = (keep & sid) - live
            if not newly:
                break
            for n in newly:
                live.add(n)
                stack.append(n)
            while stack:
                for c in edges.get(stack.pop(), ()):
                    if c not in live:
                        live.add(c)
                        stack.append(c)
        dead = sid - live
        self._inl_defer |= dead                # the same seam, extended
        self._inl_discard |= dead              # compile() emit loop: skip

    def _inl_universe(self, fd):
        """Reason the fd CANNOT be spliced, or None. Records per-param
        slot-only names for the imm-map guard."""
        slot_only = set()
        rt = self._decay(self._untype(fd.ret_type))
        is_void = isinstance(rt, ast.BuiltinType) and rt.name == "void"
        if not is_void and (isinstance(rt, (ast.StructType, ast.ArrayType))
                            or _fp(rt) or is_i128(rt)):
            return "return type not void/scalar/pointer"
        for p in fd.params:
            pt = self._decay(self._untype(p.type))
            if _fp(pt) or isinstance(pt, ast.StructType) or is_i128(pt):
                return "param not scalar/pointer/array"
        pnames = {p.name for p in fd.params}
        for s in _stmts_of(fd.body):
            if isinstance(s, ast.VarDecl) and (s.is_static
                                               or s.asm_bind is not None):
                return "static/register-asm local"
            if isinstance(s, ast.LabelDecl):
                return "__label__"
            if isinstance(s, ast.Goto):
                return "C goto in the body stays the CALL law"  # w03
            if isinstance(s, ast.ComputedGoto):
                # M4 W16: the indirect jump's TARGET VALUE (a static
                # jumptable built from &&label) names the ORIGINAL
                # function's labels; a clone's renamed labels would never
                # be reached (the inlclone rename law has no data-fold
                # arm — the table folds ONCE). Stricter than the shipped
                # plain-Goto refuse: the fold-guard direction law.
                return "computed goto in the body stays the CALL law"
            if isinstance(s, ast.AsmStmt) and (s.goto_ or s.labels):
                # W-R: asm-goto enters under the label law below;
                # outputs+goto is the measured gcc w05 value-DIVERGE.
                if s.outs:
                    return "asm goto with outputs stays the CALL law"
                if not s.goto_:
                    return "asm label section without goto"
            if isinstance(s, ast.Return) and s.value is not None and is_void:
                return "value return in void fn"
            if isinstance(s, ast.AsmStmt):
                # Only WRITING operands pin a param to its slot: outputs
                # and `+`/`=` constraints. A read-only `"i"(feat)` input
                # is exactly the W-P witness — it rides the imm-map.
                def writes(o):
                    return o in s.outs or "=" in o.constraint \
                        or "+" in o.constraint
                for o in tuple(s.outs) + tuple(s.ins):
                    if not writes(o):
                        continue
                    e = o.expr
                    while isinstance(e, ast.Cast):
                        e = e.operand
                    if isinstance(e, ast.Ident) and e.name in pnames:
                        slot_only.add(e.name)
        labels = {s.name for s in _stmts_of(fd.body)
                  if isinstance(s, ast.Label)}
        gnames = _inl_goto_names(fd.body)
        # M4 W-S (MC 12716): labels DEFINED inside `({...})` groups ride
        # a per-site scoped mint (the `_THIS_IP_` 191-crowd shape: a
        # group-local `__label__`+def+`&&ref` spliced into a caller that
        # never saw it). A DUPLICATE inside ONE group is invalid C
        # (gcc l12 LOUD) — the candidate stays CALL law so the callee's
        # own copy emits the honest §2.5 wall, never a silent splice.
        gdefs, gseq = _inl_group_defs(fd.body)
        if gdefs is None:
            return "duplicate label inside one braced group (invalid C "  \
                   "— gcc l12; the copy posture catches it LOUD)"
        if gdefs:
            self._inl_scoped[fd.name] = (gdefs, gseq)
        if gnames:
            # W-R label law (cpufeature.h:187 shape): targets sit
            # FLAT at the body top, no other label anywhere (below-
            # top = `({...})` groups stay CALL law; §2.5 not re-lit).
            # W-S COMMIT-0 (MC 12716, gate 12715 F-1): the former clause
            # "asm-goto body with a statement-expression" is REMOVED —
            # structurally dead: _stmts_of surfaces only stmt_children
            # outputs and stmt_children never yields an expression-
            # position StmtExpr (VarDecl/ExprStmt yield []), so the
            # isinstance test could never fire. The shape it NAMED
            # measures PAIR (gate x15; suite leg test_ws0_stmtexpr_body_
            # splices): asm-goto NESTED inside a `({...})` stays LOUD
            # through the clauses below — the goto-name walk is
            # statement-based, so a nested goto never claims a flat
            # label and the plain-label clause owns the shape (own
            # probe f1_se1: refusal + the copy's S5/L4 'i' twin).
            top = {s.name for s in fd.body.body
                   if isinstance(s, ast.Label)}
            if labels != top:
                return "asm-goto label below the body top"
            if not labels >= gnames:
                return "asm-goto target label never defined"
            if labels - gnames:
                return "plain label w/o asm-goto stays the CALL law"
        elif labels:
            return "labels without asm-goto stay the CALL law"
        for e in _exprs_of(fd.body):
            nm = _writes_ident(e)
            if nm is not None:
                slot_only.add(nm)
        self._inl_imm_off[fd.name] = slot_only
        return None

    def _inl_calls(self, body):
        return {e.callee.name for e in _exprs_of(body)
                if isinstance(e, ast.Call)
                and isinstance(e.callee, ast.Ident)}

    def _inl_addr_names(self, node):
        """Names used as VALUES (anything but a direct callee position):
        every Ident mention MINUS the names that appear only as the
        callee of a direct call (a bare mention of a function name —
        `&f`, `= f`, `[f]` in an initializer — is the address). Type/
        struct positions carry no Idents; conservative either way."""
        names, callees = set(), set()
        for e in _exprs_of(node):
            if isinstance(e, ast.Ident):
                names.add(e.name)
            elif isinstance(e, ast.Call) and isinstance(e.callee,
                                                       ast.Ident):
                callees.add(e.callee.name)
        return names - callees

    def _inl_sites(self, body, sites):
        # W-R: coverage is positional-INDEPENDENT (statement seam AND
        # value seam); the True/False split of the W-P all-statement law
        # is gone — every Ident call site counts.
        pos = set()
        for s in _stmts_of(body):
            if isinstance(s, ast.ExprStmt) and \
                    isinstance(s.expr, ast.Call) and \
                    isinstance(s.expr.callee, ast.Ident):
                pos.add(id(s.expr))
                sites.setdefault(s.expr.callee.name, []).append(True)
        for e in _exprs_of(body):
            if isinstance(e, ast.Call) and isinstance(e.callee, ast.Ident) \
                    and id(e) not in pos:
                sites.setdefault(e.callee.name, []).append(False)

    # ------------------------------------------------------------- splice --

    def _splice_call(self, call):
        fd = self._inl_map[call.callee.name]
        if len(call.args) != len(fd.params):
            self._err(call, "inline splice arity mismatch (internal law)",
                      call.callee.name)
        saved = (dict(self.fn.locals), self._fn_ret, self._sret,
                 self.fn.epilogue, self.loops, self._inl_imm, self.fn.frame)
        # The splice restores the caller's local-name map on exit.  Its
        # alpha-renamed parameter/local slots are therefore dead at that
        # boundary too; reclaim them for later caller slots.  Nested splices
        # save their own entry frame and keep the outer slots live.
        self.fn.epilogue = self._label("inlend")
        self._fn_ret = fd.ret_type
        self._sret = None
        self.loops = []                  # stray break/continue LOUD law
        outer = self._inl_imm
        imm = {}
        # M4 W-W COMMIT-3 (MC 12753): SPICE-SCOPE LAW — the measured
        # bi_size root cause was NAME CAPTURE: binding a callee param
        # into the caller's locals under its own name makes every
        # LATER call-argument expression that mentions a same-named
        # caller object resolve into the callee's slot (the bi7
        # witness: `iter.bi_size` at the column-36 wall; the r1/r3
        # legs: the same capture SILENT when the types fit —
        # silent-wrong is the corruption class this wave never ships).
        # gcc law: call-arg expressions bind in the CALLER scope,
        # before any splice binding. MEASURED FIX (sims §4: rename,
        # NEVER refuse — refusal re-walls 485 imm-fold streams, the
        # -266 mutant): mint a fresh caller-invisible binding name per
        # param; the clone renames its Idents with it; the imm-map
        # keys rename TOGETHER (W-R row i16 universe survives — see
        # the fold-census corpus leg).
        alpha = {}
        for p in fd.params:
            if not p.name or p.name in alpha:
                continue
            k = 1
            nm = "{}__blccinl{}".format(p.name, k)
            while nm in self.fn.locals or nm in alpha.values():
                k += 1
                nm = "{}__blccinl{}".format(p.name, k)
            alpha[p.name] = nm
        for p, a in zip(fd.params, call.args):
            arg_frame = self.fn.frame
            self._emit_expr(a)
            self._convert(p.type, a)     # §2.2 conversion, the call law
            # Argument evaluation may allocate storage whose address escapes
            # this splice (a compound literal, for example).  Pin only the
            # growth from THIS argument; earlier inline parameter slots stay
            # reclaimable when a later argument allocates nothing.
            if self._sched_frame_reuse and self.fn.frame > arg_frame:
                self.fn.frame_floor = max(self.fn.frame_floor, self.fn.frame)
            off = self._slot(p.type, a)
            self._e("movq %rax, {}(%rbp)".format(off))
            self.fn.locals[alpha.get(p.name, p.name)] = (off,
                self._decay(self._untype(p.type)), p.type, "param")
            # W-R TRANSITIVE SITE LAW (own table w02): an argument
            # folds THROUGH the map of the splice we are nested in
            # (`h(0)` maps bit=0; its body's `g(8 + bit)` site folds
            # 8; that body's `f(bit)` answers 8) — the chain gcc -Os
            # propagation walks. A RUNTIME Ident folds to None from
            # the engine (the slot-only S5/L4 twin stands); the old
            # blanket Ident-ban only blocked this sound chain.
            # M6f {DOOR-5} (MC 12404.23): the entry now asks the ONE
            # closure engine the OPERAND already answers with — W-P row
            # i03 folded the INT literal (`.word 245`) through
            # `_asm_const`; an argument that is a constant ADDRESS
            # (`&mykey`, `&(x)->key` — the jump_label.h `"i" (key)`
            # face, 351 defconfig files) answers ("sym", name, off)
            # through the shipped `_asm_sym` arms — the SAME tuple the
            # operand fold answers for globals everywhere else, and the
            # fold engine's own guard (type_map `_fold_const`: "A symbol
            # closure (tuple) is NOT an int fold") keeps it OUT of every
            # int context. `_asm_fold` answers every existing case the
            # old `_asm_const` did (its ident hook and fold arms are the
            # same maps/engine, int-first inside) AND rides the OUTER
            # map for a nested site (W-R w02), which is how
            # `static_key_false(&q)` → `arch_static_branch(q, 0)`
            # composes. A runtime argument still folds None: the
            # slot-only S5/L4 refusal stands UNMOVED.
            v = self._asm_fold(a, a)
            if v is not None and v is not _AI_DEFERRED and p.name \
                    not in self._inl_imm_off.get(fd.name, ()):
                imm[alpha.get(p.name, p.name)] = v
        self._inl_imm = imm
        # M4 W20 DCE-1 ROOT-3 (MC 12404.2.230 / card 13247): the constprop
        # map RIDES A SPLICE. Line 445 above already folds the CALLER's
        # argument expression at the ONE entry — with the map live, an
        # argument that is a local whose value the caller just wrote answers
        # it, which is how `sanitize_restored_user_xstate(&fpu->state, envp,
        # …)` binds `ia32_env` to the caller's `envp = NULL` and the spliced
        # body's `if (ia32_env)` at arch/x86/kernel/fpu/signal.c:245 decides
        # WITHOUT emitting `convert_to_fxsr` (a NOT-BUILT extern). Inside the
        # spliced body the map keeps working on the callee's OWN locals; the
        # callee's soundness facts are MERGED for the duration (its address-
        # taken / volatile / asm / static names join the never-track set, and
        # a body carrying any re-entry surface switches tracking OFF for the
        # splice — `_inl_imm` above is a separate map and keeps working). The
        # caller's snapshot is RESTORED after: the callee's writes are under
        # alpha-renamed names, never the caller's objects.
        _cw = getattr(self, "_const_loc", None)
        _co = getattr(self, "_const_loc_off", frozenset())
        if _cw is not None:
            _ref, _off = self._w20_body_facts(getattr(fd, "body", None))
            self._const_loc = None if _ref else dict(_cw)
            self._const_loc_off = frozenset(_off) | _co
        self._stmt(self._inl_site_body(fd, alpha))  # ONE stmt emitter
        self._const_loc, self._const_loc_off = _cw, _co
        self.fn.lines.append("{}:".format(self.fn.epilogue))
        (self.fn.locals, self._fn_ret, self._sret, self.fn.epilogue,
         self.loops, self._inl_imm, frame) = saved
        if self._sched_frame_reuse:
            self.fn.frame = max(frame, self.fn.frame_floor)

    def _inl_site_body(self, fd, idents=None):
        """THE per-site splice body. An asm-goto candidate gets a CLONE
        whose body labels carry FRESH minted names — the measured gcc
        law of per-copy label scoping (own table w01/w11: shared `t_yes`
        merges the arms; a caller's own same-named label must not
        collide). The minted names ride fn_labels as identity entries
        (flat depth 0, §2.5); the clone rewrites Label stmt, asm-goto
        label list AND `%l[old]` escapes TOGETHER (a partial rename is
        the plant-1 class). Other candidates splice the shared body
        untouched (W-P posture, byte-for-byte)."""
        names = self._inl_goto.get(fd.name)
        scoped = self._inl_scoped.get(fd.name)
        if not names and not scoped:
            if not idents:
                return fd.body
            return inl_clone(fd.body, {}, idents=idents)
        fresh = {}
        for nm in sorted(names or ()):
            fresh[nm] = self._label("inl_" + nm)
            self.fn_labels[fresh[nm]] = fresh[nm]
        scoped_fresh = None
        if scoped:
            # W-S per-site scoped mint: ONE fresh name per (group, name)
            # per site — two groups sharing `__here` in one body get TWO
            # freshes (the l13 pair law), and each minted name registers
            # flat with the §2.4d depth of ITS def (a jump INTO the
            # cloned group stays LOUD at the caller too).
            gdefs, gseq = scoped
            scoped_fresh = {}
            for seq in sorted(gdefs):
                m = {}
                for nm, d in sorted(gdefs[seq]):
                    m[nm] = self._label("inl_" + nm)
                    self.fn_labels[m[nm]] = m[nm]
                    self._lbl_depth[m[nm]] = d
                scoped_fresh[seq] = m
        return inl_clone(fd.body, fresh, scoped=scoped_fresh,
                         seq_by_id=gseq if scoped else None,
                         idents=idents)
