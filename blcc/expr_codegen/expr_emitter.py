# LINES reason: expression EMISSION dispatches on node class with the shared
# intern-in-%rax convention; splitting emitters would duplicate the frame/temp
# and _convert discipline across files. The audit row F-05 ships the class
# UNTOUCHED at ONE home (its MemFoldMixin/I128Mixin MRO IS behavior; the 65-
# method class is not the doctrine violation — the two top-level funcs are);
# splitting a class across files is NOT a mechanical move (method extraction
# rides the mixin precedent — w23b type_map.py / w23c inliner_mixin.py / w23d
# codegen_core.py / w23e parser_core.py law).

from __future__ import annotations

from blcc import ast, predef
from blcc.i128 import I128Mixin
from blcc.memfold import MemFoldMixin
from blcc.runtime import BUILTINS, CALL_SYMBOLS
from blcc.types._fold_pure import _fold_pure   # M6k K-1: purity gate of
#   the add_overflow_p rewrite (the SHIPPED purity question — type_map
#   line 31 — no second oracle for "does this operand have effects").
from blcc.types import TYPE_SIZE, is_i128, is_unsigned
from blcc.types import _fold_unsafe   # M4 W20 DCE-1: the shared dead-arm
#   guard (types.py, the module this file MAY import — its own header law
#   keeps blcc.codegen out of reach). ONE guard for the statement `if` fold
#   AND the conditional-expression fold; no second copy.

from blcc.expr_codegen.expr_tables import (REG_ARGS, _SETCC, _SETCC_U, _ARITH, _CONV, _REGFAM)
from blcc.expr_codegen.fp import _fp
from blcc.expr_codegen.rsp_slot import _rsp_slot

class ExprEmitter(MemFoldMixin, I128Mixin):
    # M4 W-V COMMIT-V (MC 12747): the VOID-DISCARD context. `_discarding`
    # is a one-level ASK from the caller to the next dispatch; a handler
    # that descends further re-arms it explicitly. `_discarded_parent`
    # is what THIS node's caller asked for (see `_emit_expr`).
    _discarding = False
    _discarded_parent = False
    # M4 W20d D-E2 (MC 12404.2.233 / card 13328): the live
    # SHORT-CIRCUIT GUARD FACT map (name -> 0/1), installed by
    # `_short_circuit` around its RHS evaluation only, killed by
    # every surface that could move what the guard read. The law,
    # its proof bar and its fold entry: `codegen._w20d_guard_fact`,
    # `types._fold_const`.
    _w20d_facts = None
    _w20d_killn = 0
            # inner ast.Switch bodies are the inner switch's own chain (§4)

    # -- expressions: result lands in %rax --------------------------------------------------------

    def _emit_expr(self, n: ast.Node) -> None:
        m = getattr(self, "_ex_" + type(n).__name__.lower(), None)
        if m is None:
            self._err(n, "cannot emit expression", self._what(n))
        # M4 W-V COMMIT-V: the DISCARD context is consumed ONE level —
        # handlers re-arm it before the positions that truly drop a
        # value (comma LHS, the arms a discarded conditional owes);
        # every OTHER descent REQUIRES a value, so the context clears
        # at dispatch and `_discarded_parent` is what this node's
        # CALLER was asked for. That one-level law is why a void group
        # as ASSIGN-RHS / CALL-ARG / BINARY-OPERAND (risk seam 3) can
        # never inherit the context — it never reaches those doors.
        parent = self._discarding
        self._discarding = False
        self._discarded_parent = parent
        m(n)

    def _ex_intlit(self, n) -> None:
        self._imm(n.value)

    def _ex_bcpdeferred(self, n) -> None:
        # M4 W-AK LEVER-BP (MC 12404.2.156, sims bj-family): the DEFERRED
        # bcp answer at CODEGEN, where the choose arm IS typed. A fold
        # that ANSWERS means the expression IS a compile-time constant
        # (bcp=1); a fold that REFUSES is gcc's own answer for
        # non-constant expressions (bcp=0) — with the arm typed this is
        # the HONEST 0, never the parse-time guess the shipped C0 guard
        # refuses to make (the y27 wrong-0 twin row bj01 answers 2).
        import dataclasses
        from blcc.lexer import DiagError as _DE
        v = None
        try:
            v = self._fold_const(n.arg, n)
        except _DE:
            v = None
        if v is None:
            # THE PROPAGATION HALF (W-Z's named "sema-re-order / bcp-
            # PROPAGATION" family): a never-written const-init local
            # substitutes into a DEFERRED COMPARISON SIDE and re-folds.
            # The corpus shape is max_t's `(__UNIQUE_ID >= 0)`; bj02 is
            # the pairing row: WITHOUT this half the corpus const shape
            # answers the WRONG BRANCH SILENT (11/22) — WITH it, PAIR.
            fd = getattr(self, "_wak_fd", None)
            arg = n.arg
            if fd is not None and isinstance(arg, ast.Binary) \
                    and arg.op in ("<", ">", "<=", ">=", "==", "!="):
                import blcc.ast as _A
                subs = []
                for side in (arg.left, arg.right):
                    e = side
                    while isinstance(e, ast.Cast):
                        e = e.operand
                    if isinstance(e, ast.Ident):
                        c = self._wak_lconst(fd, e.name)
                        if c is not None:
                            subs.append((side, _A.IntLit(e.file,
                                                          e.line, e.col,
                                                          c, "int")))
                if subs:
                    rep = arg
                    for side, lit in subs:
                        for fld in dataclasses.fields(rep):
                            if getattr(rep, fld.name) is side:
                                rep = dataclasses.replace(rep, **{
                                    fld.name: lit})
                                break
                    try:
                        v = self._fold_const(rep, n)
                    except _DE:
                        v = None
        self._imm(1 if v is not None else 0)

    def _wak_lconst(self, fd, name):
        # M4 W-AK LEVER-BP PAIRING GUARDS (load-bearing — {B}-alone is
        # SILENT-WRONG-BRANCH; bj17 is the receipt): a name qualifies for
        # the deferred substitution iff it has EXACTLY ONE Decl with a
        # constant-foldable scalar init in THIS function, is NEVER
        # WRITTEN again (no Assign/AssignOp/IncDec target — an assigned
        # local's init is not its value: bj10/bj18 answer the honest 0),
        # and is NOT VOLATILE-qualified:
        #   VOLATILE GUARD (bj17 measured own hands) — a volatile-
        #   qualified local with a constant init is NOT a compile-time
        #   constant; gcc's bcp answers 0, answering 1 is the WRONG-1
        #   crime the shipped C0 guard exists to refuse (the pre-guard
        #   stub answered 4/3 SILENT — sims plant-hunting caught it).
        # Never-assigned + const-init is what the ({ typeof(T) x = (K);
        # ... }) statement-expr idiom guarantees; anything looser stays 0.
        import dataclasses
        from blcc.lexer import DiagError as _DE
        cache = getattr(self, "_wak_lc", None)
        if cache is None:
            cache = self._wak_lc = {}
        per = cache.get(id(fd))
        if per is None:
            per = cache[id(fd)] = {}
        if name in per:
            return per[name]
        decls = []
        writes = set()
        stack = [fd.body]
        while stack:
            x = stack.pop()
            if not dataclasses.is_dataclass(x):
                continue
            if isinstance(x, ast.VarDecl):
                decls.append((x.name, x))
            if isinstance(x, (ast.Assign, ast.AssignOp)) \
                    and isinstance(getattr(x, "target", None),
                                   ast.Ident):
                writes.add(x.target.name)
            if isinstance(x, ast.IncDec) \
                    and isinstance(getattr(x, "operand", None),
                                   ast.Ident):
                writes.add(x.operand.name)
            for f in dataclasses.fields(x):
                val = getattr(x, f.name, None)
                for y in (val if isinstance(val, (tuple, list))
                          else (val,)):
                    if dataclasses.is_dataclass(y):
                        stack.append(y)
        ans = None
        hits = [vd for nm, vd in decls if nm == name]
        if len(hits) == 1 and name not in writes \
                and hits[0].init is not None:
            _ty0 = getattr(hits[0], "type", None)
            _vol = False
            while isinstance(_ty0, ast.Qualified):
                if _ty0.qual == "volatile":
                    _vol = True
                _ty0 = _ty0.inner
            if not _vol:
                try:
                    v = self._fold_const(hits[0].init, hits[0])
                    if isinstance(v, int):
                        ans = v
                except _DE:
                    ans = None
        per[name] = ans
        return ans

    def _ex_charlit(self, n) -> None:
        self._imm(n.value - 256 if n.value > 127 else n.value)

    def _ex_floatlit(self, n) -> None:
        # §1 row 14: STORAGE value only — the raw IEEE-754 bits. A consumer
        # that needs an integer (arith/cast/return/arg) hits _fp_guard LOUD.
        self._imm(n.bits)

    def _fp_guard(self, src_ty, tgt_ty, at, what: str = "") -> None:
        """M2 §1 row 14 / §2.14 v4: float/double values exist ONLY as
        same-kind storage (movq/movl of bits). Every conversion, cast, call
        argument or return that would MATERIALIZE an FP value is a LOUD
        sema wall (gcc uses XMM regs; blcc has no SSE story at M2)."""
        if (_fp(src_ty) or _fp(tgt_ty)) and not (
                _fp(src_ty) and _fp(tgt_ty) and src_ty.name == tgt_ty.name):
            self._err(at, "'float'/'double' cast, conversion, call argument "
                      "or return is DEFERRED — storage only (§1 row 14)",
                      what or self._what(at))

    def _ex_strlit(self, n) -> None:
        self._e("leaq {}(%rip), %rax".format(self._str_label(n.value)))

    def _ex_labeladdr(self, n) -> None:
        # §2.6 `_THIS_IP_` shape: `&&label` = the label's code address, via
        # the M2-C1 name through the shared map (never a fresh name).
        self._e("leaq {}(%rip), %rax".format(self._label_ref(n, n.name)))

    def _static_visible(self, name: str) -> bool:
        """M4 W-U COMMIT-3 (MC 12739) — THE scope-correct resolution law
        for a name a splice made ambiguous, in ONE place.

        A function-scope `static` local lives in TU storage and shadows
        the same-name global (§1c, MC 12486) — that part is unchanged.
        But the INLINER splices a callee body into the caller and the two
        maps it lands into are FLAT per function: the callee's parameters
        and autos go to `fn.locals`, the caller's function-scope statics
        to `fn.statics`. In unspliced C the two are DISJOINT — the parser
        LOUDs "'x' collides with a name declared in this scope" — so
        resolving `fn.statics` first was harmless… until a splice put the
        caller's `static union text_poke_insn insn` and the callee's local
        `union text_poke_insn *insn` into ONE function: the spliced body
        then read the WRONG object (the 28-stream 'cannot load a 5-byte
        value' class, and silent mis-computes where it did not even fail).

        THE LAW: a name means what the INNERMOST DECLARING scope says at
        the point of use; inside a spliced region that declaration is the
        callee's LOCAL, so a live `fn.locals` entry beats the caller's
        static of the same name. Outside the call the caller's own static
        keeps its meaning (a spliced region cannot remove it — the run-
        pair leg `s5` pins both halves). Every arm that resolves
        `fn.statics` calls THIS predicate — `_ex_ident`, the `_ex_assign`
        fast store, `_emit_addr`'s Ident arm, the asm operand fold and the
        asm memory arm. The sixth statics reader, `_asm_addr_base`,
        already resolves locals-first and is deliberately NOT touched: it
        is named here so the law has one owner, not five variants.
        """
        fn = self.fn
        return fn is not None and name in fn.statics and \
            name not in fn.locals

    def _ex_ident(self, n) -> None:
        ra = self._asm_regasm(n.name)
        if ra is not None and is_i128(self._decay(self._ty(n))):
            self._err(n, "an asm-bound 128-bit value is not in the subset "
                      "(§3.10 binds 64-bit registers)", n.name)
        if ra is not None:
            # M3 §3.10(b) C-READ: STABLE bind rides the register itself
            # (value persistently there); SCRATCH loads the shadow slot at
            # the C width (never silently the stale slot for STABLE).
            self._asm_c_read(n, ra)
            return
        if self._static_visible(n.name):
            # §1c (MC 12486): a function-scope `static` local lives in
            # TU storage and SHADOWS the same-name global, %rip-accessed
            # (gcc w4 law); W-U COMMIT-3 gates the arm on the ONE
            # resolution predicate (a spliced callee local wins).
            sym, ty = self.fn.statics[n.name][0], self.fn.statics[n.name][1]
            if isinstance(ty, ast.ArrayType) and ty.size is not None:
                self._e("leaq {}(%rip), %rax".format(sym))  # decay (§4)
            else:
                self._load(ty, "{}(%rip)".format(sym), at=n)
            return
        if n.name in self.fn.locals:
            off, ty = self.fn.locals[n.name][:2]     # W-AB: raw slot rides
            if isinstance(ty, ast.ArrayType) and ty.size is not None:
                self._e("leaq {}(%rbp), %rax".format(off))     # decay (§4)
            else:
                self._load(ty, "{}(%rbp)".format(off), at=n)   # param array
                                                                # already decayed
            return
        if n.name in self.enums:
            self._imm(self.enums[n.name])
            return
        if n.name in self.globals:
            ty = self.globals[n.name].type
            if isinstance(ty, ast.ArrayType):
                if self._head_linkaddr_law(n) and not self._runtime_pair:
                    # M4 W21 COMMIT-2 L-LINKADDR-HEAD (MC 13375): inside
                    # kernel-proper `.head.text` the address of a global IS
                    # a link-time constant (gcc twin, measured at its
                    # __startup_64: `movabs $0; R_X86_64_64
                    # level3_kernel_pgt+0x80000067` — the whole C
                    # expression folded to ONE absolute); that C is written
                    # so fixup_pointer() absorbs the runtime offset (the
                    # head64.c comment is the source law). A runtime-
                    # materialized address (RIP under the identity map)
                    # DISAGREES — boot-8 #PF at ffffffff810000a5 with the
                    # early page-table entry pointing 0x100000000 astray.
                    # The decompressor TUs share the __head spelling but
                    # not the regime (they RUN where they LOADED): they keep
                    # runtime %rip UNMOVED.
                    self._e("movabsq ${}, %rax".format(n.name))
                else:
                    self._e("leaq {}(%rip), %rax".format(n.name))  # decay (§4)
            else:
                self._load(ty, "{}(%rip)".format(n.name), at=n)
            return
        if n.name in self.sigs:
            # M4 W2 VALUES (MC 12545, plan §2 R1): a bare fn-name is a
            # normal 8-byte rvalue — the function's ADDRESS. The kernel
            # recipe law is MEASURED (-fno-pic -Os): taking an address is
            # a DATA reference — `movq $add, ...` (R_X86_64_32S), never
            # the PLT32 the direct-call form rides and (with -fno-pic)
            # never a GOT load. The CALL path is UNTOUCHED.
            self._e("movq ${}, %rax".format(n.name))
            return
        self._err(n, "'{}' undeclared — not a local, parameter, global or "
                  "enum constant".format(n.name), n.name)

    def _ex_unary(self, n) -> None:
        if n.op == "&":
            self._emit_addr(n.operand)
        elif n.op == "*":
            self._emit_expr(n.operand)
            ty = self._ty(n)
            if isinstance(ty, ast.ArrayType):
                # array-typed lvalue in VALUE position decays to a pointer to
                # its first element — the dereferenced ADDRESS itself (gcc:
                # &(*p) == p), never a content load of the row bytes.
                pass
            else:
                self._load(ty, "(%rax)", at=n)
        elif n.op == "-":
            if is_i128(self._decay(self._ty(n.operand))):
                self._i128_unary(n)           # measured fneg pair law
                return
            self._emit_expr(n.operand)
            self._e("negq %rax")
            self._narrow_int(self._ty(n))  # int negation wraps in 32 bits (§4)
        elif n.op == "+":
            self._emit_expr(n.operand)
        elif n.op == "~":
            if is_i128(self._decay(self._ty(n.operand))):
                self._i128_unary(n)           # measured fcomp pair law
                return
            self._emit_expr(n.operand)
            self._e("notq %rax")
        elif n.op == "!":
            self._fp_guard(self._ty(n.operand), self._int(n), n)
            self._emit_expr(n.operand)
            self._truth(n.operand)
            self._e("sete %al")
            self._e("movzbq %al, %rax")
        else:
            self._err(n, "cannot emit unary operator", n.op)

    def _ex_sizeof(self, n) -> None:
        # M4 W-V COMMIT-0: the never-completed-extern-array law (ONE
        # home, `TypeMap._sizeof_obj_law`) rides the codegen door too.
        self._sizeof_obj_law(n, n)
        self._imm(self._size(n.typ, n) if n.typ is not None
                  else self._size(self._ty(n.arg), n))

    def _ex_alignof(self, n) -> None:
        # M4 W2.5 (MC 12557): the runtime arm mirrors _ex_sizeof over the
        # SAME TypeMap._align law — one layout mechanism, both operators.
        self._imm(self._align(n.typ, n) if n.typ is not None
                  else self._align(self._ty(n.arg), n))

    _OF_SFX = {1: "b", 2: "w", 4: "l", 8: "q"}
    _OF_IDX = {8: 0, 4: 1, 1: 2, 2: 3}          # into _REGFAM tuples

    def _of_scalar(self, ty) -> bool:
        return (isinstance(ty, ast.BuiltinType)
                and ty.name in TYPE_SIZE and ty.name != "void"
                and ty.name not in ("float", "double"))

    def _ex_overflow(self, n) -> None:
        """§1 row 16 (M53): __builtin_{add,sub,mul}_overflow(a, b, &r).
        The gcc-11.4 -std=gnu89 law measured in oflo3.c/ofshape.c:
        flag = the TRUE result is outside the RESULT type (0/1 only);
        stored = low bits reinterpreted as the result. WIDTH legs (both
        operands at the result width AND same sign) ride ONE hardware op
        at that width with seto (signed) / setc (unsigned); everything
        else rides the wide path's true-arithmetic law (hi/lo range fit,
        M2 fix-g2 — the old jno mirror was dead code, see there). Values
        are INTERNED 64-bit, so the slot values ARE the true operands;
        char/short MUL rides the wide path (no imulb/imulw exist)."""
        pty = self._decay(self._ty(n.ptr))
        if not isinstance(pty, ast.PtrType):
            self._err(n, "'__builtin_{}_overflow' result argument needs a "
                      "pointer to the result type (§1 row 16)".format(n.op),
                      n.op)
        rt = self._untype(pty.inner)
        ta = self._decay(self._untype(self._ty(n.a)))
        tb = self._decay(self._untype(self._ty(n.b)))
        if not (self._of_scalar(rt) and self._of_scalar(ta)
                and self._of_scalar(tb)):
            self._err(n, "'__builtin_{}_overflow' needs scalar integer "
                      "operands and result type (§1 row 16)".format(n.op),
                      "overflow")
        w = TYPE_SIZE[rt.name]
        ru = is_unsigned(rt)
        sa = is_unsigned(ta)
        sb = is_unsigned(tb)
        # evaluate b, then a into interned slots, then the result pointer
        # (_t RESERVES the slot; the caller stores — existing convention)
        self._emit_expr(n.b)
        tb_slot = self._t()
        self._e("movq %rax, {}".format(tb_slot))
        self._emit_expr(n.a)
        ta_slot = self._t()
        self._e("movq %rax, {}".format(ta_slot))
        self._emit_expr(n.ptr)
        self._e("movq %rax, %rdx")
        self._e("movq {}, %rcx".format(tb_slot))
        self._e("movq {}, %rax".format(ta_slot))
        self._unt(2)
        case_a = (sa == sb == ru and TYPE_SIZE[ta.name] == w
                  and TYPE_SIZE[tb.name] == w
                  and not (n.op == "mul" and (w < 4 or ru)))
        ra, rc = _REGFAM["%rax"], _REGFAM["%rcx"]
        i = self._OF_IDX[w]
        if case_a:
            sfx = self._OF_SFX[w]
            if n.op == "mul":                    # signed, w>=4 (gcc shape)
                self._e("imul{} {}, {}".format(sfx, rc[i], ra[i]))
            else:
                self._e("{}{} {}, {}".format(n.op, sfx, rc[i], ra[i]))
            # b/w ops define ONLY the low byte/word and clobber FLAGS, so
            # re-INTERN %rax (the store's source contract) BEFORE reading
            # the flag — setcc survives the movsx/movzx (they don't write
            # flags). The 0/1 rides %rbx while %rax carries the value.
            if w == 1:
                self._e(("movzbl %al, %eax" if ru else "movsbq %al, %rax"))
            elif w == 2:
                self._e(("movzwq %ax, %rax" if ru else "movswq %ax, %rax"))
            self._e("set{} %bl".format("c" if ru else "o"))
            self._e("movzbl %bl, %ebx")
            self._store(rt, "(%rdx)")            # wrapped value, §1 row 16
            self._e("movq %rbx, %rax")
            return
        # ---- wide path (M2 fix-g2, MC 12460): ONE true-arithmetic law ---
        # The f1..f6 mirror was DEAD at its own core: `xorl %esi,%esi`
        # CLEARED OF before `jno` read it (measured .tmp/fixg2/dbg_add.c),
        # and MUL had no predicate at all — every mixed-shape w=8 leg
        # silently flagged 0 where gcc flags 1. The law (oflaw.c, -O0 ==
        # -Os): flag = the TRUE result of the operands' TRUE values lies
        # outside the result type; stored = low bits. Carry the true
        # result as a signed hi + 64-bit lo and fit THAT:
        #   mul: mulq gives the 128-bit product of the slot bits; for
        #        every SIGNED operand whose slot is negative, the slot
        #        carries true + 2^64, so true_hi -= the other slot.
        #   add: true_hi = CF - [sa & a<0] - [sb & b<0].
        #   sub: true_hi = -CF + [sb & b<0] - [sa & a<0].
        # fits(u)  <-> hi == 0 (& w<8: low zero-extends equal);
        # fits(s)  <-> (hi==0 && lo>=0 || hi==-1 && lo<0)
        #              (& w<8: low sign-extends equal).
        # %r8 parks the result pointer (mulq clobbers %rdx), %r9 keeps
        # the a-slot, %r10 the hi, %r11b catches CF — r8..r11 are call-
        # arg regs only, dead between this op and the store (no nested
        # emit runs here), and the w<8 f-shape check still frees %rdx.
        self._e("movq %rdx, %r8")
        self._e("movq %rax, %r9")
        if n.op == "mul":
            self._e("mulq %rcx")                # rdx:rax = slots' 128-bit
            if not sa:
                lbl = self._label("ofhi")
                self._e("testq %r9, %r9")
                self._e("jns {}".format(lbl))
                self._e("subq %rcx, %rdx")
                self._e(lbl + ":")
            if not sb:
                lbl = self._label("ofhi")
                self._e("testq %rcx, %rcx")
                self._e("jns {}".format(lbl))
                self._e("subq %r9, %rdx")
                self._e(lbl + ":")
            self._e("movq %rdx, %r10")
        else:
            self._e("addq %rcx, %rax" if n.op == "add" else "subq %rcx, %rax")
            self._e("setc %r11b")
            self._e("movzbl %r11b, %r11d")
            self._e("movq %r11, %r10")
            if n.op == "sub":
                self._e("negq %r10")
            if not sa:
                lbl = self._label("ofhi")
                self._e("testq %r9, %r9")
                self._e("jns {}".format(lbl))
                self._e("subq $1, %r10")
                self._e(lbl + ":")
            if not sb:
                lbl = self._label("ofhi")
                self._e("testq %rcx, %rcx")
                self._e("jns {}".format(lbl))
                self._e(("subq $1, %r10" if n.op == "add"
                         else "addq $1, %r10"))
                self._e(lbl + ":")
        self._e("movq %r8, %rdx")
        self._store(rt, "(%rdx)")               # low bits, §1 row 16
        # w-extend-equality templates (f-shape); no "movzlq" exists —
        # 32-bit zero-extension is the plain 32-bit MOV.
        movx = ((("movsbq %al, %rdx", "movswq %ax, %rdx",
                  "movslq %eax, %rdx") if not ru else
                 ("movzbq %al, %rdx", "movzwq %ax, %rdx",
                  "movl %eax, %edx"))[0 if w == 1 else w // 2]
                if w < 8 else None)
        l_done = self._label("oflo")
        self._e("xorl %esi, %esi")              # flag=0; no live flags now
        if ru:
            l_fit = self._label("oflo")
            self._e("testq %r10, %r10")
            self._e("jz {}".format(l_fit))
            self._e("movl $1, %esi")            # hi != 0: true out of range
            self._e("jmp {}".format(l_done))
            self._e(l_fit + ":")
            if w < 8:
                self._e(movx)
                self._e("cmpq %rdx, %rax")
                self._e("je {}".format(l_done))
                self._e("movl $1, %esi")
        else:
            l_bad = self._label("oflo")
            l_w = self._label("oflo")
            l_m1 = self._label("oflo")
            self._e("cmpq $0, %r10")
            self._e("jne {}".format(l_m1))
            self._e("testq %rax, %rax")         # hi==0: lo>=0 or > SMAX
            self._e("js {}".format(l_bad))
            self._e("jmp {}".format(l_w))
            self._e(l_m1 + ":")
            self._e("cmpq $-1, %r10")
            self._e("jne {}".format(l_bad))     # |hi| > 1: out of range
            self._e("testq %rax, %rax")         # hi==-1: lo<0 or < SMIN
            self._e("jns {}".format(l_bad))
            self._e(l_w + ":")
            if w < 8:
                self._e(movx)
                self._e("cmpq %rdx, %rax")
                self._e("je {}".format(l_done))
            else:
                self._e("jmp {}".format(l_done))
            self._e(l_bad + ":")
            self._e("movl $1, %esi")
        self._e(l_done + ":")
        self._e("movq %rsi, %rax")

    def _va_intrinsic(self, n, name) -> None:
        if name == "__builtin_va_start":
            # §2.7: gp_offset = 8×(named args), fp_offset = 48, the area
            # pointers from the prologue spill (GP-only: the fp area is
            # pinned 48, never read by va_arg in this model).
            if len(n.args) != 2:
                self._err(n, "'__builtin_va_start' takes 2 arguments "
                             "(§2.7)", name)
            fd = self.funcs.get(self.fn.name)
            named = len(fd.params) if fd is not None else 0
            self._emit_expr(n.args[0])          # %rax = &ap[0] (decay)
            # M6j (MC 12404.27 / card 13633): the >6-NAMED variadic law
            # retires the W-L LOUD-DIV twin (test_core_m4wl1 FLIPPED).
            # MEASURED (gcc 11.4, probes/p_v6a run-pair): the save area
            # holds ONLY the six register spills, so gp_offset starts at
            # min(8*named, 48) — with >6 named params EVERY GP register
            # was consumed by a named param — and the overflow area
            # starts RIGHT AFTER the named stack params, at
            # 16+8*max(named-6,0)(%rbp). The <=6 face is byte-identical
            # to the shipped law (min(8n,48)=8n, offset 16).
            gp = min(8 * named, 48)
            ovf = 16 + 8 * max(named - 6, 0)
            self._e("movl ${}, %ecx".format(gp))
            self._e("movl %ecx, {}(%rax)".format(predef.VA_GP_OFF))
            self._e("movl $48, {}(%rax)".format(predef.VA_FP_OFF))
            # overflow_arg_area (§2.14 measured geometry): caller `subq
            # $16` then reverse-pushes extras — the 7th arg sits at
            # [rsp+8] at the call ⇒ rbp+16 after the callee pushed rbp
            # (M6j: +8 per NAMED param that already rode that area).
            self._e("leaq {}(%rbp), %rcx".format(ovf))
            self._e("movq %rcx, {}(%rax)".format(predef.VA_OVF_OFF))
            self._e("leaq {}(%rbp), %rcx".format(self.fn.var_save))
            self._e("movq %rcx, {}(%rax)".format(predef.VA_RSA_OFF))
            return
        if name == "__builtin_va_end":
            if len(n.args) != 1:
                self._err(n, "'__builtin_va_end' takes 1 argument (§2.7)",
                          name)
            return                             # blcc model: no-op
        if name == "__builtin_va_copy":
            if len(n.args) != 2:
                self._err(n, "'__builtin_va_copy' takes 2 arguments "
                             "(§2.7)", name)
            self._emit_expr(n.args[1])         # src → %rax
            t = self._t()
            self._e("movq %rax, {}".format(t))
            self._emit_expr(n.args[0])         # dst → %rax
            self._e("movq {}, %rcx".format(t))
            self._unt(1)
            self._e("movq (%rcx), %rdx")       # gp+fp as one 8-byte unit
            self._e("movq %rdx, (%rax)")
            self._e("movq 8(%rcx), %rdx")
            self._e("movq %rdx, 8(%rax)")
            self._e("movq 16(%rcx), %rdx")
            self._e("movq %rdx, 16(%rax)")
            return
        # __builtin_va_arg(ap, TYPE): §2.7 pinned reads — gp_offset 0..48
        # rides the save area, then the overflow area; stride 8 per read.
        # The TYPE ARG was parsed as a type (parse interception).
        # float/double and struct (§2.7 all-GP) are LOUD, never silent.
        if len(n.args) != 2:
            self._err(n, "'__builtin_va_arg' takes 2 arguments (§2.7)",
                      "__builtin_va_arg")
        ty = self._decay(self._untype(n.args[1]))
        if isinstance(ty, ast.BuiltinType) and ty.name in ("float",
                                                           "double"):
            self._err(n, "va_arg of 'float'/'double' is not in the subset "
                         "— the tree has ZERO FP va args (§2.7)", "float")
        if isinstance(ty, ast.StructType):
            self._err(n, "va_arg of a 'struct' type breaks the 8-byte-slot "
                         "model (§2.7 all-GP)", "struct")
        sz = self._size(ty, n)
        if sz > 8:
            self._err(n, "va_arg type wider than 8 bytes is beyond the "
                         "GP-slot model (§2.7)", "__builtin_va_arg")
        self._emit_expr(n.args[0])             # %rax = &ap[0]
        self._e("movq %rax, %rsi")
        self._e("movl {}(%rax), %ecx".format(predef.VA_GP_OFF))
        lab_ovf = self._label("va")
        lab_end = self._label("va")
        self._e("cmpl $48, %ecx")
        self._e("jge {}".format(lab_ovf))
        self._e("movq {}(%rsi), %rdx".format(predef.VA_RSA_OFF))
        self._e("addq %rcx, %rdx")
        self._load(ty, "(%rdx)", n)
        self._e("addq $8, {}(%rsi)".format(predef.VA_GP_OFF))
        self._e("jmp {}".format(lab_end))
        self.fn.lines.append("{}:".format(lab_ovf))
        self._e("movq {}(%rsi), %rdx".format(predef.VA_OVF_OFF))
        self._load(ty, "(%rdx)", n)
        self._e("addq $8, {}(%rsi)".format(predef.VA_OVF_OFF))
        self.fn.lines.append("{}:".format(lab_end))

    def _frame_level0(self, n, name, line):
        """§1 row 19: level 0 ONLY. blcc's frame model (pushq %rbp;
        movq %rsp,%rbp) puts the return address at 8(%rbp) and the frame
        base in %rbp — the same slot gcc's frame-pointer layout uses,
        which the run-pair pins. Levels >= 1 walk the caller chain and
        stay §5-DEFER (LOUD)."""
        if len(n.args) != 1:
            self._err(n, "'{}' takes exactly 1 argument (§1 row 19)"
                      .format(name), name)
        try:
            lvl = self._fold_ice(n.args[0], n)
        except Exception:
            lvl = None
        if lvl != 0:
            self._err(n, "'{}' levels above 0 are not in the subset (§5)"
                      .format(name), name)
        self._e(line)

    def _ex_call(self, n) -> None:
        if not isinstance(n.callee, ast.Ident):
            # M4 W3 (MC 12563) §2: the TARGET is an expression value —
            # the indirect arm (deref form, member, slot, cast).
            self._ex_call_ind(n)
            return
        name = n.callee.name
        if self._discarded_parent and self._w20c_discard_call(name, n):
            # M4 W20c D-A2 (MC 12404.2.232 / card 13272): the value is
            # DROPPED here (the shipped W-V context is the ONLY door) and
            # the body touches nothing — the oracle's own discarded
            # evaluation, emitted by no -Os compiler. See
            # `codegen._w20c_discard_call` for the law and its homes.
            return
        if getattr(self, "_w20d_facts", None) is not None \
                and not (name in BUILTINS or name in predef.MEM_FOLDS
                         or name in predef.MEM_PLAIN
                         or name in predef.VA_FOLDS
                         or name in predef.INTRINSIC_FOLDS
                         or name.startswith("__builtin")
                         or name in self._inl_map):
            # M4 W20d D-E2 positional kill: a REAL call is opaque — it
            # could write whatever the guard read. The fact dies HERE,
            # where the call happens (never preemptively at the splice
            # entry: the guard call inside the clone folds FIRST).
            self._w20d_facts = None
            self._w20d_killn += 1
        fd_inl = self._inl_map.get(name)
        if fd_inl is not None:
            # M4 W-R (MC 12714): THE VALUE SEAM of the same inline pass —
            # the body splices HERE, the epilogue pattern leaves the value
            # in %rax at statement boundaries (§2.4, the house law the
            # real call already rode). Params copy-in left-to-right — the
            # ORDER-UNDEFINED twin values STAND (row i15: blcc 21, gcc 12
            # unchanged). VOID returns splice HERE TOO since M4b W5 (card
            # 12957): the W-R fallthrough ("a void return used as a value
            # falls through") emitted a `call` against a copy THIS PASS
            # DISCARDS — the K1d dangling class (mm/memory.c's
            # `? native_pgd_clear(pgd) : 0` arm ×4). The call site
            # retires ALONGSIDE the copy — retire-or-splice, the inliner
            # owns BOTH sides (m4-way-sims.md §4 correction 1). The value
            # a discarded void arm "produces" is whatever the callee left
            # in %rax — the spliced body answers exactly what the shipped
            # call answered. A callee outside `_inl_map` (universe MISS,
            # extern decl) keeps today's call+copy posture untouched.
            self._splice_call(n)
            return
        if (name not in self.sigs and name not in BUILTINS
                and name not in predef.MEM_FOLDS
                and name not in predef.MEM_PLAIN
                and name not in predef.VA_FOLDS
                and name not in predef.INTRINSIC_FOLDS
                and not name.startswith("__builtin")):
            self._ex_call_ind(n)               # §2 R1: fn-ptr VARIABLE
            return
        if name in predef.VA_FOLDS:
            # §2.7: the four va intrinsics — never a symbol, never a
            # sigs entry; emitted here from the pinned field layout.
            self._va_intrinsic(n, name)
            return
        if self._is_mem_fold(name):
            # §2.17: mem* SIZE-CLASS fold — never a symbol; every spelling
            # with no visible in-TU DEFINITION expands inline here.
            self._mem_fold(n)
            return
        if name == "__builtin_types_compatible_p":
            # §2.12 IDENTITY FOLD: resolve the two type arguments (they are
            # TYPE nodes, carried in place of expressions — parse-time
            # interception) and emit the constant 0/1. `__same_type`
            # (compiler_types.h:250) rides this exact fold.
            if len(n.args) != 2:
                self._err(n, "'__builtin_types_compatible_p' takes exactly "
                          "2 arguments (§2.12)", name)
            self._imm(1 if self._types_compatible(n.args[0], n.args[1])
                      else 0)
            return
        if name in ("__builtin_bswap16", "__builtin_bswap32",
                    "__builtin_bswap64", "__builtin_ctz", "__builtin_ctzll",
                    "__builtin_clz", "__builtin_clzll",
                    "__builtin_ffs"):
            # §1 row 19 bit-manipulation intrinsics. Sequences are the
            # x86-64 primitives gcc itself lowers these to (operand in
            # %rax, result in %rax; run-pairs in test_core_m2_intrinsics).
            if len(n.args) != 1:
                self._err(n, "'{}' takes exactly 1 argument (§1 row 19)"
                          .format(name), name)
            self._emit_expr(n.args[0])
            if name == "__builtin_bswap16":
                self._e("movzwl %ax, %eax")
                self._e("rorw $8, %ax")
            elif name == "__builtin_bswap32":
                self._e("bswapl %eax")
            elif name == "__builtin_bswap64":
                self._e("bswapq %rax")
            elif name == "__builtin_ctz":
                self._e("bsrl %eax, %eax")       # 0-input = UB (gcc too)
            elif name == "__builtin_ctzll":
                self._e("bsfq %rax, %rax")
            elif name == "__builtin_clz":
                self._e("bsrl %eax, %ecx")
                self._e("movl $31, %eax")
                self._e("subl %ecx, %eax")
            elif name == "__builtin_ffs":
                # M6j (card 13633): gcc's own law — 0 input IS 0 (defined,
                # not UB), else bsf+1. Leg m6j_e12b run-pair vs the oracle.
                l0 = self._label("ffs0")
                l1 = self._label("ffs1")
                self._e("testl %eax, %eax")
                self._e("jz {}".format(l0))
                self._e("bsfl %eax, %eax")
                self._e("incl %eax")
                self._e("jmp {}".format(l1))
                self.fn.lines.append("{}:".format(l0))
                self._e("xorl %eax, %eax")
                self.fn.lines.append("{}:".format(l1))
            else:
                self._e("bsrq %rax, %rcx")
                self._e("movl $63, %eax")
                self._e("subl %ecx, %eax")
            return
        if name == "__builtin_add_overflow_p":
            # M6k K-1 (card 13665 / MC 12404.28): the RUNTIME door of
            # the ONE add-overflow law (bounds home `_aop_bounds`; the
            # constant fold at type_map answers the same question).
            # i915_utils.h:86 `add_overflows_t` =
            # `__builtin_add_overflow_p((A), (B), (T)0)`. The rewrite
            # is the SHIPPED i128 lowering (M4 W-B, MC 12596 — the
            # pair-cmp/cast family; own hands p_i128.c: the exact
            # tree below COMPILES AT BASE and the e01 run-pair carries
            # the truth table): cast both operands to SIGNED __int128
            # (the mathematical embedding: sign-extend signed,
            # zero-extend unsigned), sum, compare against the type's
            # bounds — `sum > (i128)UMAX | (signed: sum < SMIN)`, the
            # unsigned lower bound being `sum < 0` (the MEASURED row-4
            # law: a negative operand into an unsigned witness answers
            # only when the SUM is negative). Purity gate (the shipped
            # `_fold_pure` question, no second oracle): `||`
            # re-evaluates its arms, so an operand WITH effects stays
            # the named LOUD — volume 0 in the defconfig universe
            # (i915's operands: a pure member load, a local copy).
            # nm parity: no `__builtin_add_overflow_p` symbol exists
            # (m6k_e03, the m6j L-6 law).
            if len(n.args) != 3:
                self._err(n, "'__builtin_add_overflow_p' takes exactly "
                          "3 arguments (§6 table, card 13665)", name)
            w, sgn = self._aop_bounds(self._ty(n.args[2]), n)
            if not (_fold_pure(n.args[0], self)
                    and _fold_pure(n.args[1], self)):
                self._err(n, "'__builtin_add_overflow_p' operands with "
                          "effects (call/inc/dec) are the named LOUD — "
                          "the || rewrite re-evaluates (§6, card 13665)",
                          name)
            f, l, c = n.file, n.line, n.col
            i128 = ast.BuiltinType(f, l, c, "__int128")
            suma = ast.Cast(f, l, c, i128, n.args[0])
            sumb = ast.Cast(f, l, c, i128, n.args[1])
            tot = ast.Binary(f, l, c, "+", suma, sumb)
            if sgn:
                hi = (1 << (8 * w - 1)) - 1
                lo = -(1 << (8 * w - 1))
                cmp1 = ast.Binary(f, l, c, ">", tot,
                                  ast.IntLit(f, l, c, hi, "long"))
                cmp2 = ast.Binary(f, l, c, "<", tot,
                                  ast.IntLit(f, l, c, lo, "long"))
                pred = ast.Binary(f, l, c, "||", cmp1, cmp2)
            else:
                umax = (1 << 8 * w) - 1
                cmp1 = ast.Binary(f, l, c, ">", tot,
                                  ast.IntLit(f, l, c, umax,
                                             "unsigned long"))
                cmp2 = ast.Binary(f, l, c, "<", tot, ast.IntLit(f, l, c, 0))
                pred = ast.Binary(f, l, c, "||", cmp1, cmp2)
            self._emit_expr(pred)
            return
        if name == "__builtin_unreachable":
            # §1 row 19: the hint emits NOTHING (gcc -Os measured: zero
            # instructions); UB if reached, and blcc does not optimize on
            # the hint — the run-pair legs never reach it.
            if n.args:
                self._err(n, "'__builtin_unreachable' takes no arguments "
                          "(§1 row 19)", name)
            self._imm(0)
            return
        if name == "__builtin_prefetch":
            # §1 row 19: pure hint — gcc emits no code and does not
            # evaluate the address operand's side effects.
            if not 1 <= len(n.args) <= 3:
                self._err(n, "'__builtin_prefetch' takes 1-3 arguments "
                          "(§1 row 19)", name)
            self._imm(0)
            return
        if name == "__builtin_return_address":
            self._frame_level0(n, name, "movq 8(%rbp), %rax")
            return
        if name == "__builtin_frame_address":
            self._frame_level0(n, name, "movq %rbp, %rax")
            return
        variadic = False
        if (name in BUILTINS and name not in self.sigs
                and name not in getattr(self.fn, "locals", {})):
            # M4 W3 COMMIT-0 (MC 12563): the WINNER law — a re-declared
            # builtin TYPES and ARITIES from the user prototype (measured
            # int-strlen call rides the int→long sign-extend); the §6
            # table answers only the UNDECLARED spelling.
            want = BUILTINS[name][0]
            sret_sz = None
        else:
            params, ret, variadic = self.sigs[name]
            want = len(params)
            # M4 W-M (MC 12670): the §5 struct-return CALL wall is the
            # caller-temp mechanism now (the size class decides the
            # shape; tests/test_core_m4wm2.py). An fp-bearing struct is
            # the SSE-class LOUD-DIV twin (the definition door checks
            # too — an extern-only declaration reaches it HERE); a
            # struct from a VARIADIC call is a named LOUD twin (the
            # `%al=0` vector law and a pair-class return would fight
            # over %rax; 706-stream volume 0).
            sret_sz = (self._size(self._decay(ret), n)
                       if isinstance(self._decay(ret), ast.StructType)
                       else None)
            if sret_sz is not None and variadic:
                self._err(n, "a 'struct' returned by a variadic call is "
                          "not in the subset (§2.14 LOUD-DIV twin)", name)
            if sret_sz is not None and self._struct_has_fp(
                    self._decay(ret)):
                self._err(n, "an SSE-class 'struct' returned by value "
                          "(float/double member) is not in the GP-only "
                          "subset (§1 row 14)", name)
        if variadic:
            # §1 row 17 caller side + §2.14: fewer than the NAMED
            # parameters is LOUD; the extras must be scalar (§2.14 NEG
            # legs measured at −Os AND −mno-sse: a float/double extra has
            # no GP-only representation — §1 row 14, float STORAGE only;
            # a struct/union extra SPLITS across classes and breaks the
            # one-8-byte-slot model).
            if len(n.args) < want:
                self._err(n, "call to variadic '{}' passes {} argument(s); "
                          "the declaration names {} (§2.14)".format(
                              name, len(n.args), want), name)
            for a in n.args[want:]:
                ety = self._decay(self._ty(a))
                if isinstance(ety, ast.BuiltinType) and ety.name in (
                        "float", "double"):
                    self._err(n, "float/double variadic extra argument at "
                              "'{}' is not in the subset (§2.14)".format(
                                  name), "float")
                if isinstance(ety, ast.StructType):
                    self._err(n, "struct/union variadic extra argument at "
                              "'{}' breaks the 8-byte-slot model "
                              "(§2.14)".format(name), "struct")
        else:
            if len(n.args) != want:
                self._err(n, "call to '{}' has {} argument(s), the "
                          "declaration takes {} (§4)".format(
                              name, len(n.args), want), name)
            # M4 W-L (MC 12665): FIXED-arity >6 SHIPS — the M48 residual
            # died with the measured stack-passing law (gate table in
            # tests/test_core_m4wl0.py); args 7+ ride _stage_call's block.
        # M4 W3 COMMIT-0: the WINNER law — a re-declared builtin stages
        # and converts through the USER prototype (same precedence).
        decl_params = (self.sigs[name][0]
                       if name not in BUILTINS or name in self.sigs
                       else None)
        sret_off = self._sret_pre(sret_sz, self._decay(ret), n) \
            if sret_sz is not None else None
        # M6j (MC 12404.27): nm-parity rewrite — __builtin_strcmp CALLS
        # the `strcmp` symbol (measured gcc nm; leg m6j_e41).
        self._stage_call(n.args, want, decl_params, variadic,
                         CALL_SYMBOLS.get(name, name),
                         hidden=sret_off if sret_sz and sret_sz > 16
                         else None)
        if sret_sz is not None:
            self._sret_post(sret_sz, sret_off)

    # -- staging + call tail: ONE mechanism for named AND indirect calls ----

    def _sret_pre(self, sret_sz, ret_ty, n):
        """M4 W-M (MC 12670) caller step 1: ONE `sizeof`-byte RESULT
        slot on the frame — the address the MEMORY class (>16) stages
        as a hidden FIRST argument inside _stage_call (it consumes
        %rdi and shifts the callee's GP ladder by one — measured mem17:
        args 1..5 ride rsi..r9, arg 6+ hit the stack early; the W-L
        push block COUNTS the hidden slot, so the pad law holds)."""
        return self._slot(ret_ty, n)

    def _sret_post(self, sret_sz, off):
        """M4 W-M caller step 2 (AFTER the call): the register classes
        spill %rax(:rdx) INTO the temp — blcc's spill-to-slot form, the
        named shape superset of gcc's register-form carry (W-L
        precedent, value-equal, run-pair pinned); the MEMORY class was
        written IN PLACE through the hidden pointer already. The call
        expression answers with the result ADDRESS — the shipped W-H
        source-address/block-copy law takes it from there."""
        if sret_sz <= 16:
            self._e("movq %rax, {}(%rbp)".format(off))
            if sret_sz > 8:
                self._e("movq %rdx, {}(%rbp)".format(off + 8))
        self._e("leaq {}(%rbp), %rax".format(off))

    def _stage_call(self, args, want, decl_params, variadic, call_arm,
                    target=None, hidden=None) -> None:
        """§2.14 caller sequence, the single home of: args → temps →
        rdi/rsi/rdx/rcx/r8/r9, the args-7+ stack block (M4 W-L: fixed
        arity AND variadic), `%al = 0` on a variadic call, and the `call`
        itself. `call_arm` is the operand
        text ("add" for the direct arm — the shipped R_X86_64_PLT32
        shape; "*%r10" / "*%rax" for the indirect arms of M4 W3).

        THE TARGET LAW (M4 W3-fix MC 12573, gate classes C1/C2): when
        `target` is set (an indirect call), the callee EXPRESSION is
        evaluated FIRST — it may clobber anything, because nothing is
        staged yet — and its ADDRESS is materialized into a pool temp
        that arg staging cannot reach; only the final MOVE slot→reg
        rides the tail, AFTER the arg-register staging (§2 R6's letter:
        the target MOVE happens after arg staging). Both earlier
        placements were SILENT-CORRUPTION classes measured by the gate:
        evaluating the target AFTER the REG_ARGS loads let the
        addressing/arithmetic machinery clobber %rcx/%rdx/%r8/%r9 —
        staged args 3..6 (C1: `tbl[i].fn(1,2,3,4)` dispatched with arg4
        = the base address; a div-bearing target kills arg3 at arity 3);
        and pre-loading %r10 for the variadic arm let a NESTED call
        inside the args rewrite %r10 — a silent CALLEE SWAP (C2). The
        push block moves %rsp, so the variadic overflow arm addresses
        the target slot through the SAME +16+8*extras shift law as the
        pushed arg slots and re-materializes the register there. This IS
        the measured gcc law: the oracle stages the callee address in a
        stack slot and re-materializes the register at the call —
        evaluation order (target vs args) is UNSPECIFIED in C; blcc's
        law now reads target-ADDRESS-FIRST, a consistent, clobber-free
        choice."""
        tgt_slot = None
        tgt_reg = None
        if target is not None:
            tgt_reg = call_arm[1:]                  # "*%rax" → "%rax"
            self._emit_expr(target)                 # → %rax: the address
            tgt_slot = self._t()                    # held until the tail
            self._e("movq %rax, {}".format(tgt_slot))
        slots = []
        stacked_only = set()   # M4 W-X: ARGW positions of MEMORY args —
        # a MEMORY arg's EVERY word stacks, the GP ladder never touches
        # them (l02/l03 measured: the ladder is INDEPENDENT of stacked
        # MEMORY args).
        # temp slots of THIS call start at fn.temp_top + 1 — a nested call
        # evaluated after another temp (e.g. `a*100 + f(...)`) is NOT based
        # at T1; the stack-push addressing below must honour the base.
        slot_base = self.fn.temp_top
        # M4 W-M (MC 12670): the hidden struct-result pointer enters as
        # the FIRST temp of THIS call (physical 8*(slot_base+1) — the
        # push-source formula below counts it in its list position, the
        # SAME law as an argument), consuming %rdi; the GP ladder shifts
        # and the >6 block counts it toward K (pad law unchanged).
        argw = []          # M4 W-M: GP/stack width per ARGUMENT (1
        # scalar or ≤8-struct, 2 for an INTEGER PAIR 9..16) — the
        # symmetric twin of the callee's ladder; the no-split boundary
        # below walks it.
        if hidden is not None:
            self._e("leaq {}(%rbp), %rax".format(hidden))
            ht = self._t()
            self._e("movq %rax, {}".format(ht))
            slots.append(ht)
            argw.append(1)
        for idx, a in enumerate(args):
            if is_i128(self._decay(self._ty(a))):
                self._i128_byval_guard(a, "as a call argument")
            named = decl_params is not None and idx < want
            if named:
                self._fp_guard(self._ty(a), decl_params[idx].type, a)
            aty = self._decay(decl_params[idx].type) if named \
                else self._decay(self._ty(a))
            # M4 W-X (MC 12756) door-widen, l21 MEASURED: the §5 by-value
            # door UNWRAPS a top-level qualifier — gcc folds `const struct
            # S14 s` identically to `struct S14 s` (l21 run-pair rc14).
            # A QUALIFIED fp spine stays LOUD: the _fp_guard above runs
            # PRE-unwrap and the shipped §1-row-14 DEFERDED sentence
            # answers (l22 `volatile double` twin pinned), so widening
            # cannot smuggle an fp arm through the door.
            if isinstance(aty, ast.Qualified):
                aty = aty.inner
            if isinstance(aty, ast.StructType):
                # M4 W-M COMMIT-4 by-value arg law (bp2 arrival table):
                # source ADDRESS, load LOW word (one GP for ≤8) and
                # HIGH word (9..16 → the pair, low staged FIRST).
                # fp-member, union and NO-named-param (unprototyped/
                # builtin) cases keep the §5 LOUD wall — the named twins
                # with the measured gcc behaviour in the leg docstrings.
                # M4 W-X (MC 12756): MEMORY (>16) ships here too — the
                # size-class EXTENSION of this same law home (the ≤16
                # pair arm unchanged, see the MEMORY branch).
                # M4 W18 D1 (MC 12404.2.225, THE PIN SITE): the UNION
                # exclusion retires for the MEASURED closed set (census:
                # sigval_t/l1_cache/sctp_cmsg_t one-word, inet_addr/
                # entry_union pair, devlink_param_value/apic_ir MEMORY —
                # all INTEGER-class, all shipped size classes; gcc-twin
                # run-pair receipts v01..v05). A SysV INTEGER-class union
                # is copied WORD-WISE exactly like the struct twin —
                # `_struct_has_fp` walks union MEMBERS, so an fp union
                # (SSE class, outside the set) keeps this sentence
                # VERBATIM, and NO-named (unprototyped/builtin) keeps it
                # by the shipped `named` guard. Blanket law NO: this is
                # the same word-copy home the struct crowd already rides.
                if not named or self._struct_has_fp(aty):
                    self._err(a, "'struct' passed by value is 'struct "
                              "assignment' (§5) — pass a pointer", "call")
                if self._size(aty, a) > 16:
                    # M4 W-X THE MEMORY LAW (MC 12756; measured gcc -Os
                    # battery m4-wx-sims.md §1, 22 rows + l21/l22,
                    # DIVERGE=0 — W-M's named KEEP "the multi-participant
                    # stack law", shipped by NAME at its measurement):
                    # the arg consumes ceil(size/8) ASCENDING 8-byte
                    # incoming words, takes NO GP and flips NO ladder
                    # boundary (l02/l03: `f(struct20 m, long b)` keeps b
                    # on %rdi; l08: GP exhaustion AFTER the struct still
                    # stacks normally), pad parity COUNTS every MEMORY
                    # word (l05), a hidden sret occupies %rdi FIRST
                    # (l06). The caller stages each word into a pool
                    # temp (the shipped W3/S16 staging-then-push shape,
                    # never push-from-arg), tail bytes zero-extended and
                    # byte-exact THROUGH the stack (l16; args are
                    # memory-visible l17). KEEP-LOUD: a >8-alignment
                    # struct needs stack alignment blcc does not model
                    # (l09, census volume 0) — LOUD BY NAME, never a
                    # silent mis-slot.
                    asz = self._size(aty, a)
                    if self._align(aty, a) > 8:
                        self._err(a, "'struct' passed by value needs 16-"
                                  "byte stack alignment — not modelled "
                                  "(W-X KEEP-law)", "call")
                    full, tail = asz // 8, asz % 8
                    nword = full + (1 if tail else 0)
                    self._emit_addr(a)
                    for w_i in range(nword):
                        t = self._t()
                        if w_i < full:
                            # mem→temp rides %rcx, the shipped pair arm
                            # one line above (nothing else is live
                            # across these moves).
                            self._e("movq {}(%rax), %rcx".format(8 * w_i))
                            self._e("movq %rcx, {}".format(t))
                        else:
                            self._e("movq $0, {}".format(t))
                            off_b, base = _rsp_slot(t)
                            for b_i in range(tail):
                                self._e("movzbq {}(%rax), %rcx".format(
                                    full * 8 + b_i))
                                self._e("movb %cl, {}{}".format(
                                    off_b + b_i, base))
                        slots.append(t)
                    stacked_only.add(len(argw))   # ARGW position: the
                    argw.append(nword)            # WHOLE arg is stacked
                    continue
                self._emit_addr(a)
                # mem→temp rides %rcx (nothing else is live across
                # these two moves — the staged values live in SLOTS;
                # %rax KEEPS the address for the high half).
                t = self._t()
                self._e("movq (%rax), %rcx")
                self._e("movq %rcx, {}".format(t))
                slots.append(t)
                if self._size(aty, a) > 8:
                    t2 = self._t()
                    self._e("movq 8(%rax), %rcx")
                    self._e("movq %rcx, {}".format(t2))
                    slots.append(t2)
                    argw.append(2)
                else:
                    argw.append(1)
                continue
            if isinstance(aty, ast.PtrType):
                # M4 W21b CALL-ARG leg of the MIXED-REGIME law (MC 13375,
                # boot-11): a bare global decay handed to a POINTER
                # parameter in .head.text is a caller leg of the same
                # runtime chain — blcc never inlines fixup_pointer, so
                # the arg arrives in the regime its body computes in
                # (COMMIT-3's &-door already gives the address-of form).
                # At 64deb1a link-arg + link-body cancelled into an
                # accidentally-correct GDTR; COMMIT-4's runtime body
                # made the link arg poison it (boot-11 #PF, CR2 =
                # startup_gdt link + 0x18).
                self._runtime_pair += 1
                try:
                    self._emit_expr(a)
                finally:
                    self._runtime_pair -= 1
            else:
                self._emit_expr(a)
            if named:
                self._convert(decl_params[idx].type, a)  # §2.2 conversion
            t = self._t()
            self._e("movq %rax, {}".format(t))
            slots.append(t)
            argw.append(1)
        # THE NO-SPLIT BOUNDARY (symmetric with the callee's stacked
        # flag): walk the arg widths; the first arg that does not FIT
        # wholly in the GP door stacks — and it plus EVERY later arg
        # stack, in slot order. nreg = leading slots that ride GP.
        # M4 W-X: a MEMORY arg (stacked_only) never rides GP and never
        # FLIPS the boundary — later scalars still fill the ladder
        # (l02/l03: MEMORY then scalar b → b rides %rdi; l03: scalar,
        # MEMORY, scalar → both scalars on GP, struct words BETWEEN
        # them on the stack). The walk plans ONE GP per non-MEMORY slot
        # word; `stacked` keeps its shipped meaning for scalars.
        nreg, stacked = 0, False
        gp_plan = []          # per SLOT: GP index or None (stacked)
        _wi = 0               # ARGW position (MEMORY args span nword)
        for w in argw:
            if _wi in stacked_only:
                gp_plan.extend([None] * w)      # whole arg: stack-only
            elif stacked or nreg + w > 6:
                stacked = True
                gp_plan.extend([None] * w)
            else:
                gp_plan.extend(nreg + i for i in range(w))
                nreg += w
            _wi += 1
        stacked_idx = [i for i, g in enumerate(gp_plan) if g is None]
        if len(slots) > 6 or stacked_idx:
            # M4 W-L (MC 12665): the §2.14 push block IS the block for
            # EVERY >6 call, fixed arity AND variadic (gate MC 12664 F-7:
            # a wall-flip alone ICEd 90/90 — the 335 print_hex_dump_debug
            # first-blockers need this real law). MEASURED (gcc -Os kernel
            # recipe, two-TU table in tests/test_core_m4wl0.py): args 1..6
            # ride rdi..r9; args 7+ go into 8-byte stack slots pushed in
            # REVERSE order (arg 7 LOWEST, right at the return address,
            # where the rbp-frame callee reads it at 16(%rbp)+8i and the
            # §2.7 va_arg switch reads forward from rbp+16); rsp must be
            # 16-aligned AT the call instruction — with blcc's phase
            # (rsp ≡ 0 after pushq %rbp + a 16-multiple frame) the pad is
            # 16 bytes for an EVEN number of stack args — the shipped §2.14
            # sequence, byte-identical, M2 pins intact — and 8 for an ODD
            # one (the old fixed $16 left rsp ≡ 8 at odd-K calls: invisible
            # to GP-only kernel callees, WRONG to any SSE one — the
            # alignment law now holds at every call site, pinned by
            # test_wl1_alignment_invariant_leg). `%al = 0` stays EXCLUSIVE
            # to the variadic arm (the §2.14 pin); one addq restores
            # pad + slots after the call.
            # M4 W-X: the PAD law counts STACKED WORDS (l05 measured:
            # pad parity COUNTS MEMORY words), and the GP move rides
            # the per-slot plan, not the leading index (a MEMORY arg
            # interleaves with GP scalars, l03).
            k = len(stacked_idx)
            pad = 8 if k & 1 else 16
            for idx, g in enumerate(gp_plan):
                if g is not None:
                    self._e("movq {}, {}".format(slots[idx], REG_ARGS[g]))
            self._e("subq ${}, %rsp".format(pad))
            for m, idx in enumerate(reversed(stacked_idx)):
                off = 8 * (slot_base + idx + 1) + pad + 8 * m
                # push-from-memory: a scratch register would clobber a
                # live arg slot (rdi..r9 still hold args 1..6 here).
                self._e("pushq {}(%rsp)".format(off))
            if tgt_slot is not None:
                # C2 fix: re-materialize the callee register AFTER the
                # %rsp shift — the target slot moved with the frame
                # (same shift law as the pushes above), and no nested
                # call can run between this mov and the call.
                self._e("movq {}(%rsp), {}".format(
                    8 * slot_base + pad + 8 * k, tgt_reg))
            if variadic:
                self._e("xorl %eax, %eax")
            self._e("call {}".format(call_arm))
            self._e("addq ${}, %rsp".format(pad + 8 * k))
            self._unt(len(slots) + (1 if tgt_slot is not None else 0))
            return
        for i, t in enumerate(slots):
            self._e("movq {}, {}".format(t, REG_ARGS[i]))
        self._unt(len(slots))
        if variadic:
            # §2.14: the vector-register count — GP-only universe ⇒ 0,
            # pinned on EVERY variadic call site (call3 leg).
            self._e("xorl %eax, %eax")
        if tgt_slot is not None:
            # THE TARGET LAW's tail: the slot→reg move is the LAST
            # emission before `call *%reg` — after the REG_ARGS loads,
            # so no target addressing can reach a staged arg.
            self._e("movq {}, {}".format(tgt_slot, tgt_reg))
            self._unt(1)
        self._e("call {}".format(call_arm))

    def _ex_call_ind(self, n) -> None:
        """M4 W3 (MC 12563) §2 R1–R10: the INDIRECT CALL — the target is
        a VALUE (fn-ptr variable / `(*fp)` designator / table slot /
        struct member). The arity, §2.14 scalar-extra and >6-§6-ABI law
        all ride the TARGET FuncType, identical to the named arm; the
        ADDRESSING differs (measured gcc -O0 oracle, .tmp/m4-w3/indir.s):
        the callee reaches a scratch register and the call is
        `call *%reg` — a named call emits the R_X86_64_PLT32 relocation,
        an indirect call emits NO call-site relocation at all (the two
        shapes are pinned apart in tests/test_core_m4w3_ind.py)."""
        tgt = self._decay(self._ty(n.callee))
        if isinstance(tgt, ast.PtrType) and \
                isinstance(tgt.inner, ast.FuncType):
            ft = tgt.inner
        elif isinstance(tgt, ast.FuncType):
            ft = tgt
        else:
            # M4 W-AF COMMIT-0 (MC 12404.2.144 / job 12831, W-AE gate
            # F-2 P1): the "(§8 — gcc rc1 twin)" oracle tag is RETRACTED
            # at THIS home. Reaching it means the parse-side light
            # mirror said the target is callable while codegen's own
            # _decay/_ty view disagrees — a per-shape MISMATCH whose gcc
            # posture is UNMEASURED as a twin (the {T}-arm instrumented
            # pass of arch_x86_events_core.c.i lands HERE on the corpus
            # site, and that site is gcc rc0 — W-AF receipt). Refusal
            # stands, blcc-only, until the {TF} arms of this wave land.
            self._err(n, "called object is not a 'function' or a 'function "
                      "pointer' (§8 — blcc-only: parse-mirror and codegen "
                      "type views disagree; rc1 twin UNMEASURED here)",
                      "call")
        want = len(ft.params)
        # `(*fp)(x)` IS `fp(x)` (measured rc0, the pointer law): a
        # deref whose expression TYPES as a FuncType is the function
        # DESIGNATOR — the star folds through the decay and must NOT
        # emit a memory load (a second load would chase the target's
        # first word — a segfault, not a call).
        ce = n.callee
        while isinstance(ce, ast.Unary) and ce.op == "*" \
                and isinstance(self._ty(ce), ast.FuncType):
            ce = ce.operand
        # M4 W-M (MC 12670): the indirect arm rides the SAME caller-temp
        # mechanism (the TARGET law untouched — the target is evaluated
        # into its pool temp before ANY staging, hidden slot included).
        sret_sz = (self._size(self._decay(ft.ret), n)
                   if isinstance(self._decay(ft.ret), ast.StructType)
                   else None)
        if sret_sz is not None and ft.variadic:
            self._err(n, "a 'struct' returned by a variadic call is "
                      "not in the subset (§2.14 LOUD-DIV twin)",
                      "function pointer")
        if sret_sz is not None and self._struct_has_fp(
                self._decay(ft.ret)):
            self._err(n, "an SSE-class 'struct' returned by value "
                      "(float/double member) is not in the GP-only "
                      "subset (§1 row 14)", ft.ret.tag or "struct")
        if ft.variadic:
            if len(n.args) < want:
                self._err(n, "variadic 'function pointer' call passes {} "
                          "argument(s); the target names {} (§2.14)".format(
                              len(n.args), want), "function pointer")
            for a in n.args[want:]:
                ety = self._decay(self._ty(a))
                if isinstance(ety, ast.BuiltinType) and ety.name in (
                        "float", "double"):
                    self._err(n, "float/double variadic extra argument at a "
                              "'function pointer' call is not in the subset "
                              "(§2.14)", "float")
                if isinstance(ety, ast.StructType):
                    self._err(n, "struct/union variadic extra argument "
                              "breaks the 8-byte-slot model (§2.14)",
                              "struct")
        else:
            if len(n.args) != want:
                self._err(n, "'function pointer' call has {} argument(s), "
                          "the target takes {} (§4)".format(
                              len(n.args), want), "function pointer")
            # M4 W-L (MC 12665): >6 FIXED arity ships on the indirect arm
            # too — the ONE _stage_call block serves both (the gate's C1/
            # C2 target law untouched: the target is still evaluated into
            # its pool temp before any staging).
        sret_off = self._sret_pre(sret_sz, self._decay(ft.ret), n) \
            if sret_sz is not None else None
        hidden = sret_off if sret_sz and sret_sz > 16 else None
        if ft.variadic:
            # §2 R5: the variadic target rides %r10 — the TARGET LAW in
            # _stage_call materializes it into a pool temp BEFORE the
            # args and re-loads %r10 immediately before `call *%r10`
            # (a nested call in the args must not be able to rewrite
            # the callee — gate class C2).
            self._stage_call(n.args, want, ft.params, True, "*%r10",
                             target=ce, hidden=hidden)
        else:
            self._stage_call(n.args, want, ft.params, False, "*%rax",
                             target=ce, hidden=hidden)
        if sret_sz is not None:
            self._sret_post(sret_sz, sret_off)

    def _ex_cast(self, n) -> None:
        # M4 W-B (MC 12596): a Cast with a 128-bit side rides the pair law
        # module — trunc = the measured LOW-limb movq, widening = the
        # measured lo/hi pair; same-type 128 casts are a no-op passthrough.
        nty = self._decay(n.type)
        if is_i128(nty) or is_i128(self._decay(self._ty(n.operand))):
            self._fp_guard(self._ty(n.operand), n.type, n)
            self._i128_cast(n)
            return
        if (self._discarded_parent and isinstance(nty, ast.BuiltinType)
                and nty.name == "void"):
            # M4 W11 COMMIT-1b (MC 12404.2.195): a cast-to-void DROPS the
            # operand's value BY TYPE LAW — no value can escape `(void)`,
            # so the caller's discard context INHERITS through this one
            # level (the W-V e19 arm-inheritance posture at the cond-arm
            # home). This is the last level the `(void)(STEP)` iterate_*
            # spine of lib/iov_iter.c (_copy_to_iter :619, the NAMED
            # volume-1 §1c over-refusal) needs to reach its group/ternary
            # tail; non-void casts ride the shipped path untouched.
            self._discarding = True
        self._fp_guard(self._ty(n.operand), n.type, n)
        self._emit_expr(n.operand)
        ty = self._decay(n.type)
        if isinstance(ty, ast.BuiltinType):
            self._convert(ty, n)          # §2.2 width+sign wrap incl. (unsigned)
        elif isinstance(ty, ast.StructType):
            self._err(n, "a cast to 'struct' type is not in the subset (§5)",
                      "struct")

    def _narrow_int(self, ty: ast.Node) -> None:
        """§4 v3 + §2.2 M2: an arithmetic result of a narrower type
        re-interns through its own width+sign — int movl+movslq, unsigned
        int movl (zero-fill wrap), long/pointer stay 64-bit."""
        self._convert(ty)

    def _reintern_stored(self, ty: ast.Node) -> None:
        """C: an assignment's value is the CONVERTED STORED value (gcc:
        (xi = 3000000000) is the int -1294967296, not the 64-bit source).
        Re-intern %rax through the target's own width (§2.2 table)."""
        self._convert(ty)

    # -- §1 row 12 (M45): bitfield extraction and read-modify-write ----------

    _BF_UNS = {"char": "unsigned char", "signed char": "unsigned char",
               "unsigned char": "unsigned char",
               "short": "unsigned short",
               "unsigned short": "unsigned short",
               "int": "unsigned int", "unsigned int": "unsigned int",
               "long": "unsigned long", "unsigned long": "unsigned long",
               "long long": "unsigned long long",
               "unsigned long long": "unsigned long long",
               # M4 W2 COMMIT-0 (MC 12545): _Bool is a 1-BYTE unit, read
               # unsigned (measured: `bool x:1` values are 0/1).
               "_Bool": "unsigned char"}

    def _bf_signed(self, un: str) -> bool:
        """The unit's signedness for the extraction shifts (measured E2).
        The `_BF_UNS` answer is 'different name' for every signed unit and
        'same name' for every unsigned one — EXCEPT `_Bool` (it loads as
        unsigned char yet NAMES differently): a _Bool unit must never
        sign-extend, its values are 0/1 (measured). ONE helper, all three
        shift sites ride it."""
        return un != "_Bool" and self._BF_UNS[un] != un

    def _bf_is_packed(self, n: ast.Select) -> bool:
        """M4 W-G COMMIT-0 (MC 12633, gate P2-F1/T6) KEYING, now the
        LAW KEY of M4 W-X COMMIT-PACKED: the OWNER resolved through the
        access, not the access base — a packed descriptor hoisted from
        an ANON nested packed struct into an UNPACKED outer carries the
        shrunk-unit form too (_bf_owner_packed, types.py; measured
        t6gap2.c at 9c84499)."""
        base = self._struct_of(n)
        return bool(self._attr_packed(base) or self._bf_owner_packed(n))

    def _bf_access_guard(self, n: ast.Select, d) -> None:
        """M4 W-F COMMIT-1 (MC 12621) shipped the packed bitfield
        LAYOUT law and named the unit-window codegen LOUD. M4 W-X
        COMMIT-PACKED (MC 12756) SHIPS that codegen: the field's OWN
        byte-window LE load + window-RMW (_ex_bitfield/_bf_store/
        _bf_assignop packed arms; battery l19/l20/l10 + the W-G
        straddle shapes, run-paired) — the LOUD sentence retires with
        this commit (its W-F/W-G pins FLIP there, named). What remains
        LOUD here by NAME: the __int128-unit twin — tip crashed with a
        raw `KeyError: unsigned __int128` ICE on `{u128 x:4;}` access
        (probe .tmp/m4-wf/probes/i128bf2.c); a 16-byte window would
        need a two-word join, the 64-bit shift law's ceiling, so the
        NAMED LOUD stands (never a silent half-window)."""
        if d[3] not in self._BF_UNS:
            self._err(n, "bitfield unit type '{}' has no extraction "
                      "model (§1 row 12 LOUD twin)".format(d[3]),
                      "bitfield")

    def _bf_win_load(self, base: str, dst: str, sc: str, nb: int) -> None:
        """The W-X packed window law (MC 12756): assemble the field's
        OWN nb bytes LITTLE-endian into dst — byte loads ONLY (the
        field may sit at any alignment; gcc emits the same self-align
        shape, never a relocating wide load), joined `dst |= byte<<8i`.
        p_p3 tooth: assembling BIG-endian turns l19 74≠114 RED — the
        battery is the proof the order is pinned."""
        self._e("movzbq ({}), {}".format(base, dst))
        for i in range(1, nb):
            self._e("movzbq {}({}), {}".format(i, base, sc))
            self._e("shlq ${}, {}".format(8 * i, sc))
            self._e("orq {}, {}".format(sc, dst))

    def _bf_addr(self, n: ast.Select) -> None:
        """Struct base ADDRESS in %rax for a member select."""
        if n.arrow:
            self._emit_expr(n.base)
        else:
            self._emit_addr(n.base)

    def _bf_mem(self, d) -> str:
        return ("{}(%rdx)".format(d[0]) if d[0] else "(%rdx)")

    def _ex_bitfield(self, n, d: Tuple) -> None:
        self._bf_access_guard(n, d)         # int128-unit LOUD twin
        boff, bit, w, un = d
        if self._bf_is_packed(n):
            # M4 W-X COMMIT-PACKED READ arm (MC 12756, l19/l10 paired):
            # the W-F descriptor is (first byte, bit-in-byte, w) and the
            # bit-contiguous layout keeps the field INSIDE the object —
            # the span is EXACTLY ceil((bit+w)/8) bytes, byte-loaded LE,
            # >> bit, mask/sign-extend by the shipped E2 law.
            nb = (bit + w + 7) // 8
            self._bf_addr(n)
            if boff:
                self._e("addq ${}, %rax".format(boff))
            self._bf_win_load("%rax", "%rdx", "%rcx", nb)
            self._e("movq %rdx, %rax")
            if bit:
                self._e("shrq ${}, %rax".format(bit))
            left = 64 - w
            if left:
                self._e("shlq ${}, %rax".format(left))
                self._e(("sarq" if self._bf_signed(un) else "shrq") +
                        " ${}, %rax".format(left))
            return
        self._bf_addr(n)
        if boff:
            self._e("addq ${}, %rax".format(boff))
        # zero-extend load of the unit: the shifts below decide the sign,
        # so the load never needs the declared signedness.
        self._load(ast.BuiltinType(n.file, n.line, n.col,
                                   self._BF_UNS[un]), "(%rax)", at=n)
        # (unit << (64 - bit - w)) >> (64 - w): the LEFT shift carries the
        # field (bits [bit, bit+w)) to the top; the RIGHT shift is sar for
        # a signed unit (sign-extends from bit w-1, measured E2: int:31 of
        # 0xFFFFFFFF reads -1) and shr otherwise.
        left = 64 - bit - w
        if left:
            self._e("shlq ${}, %rax".format(left))
        right = 64 - w
        if right:
            signed = self._bf_signed(un)
            self._e(("sarq" if signed else "shrq") +
                    " ${}, %rax".format(right))
        return

    def _bf_store(self, n, d: Tuple, value_ready: bool = False,
                  base_slot=None) -> None:
        """Assign to a bitfield: read-modify-write of the containing unit
        (measured bf3 leg: clearing b leaves a intact). The expression
        value is the CONVERTED stored value (§4 law), sign/zero-extended
        from the field width. M2 fix-g2 (MC 12460) params: value_ready —
        the new value is already in %rax (the compound path computed it
        through the promoted-type arithmetic); base_slot — the unit's
        BASE ADDRESS is stashed in that slot (E1 evaluated exactly once,
        shared by the read and the RMW); both default to the plain-assign
        behaviour, untouched."""
        # M4 W-Y COMMIT-BF (MC 12764): the §BF read-modify-write arm
        # (`X++`, `X--`) hands THIS the member select itself; the shipped
        # compound-assign shape hands it an AssignOp with `.target`. Both
        # name the SAME member and position, so the RMW law below runs
        # verbatim for either — one law, one body, no second copy.
        tgt = getattr(n, "target", n)
        self._bf_access_guard(tgt, d)       # int128-unit LOUD twin
        boff, bit, w, un = d
        if self._bf_is_packed(tgt):
            # M4 W-X COMMIT-PACKED STORE arm (MC 12756, l20/l10
            # paired): READ the field's OWN byte window, clear its
            # bits, land (v mod 2^w) << bit, write back THE SAME bytes
            # (movb per byte — no wide store, so no self-align fault,
            # no neighbour byte touched — l20's raw-view canary pins
            # pre/post survive; window-inside neighbours survive by
            # the RMW). Scratch discipline mirrors the shipped
            # _bf_store below (%rdx base, %rcx value, %rsi scratch):
            # no new live-range claims.
            nb = (bit + w + 7) // 8
            unit_bt = ast.BuiltinType(n.file, n.line, n.col, un)
            if not value_ready:
                self._fp_guard(self._ty(n.value), unit_bt, n)
                self._emit_expr(n.value)
            if un == "_Bool":
                self._convert(unit_bt, n)   # shipped normalize law
            t = self._t()
            self._e("movq %rax, {}".format(t))
            if base_slot is None:
                self._bf_addr(tgt)
                self._e("movq %rax, %rdx")
            else:
                self._e("movq {}, %rdx".format(base_slot))
            if boff:
                self._e("addq ${}, %rdx".format(boff))
            self._e("movq {}, %rcx".format(t))
            left = 64 - w
            if left:
                self._e("shlq ${}, %rcx".format(left))
                self._e("shrq ${}, %rcx".format(left))  # low w bits
            if bit:
                self._e("shlq ${}, %rcx".format(bit))  # position
            self._bf_win_load("%rdx", "%rax", "%rsi", nb)
            keep = ~(((1 << w) - 1) << bit) & 0xFFFFFFFFFFFFFFFF
            if keep >= 1 << 63:
                keep -= 1 << 64
            self._e("movabsq ${}, %rsi".format(keep))
            self._e("andq %rsi, %rax")
            self._e("orq %rcx, %rax")
            for i in range(nb):
                self._e("movb %al, {}(%rdx)".format(i))
                if i < nb - 1:
                    self._e("shrq $8, %rax")
            self._e("movq {}, %rax".format(t))   # stored-value law:
            if left:
                self._e("shlq ${}, %rax".format(left))
                self._e(("sarq" if self._bf_signed(un) else "shrq") +
                        " ${}, %rax".format(left))
            self._unt()
            return
        left = 64 - w
        unit_bt = ast.BuiltinType(n.file, n.line, n.col, un)
        uns_bt = ast.BuiltinType(n.file, n.line, n.col, self._BF_UNS[un])
        signed = self._bf_signed(un)
        if not value_ready:
            self._fp_guard(self._ty(n.value), unit_bt, n)
            self._emit_expr(n.value)
        # M4 W2 COMMIT-0 (MC 12545): a _Bool bitfield NORMALIZES before the
        # mask — measured gcc `bf.x = 2` on `bool x:1` reads back 1, NOT the
        # mask product 0. The SAME _CONV arm the plain _Bool store rides.
        if un == "_Bool":
            self._convert(unit_bt, n)
        t = self._t()
        self._e("movq %rax, {}".format(t))
        if base_slot is None:
            self._bf_addr(tgt)
            self._e("movq %rax, %rdx")
        else:
            self._e("movq {}, %rdx".format(base_slot))
        self._e("movq {}, %rcx".format(t))
        if left:
            self._e("shlq ${}, %rcx".format(left))
            self._e("shrq ${}, %rcx".format(left))   # low w bits, zero-fill
        if bit:
            self._e("shlq ${}, %rcx".format(bit))    # position in the unit
        self._load(uns_bt, self._bf_mem(d), at=n)    # rax = unit (zext)
        keep = ~(((1 << w) - 1) << bit) & 0xFFFFFFFFFFFFFFFF
        if keep >= 1 << 63:
            keep -= 1 << 64
        if -2 ** 31 <= keep < 2 ** 31:
            self._e("andq ${}, %rax".format(keep))
        else:
            self._e("movabsq ${}, %rsi".format(keep))
            self._e("andq %rsi, %rax")
        self._e("orq %rcx, %rax")
        self._store(uns_bt, self._bf_mem(d), at=n)   # width from %rax
        self._e("movq {}, %rax".format(t))           # stored-value law:
        if left:
            self._e("shlq ${}, %rax".format(left))
            self._e(("sarq" if signed else "shrq") + " ${}, %rax".format(left))
        self._unt()

    def _bf_field_at_base(self, n, d: Tuple, base_slot: str) -> None:
        """THE §BF read half, ONE home (M4 W-Y COMMIT-BF extraction out of
        `_bf_assignop`, emission byte-identical — corpus-proved at the
        close leg): the unit base is already evaluated and parked in
        `base_slot`; the field lands in %rax at its own sign and width.

        M4 W-X COMMIT-PACKED rides the packed window here (byte LE join
        of the field's OWN ceil((bit+w)/8) bytes, never a wide load); the
        unpacked arm rides the shipped `_ex_bitfield` shift law. Both
        `_bf_assignop` and the W-Y `++/--` arm call THIS, so the read
        cannot drift into a second copy and the base is evaluated
        EXACTLY ONCE by either law (E1)."""
        boff, bit, w, un = d
        pk = self._bf_is_packed(n)
        self._e("movq {}, %rax".format(base_slot))
        if boff:
            self._e("addq ${}, %rax".format(boff))
        if pk:
            nb = (bit + w + 7) // 8
            self._bf_win_load("%rax", "%rdx", "%rcx", nb)
            self._e("movq %rdx, %rax")
            if bit:
                self._e("shrq ${}, %rax".format(bit))
            lft = 64 - w
            if lft:
                self._e("shlq ${}, %rax".format(lft))
                self._e(("sarq" if self._bf_signed(un) else "shrq") +
                        " ${}, %rax".format(lft))
        else:
            self._load(ast.BuiltinType(n.file, n.line, n.col,
                                       self._BF_UNS[un]), "(%rax)", at=n)
            left = 64 - bit - w
            if left:
                self._e("shlq ${}, %rax".format(left))
            right = 64 - w
            if right:
                self._e(("sarq" if self._bf_signed(un) else "shrq") +
                        " ${}, %rax".format(right))

    def _bf_incdec(self, n, d: Tuple) -> None:
        """M4 W-Y COMMIT-BF (MC 12764) — `skb->csum_level++;` is NOT
        address-of-bitfield. The whole 19-stream crowd is a
        read-modify-write with NO `&` in the source (sims §3b: 19/19
        identical at include/linux/skbuff.h:4045; gcc rc0 exit=90 at REC,
        while the genuine `&s.bf` is gcc rc1 — the true twin, still LOUD
        below). It is the shape the shipped `_bf_assignop` law already
        owns, so `++/--` rides THAT law: ONE base evaluation, the field
        read at its own sign by the shared read half, arithmetic at the
        promoted width, the masked unit-RMW merge with the neighbour bits
        intact.

        The value the expression YIELDS is the half a desugar cannot
        express, so it is pinned here: POSTFIX answers the value READ (the
        W-Y sims' own stub desugared `++` into `+= 1` and answered the
        NEW value — exit 59 where gcc answers 58 on `wy2_postfix_value`,
        a SILENT the sims named and this commit fixes), so the old value
        is parked and restored; PREFIX answers the value STORED, which is
        exactly what `_bf_store(value_ready=True)` leaves in %rax."""
        sel = n.operand
        self._bf_access_guard(sel, d)            # int128-unit LOUD twin
        self._bf_addr(sel)
        t1 = self._t()
        self._e("movq %rax, {}".format(t1))
        self._bf_field_at_base(sel, d, t1)       # %rax = OLD, promoted
        t2 = ""
        if not n.prefix:
            t2 = self._t()
            self._e("movq %rax, {}".format(t2))  # the value POSTFIX yields
        self._e("addq ${}, %rax".format(1 if n.op == "++" else -1))
        self._bf_store(sel, d, value_ready=True, base_slot=t1)
        if t2:
            self._e("movq {}, %rax".format(t2))
            self._unt(2)
        else:
            self._unt()
        self._narrow_int(self._ty(n.operand))

    def _bf_assignop(self, n, d: Tuple) -> None:
        """M2 fix-g2 (MC 12460): bitfield compound assign — the §5
        &bitfield wall is replaced by the MEASURED gcc law (bfc.O0.out,
        -O0 == -Os): read the field at its own sign, arithmetic at the
        PROMOTED type (the scalar _ex_assignop law), then the SAME masked
        unit-RMW of _bf_store (neighbour bits survive — byte-window leg);
        the expression value is the converted STORED value (gcc: 3 += 1
        in int:3 reads back -4). Base evaluated EXACTLY once: t1 holds
        the unit base for both the read and the merge."""
        self._bf_access_guard(n.target, d)  # int128-unit LOUD twin
        boff, bit, w, un = d
        op = n.op[:-1]
        vt = self._decay(self._ty(n.value))
        if isinstance(vt, ast.PtrType):
            # gcc rc1 "invalid operands" (measured) — the _binary_ty law,
            # LOUD like every other pointer-with-bitwise shape.
            self._err(n, "'{}' with a pointer operand is not in the subset "
                      "(§4)".format(op), op)
        nty = self._promote(self._ty(n))
        self._fp_guard(vt, nty, n)               # row 14 posture, as _bf_store
        self._emit_expr(n.value)
        self._convert(nty, n)                    # E2 at the promoted type
        t0 = self._t()
        self._e("movq %rax, {}".format(t0))
        t1 = self._t()
        self._bf_addr(n.target)                  # the ONE base evaluation
        self._e("movq %rax, {}".format(t1))
        # read the OLD field through t1 — the shared §BF read half:
        self._bf_field_at_base(n.target, d, t1)
        self._e("movq {}, %rcx".format(t0))      # E2
        if op in ("/", "%"):
            if is_unsigned(nty):
                self._e("xorl %edx, %edx")
                self._e("divq %rcx")
            else:
                self._e("cqto")
                self._e("idivq %rcx")
            if op == "%":
                self._e("movq %rdx, %rax")
        elif op in ("<<", ">>"):
            self._e("{} %cl, %rax".format(
                "shlq" if op == "<<" else
                ("shrq" if is_unsigned(nty) else "sarq")))
        elif op == "*":
            self._e("imulq %rcx, %rax")
        else:
            self._e("{} %rcx, %rax".format(_ARITH[op]))
        # merge through the shipped RMW: value_ready (result in %rax),
        # base_slot (unit base in t1) — the stored-value law rides back.
        self._bf_store(n, d, value_ready=True, base_slot=t1)
        self._unt(2)

    def _ex_select(self, n) -> None:
        d = self._bitfield(n)                # §1 row 12 (M45)
        if d is not None:
            self._ex_bitfield(n, d)
            return
        self._emit_addr(n)
        if isinstance(self._ty(n), ast.ArrayType):
            return                         # member array decays to address (§4)
        self._load(self._ty(n), "(%rax)", at=n)

    def _ex_index(self, n) -> None:
        self._emit_addr(n)
        if isinstance(self._ty(n), ast.ArrayType):
            return                         # nested row decays to address (§4)
        self._load(self._ty(n), "(%rax)", at=n)

    # -- M4 W-AB COMMIT-0 (MC 12783): the const-store door ------------------

    def _ro_lval(self, n, target, verb) -> None:
        """M4 W-AB COMMIT-0 (MC 12783; W-AB sims card 12781, rows sa04/
        sa27): the tip ACCEPTED stores into const-qualified objects —
        `cs = s` AND the scalar `c = x` — where gcc LOUDs rc1. This
        door rides ALL THREE store homes (plain `=`, compound `op=` —
        gcc answers the ASSIGNMENT verb for those — and `++/--`), and
        the sentence is the MEASURED gcc family: '<verb> of read-only
        variable|parameter <name>', '<verb> of member <f> in read-only
        object', '<verb> of read-only location <name>'.

        The raw declared type rides the `fn.locals` ENTRY (slot 2, set
        at bind time in codegen.py/inliner.py — the block save/restore
        moves the WHOLE dict, so the marker can never drift beside it);
        statics carry it at slot 3, globals hold their VarDecl raw type.
        A const at the ROOT layer freezes everything below it (C law:
        the object is not modifiable); an INDEX/DEREF step that only
        PASSES THROUGH a qualified layer writes what the layer points
        or indexes (`int *const cp; cp[i] = 1` is LEGAL — cp itself is
        frozen, not the pointee), so the layer's own const gates only
        stores to the layer object. NAMED residuals (loud-NOT-lax means
        the gap is named, never faked): `->` chains, member types that
        are themselves const, and typeof(...)/__auto_type names answer
        None — a pointer's pointee qual is not carried through
        `_untype`'s recursive strip, and a gcc-compiled corpus cannot
        contain the violation (volume 0)."""
        steps = []                       # outermost-first: field name | None
        t = target
        while True:
            if isinstance(t, ast.Select):
                if t.arrow:
                    return               # pointee const not carried (named)
                steps.append(t.field)
                t = t.base
            elif isinstance(t, ast.Index):
                steps.append(None)
                t = t.base
            elif isinstance(t, ast.Unary) and t.op == "*":
                steps.append(None)
                t = t.operand
            else:
                break
        if not isinstance(t, ast.Ident):
            return
        name = t.name
        param = False
        if name in self.fn.locals:
            loc = self.fn.locals[name]
            raw = loc[2] if len(loc) > 2 else None
            param = len(loc) > 3
        elif name in getattr(self.fn, "statics", {}):
            st = self.fn.statics[name]
            raw = st[3] if len(st) > 3 else None
        elif name in self.globals:
            raw = getattr(self.globals[name], "type", None)
        else:
            return
        if raw is None or isinstance(raw, ast.TypeOf):
            return                       # typeof forms: named residual
        ty = raw
        ro = False
        # M4 W-AC COMMIT-0 (MC 12787; W-AB gate F-1, card verdict
        # m4-wab-gate-verdict.md): a crossed const layer freezes writes to
        # that layer's OWN storage — a write TO a member (member step
        # outermost) or an INDEX into an ARRAY member (elements live in
        # the frozen object). An INDEX/DEREF of a POINTER member's VALUE
        # lands in OTHER storage and passes through, exactly as the
        # pointer layer below already does; the pointee's own quals still
        # gate the store (ff09f). A LIVE (never-const-crossed) root keeps
        # the shipped walk VERBATIM — the `break` below and every
        # disclosed lax residual are unchanged (zero collateral).
        frozen = False
        nsteps = len(steps)
        for i, step in enumerate(reversed(steps)):   # root side inward
            while isinstance(ty, ast.Qualified):
                if ty.qual == "const" and step is not None:
                    frozen = True        # root-side const layer crossed
                ty = ty.inner
            if step is not None:
                if not frozen:
                    break                # member through a live layer
                if i == nsteps - 1:
                    ro = True            # write TO a member of a frozen layer
                    break
                mt = self._ro_member_ty(ty, step)
                if mt is None:
                    return               # member type unresolvable (named)
                ty = mt                  # member READ through frozen storage
            else:                        # INDEX/DEREF pass-through step
                if isinstance(ty, ast.ArrayType):
                    if frozen:
                        ro = True        # elements live in the frozen object
                        break
                    ty = ty.inner
                elif isinstance(ty, ast.PtrType):
                    frozen = False       # the pointer VALUE points at OTHER
                    ty = ty.inner        # storage; its quals still gate
                else:
                    break                # unresolved: named pass-through
        while not ro and isinstance(ty, ast.Qualified):
            if ty.qual == "const":
                ro = True
            ty = ty.inner
        if not ro:
            return
        if not steps:
            self._err(n, "{} of read-only {} '{}'".format(
                verb, "parameter" if param else "variable", name), name)
        if steps[0] is None:
            self._err(n, "{} of read-only location '{}'".format(
                verb, name), name)
        self._err(n, "{} of member '{}' in read-only object".format(
            verb, steps[0]), steps[0])

    def _ro_member_ty(self, ty, field):
        """M4 W-AC COMMIT-0 (MC 12787, W-AB gate F-1): the DECLARED type
        of `field` inside a frozen layer — needed only by the pass-through
        law to tell an array member (elements live in the frozen object)
        from a pointer member (its value points elsewhere). A type LOOKUP,
        not a second door: it freezes nothing and gates nothing. Member
        types below a LIVE layer are never consulted here — that stays the
        W-AB disclosed residual, unchanged."""
        if isinstance(ty, ast.StructType):
            members = getattr(ty, "members", None)
            if not members:
                members = self.structs.get(ty.tag)
            for m in members or ():
                if getattr(m, "name", None) == field:
                    return getattr(m, "type", None)
                if (isinstance(m, tuple) and len(m) >= 2
                        and m[0] == field):
                    return m[1]
        return None

    def _ex_assign(self, n) -> None:
        self._w20d_kill_if_store(n.target)  # M4 W20d D-E2
        # M4 W-AB COMMIT-0 (MC 12783): the const door runs BEFORE every
        # store dispatch below (the aggregate copy, the bitfield arm, the
        # i128 pair and the scalar Ident fast path all STORE).
        self._ro_lval(n, n.target, "assignment")
        # M4 W-H COMMIT-2 (MC 12645): when either side is an AGGREGATE
        # type the MEASURED copy law decides, BEFORE the bitfield/asm/
        # i128 arms (none is meaningful for a struct-valued store) and
        # for the ARRAY-typed LHS too — `a2 = b2` was a FALSE ACCEPT at
        # tip (the decayed generic store wrote the RHS address into the
        # array's first 8 bytes; the compound-assign guard at §1406 was
        # the fixg2b sibling this closes).
        rty = self._untype(self._ty(n.value))
        lraw0 = self._untype(self._ty(n.target))
        if (isinstance(rty, ast.StructType)
                or isinstance(lraw0, ast.ArrayType)
                or isinstance(self._decay(lraw0), ast.StructType)):
            self._assign_copy(n, rty)
            return
        if isinstance(n.target, ast.Select):
            d = self._bitfield(n.target)     # §1 row 12 (M45)
            if d is not None:
                self._bf_store(n, d)
                return
        if isinstance(n.target, ast.Ident):
            ra = self._asm_regasm(n.target.name)
            if ra is not None and is_i128(self._decay(self._ty(n.target))):
                self._err(n, "an asm-bound 128-bit store is not in the "
                          "subset (§3.10 binds 64-bit registers)", "=")
            if ra is not None:
                # M3 §3.10(c) C-WRITE: %rax → shadow; STABLE additionally
                # movq into the register; %rsp/%rbp binds LOUD (N2).
                self._asm_c_write(n, ra)
                return
        ty = self._decay(self._ty(n.target))
        self._fp_guard(self._ty(n.value), ty, n)
        # (M4 W-H COMMIT-2: the old `isinstance(ty, ast.StructType) →
        # §5 wall` line is GONE — struct stores were routed to the
        # measured copy/mismatch law by `_assign_copy` above; scalar
        # LHS × struct RHS cannot reach here either.)
        if is_i128(ty):
            # W-B value law: assign = PAIR COPY (RHS 128-address, or a
            # scalar widened through the measured pair); the assignment
            # VALUE is the target's address (the object IS the value).
            k = self._i128_value(n.value)
            t = self._t()
            self._e("movq %rax, {}".format(t))
            self._emit_addr(n.target)
            self._e("movq {}, %rcx".format(t))
            self._e("movq (%rcx), %rdx")
            self._e("movq %rdx, (%rax)")
            self._e("movq 8(%rcx), %rdx")
            self._e("movq %rdx, 8(%rax)")
            self._unt(k + 1)                  # address temp + any
            return                            # widened source pair

        if isinstance(n.target, ast.Ident) and not isinstance(
                self._ty(n.target), ast.ArrayType):
            self._emit_expr(n.value)
            if self._static_visible(n.target.name):
                # §1c (MC 12486): store through the static's TU symbol;
                # W-U COMMIT-3: same ONE predicate (spliced local wins).
                sym = self.fn.statics[n.target.name][0]
                self._store(ty, "{}(%rip)".format(sym), at=n)
            elif n.target.name in self.fn.locals:
                self._store(ty, "{}(%rbp)".format(
                    self.fn.locals[n.target.name][0]), at=n)
            elif n.target.name in self.globals:
                self._store(ty, "{}(%rip)".format(n.target.name), at=n)
            else:
                self._ty(n.target)      # raises 'undeclared'
            self._reintern_stored(ty)   # result = converted stored value (§4)
            return
        self._emit_expr(n.value)
        t = self._t()
        self._e("movq %rax, {}".format(t))
        self._emit_addr(n.target)
        self._e("movq %rax, %rdx")          # addr
        self._e("movq {}, %rcx".format(t))  # value
        self._store(ty, "(%rdx)", src="c", at=n)
        self._e("movq {}, %rax".format(t))  # result = value
        self._reintern_stored(ty)           # converted, not the raw source
        self._unt()

    # -- M4 W-H COMMIT-2: the measured struct-copy law (MC 12645) ----------

    def _assign_copy(self, n, rty) -> None:
        """SAME TYPE copies the sizeof-bytes BLOCK (measured gcc -Os:
        inline at EVERY size to 100B, zero libcall — the shape-deviation
        rows against gcc's movaps/rep-movsb choices are named, both
        inline, in tests/test_core_m4wh2.py's header). Every other
        pairing LOUDs with gcc's own sentence naming BOTH types — the
        sentence the tip's blunt §5 wall never reached, and the one the
        tip's false ACCEPTs (`n = w`, `a2 = b2`) never ran at all.
        The assignment VALUE is the TARGET address (the i128 PAIR COPY
        law: the object IS the value — `(w = gs).a`, `v2 = w = gs`)."""
        lraw = self._untype(self._ty(n.target))
        if isinstance(lraw, ast.ArrayType):
            self._err(n, "assignment to expression with array type", "=")
        lty = self._decay(lraw)
        same = (isinstance(lty, ast.StructType)
                and (rty is lty
                     or (isinstance(rty, ast.StructType)
                         and rty.tag is not None
                         and rty.tag == lty.tag
                         and bool(rty.is_union) == bool(lty.is_union))))
        if not same:
            # An ANONYMOUS struct is identity ONLY through the node
            # itself (`rty is lty`): two same-spelled anon types are
            # DIFFERENT types (measured gcc rc1); a union is never its
            # same-named struct (the is_union arm, measured rc1).
            self._err(n, "incompatible types when assigning to type "
                      "'{}' from type '{}'".format(
                          self._tyof_name(lraw), self._tyof_name(rty)),
                      "=")
        sz = self._size(lty, n)
        # SOURCE-ADDRESS law: ident/member/deref/index/compound-literal
        # ride `_emit_addr` (aggregates answer address there); an
        # assignment feeds its target through the SAME door (the new
        # Assign arm — value-as-address); everything else evaluates, so
        # a struct-returning CALL hits the shipped §5 return wall
        # instead of faking a hidden return (the named defer).
        self._emit_addr(n.value)
        t1 = self._t()
        self._e("movq %rax, {}".format(t1))
        self._emit_addr(n.target)
        t2 = self._t()
        self._e("movq %rax, {}".format(t2))
        self._e("movq %rax, %rdi")
        self._e("movq {}, %rsi".format(t1))
        self._copy_block(sz, n)
        self._e("movq {}, %rax".format(t2))   # value = target address
        self._unt(2)

    def _copy_block(self, sz, at) -> None:
        """%rdi dst / %rsi src — the SHIPPED memcpy size law (memfold):
        chunked GPR moves ≤16 (the `_chunks` movq/movl/movw/movb
        classes — the same GPR-tail shape gcc -Os emits at 9-15),
        `rep movsb` beyond, ZERO libcalls either side."""
        if sz <= 16:
            self._copy_pairs(sz)
            return
        self._e("movl ${}, %ecx".format(sz))
        self._e("rep movsb")

    def _tyof_name(self, ty) -> str:
        # gcc's diagnostic spelling for the incompatible-assignment
        # sentence (struct/union + tag, scalars by name, pointers
        # spelled off the pointee — the forms the sentence sees).
        ty = self._untype(ty)
        if isinstance(ty, ast.StructType):
            return "{} {}".format(
                "union" if ty.is_union else "struct",
                "<anonymous>" if ty.tag is not None
                and ty.tag.startswith("<anon@")
                else (ty.tag if ty.tag is not None else "<anonymous>"))
        if isinstance(ty, ast.BuiltinType):
            return ty.name
        if isinstance(ty, ast.PtrType):
            return "{} *".format(self._tyof_name(ty.inner))
        if isinstance(ty, ast.ArrayType):
            return "{} [{}]".format(self._tyof_name(ty.inner),
                                    self._size(ty, ty))
        return "‘{}’".format(self._what(ty))

    def _ex_assignop(self, n) -> None:
        self._w20d_kill_if_store(n.target)  # M4 W20d D-E2
        # M4 W-AB COMMIT-0 (MC 12783): compound assign to a const object
        # LOUDs with the ASSIGNMENT sentence (gcc measured: `c += x`
        # answers "assignment of read-only variable 'c'").
        self._ro_lval(n, n.target, "assignment")
        self._asm_c_rmw_blocked(n, "'op=' compound assignment")
        if is_i128(self._decay(self._ty(n.target))):
            # LOUD twin (gcc rc 0): a 128-bit RMW rides the pair ops the
            # §5 wall below names; corpus volume 0 (706-stream census).
            self._err(n, "compound assignment '{}' on a 128-bit value is "
                      "not in the subset (§5)".format(n.op), n.op)
        if isinstance(n.target, ast.Select):
            d = self._bitfield(n.target)         # §1 row 12 (M45)
            if d is not None:                    # M2 fix-g2 (MC 12460):
                self._bf_assignop(n, d)          # measured RMW law SHIPPED
                return                           # (was the §5 &bitfield wall)
        ty = self._decay(self._ty(n.target))
        if isinstance(ty, ast.StructType):
            self._err(n, "'struct assignment' is not in the subset (§5)", n.op)
        op = n.op[:-1]
        vt = self._decay(self._ty(n.value))
        if isinstance(ty, ast.PtrType) or isinstance(vt, ast.PtrType):
            # M2 fix-g2 (MC 12460): the C2-2 SILENT — p += n used to ride
            # the raw addq below (bytes, not elements). Pointer sides ride
            # the SHIPPED scaled law through _ptr_scale, one mechanism.
            self._ptr_assignop(n, op, ty, vt, isinstance(ty, ast.PtrType),
                               isinstance(vt, ast.PtrType))
            return
        nty = self._promote(self._ty(n))       # arithmetic AT the target type
        self._emit_expr(n.value)
        self._convert(nty, n)                  # E2 converted to promoted T
        t0 = self._t()
        self._e("movq %rax, {}".format(t0))
        self._emit_addr(n.target)
        t1 = self._t()
        self._e("movq %rax, {}".format(t1))
        self._load(ty, "(%rax)", at=n)               # old value
        if op in ("/", "%"):
            self._e("movq {}, %rcx".format(t0))
            if is_unsigned(nty):
                self._e("xorl %edx, %edx")
                self._e("divq %rcx")
            else:
                self._e("cqto")
                self._e("idivq %rcx")
            if op == "%":
                self._e("movq %rdx, %rax")
        elif op in ("<<", ">>"):
            self._e("movq {}, %rcx".format(t0))
            self._e("{} %cl, %rax".format(
                "shlq" if op == "<<" else
                ("shrq" if is_unsigned(nty) else "sarq")))
        elif op == "*":
            self._e("imulq {}, %rax".format(t0))
        else:
            self._e("{} {}, %rax".format(_ARITH[op], t0))
        self._convert(self._ty(n), n)          # = converted stored value (§4)
        self._e("movq {}, %rdx".format(t1))
        self._store(ty, "(%rdx)", at=n)
        self._unt(2)

    def _ex_incdec(self, n) -> None:
        self._w20d_kill_if_store(n.operand)  # M4 W20d D-E2
        # M4 W-AB COMMIT-0 (MC 12783): ++/-- on a const object LOUDs
        # with the measured INCREMENT/DECREMENT sentence.
        self._ro_lval(n, n.operand,
                      "increment" if n.op == "++" else "decrement")
        ty = self._decay(self._ty(n.operand))
        if isinstance(ty, ast.StructType):
            self._err(n, "'{}' on a struct is 'struct assignment' (§5)"
                      .format(n.op), n.op, "asm")
        if isinstance(n.operand, ast.Select):
            # M4 W-Y COMMIT-BF (MC 12764): the §BF RMW arm BEFORE the
            # address path — `++/--` never needed an address, and routing
            # it through `_emit_addr` is what let the §1-row-12 gcc-ERROR
            # sentence count a gcc-LEGAL crowd.
            d = self._bitfield(n.operand)
            if d is not None:
                self._bf_incdec(n, d)
                return
        step = self._size(ty.inner, n) if isinstance(ty, ast.PtrType) else 1
        delta = step if n.op == "++" else -step
        self._emit_addr(n.operand)
        t0 = self._t()
        self._e("movq %rax, {}".format(t0))
        self._load(ty, "(%rax)", at=n)
        t1 = ""
        if not n.prefix:
            t1 = self._t()
            self._e("movq %rax, {}".format(t1))
        self._e("addq ${}, %rax".format(delta))
        self._e("movq {}, %rdx".format(t0))
        self._store(ty, "(%rdx)", at=n)
        if t1:
            self._e("movq {}, %rax".format(t1))
            self._unt(2)
        else:
            self._unt()
        self._narrow_int(self._ty(n.operand))   # ++/-- result keeps its type

    def _ex_comma(self, n) -> None:
        """Comma operator — evaluate LEFT for its side effects (value
        dropped), then RIGHT becomes the value (type = RIGHT's, types.py
        _ty). Shipped from §1c (MC 12486, the conditional's MIDDLE
        operand); M4 W-G COMMIT-1 (MC 12633) rode it UNCHANGED when the
        C `expression` nonterminal opened every other grammar slot
        (each _emit_expr completes before the next — the LEFT-fully-
        BEFORE-RIGHT sequencing law needs no machinery here)."""
        # M4 W-V COMMIT-V (law row e23): the comma's LEFT value is
        # ALWAYS dropped (gcc: a void group there is legal); RIGHT
        # inherits the CAPTURED context (the LHS dispatch consumes the
        # one-level flag slot).
        d_keep = self._discarded_parent
        self._discarding = True
        self._emit_expr(n.left)
        self._discarding = d_keep
        self._emit_expr(n.right)

    def _ex_cond(self, n) -> None:
        """§1c AMENDMENT v4.2 (MC 12486): runtime conditional,
        SHORT-CIRCUIT: the condition is evaluated EXACTLY once and
        exactly ONE arm runs (test_core_m2_tern pins both directions
        with side-effect counters). Arms are converted to the result
        type (_convert — the §2.2 re-intern; pointers and void skip the
        scalar wrap, as _ex_binary's pointer path does). GNU `a ?: b`
        keeps TEST's own value — never re-evaluated."""
        ty = self._decay(self._ty(n))
        if (isinstance(ty, ast.BuiltinType) and ty.name == "void"
                and not self._discarded_parent):
            # M4 W-AQ {A2-TERN} USE-HOME (MC 12404.2.165 / card 12898): a
            # VOID-typed conditional used AS A VALUE speaks the SHIPPED
            # §2.4c sentence — the SAME law `_ex_stmtexpr` speaks for
            # `({;})` — keyed on the ONE W-V discard view: only the
            # statement dispatch and the comma inheritance law drop a
            # value. Named honest over-refusals vs gcc (sims t07/t16;
            # corpus volume 1 = lib_iov_iter, NAMED): return of a void
            # ternary; a void ternary discarded in a statement-expression
            # group body.
            self._err(n, "void value not ignored as it ought to be (§1c)",
                      "?:")
        if is_i128(ty):
            self._err(n, "a 128-bit conditional arm is not in the subset "
                      "(§5 — mirrors the struct-arm wall)", "?:")
        # M4 W20 DCE-1 ROOT-1 (MC 12404.2.230 / card 13247): THE CONDITIONAL
        # EXPRESSION RIDES THE DEAD-BRANCH FOLD — the SAME entry the statement
        # `if` ships on since WHG-B (WHG-B COMMIT-1 law row f01-f04: a control
        # that folds at the ONE fold entry keeps the arm it selects and
        # DISCARDS the other ENTIRELY: no test, no arm, no symbol reference)
        # and the SAME guard (`_fold_unsafe`, now shared in types.py). Until
        # this row the fold answered the STATEMENT form only, so a folded
        # control spelled as `?:` still emitted a runtime test and BOTH arms —
        # the reference the dead arm carried survived to the link. Measured
        # pair (.tmp/evidence/m4-w20-pairs/p01-udelay-mdelay): `mdelay(20)`
        # expands to `__builtin_constant_p(20) && 20<=5 ? udelay(20*1000) :
        # ({ … udelay(1000); })`; the control folds to 0, gcc emits the loop
        # arm ONLY, blcc emitted both and carried `__bad_udelay` into
        # kernel/panic.o and drivers/tty/serial/8250/8250_port.o (vmlinux link
        # class). NAMED limits, all of them the shipped posture riding: GNU
        # `a ?: b` (its value is TEST, which the fold never evaluated), a
        # STRUCT arm (the W-AB temp + `_copy_block` law), an fp arm (the row-14
        # `_fp_guard` posture) and an i128 arm (already LOUD above). The
        # dropped arm answering `_fold_unsafe` (label/case/goto/asm surface)
        # refuses exactly as the statement fold does.
        if (not n.gnu and not isinstance(ty, ast.StructType)
                and not _fp(ty) and not is_i128(ty)):
            k = self._asm_const(n.test)
            if k is not None and not _fold_unsafe(n.arm2 if k != 0 else n.arm1,
                                    getattr(self, "_fn_lref", None)):
                arm = n.arm1 if k != 0 else n.arm2
                d_keep = self._discarded_parent   # W-V e19: caller's context
                self._discarding = d_keep
                self._emit_expr(arm)
                self._arm_convert(ty, self._decay(self._ty(arm)), n)
                return
        if isinstance(ty, ast.StructType):
            # M4 W-AB COMMIT-1 (MC 12783) — the conditional's STRUCT arm
            # is armed: ONE frame temp of the result size materialized by
            # the shipped `_slot` law; the SELECTED arm's sizeof bytes
            # copied into it by the shipped block-copy size law
            # (`_copy_block`: chunked GPR ≤ 16, `rep movsb` beyond, zero
            # libcalls — W-H MC 12645, ONE emission home). The VALUE is
            # the temp's ADDRESS — the object-IS-the-value law the
            # shipped struct assign, the W-M struct-call temp and the
            # W-U statement-expression source already ride; the arms are
            # addressed through the SAME value-as-address family via
            # `_emit_addr` (no second copy law, no hidden return).
            # Exactly ONE arm runs (this conditional's own short-circuit,
            # row e19). An arm `_emit_addr` cannot address keeps the
            # shipped §5 wall below the family — never a faked address.
            # GNU `a ?: b` keeps the §5 wall (NAMED, safe direction).
            if n.gnu:
                self._err(n, "'struct assignment' is not in the subset (§5) — "
                          "the conditional arm would copy a struct", "?:")
            sz = self._size(ty, n)
            toff = self._slot(ty, n)
            l_arm2 = self._label("tern")
            l_end = self._label("ternend")
            self._emit_expr(n.test)
            self._truth(n.test)
            self._e("je {}".format(l_arm2))
            self._emit_addr(n.arm1)
            self._e("movq %rax, %rsi")
            self._e("leaq {}(%rbp), %rdi".format(toff))
            if sz:
                self._copy_block(sz, n)
            self._e("jmp {}".format(l_end))
            self.fn.lines.append("{}:".format(l_arm2))
            self._emit_addr(n.arm2)
            self._e("movq %rax, %rsi")
            self._e("leaq {}(%rbp), %rdi".format(toff))
            if sz:
                self._copy_block(sz, n)
            self.fn.lines.append("{}:".format(l_end))
            self._e("leaq {}(%rbp), %rax".format(toff))
            return
        if _fp(ty):
            # row 14: bits-only. Same-kind arms already intern their
            # storage; mixed kinds were LOUD at _ty via _uac.
            self._fp_guard(
                self._decay(self._ty(n.test if n.gnu else n.arm1)), ty, n)
            self._fp_guard(self._decay(self._ty(n.arm2)), ty, n)
        l_arm2 = self._label("tern")
        l_end = self._label("ternend")
        # M4 W-V COMMIT-V (law row e19): capture the CALLER's context
        # ONCE (the test dispatch below consumes the one-level slot).
        d_keep = self._discarded_parent
        self._emit_expr(n.test)
        self._truth(n.test)
        self._e("je {}".format(l_arm2))
        if n.gnu:
            # true-side value is TEST itself — already in %rax; only the
            # re-intern to the result type may still be owed.
            self._arm_convert(ty, self._decay(self._ty(n.test)), n)
        else:
            # M4 W-V COMMIT-V: a conditional arm inherits the CALLER's
            # context (void arms as a DISCARDED statement compile; void
            # arms in a value context stay LOUD — rows e19/e24, gcc law).
            self._discarding = d_keep
            self._emit_expr(n.arm1)
            self._arm_convert(ty, self._decay(self._ty(n.arm1)), n)
        self._e("jmp {}".format(l_end))
        self.fn.lines.append("{}:".format(l_arm2))
        self._discarding = d_keep
        self._emit_expr(n.arm2)
        self._arm_convert(ty, self._decay(self._ty(n.arm2)), n)
        self.fn.lines.append("{}:".format(l_end))

    def _arm_convert(self, to_ty, arm_ty, at) -> None:
        """Convert one conditional arm to the result type (§1c): the
        scalar re-intern rides _convert; pointer slots and the void
        statement shape carry the 64-bit interned value untouched (the
        same law _ex_binary's pointer path applies); fp bits are guarded
        once in _ex_cond and never re-wrapped (row 14)."""
        if isinstance(to_ty, ast.PtrType):
            return
        if _fp(to_ty):
            return                              # bits already guarded
        if isinstance(to_ty, ast.BuiltinType) and to_ty.name == "void":
            return
        self._convert(to_ty, at)

    def _w20d_kill_if_store(self, tgt) -> None:
        """M4 W20d D-E2 positional kill: a guard fact survives only while
        nothing that could move the guard's reads runs. A write landing in
        this frame's OWN scalar/struct slot (`env`, `env.swd`, the clone's
        renamed copies) cannot move a global the callee read; a global,
        an `*p`/`p->f`/`p[i]` write, or anything not a plain local can,
        and the fact dies (doubt keeps the call)."""
        if getattr(self, "_w20d_facts", None) is None:
            return
        n = tgt
        ok = False
        while True:
            if isinstance(n, ast.Ident):
                ok = n.name in getattr(self.fn, "locals", {})
                break
            if isinstance(n, ast.Select) and not n.arrow:
                n = n.base
                continue
            if isinstance(n, ast.Cast):
                n = n.operand
                continue
            break
        if not ok:
            self._w20d_facts = None
            self._w20d_killn += 1

    def _short_circuit(self, n) -> None:
        if _fp(self._ty(n.left)) or _fp(self._ty(n.right)):
            self._fp_guard(self._ty(n.left), self._int(n), n)
        l_out = self._label("sc")
        # M4 W20d D-E2: the RHS of `&&` runs ONLY on the operand's TRUTH
        # and the RHS of `||` ONLY on its FALSEHOOD — a zero-argument
        # guard call that decided that path carries its value into the
        # RHS evaluation (the fold entry answers it; see
        # `codegen._w20d_guard_fact`). The map is stacked and restored
        # around exactly the RHS; anything inside that could move the
        # guard's reads kills it positionally.
        _w20d_saved = self._w20d_facts
        _w20d_k0 = self._w20d_killn
        _w20d_fact = self._w20d_guard_fact(n.left, 1 if n.op == "&&" else 0)
        if _w20d_fact:
            self._w20d_facts = dict(_w20d_saved or {})
            self._w20d_facts.update(_w20d_fact)
        if n.op == "&&":
            l_false = self._label("scfalse")   # F1: zero path needs its own
            self._emit_expr(n.left)            # label; the true path jumps
            self._truth(n.left)                # over the xorl to l_out
            self._e("je {}".format(l_false))
            self._emit_expr(n.right)
            self._truth(n.right)
            self._e("setne %al")
            self._e("movzbq %al, %rax")
            self._e("jmp {}".format(l_out))
            self.fn.lines.append("{}:".format(l_false))
            self._e("xorl %eax, %eax")
            self.fn.lines.append("{}:".format(l_out))
        else:
            l_true = self._label("sctrue")
            self._emit_expr(n.left)
            self._truth(n.left)
            self._e("jne {}".format(l_true))
            self._emit_expr(n.right)
            self._truth(n.right)
            self._e("setne %al")
            self._e("movzbq %al, %rax")
            self._e("jmp {}".format(l_out))
            self.fn.lines.append("{}:".format(l_true))
            self._e("movl $1, %eax")
            self.fn.lines.append("{}:".format(l_out))
        # M4 W20d D-E2: the fact expires with the RHS scope (never
        # crosses a short-circuit boundary — the scope pin), and a KILL
        # that ran anywhere in here is positional: it died for the
        # enclosing scope too, so the saved map does NOT revive.
        self._w20d_facts = (None if self._w20d_killn != _w20d_k0
                            else _w20d_saved)

    def _convert(self, to_ty: ast.Node, at=None) -> None:
        """Truncate+extend the %rax slot to the canonical internment of
        to_ty (§2.2). A no-op for 64-bit targets and pointers; narrow signed
        re-signs, narrow unsigned zero-fills (§2.2 wrap both ways)."""
        to_ty = self._decay(to_ty)
        if is_i128(to_ty):
            # The 128-bit class never re-interns through %rax (the pair
            # law owns it — _i128_cast/_i128_value); reaching HERE is a
            # dispatch hole, so it stays LOUD and NAMED, never silent.
            self._err(at or self.tu, "internal: 128-bit value reached the "
                      "64-bit re-intern (§4 pair law)", "128-bit value")
        if isinstance(to_ty, ast.BuiltinType):
            ops = _CONV.get(to_ty.name)
            if ops is None:                     # float/double: storage only
                self._err(at or self.tu, "'{}' arithmetic is DEFERRED — "
                          "storage only (§1 row 14)".format(to_ty.name),
                          to_ty.name)
            for tmpl in ops:
                self._e(tmpl.format(r="%rax", e="%eax", b="%al", w="%ax"))

    def _convert_reg(self, to_ty: ast.Node, reg: str, at=None) -> None:
        """_convert for a named 64-bit register (%rax | %rcx | %rdx)."""
        to_ty = self._decay(to_ty)
        if not isinstance(to_ty, ast.BuiltinType):
            return
        ops = _CONV.get(to_ty.name)
        if ops is None:
            self._err(at or self.tu, "'{}' arithmetic is DEFERRED — "
                      "storage only (§1 row 14)".format(to_ty.name),
                      to_ty.name)
        fam = _REGFAM[reg]
        for tmpl in ops:
            self._e(tmpl.format(r=fam[0], e=fam[1], b=fam[2], w=fam[3]))

    def _common_ty(self, n: ast.Binary) -> ast.Node:
        lt = self._decay(self._ty(n.left))
        rt = self._decay(self._ty(n.right))
        if isinstance(lt, ast.PtrType) or isinstance(rt, ast.PtrType):
            return None                          # pointer op: no scalar wrap
        return self._uac(lt, rt, n)

    def _ex_binary(self, n) -> None:
        op = n.op
        if op in ("&&", "||"):
            self._short_circuit(n)
            return
        lt = self._decay(self._ty(n.left))
        rt = self._decay(self._ty(n.right))
        if (is_i128(lt) or is_i128(rt)) and not (
                isinstance(lt, ast.PtrType) or isinstance(rt, ast.PtrType)):
            # M4 W-B COMMIT-2: the PAIR module owns every pure-128 binary;
            # outside the measured subset (and for ptr+i128 mixes, a
            # named LOUD twin — gcc scales 128 indices, corpus volume 0)
            # the LOUD §5 wall answers. Nothing 128-bit silently rides
            # the 64-bit shapes below.
            if op in self._TI_PAIR_OPS:
                self._i128_binary(n, self._i128_signed(lt, rt))
                return
            self._err(n, "'{}' on 128-bit values is not in the subset "
                      "(§5)".format(op), op)
        lp, rp = isinstance(lt, ast.PtrType), isinstance(rt, ast.PtrType)
        if op in ("+", "-") and (lp or rp):
            # M4 W21 L-LINKADDR (MC 12404, card 13375): the link-time
            # address law folds (global symbol) +/- integer-constant BEFORE
            # the runtime shape; the fold's own doors (ptrdiff, non-const
            # count, statics) fall through to _ptr_add UNMOVED.
            if self._linkaddr_fold(n, op, lp, rp):
                return
            # M4 W21b MIXED-REGIME PAIR (MC 13375, boot-10): the runtime
            # pointer shape runs — its operand legs materialize UNDER the
            # pair door: every symbol in this subtree stays %rip (one
            # regime; gcc twin measured non-inlined, logs/w21-twin-
            # noninlined.txt). The foldable side (`p - (s + 4)`) defers
            # through the same counter — see _linkaddr_fold.
            self._runtime_pair += 1
            try:
                # elem_ty = the POINTED-TO type: .inner of the pointer (§4)
                self._ptr_add(n, op, (lt if lp else rt).inner)
            finally:
                self._runtime_pair -= 1
            return
        if op in ("<<", ">>"):
            # C: a shift's result type is its promoted LEFT operand alone.
            self._emit_expr(n.left)
            self._convert(self._ty(n), n)
            t = self._t()
            self._e("movq %rax, {}".format(t))
            self._emit_expr(n.right)
            self._e("movq %rax, %rcx")
            self._e("movq {}, %rax".format(t))
            self._unt()
            uns = is_unsigned(self._ty(n))
            self._e("{} %cl, %rax".format("shlq" if op == "<<"
                                          else ("shrq" if uns else "sarq")))
            self._convert(self._ty(n), n)
            return
        # scalar: usual arithmetic conversions bring BOTH operands to the
        # common type (§2.2) — convert, operate, re-wrap the result.
        ct = self._common_ty(n)
        self._emit_expr(n.left)
        self._convert(ct, n)
        t = self._t()
        self._e("movq %rax, {}".format(t))
        self._emit_expr(n.right)
        self._convert(ct, n)
        self._e("movq %rax, %rcx")
        self._e("movq {}, %rax".format(t))
        self._unt()
        uns = ct is not None and is_unsigned(ct)
        if op in _SETCC:
            self._e("cmpq %rcx, %rax")
            self._e("{} %cl".format((_SETCC_U if uns or lp or rp
                                     else _SETCC)[op]))
            self._e("movzbq %cl, %rax")
            return                             # 0/1 result: already interned
        elif op == "*":
            self._e("imulq %rcx, %rax")
        elif op in ("/", "%"):
            if uns:
                self._e("xorl %edx, %edx")
                self._e("divq %rcx")           # §2.2: unsigned division
            else:
                self._e("cqto")
                self._e("idivq %rcx")          # §4: truncate toward zero
            if op == "%":
                self._e("movq %rdx, %rax")
        else:
            self._e("{} %rcx, %rax".format(_ARITH[op]))
        self._convert(ct, n)                    # wrap the result to common type

    def _ptr_scale(self, esz: int, reg: str) -> None:
        """§4 scaling law, ONE mechanism (M2 fix-g2, MC 12460): an element
        COUNT in `reg` becomes bytes — x sizeof(elem). The binary path
        (_ptr_add) and the compound path (_ptr_assignop) share it; a
        missing scale here is the C2-2 SILENT (p += n moving n BYTES)."""
        if esz > 1:
            self._e("imulq ${}, {}".format(esz, reg))

    def _ptr_assignop(self, n, op, ty, vt, lp, rp) -> None:
        """§4 + M2 fix-g2 (MC 12460): `E1 op= E2` with a pointer side rides
        the SAME scaled law as the binary path (_ptr_scale), E1 evaluated
        EXACTLY once (address stashed, load + RMW through it). Measured
        gcc posture: p += p / p -= p / p &= k / i &= p are all rc1 ERRORS
        (probes sib*.c) — LOUD, never the raw addq/andq the old path
        emitted; i += p is the gnu89 warning-shape (rc0) and computes
        (int)(p + i*esz) — the binary law's pointer wins, scaled."""
        raw = self._ty(n.target)
        if isinstance(raw, ast.ArrayType):
            self._err(n, "assignment to expression with array type is not "
                      "in the subset (§4 — a gcc error)", n.op)
        if op not in ("+", "-") and (lp or rp):
            self._err(n, "'{}' with a pointer operand is not in the subset "
                      "(§4)".format(op), op)      # _binary_ty's law
        if lp and rp:
            if op == "+":
                self._err(n, "pointer + pointer is not in the subset (§4)",
                          "+")
            self._err(n, "'{}=' on two pointers is not in the subset (§4) "
                      "— the DIFFERENCE p - q is a value, never a pointer "
                      "update".format(op), n.op)
        if rp and op == "-":
            self._err(n, "'long - pointer' is not in the subset (§4)", "-")
        if lp:
            # p += n / p -= n: old pointer OP n*sizeof(*p)
            self._emit_expr(n.value)              # element count
            t0 = self._t()
            self._e("movq %rax, {}".format(t0))
            self._emit_addr(n.target)
            t1 = self._t()
            self._e("movq %rax, {}".format(t1))
            self._load(ty, "(%rax)", at=n)        # old pointer value
            self._e("movq {}, %rcx".format(t0))
            self._ptr_scale(self._size(ty.inner, n), "%rcx")
            self._e("addq %rcx, %rax" if op == "+" else "subq %rcx, %rax")
            self._e("movq {}, %rdx".format(t1))
            self._store(ty, "(%rdx)", at=n)       # value = new pointer (§4)
            self._unt(2)
            return
        # i += p: i*esz + p, stored through the scalar target (wrap = the
        # gnu89 truncation the assignment carries; run-pair cannot print
        # the ASLR value — test_core_m2_fixg2b pins compile+exit).
        self._emit_expr(n.value)                  # pointer value
        t0 = self._t()
        self._e("movq %rax, {}".format(t0))
        self._emit_addr(n.target)
        t1 = self._t()
        self._e("movq %rax, {}".format(t1))
        self._load(ty, "(%rax)", at=n)            # old scalar
        self._ptr_scale(self._size(vt.inner, n), "%rax")
        self._e("movq {}, %rcx".format(t0))
        self._e("addq %rcx, %rax")
        self._convert(self._ty(n), n)             # store-law wrap (§4)
        self._e("movq {}, %rdx".format(t1))
        self._store(ty, "(%rdx)", at=n)
        self._reintern_stored(ty)
        self._unt(2)

    def _arith_scale(self, elem_ty, at) -> int:
        """M4 W15e (MC 12404.2.219): the element SIZE OF POINTER
        ARITHMETIC — the shipped `_size` law with ONE named widening: a
        FUNCTION element scales 1. gcc 11.4 REC MEASURED at own hands:
        `f - 3` moves the address by 3 and `f - g` answers the raw
        difference (BPF_EMIT_CALL's `.imm = (FUNC) - __bpf_call_base`,
        filter.c:441:163 seed) — rc0 both. The SIZEOF sentence is NOT
        this helper's business: sizeof(function) keeps the VERBATIM §4
        wall (p04 pins it; the W15a pair's "gcc ERRORS the same form"
        is contradicted at own hands — gcc answers 1 — the wall stands
        as a NAMED LOUD-DIV, GATE IS THE WALL)."""
        if isinstance(elem_ty, ast.FuncType):
            return 1
        return self._size(elem_ty, at)

    def _ptr_add(self, n, op, elem_ty) -> None:
        lt = self._decay(self._ty(n.left))
        lp = isinstance(lt, ast.PtrType)
        if op == "+" and lp and isinstance(self._decay(self._ty(n.right)),
                                           ast.PtrType):
            # M2 fix-g2 (MC 12460): binary p + p is a gcc ERROR — mirrored
            # LOUD here (the _ty law already walls it; codegen mirrors).
            self._err(n, "pointer + pointer is not in the subset (§4)", "+")
        if op == "-" and lp and isinstance(self._decay(self._ty(n.right)),
                                           ast.PtrType):
            self._emit_expr(n.left)
            t = self._t()
            self._e("movq %rax, {}".format(t))
            self._emit_expr(n.right)
            self._e("movq %rax, %rcx")
            self._e("movq {}, %rax".format(t))
            self._unt()
            self._e("subq %rcx, %rax")
            esz = self._arith_scale(elem_ty, n)
            if esz > 1:
                self._e("movq ${}, %rcx".format(esz))
                self._e("cqto")
                self._e("idivq %rcx")       # §6 builtins never take pointers
            return
        if op == "-" and not lp:
            self._err(n, "'long - pointer' is not in the subset (§4)", "-")
        self._emit_expr(n.left if lp else n.right)     # pointer value
        t = self._t()
        self._e("movq %rax, {}".format(t))
        self._emit_expr(n.right if lp else n.left)     # integer count
        self._ptr_scale(self._arith_scale(elem_ty, n), "%rax")
        self._e("movq %rax, %rcx")
        self._e("movq {}, %rax".format(t))
        self._unt()
        self._e("addq %rcx, %rax" if op == "+" else "subq %rcx, %rax")

    def _head_linkaddr_law(self, at) -> bool:
        # M4 W21 (MC 13375) — the ONE predicate of the head-gate. C in
        # kernel-proper `.head.text` is written for LINK-TIME semantics and
        # `fixup_pointer()` absorbs the runtime offset (head64.c's own
        # comment: "the compiler doesn't have to generate PC-relative
        # relocations ... clang does not ... boot-time crashes"). The
        # decompressor TUs share the `__head` spelling but NOT the regime
        # (they run where they loaded) — file path is the regime witness.
        f = getattr(at, "file", None) or ""
        return (getattr(self.fn, "section", None) == ".head.text"
                and "boot/compressed" not in f)

    def _linkaddr_fold(self, n, op, lp, rp) -> bool:
        # M4 W21 L-LINKADDR (MC 12404, card 13375): THE LINK-TIME ADDRESS
        # LAW. The C value of `(address of a global symbol) +/- integer
        # constant expression` is a LINK-TIME constant — the gcc twin
        # materializes it as ONE absolute expression (measured at W21:
        # head64.o `movabs $0x1000000` for `_text - __START_KERNEL_map`).
        # blcc's runtime shape (`lea sym(%rip)` then sub) computes the
        # value AT RUN TIME, which differs whenever code does not execute
        # at its link VA: __head/.head.text runs identity-mapped, where
        # the lea yields the PHYSICAL load address — the boot crash of
        # e157935 (load_delta 0xffffffff80000000, poisoned phys_base and
        # CR3 candidate 0xffffffff825ba000, hung RAX at
        # secondary_startup_64_no_verify+0x34, both runtime-probed faces
        # .tmp/m4-w21-build). Emission: `movabsq $sym+(delta), %rax` —
        # GAS resolves the absolute expression with the full signed-64
        # addend (R_X86_64_64), link-time semantics by construction.
        # DOORS (priced, UNMOVED): ptrdiff (lp == rp); a non-constant or
        # unfordable count; `int - ptr`; function-scope statics (shadowed
        # name) and file-scope statics (is_static — head code always
        # carries those through fixup_pointer(), self-consistent RIP);
        # the scalar sibling `(unsigned long)sym - K` (Cast-wrapped, no
        # pointer operand) stays runtime and is DISCLOSED in the verdict.
        if lp == rp:
            return False
        if self._runtime_pair:
            # M4 W21b MIXED-REGIME PAIR (MC 13375, boot-10 #PF class): a
            # foldable side INSIDE a live runtime pointer-arithmetic
            # subtree (e.g. `p - (s + 4)`, or the bare `_text` decay of
            # fixup_pointer's `ptr - (void *)_text`) is MIXED regime —
            # the pair runs runtime, both legs. The gcc twin (measured
            # non-inlined, logs/w21-twin-noninlined.txt) references the
            # symbol R_X86_64_PC32 in every such parent; a movabs under
            # the pair computes runtime-minus-link = the +0x80000000
            # skew on every fixup base that killed boot-10.
            return False
        if not self._head_linkaddr_law(n):
            # COMMIT-2 head-gate (MC 13375): outside kernel-proper
            # .head.text the runtime shape is kept UNMOVED — normal code
            # executes at its link VA (values agree) and the relocated
            # decompressor NEEDS the runtime reading.
            return False
        L, R = n.left, n.right
        if lp:
            symx, cntx, sign = L, R, (1 if op == "+" else -1)
        elif op == "+":
            symx, cntx, sign = R, L, 1
        else:
            return False
        while isinstance(symx, ast.Cast):
            symx = symx.operand
        if isinstance(symx, ast.Unary) and symx.op == "&":
            symx = symx.operand
        if not (isinstance(symx, ast.Ident)
                and not self._static_visible(symx.name)):
            return False
        g = self.globals.get(symx.name)
        if g is None or g.is_static:
            return False
        from blcc.lexer import DiagError as _DE
        try:
            # THE ONE fold entry (types._fold_const) answers the count;
            # a non-constant raises and the runtime shape stands (the
            # consult-and-catch precedent is types.py `_types_compatible`
            # consult at the same door).
            c = self._fold_const(cntx, n)
        except _DE:
            return False
        if c is None:
            return False
        elem = (self._decay(self._ty(L)) if lp
                else self._decay(self._ty(R))).inner
        delta = sign * c * self._arith_scale(elem, n)
        self._e("movabsq ${}+({}), %rax".format(symx.name, hex(delta)))
        return True

    # -- lvalue addresses --------------------------------------------------------------------

    def _ex_compoundlit(self, n) -> None:
        # §1 row 11 VALUE position: scalars yield the value; aggregates
        # yield the object's address (blcc's aggregate-value convention).
        ty = self._untype(n.ty)
        if not isinstance(ty, (ast.ArrayType, ast.StructType)):
            init = n.init
            if isinstance(init, ast.InitList):
                if len(init.items) != 1:
                    self._err(n, "too many initializers for a scalar "
                              "compound literal (§4)", "{")
                init = init.items[0]
            self._emit_expr(ast.Cast(n.file, n.line, n.col, n.ty, init))
            return
        self._emit_clit_slot(n)

    def _emit_clit_slot(self, n):
        """Materialize a compound literal into an unnamed frame object and
        leave its ADDRESS in %rax (the auto-storage law of §1 row 11: the
        object lives as long as the enclosing block — a frame slot is a
        safe superset; the address may escape, gcc-verified)."""
        ty = self._sized_array_decl(self._untype(n.ty), n.init, n) \
            if isinstance(n.ty, ast.ArrayType) else self._untype(n.ty)
        off = self._slot(ty, n)
        self._zero_local(off, self._size(ty, n))
        self._init_item(off, ty, n.init, n)
        self._e("leaq {}(%rbp), %rax".format(off))
        return off

    def _emit_addr(self, n: ast.Node) -> None:
        """Address of an lvalue into %rax (§4 lvalues: idents, *p, [], members)."""
        if isinstance(n, ast.Ident):
            ra = self._asm_regasm(n.name)
            if ra is not None:
                # M3 §3.10/S17: a bind has NO storage object — &bind and
                # compound RMW (which ride address materialization) hit
                # this wall; 0 sites, never silently wrong.
                self._err(n, "address of a §3.10 register-asm variable: "
                          "the value has no storage object — '&bind' and "
                          "compound read-modify-write on a bind are "
                          "0-site constructs (§3.10/S17)", "&", "asm")
        if isinstance(n, ast.CompoundLit):
            # §1 row 11: &literal — scalar literals need the storage too
            # (`int *q = &(int){42};` is legal gnu89 and writable).
            ty = self._untype(n.ty)
            if isinstance(ty, (ast.ArrayType, ast.StructType)):
                self._emit_clit_slot(n)
                return
            off = self._slot(ty, n)
            init = n.init
            if isinstance(init, ast.InitList):
                if len(init.items) != 1:
                    self._err(n, "too many initializers for a scalar "
                              "compound literal (§4)", "{")
                init = init.items[0]
            self._emit_expr(ast.Cast(n.file, n.line, n.col, n.ty, init))
            self._store(self._decay(ty), "{}(%rbp)".format(off), at=n)
            self._e("leaq {}(%rbp), %rax".format(off))
            return
        if isinstance(n, ast.Ident):
            if self._static_visible(n.name):
                # §1c (MC 12486): &static-local = its TU symbol (§1c law);
                # W-U COMMIT-3: same ONE predicate (spliced local wins).
                sym = self.fn.statics[n.name][0]
                self._e("leaq {}(%rip), %rax".format(sym))
                return
            if n.name in self.fn.locals:
                self._e("leaq {}(%rbp), %rax".format(self.fn.locals[n.name][0]))
                return
            if n.name in self.globals:
                # M4 W21 COMMIT-3 (MC 13375): the address-of door stays
                # %rip UNMOVED even in .head.text — the gcc twin's OPERAND
                # law: loads/stores and pointer-argument materialization
                # ride `sym(%rip)` everywhere (measured: its
                # startup_64_setup_env stores to startup_gdt_descr(%rip));
                # that function runs identity-mapped on the DECOMPRESSOR's
                # tables, where the link VA of .data is NOT MAPPED — an
                # absolute store base there is the boot-9 #PF
                # (e=0002 CR2=ffffffff824240a2 at startup_64_setup_env,
                # intlog face). Only the VALUE materialization of an
                # address (integer-cast, decay) is the link-time absolute.
                self._e("leaq {}(%rip), %rax".format(n.name))
                return
            if n.name in self.sigs:
                # M4 W2 VALUES (MC 12545): `&fn` decays to the SAME
                # measured data-reference emission as the bare name
                # (b1k.s: `cmpq $add, slot(%rip)` — absolute immediate).
                self._e("movq ${}, %rax".format(n.name))
                return
            self._err(n, "no addressable object '{}': enum constants have "
                     "no address (§4)".format(n.name), n.name)
        if isinstance(n, ast.Assign):
            # M4 W-H COMMIT-2 (MC 12645): the VALUE-AS-ADDRESS law —
            # the assignment's value IS its target (the i128 PAIR COPY
            # precedent), so `(w = gs).a` and `v2 = w = gs` read the
            # object the copy just filled. Emit it: %rax lands on the
            # target already.
            self._ex_assign(n)
            return
        if isinstance(n, ast.Unary) and n.op == "*":
            self._emit_expr(n.operand)                 # pointer value IS it
            return
        if isinstance(n, ast.Index):
            self._emit_expr(n.base)                    # array decay (§4)
            t = self._t()
            self._e("movq %rax, {}".format(t))
            self._emit_expr(n.index)
            esz = self._size(self._ty(n), n)
            if esz not in (0, 1):
                self._e("imulq ${}, %rax".format(esz))
            self._e("movq {}, %rcx".format(t))
            self._unt()
            self._e("addq %rcx, %rax")
            return
        if isinstance(n, ast.Select):
            off = self._member_off(n)
            if n.arrow:
                self._emit_expr(n.base)
            else:
                self._emit_addr(n.base)
            if off:
                self._e("addq ${}, %rax".format(off))
            return
        if isinstance(n, ast.Call) and isinstance(
                self._decay(self._ty(n)), ast.StructType):
            # M4 W-M (MC 12670): a struct-by-value CALL IS addressable —
            # at its caller temp. _sret_post left the RESULT ADDRESS in
            # %rax; the shipped W-H source-address/block-copy law takes
            # it from here (`t = f();` and `struct S t = f();` both
            # copy from the temp; `f().m` adds the member offset).
            self._emit_expr(n)
            return
        if isinstance(n, ast.Cond) and isinstance(
                self._decay(self._ty(n)), ast.StructType):
            # M4 W-AB COMMIT-1 (MC 12783) — the SECOND home of the ONE
            # struct-value law, its VALUE-as-address FAMILY: this family
            # already carries Assign (W-H), struct-valued Call (W-M) and
            # StmtExpr (W-U) as copy-SOURCE addresses; the conditional
            # was the missing member. Its value IS the address of the
            # materialized temp, so `r = c ? a : b;` and `(c ? a : b).m`
            # answer through `_ex_cond`'s arm — control-flow SELECTED,
            # run ONCE, no faked hidden return.
            self._emit_expr(n)
            return
        if isinstance(n, ast.StmtExpr):
            # M4 W-U COMMIT-1 (MC 12739) — L3, the SOURCE-ADDRESS arm of
            # the statement-expression law: `({...})` in copy-SOURCE
            # position answers the address of what its final expression
            # names, for ANY body (the cmpxchg/`spinlock` return-value
            # class, 279 first-wall streams at tip — the tip ran the
            # group for its side effects and then LOUDed "not an
            # addressable l-value", which is what stopped init/main.o).
            # The lvalue POSITION law (L1/L2/L4/L5: transparent body, no
            # volatile final, final must itself be an lvalue) is decided
            # where the CONTEXT is known — blcc/expr_parser.py
            # `_se_lvalue_law`; this arm is deliberately body-blind
            # because a multi-statement body IS legal as a copy source.
            self._se_run(n, True, as_addr=True)
            return
        self._emit_expr(n)                             # rvalue: not addressable
        self._err(n, "not an addressable l-value (§4)", self._what(n))
