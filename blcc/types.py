# LINES reason: the type law (sizes, UAC, decay, fold, layout, typeof) is the
# single §4 answer-table shared by parser, sema and both codegens — one file
# keeps the measured gcc gnu89 law rows beside the code that implements them.
"""Type answers for codegen (ARCHITECTURE.md §4): sizes, the decay rule,
struct layout (§4 natural alignment), type-of-expression, and the §6 builtin
result kinds. This is the shared base of blcc.codegen.Codegen: every method
reads tables Codegen collects (structs/enums/globals/sigs/fn.locals/tu)."""
from __future__ import annotations

import dataclasses
from typing import Dict, List, Tuple

from blcc import ast, predef
from blcc.lexer import DiagError
from blcc.runtime import BUILTINS

TYPE_SIZE = {
    # M2 §1 row 2 (gcc 11.4 LP64 measured): the full scalar family. Names are
    # the PARSER-NORMALIZED spellings (`signed int` → `int`, bare `signed`
    # → `int`; `signed char` keeps its distinct identity).
    # M4 W2 COMMIT-0 (MC 12545): C99 `_Bool` — measured sizeof == 1.
    "char": 1, "signed char": 1, "unsigned char": 1,
    "short": 2, "unsigned short": 2,
    "int": 4, "unsigned int": 4,
    "long": 8, "unsigned long": 8,
    "long long": 8, "unsigned long long": 8,
    # M4 W-B (MC 12596): __int128 family — sizeof/alignof MEASURED 16/16
    # (gcc 11.4, facts1.c); spec words commute with the sign family only.
    "__int128": 16, "unsigned __int128": 16,
    "float": 4, "double": 8,          # STORAGE only (§1 row 14): arith LOUD
    "_Bool": 1,                      # sizeof measured 1; promotes to int
    "void": 0,
}
UNSIGNED_NAMES = frozenset({"unsigned char", "unsigned short", "unsigned int",
                            "unsigned long", "unsigned long long",
                            "unsigned __int128"})
_RANK = {"int": 1, "unsigned int": 1, "long": 2, "unsigned long": 2,
         "long long": 3, "unsigned long long": 3,
         # M4 W-B (MC 12596): 128-bit sits ABOVE long long (gcc-measured
         # UAC: any 64-bit operand converts UP to the 128 operand's type).
         "__int128": 4, "unsigned __int128": 4}
_UNSIGNED_OF = {"int": "unsigned int", "long": "unsigned long",
                "long long": "unsigned long long",
                "__int128": "unsigned __int128"}

# M4 W-B (MC 12596): the 128-bit class, one membership test everywhere.
I128_NAMES = frozenset({"__int128", "unsigned __int128"})


def is_i128(ty) -> bool:
    return isinstance(ty, ast.BuiltinType) and ty.name in I128_NAMES


def is_unsigned(ty) -> bool:
    return isinstance(ty, ast.BuiltinType) and ty.name in UNSIGNED_NAMES


def bswap_const(name: str, v: int) -> int:
    """M4 W-Z COMMIT-CL (MC 12774): THE byte-swap-of-a-constant law, at the
    builtin's OWN result width (u16/u32/u64 masks) — one home, TWO doors.
    W-W shipped the 32/64 arm at the codegen folder (the crc32 table);
    W-Z's kill-sim measured the rest of the law's reach: the case-label
    door (`case htons(ETH_P_IP):`, the netdevice.h:4798 walk wall) needs
    the SAME arm at the parse-side folder, and the kernel_extable re-wall
    (`static const __be16 m = bswap16(0xfff0)`, etherdevice.h:80 §4) proved
    the 16-bit member was missing at THIS door. AM31's one-home warning in
    live action: the law is one law; arming one door left the other wall
    standing (sims 12768 §1c). Non-constant operands never reach here —
    each door's own LOUD twin stands (cl14: gcc refuses there too)."""
    if name.endswith("16"):
        v &= 0xFFFF
        return int.from_bytes(v.to_bytes(2, "big"), "little")
    if name.endswith("32"):
        v &= 0xFFFFFFFF
        return int.from_bytes(v.to_bytes(4, "big"), "little")
    v &= (1 << 64) - 1
    return int.from_bytes(v.to_bytes(8, "big"), "little")


def _roundup8(n: int) -> int:
    return (n + 7) & ~7


def call_target_ret(callee_ty):
    """M4 W-AA (MC 12780): THE one home of "what does a call return" —
    the body `TypeMap._ind_call_ty` shipped (the M4 W3 (MC 12563) §2 R1
    law), lifted to module level so the light parse-side mirror
    `Parser.expr_type` can answer a Call with the SAME text instead of
    restating it: the sims (card 12778 §5) planted exactly that second
    call-law home and their one-home law is binding here — engine and
    mirror type the same callee or not at all. The callee arrives in its
    undecayed typing view: the callee DECAYS to PtrType(FuncType) (the
    fn-ptr value; the FuncType designator `(*fp)` and an array element
    ride the same decay, C 6.3.2.1/6.7.6.3p7 — the `_decay` law this file
    owns) and the call's TYPE is the TARGET's return. NO qualifier eat
    here: the lifted body never had one, and the engine hands this home
    only unqualified types (`_ty` untypes at every arm) — a top-qualified
    callee is eaten by each CALLER's decay view, the engine's `_decay`
    upstream of `_ind_call_ty` and the light mirror's per-arm `_unqual`
    (the shipped posture at parser.py's Ident/Select arms; measured at
    the a22/a29/a30 rows), so the two sides can never disagree about a
    qualified callee. None answers every
    shape that is NOT a callable target — the home stays silent and each
    CALLER keeps its own refusal sentence: `_ind_call_ty` LOUDs the §8
    gcc-rc1 twin, the light mirror answers None so the parse gate keeps
    its §8 sentence (ca16/ca17 stay BOTH-REFUSE, the safe direction)."""
    ty = callee_ty
    if isinstance(ty, ast.ArrayType):
        ty = ast.PtrType(ty.file, ty.line, ty.col, ty.inner)
    elif isinstance(ty, ast.FuncType):
        ty = ast.PtrType(ty.file, ty.line, ty.col, ty)
    if isinstance(ty, ast.PtrType) and isinstance(ty.inner, ast.FuncType):
        return ty.inner.ret
    return None


def walk_fields(members, structs):
    """Flat (name, type) view of a member list with anonymous nested
    struct/union members PROMOTED (gcc 11.4 -std=gnu89 measured, MC 12460
    stage T+7: an untagged inline definition with no declarator is an
    anonymous member whose names join the enclosing namespace; a TAGGED
    specifier without declarator is never a Member record at all)."""
    for m in members:
        if m.name is not None:
            yield m.name, m.type
        elif getattr(m, "width", None) is None:
            # §1 row 12 (M45): an ANONYMOUS bitfield has no declarator
            # too, but contributes NO name — only bits (measured).
            nested = structs.get(m.type.tag)
            if nested:
                for pair in walk_fields(nested, structs):
                    yield pair



def what(n) -> str:
    """§8 literal-naming: the offending CONSTRUCT as found '...' — never a
    Python node class name (DA-c3 P1-1). Identifiers render as their own
    source token; the fallback never echoes a class name. Shared by the
    parser, sema and both codegens (module function: the mixins stay
    independent)."""
    if isinstance(n, ast.Ident):
        return n.name
    if isinstance(n, ast.IntLit):
        return "integer literal"
    if isinstance(n, ast.CharLit):
        return "char literal"
    if isinstance(n, ast.FloatLit):
        return "floating literal"
    if isinstance(n, ast.StrLit):
        return "string literal"
    if isinstance(n, ast.LabelAddr):
        return "&&label"
    if isinstance(n, ast.StmtExpr):
        return "statement expression"
    if isinstance(n, ast.TypeOf):
        return "__typeof__"
    if isinstance(n, ast.Qualified):
        return what(n.inner)
    if isinstance(n, ast.Call):
        return "call expression"
    if isinstance(n, ast.Cast):
        return "cast expression"
    if isinstance(n, ast.Sizeof):
        return "sizeof expression"
    if isinstance(n, ast.Alignof):
        return "alignof expression"              # M4 W2.5 (MC 12557)
    if isinstance(n, ast.Binary):
        return "{} expression".format(n.op)
    if isinstance(n, ast.Cond):
        return "conditional expression"        # §1c (MC 12486), §8 style
    if isinstance(n, ast.Comma):
        return "comma expression"              # §1c, §8 style
    if isinstance(n, ast.Unary):
        return "{} expression".format(n.op)
    if isinstance(n, ast.BuiltinType):
        return n.name
    if isinstance(n, ast.PtrType):
        return "pointer"
    if isinstance(n, ast.ArrayType):
        return "array"
    if isinstance(n, ast.FuncType):
        return "function"                             # M4 W1
    if isinstance(n, ast.StructType):
        return "struct {}".format(n.tag)
    if isinstance(n, ast.InitList):
        return "{"
    return "construct"


def stmtexprs_in_expr(s):
    """Statement-expressions reachable through a node's EXPRESSION fields
    (VarDecl.init, ExprStmt.expr, Return.value, binary operands, call
    args, asm operands…). Structural statement fields (stmts/body/then/
    orelse/stmt) are NOT descended — the statement walk already owns
    those (one owner, no double-registered labels). M4 W-S (MC 12716):
    relocated from blcc/codegen.py to this walker home beside
    stmt_children, because the INLINER label law now needs the same
    reach (scoped `__label__` groups); one walker, two callers."""
    out = []
    if not dataclasses.is_dataclass(s):
        return out
    for f in dataclasses.fields(s):
        if f.name in ("stmts", "body", "then", "orelse", "stmt"):
            continue
        v = getattr(s, f.name, None)
        items = v if isinstance(v, (tuple, list)) else (v,)
        for x in items:
            if isinstance(x, ast.StmtExpr):
                out.append(x)
            elif isinstance(x, ast.Node):
                out.extend(stmtexprs_in_expr(x))
    return out


def stmt_children(s):
    """Statement children of a node — the ONE walk shared by the label
    pre-pass (§2A M2-C1), the statement-expression type simulation and
    the jump-depth accounting (Codegen._child_stmts delegates)."""
    if isinstance(s, ast.Compound):
        return list(s.body)
    if isinstance(s, ast.If):
        return [x for x in (s.then, s.orelse) if x is not None]
    if isinstance(s, (ast.While, ast.DoWhile, ast.For)):
        return [s.body]
    if isinstance(s, ast.Switch):
        return list(s.body)
    if isinstance(s, ast.StmtExpr):
        return list(s.stmts)      # §2.4: labels live inside `({...})`
    if isinstance(s, (ast.Case, ast.Default, ast.CaseRange, ast.Label)):
        return [s.stmt] if s.stmt is not None else []
    return []


class CompatLawMixin:
    """§2.12/§2.6d THE ONE type-identity law text (M4 W-L, MC 12665).
    Two hosts run it: TypeMap (codegen — the §2.12 call fold, _Generic)
    and the Parser fold host (bitfield-width/enum/SA folding through
    fold_truthy's compat arm). Each host supplies the
    `_tyof_materialize(expr)` hook — TypeMap._ty on the codegen side,
    the parser's shipped expr_type mirror on the fold side (the SAME
    peel _csize/_calign already ride) — and a `_fold_const(size, at)`
    constant law for the ArrayType arm."""

    # -- §2.12 / §2.6d: the two type-identity predicates ----------------------

    def _resolve_tyof(self, ty):
        """Resolve __typeof__ wrappers WITHOUT dropping qualifiers — the
        compatibility predicates need the pointee-level markers that
        _untype erases for layout (§2.12: `(int*, const int*)` = 0)."""
        while isinstance(ty, ast.TypeOf):
            ty = (ty.typ if ty.typ is not None
                  else self._tyof_materialize(ty.expr))
        return ty

    @staticmethod
    def _split_q(ty):
        """Top-level qualifier set + the unqualified spine."""
        qs = []
        while isinstance(ty, ast.Qualified):
            qs.append(ty.qual)
            ty = ty.inner
        return frozenset(qs), ty

    def _ty_eq_strict(self, a, b) -> bool:
        """C 'compatible types' as the oracle applies it to _Generic keys
        and to POINTER POINTERS (§2.6d: key qualifiers ARE significant;
        §2.12: `(int*, const int*)` = 0 — pointee qual is NOT top-level).
        Nominal struct identity by TAG; arrays by (element, size)."""
        qa, a = self._split_q(a)
        qb, b = self._split_q(b)
        if qa != qb:
            return False
        a = self._resolve_tyof(a)      # may expose a new Qualified layer
        b = self._resolve_tyof(b)
        qa, a = self._split_q(a)
        qb, b = self._split_q(b)
        if qa != qb:
            return False
        if isinstance(a, ast.BuiltinType) and isinstance(b, ast.BuiltinType):
            return a.name == b.name    # char vs signed char: distinct names
        if isinstance(a, ast.PtrType) and isinstance(b, ast.PtrType):
            return self._ty_eq_strict(a.inner, b.inner)
        if isinstance(a, ast.ArrayType) and isinstance(b, ast.ArrayType):
            if a.size is None or b.size is None:
                return False
            return (self._fold_ice(a.size, a) ==
                    self._fold_ice(b.size, b) and
                    self._ty_eq_strict(a.inner, b.inner))
        if isinstance(a, ast.StructType) and isinstance(b, ast.StructType):
            return a.tag == b.tag      # nominal: same-shape, new tag ⇒ 0
        if isinstance(a, ast.FuncType) and isinstance(b, ast.FuncType):
            # M4 W1: fn-ptr TYPE equality (reached through PtrType recursion
            # — `__builtin_types_compatible_p(hnd_t, hnd_t)` spells the TYPE
            # with a typedef NAME, no abstract declarator).
            return (a.variadic == b.variadic
                    and len(a.params) == len(b.params)
                    and self._ty_eq_strict(a.ret, b.ret)
                    and all(self._ty_eq_strict(x.type, y.type)
                            for x, y in zip(a.params, b.params)))
        return False

    def _types_compatible(self, a, b) -> bool:
        """__builtin_types_compatible_p (§2.12 MEASURED): TOP-LEVEL quals
        are IGNORED on both sides (`(int, const int)` = 1), everything
        below stays strict (`(int*, const int*)` = 0)."""
        _, a = self._split_q(self._resolve_tyof(a))
        _, b = self._split_q(self._resolve_tyof(b))
        return self._ty_eq_strict(a, b)

    # -- §2.6d: the selection law pieces (M4 W10, MC 12404.2.193) ----------
    # LIFTED VERBATIM out of `TypeMap.generic_select` so the Parser's
    # light mirror (`Parser.expr_type`'s Generic arm) runs the SAME
    # selection text the engine and codegen ride — the W-AA
    # `call_target_ret` posture applied to the selection law: two hosts,
    # ONE law text; the LOUD policy stays with each host (TypeMap ships
    # the measured §2.6d sentences, mirror-arm refusals answer None — the
    # §2.12 safe direction that keeps every §8 gate sentence UNMOVED).

    def _generic_dup_law(self, n) -> bool:
        """§2.6d dup-assoc check — fires regardless of the control
        (the engine's ordering: dup FIRST, control typing after)."""
        for i in range(len(n.assocs)):
            for j in range(i + 1, len(n.assocs)):
                if self._ty_eq_strict(n.assocs[i][0], n.assocs[j][0]):
                    return True
        return False

    def _generic_match_law(self, n, cty):
        """§2.6d STRICT match on the CONVERTED control type (a key with a
        top-level qualifier matches NOTHING — the converted control is
        never qualified); `default:` answers when no key matches; None =
        no match AND no default — the host decides LOUD or None."""
        for pair in n.assocs:
            if self._ty_eq_strict(cty, pair[0]):
                return pair
        if n.default is not None:
            return (None, n.default)
        return None

    def _lvalue_convert(self, ty):
        """§2.6d arm of the selection rule: the control loses top-level
        qualifiers (lvalue conversion) and an ARRAY control is ADJUSTED to
        pointer-to-element (`int[4]:` key never matches, measured).
        M4 W10: LIFTED from TypeMap onto the ONE-law Mixin — the
        materializer is a HOST hook: TypeMap runs its full `_untype`,
        the Parser fold host the light `_light_type_view` (same walk,
        the §2.12-safe None direction where the mirror cannot answer)."""
        ty = self._view_materialize(ty)
        _, ty = self._split_q(ty)
        if isinstance(ty, ast.ArrayType):
            return ast.PtrType(ty.file, ty.line, ty.col, ty.inner)
        return ty


class TypeMap(CompatLawMixin):

    # -- compat-law host hooks: codegen-side materializers ----

    def _tyof_materialize(self, expr):
        return self._ty(expr)

    def _view_materialize(self, ty):
        # M4 W10 (MC 12404.2.193): the compat-law TYPE-VIEW host the
        # lifted `_lvalue_convert` runs — the data-side `_untype` law,
        # byte-identical behavior to the pre-lift generic_select face.
        return self._untype(ty)

    # -- diagnostics ---------------------------------------------------------

    def _err(self, at, message: str, found: str, phase: str = "sema"):
        raise DiagError(phase, at.file, at.line, at.col, message, found)

    def _what(self, n) -> str:
        """§8 literal-naming — see module-level what()."""
        return what(n)

    # -- type sizing (§4 table lives HERE, never in ast.py) ---------------------

    def _untype(self, ty: ast.Node) -> ast.Node:
        """§2.6 / §2A M2-C5 leg 3: materialize `__typeof__` into the
        concrete type node it stands for — `__typeof__(expr)` is the type
        of the expression (TYPED, never evaluated: `__typeof__(called=1)`
        leaves `called` untouched, §2.6 measured), `__typeof__(type)` the
        type itself. Recursive through Ptr/Array wrappers.

        M4 W-H (MC 12645): the `auto` flag marks the __auto_type FORM —
        same walk PLUS the MEASURED value-conversion law: the declared
        type is the INITIALIZER'S type after value conversion (arrays/
        functions DECAY, TOP-level qualifiers DROP, pointed-to quals
        survive inside). That is exactly where the two forms differ
        (typeof(ca) is int[4]; typeof(ci) keeps const — measured
        difference table in tests/test_core_m4wh1.py)."""
        if isinstance(ty, ast.TypeOf):
            if ty.auto:
                return self._auto_value_ty(ty)
            if ty.typ is not None:
                return self._untype(ty.typ)
            return self._ty(ty.expr)
        if isinstance(ty, ast.Qualified):
            return self._untype(ty.inner)   # layout ignores qualifiers
        if isinstance(ty, ast.PtrType):
            return ast.PtrType(ty.file, ty.line, ty.col,
                               self._untype(ty.inner))
        if isinstance(ty, ast.ArrayType):
            # §1 row 13 (M46): the FAM marker must SURVIVE materialization
            # — dropping it turned sizeof(s.v) into the silent 8 of param
            # decay instead of the gcc ERROR (caught by test_fam_sof).
            return ast.ArrayType(ty.file, ty.line, ty.col,
                                 self._untype(ty.inner), ty.size,
                                 getattr(ty, "fam", False))
        return ty

    def _auto_value_ty(self, ty: ast.Node) -> ast.Node:
        """M4 W-H (MC 12645): the MEASURED __auto_type value law —
        type of the initializer after VALUE CONVERSION: top-level
        qualifiers drop (`__auto_type v = ci; v = 7;` rc 0, the typeof
        twin rc 1), arrays and functions DECAY (`ca` -> int*, `foo` ->
        fn ptr; sizeof 8 both, probes at_probe.py), pointed-to quals
        stay where they are (inside the spine — NOT re-wrapped, the
        law only strips the TOP). A `void` init has no value type: the
        same measured sentence the parser arm ships for the light
        forms (`variable or field declared void`, gcc rc1)."""
        vty = self._untype(self._ty(ty.expr))
        _qs, spine = self._split_q(vty)
        if isinstance(spine, ast.BuiltinType) and spine.name == "void":
            self._err(ty, "variable or field declared void (measured gcc "
                      "rc1: there is no type to infer from a void "
                      "expression)", "__auto_type")
        return self._decay(spine)

    def _ty_stmtexpr(self, n: ast.Node) -> ast.Node:
        """§2.4(c): type of `({...; e;})` = type of the final expression —
        resolved with the braced group's declarations IN SCOPE (types
        registered in a locals snapshot; no emission, restore always)."""
        saved = dict(self.fn.locals)
        try:
            stack = list(n.stmts)
            while stack:
                s = stack.pop(0)
                if isinstance(s, ast.VarDecl):
                    self.fn.locals[s.name] = (0, self._untype(s.type),
                                              s.type)
                stack.extend(stmt_children(s))
            if n.value is None:
                return ast.BuiltinType(n.file, n.line, n.col, "void")
            return self._ty(n.value)
        finally:
            self.fn.locals = saved

    def _size(self, ty: ast.Node, at=None) -> int:
        if isinstance(ty, (ast.TypeOf, ast.PtrType, ast.ArrayType,
                           ast.Qualified)):
            ty = self._untype(ty)
        if isinstance(ty, ast.BuiltinType):
            if ty.name == "void":
                # M4 W-K (MC 12663): the §4 wall is DEAD — GNU sizeof(void)
                # is 1 (gcc 11.4 MEASURED rc0 at every std flag, no
                # warning; sv_* probes) and the SAME 1 is the scale of
                # `void *p + k` / the byte-unit answer of `void *p - void
                # *q` — the bitops CONST_MASK_ADDR `(void *)(addr) +
                # ((nr)>>3)` carriers (236 first-blockers at the close
                # sweep). The fold mirror (`parser._csize_impl`) mirrors
                # this arm; the old law LOUDed here while the fold said
                # 0 — one compiler, two answers, neither gcc's.
                return 1
            return TYPE_SIZE[ty.name]
        if isinstance(ty, ast.PtrType):
            return 8
        if isinstance(ty, ast.StructType):
            return self._struct_layout(ty, at or ty)[1]
        if isinstance(ty, ast.ArrayType):
            esz = self._size(ty.inner, at)
            if ty.size is None:        # parameter: decays to pointer (§4)
                if getattr(ty, "fam", False):
                    # §1 row 13 (M46): gcc ERROR "invalid application of
                    # sizeof to incomplete type" — the legacy v[0] (a
                    # COMPLETED zero-size array) reads 0 instead; both
                    # pinned in test_core_m2_fam.
                    self._err(at or self.tu, "cannot apply 'sizeof' to a "
                              "flexible array member (gcc ERROR: incomplete "
                              "type, §1 row 13)", "sizeof")
                return 8
            return esz * self._arrlen(ty, at)
        if isinstance(ty, ast.FuncType):
            # M4 W1: `sizeof(FT)` for a typedef'd FUNCTION type — gcc
            # ERROR "invalid application of 'sizeof' to function type".
            # A fn-PTR (`sizeof(hnd_t)` where hnd_t is `(*…)(…)`) is a
            # PtrType and answers 8 on the arm above — never reaches here.
            self._err(at or self.tu, "'sizeof' of a 'function' type is a "
                      "gcc ERROR (§4 — a function is not an object)",
                      "function")
        self._err(at or self.tu, "cannot size this type", self._what(ty))

    def _sizeof_obj_law(self, n, at) -> None:
        """M4 W-V COMMIT-0 (MC 12747): 'sizeof' on an extern INCOMPLETE
        array whose size NO definition in this TU completes is LOUD.
        The `_size` incomplete arm answering 8 for such an OBJECT was
        silent size-laundering (own hands at dc6d94a: `extern char a[];
        sizeof a` folded `mov $0x8` rc0; gcc 11.4 LOUDS "invalid
        application of 'sizeof' to incomplete type 'char[]'"). The law
        closes the sims' risk seam 1 BEFORE the extern-reference lever
        arms it (loud-before-arming); corpus volume 0 — no stream sizes
        any of these names (pinned). A COMPLETING definition wins
        quietly (measured: `extern int t[]; n=sizeof t; int t[5];`
        folds 20; the later `char y[16]` answers 16), a PARAMETER's
        decayed array keeps answering 8 (it resolves through fn.locals,
        never through this file-scope entry), and the flexible-member
        arm above already LOUDs its own class. BOTH sizeof doors —
        codegen `_ex_sizeof` and the fold arm in `_fold_const` — call
        this ONE law."""
        if n.typ is not None or not isinstance(n.arg, ast.Ident):
            return
        gd = self.globals.get(n.arg.name)
        if gd is None:
            return
        ty = self._untype(gd.type)
        if (isinstance(ty, ast.ArrayType) and ty.size is None
                and not getattr(ty, "fam", False)):
            self._err(at or n, "'sizeof' of extern incomplete array "
                      "'{}' has no definition completing it in this "
                      "translation unit (§4 — gcc ERROR: invalid "
                      "application of 'sizeof' to incomplete type; the "
                      "REFERENCE ships, the SIZE does not)".format(
                          n.arg.name), "sizeof")

    # -- constant-folded array sizes (P1-2: §4 sizes are expressions) ------------

    def _fold_ty(self, n, at):
        """M4 W-B (MC 12596): the TYPE a fold subexpression carries — the
        fold becomes WIDTH-aware exactly for the 128-bit class (the 64-bit
        arms keep their shipped wording and masks UNCHANGED). Answers None
        when the node is untyped in this context (the caller keeps the
        legacy 64-bit law)."""
        try:
            return self._decay(self._untype(self._ty(n)))
        except DiagError:
            return None

    @staticmethod
    def _wrapw(v, wbits, signed):
        m = (1 << wbits) - 1
        v &= m
        return ((v + 2 ** (wbits - 1)) % 2 ** wbits) - 2 ** (wbits - 1) \
            if signed and wbits else v

    def _wrap128(self, v, unsigned):
        m = (1 << 128) - 1
        v &= m
        return v if unsigned else ((v + 2 ** 127) % 2 ** 128) - 2 ** 127

    def _fold_w(self, ty):
        """M4 WHG-B COMMIT-2 (MC 12765): the (width, signedness) a folded
        scalar answers with — None when the type is not a named scalar, in
        which case the legacy 64-bit law rides, EXACTLY as before this
        commit (a width the fold cannot name is never a width the fold
        guesses)."""
        if not isinstance(ty, ast.BuiltinType) or ty.name not in TYPE_SIZE:
            return None
        if is_i128(ty):
            return 128, not is_unsigned(ty)
        return 8 * TYPE_SIZE[ty.name], not is_unsigned(ty)

    def _fold_carry(self, n):
        """THE ONE common-arithmetic-type law the fold was missing: the
        SHIPPED emitter brings BOTH operands to `_common_ty` (§2.2 usual
        arithmetic conversions), converts, operates and re-wraps the result
        (ExprEmitter._ex_binary). The fold now answers with the SAME type, so
        a folded value is the value the emitted code would have produced —
        which is what makes a folded branch a BRANCH and not a guess.
        None (pointer operand, no named scalar) keeps the legacy law."""
        fn = getattr(self, "_common_ty", None)
        if fn is None:
            return None
        try:
            ct = self._decay(self._untype(fn(n)))
        except DiagError:
            return None
        return self._fold_w(ct)

    def _fold_promo_w(self, n, at):
        """The (width, signedness) a UNARY answers with: the promoted operand
        type (§2.2 integer promotion — `_ex_unary`'s `nty` law, same home)."""
        ty = self._fold_ty(n, at)
        if ty is None:
            return None
        try:
            ty = self._promote(ty)
        except DiagError:
            return None
        return self._fold_w(self._decay(self._untype(ty)))

    def _stmt_folds_dead(self, s, pnames=frozenset()) -> bool:
        """M4 W19 CL-8 (MC 13216): may this statement be DISCARDED when
        the enclosing stub folds to its closed RETURN? Accept ONLY: an
        `if` whose control folds FALSE, with NO else, whose then-arm
        carries no re-entry surface (a Label/&&label/case marker inside a
        dead arm could be jumped to from outside — refused; the shipped
        `_tail_reachable` walk owns that law); and a Compound whose
        members all fold dead. Every other statement (live expressions,
        loops, switches, asm, gotos, declarations that DEFINE something
        the code carries) answers False: the stub stays unfolded, the
        shipped call posture rides. Nothing is
        EVALUATED here — a never-executed arm takes its references with
        it, exactly the gcc -Os posture the W19 vmlinux link measured."""
        if isinstance(s, ast.If):
            try:
                k = self._fold_const(s.cond, s.cond)
            except DiagError:
                return False
            from blcc.codegen import _tail_reachable
            _fc = set()
            _collect_idents(s.cond, _fc)
            return (k == 0 and s.orelse is None
                    and not _fc & pnames
                    and not _tail_reachable([s.then]))
        if isinstance(s, ast.Compound):
            return all(self._stmt_folds_dead(x, pnames) for x in s.body)
        if isinstance(s, ast.DoWhile):
            # `do BODY while (0)` with a dead BODY — the shipped
            # BUILD_BUG_ON_INVALID/VM_BUG_ON lattice in its do-while
            # spelling — runs once and dies with an all-dead body.
            try:
                k = self._fold_const(s.cond, s.cond)
            except DiagError:
                return False
            from blcc.codegen import _tail_reachable
            return (k == 0 and self._stmt_folds_dead(s.body, pnames)
                    and not _tail_reachable([s.body]))
        if isinstance(s, ast.StructDecl):
            # M4 W20d D-E2c (MC 12404.2.233 / card 13328): a TAG-DECL
            # statement declares a TYPE and evaluates NOTHING — the
            # parser hoists the anonymous `sizeof(struct { int:(-!!(…)
            # ); })` carriers of the cpufeature BUILD-BUG lattice into
            # the enclosing body right where `use_fxsr()` lives, and the
            # closed stub was dying on a statement that emits no code.
            # No binding the fold kernel can resolve is introduced (the
            # kernel answers Idents through `self.enums` only — a tag or
            # member name never enters that resolution), so the SHADOW
            # guard cannot be reached from here. A variable definition
            # is the `VarDecl` node's own story, never this one.
            return True
        return False

    # ------------------------------------------------------ ICE questions --
    def _fold_ice(self, n, at) -> int:
        """M4 W20b D1 (MC 12404.2.231 / card 13255): the fold answers an
        INTEGER-CONSTANT-EXPRESSION question (S6.7.5.2p4 layout/size,
        S6.7.9p11 initializers, S6.7.2.1p11 alignment): `X & 0`, `X && 0`
        and a LOCAL the emitter just wrote are NOT integer constant
        expressions, so the ROOT-3 last-write map stays out of the whole
        subtree and the constant-side identities refuse. W20 shipped the
        map unqualified and measured the cost — test_regress_c3::
        test_nonconstant_array_size_is_loud_diagnostic and test_regress_c5::
        test_size_diag_names_construct_not_node_class went rc2 -> rc0: the
        map answered `int a[n]` with the value the emitter had stored for
        n and the LOUD VLA wall (§4: "array size must be a compile-time
        constant expression") never spoke. W20b REOPENS the map behind
        this flag: the flag is instance-held, so EVERY recursive fold of
        the question inherits it (sub-expressions of an ICE are ICE);
        every OTHER fold — dead-branch tests, `?:` arms, the asm operand
        route, __builtin_constant_p (the bj14 closure proof rides it) —
        keeps the map live exactly as W20 measured. The kill-list is the
        CALLER list of this helper: array-size/layout (`_arrlen`,
        `_sized_array_decl`, the array-compatibility fold), the name-rail
        attribute fold (`_fold_natural`), the `aligned` attribute folds
        (`_ty_aligned`, `_mem_raise`), `_Alignas` at the declaration,
        every DATA-initializer fold (data.py — global AND function-scope
        static: both answer §6.7.9p11 constant questions) and the
        `__builtin_object_size` level. Everything not on that list keeps
        its shipped posture UNMOVED."""
        saved = getattr(self, "_ice_q", False)
        self._ice_q = True
        try:
            return self._fold_const(n, at)
        finally:
            self._ice_q = saved

    def _fold_const(self, n, at) -> int:
        """Constant-fold an array-size expression (§4: integer literals, enum
        constants, + - * / % and parentheses; gcc's C rules)."""
        if isinstance(n, ast.IntLit):
            return n.value
        if isinstance(n, ast.CharLit):
            return n.value - 256 if n.value > 127 else n.value
        if isinstance(n, ast.Ident) and n.name in self.enums:
            return self.enums[n.name]
        if isinstance(n, ast.Ident) and getattr(self, "_inl_imm", None):
            # M4 W-R row i16 (MC 12714): a spliced-body param bound to
            # its caller arg's literal answers the SAME fold engine
            # THROUGH composed operand expressions — the cpufeature
            # `[bitnum] "i" (1 << (bit & 7))` folds at the site. The
            # map is only ever ACTIVE during a splice (the guard law at
            # `_splice_call` owns it); inert everywhere else. A symbol
            # closure (tuple) is NOT an int fold — the Ident stays on
            # the `_asm_fold` route that answers symbol texts.
            v = self._inl_imm.get(n.name)
            if isinstance(v, int):
                return v
        if (isinstance(n, ast.Ident) and getattr(self, "_const_loc", None)
                and not getattr(self, "_ice_q", False)):
            # M4 W20 DCE-1 ROOT-3 (MC 12404.2.230 / card 13247): CONSTPROP
            # THROUGH AN OPEN BODY — a LOCAL whose value the emitter itself
            # just wrote answers the same constant the store carried. The
            # map is owned and ordered by `blcc.codegen._stmt_seq` (its
            # soundness surface lives there: locals only, never address-
            # taken, never volatile/static/asm, never a body with a re-entry
            # surface, every write dropping the name BEFORE the statement
            # runs); like `_inl_imm` above it is ACTIVE for exactly the
            # duration of a body emission and inert (None) everywhere else,
            # so a parse-time or global-initializer fold never sees it.
            v = self._const_loc.get(n.name)
            if isinstance(v, int):
                return v
        if isinstance(n, ast.Call) and getattr(n.callee, "name", "") \
                in ("__builtin_bswap16", "__builtin_bswap32",
                    "__builtin_bswap64") \
                and len(n.args) == 1:
            # M4 W-W COMMIT-2 (MC 12753): the lib_crc32 residual
            # (W-V §6 named). gcc-verified at REC: byte-swap of a
            # constant IS a constant expression — the crc32
            # polynomial table's swapped literals land in .data as
            # .longs. NAME + ARITY + CONSTANT argument only: a
            # runtime operand still raises through _fold_const like
            # any non-constant (the door's LOUD twin stands).
            # M4 W-Z COMMIT-CL (MC 12774): THE 16-BIT MEMBER joined the
            # family HERE — the sims' {CL} kill-sim re-walled
            # kernel_extable at exactly this door (`static const __be16
            # m = (( __be16)(__u16)__builtin_bswap16(...))`, etherdevice.
            # h:80 §4), proving the one-home law had ≥2 doors; the swap
            # itself moved to types.bswap_const so BOTH folders answer the
            # SAME width (no second oracle).
            v = self._fold_const(n.args[0], at)
            return bswap_const(n.callee.name, v)
        if isinstance(n, ast.Call) and getattr(n.callee, "name", "") \
                == "__builtin_types_compatible_p" and len(n.args) == 2:
            # M4b WAVE 2 (MC 12404.2.173 / card 12923): THE FOLD ENTRY NOW
            # CONSULTS THE ANSWER THAT ALREADY EXISTS. The §2.12 identity
            # law has ONE home (`_types_compatible`, CompatLawMixin) and
            # TWO doors already answer through it — the emitted identity
            # fold (`expr_codegen._ex_call`, `_imm(1 if …)`) and the parse
            # kernel (`parse_fold.fold_truthy`, W-AU §K3's own citation
            # 88-97). Three homes, one law, ONE entry that RAISED while
            # both answered: every `if (!(…__builtin_types_compatible_p
            # …))` compile-time assert (K3: 1,511 items, 197 streams) and
            # the wrong_branch &&-chain (K4: 13) reached THIS door and got
            # the raise. NO fourth home, NO second evaluator — the consult
            # is the SAME oracle, NAME+ARITY gated like the codegen door
            # (a wrong arity still falls through to the LOUD law), and the
            # TYPE nodes ride exactly as the other two consults carry
            # them. An unmaterializable TYPE folds NOT-compatible (0):
            # the safe direction the parse kernel already takes — `!0` = 1
            # keeps an error arm LIVE (p11's own measured posture: the
            # verbatim container_of spelling is a GENUINE mismatch and
            # BOTH sides emit), never a silent prune of what the runtime
            # may need.
            return 1 if self._types_compatible(n.args[0], n.args[1]) else 0
        if (isinstance(n, ast.Call)
                and isinstance(n.callee, ast.Ident)
                and n.callee.name == "__builtin_constant_p"
                and len(n.args or ()) == 1):
            # M4 W20d D-E2b (MC 12404.2.233 / card 13328): the
            # CONSTANT-PREDICATE fold at the ONE fold entry —
            # `__builtin_constant_p(x)` answers 1 when THIS
            # engine can answer x as a constant and 0 when it
            # cannot (the same question the fold asks itself;
            # a runtime operand answering 0 matches the shipped
            # `_asm_fold` posture, never a guess of 1). The
            # cpufeature word-mask chains (`boot_cpu_has(FXSR)`
            # is all literals) close with it: `use_fxsr()`
            # becomes the constant the gcc twin constant-propagated
            # at -Os (arch/x86/kernel/fpu/signal.c: the twin's
            # copy_fpstate_to_sigframe carries NONE of lines
            # 58-83, no copy_fxregs_to_kernel, no FXSR_MAGIC —
            # it folded the guard `(ia32_fxstate || !use_fxsr())`
            # to 0 over ia32_fxstate=0 and dropped the whole
            # `save_fsave_header` statement, the twin-side proof
            # banked in the W20d logs).
            try:
                self._fold_const(n.args[0], n)
            except DiagError:
                return 0
            return 1
        _w20d_facts = getattr(self, "_w20d_facts", None)
        if (_w20d_facts and isinstance(n, ast.Call)
                and isinstance(n.callee, ast.Ident)
                and not (n.args or ())):
            # M4 W20d D-E2 (MC 12404.2.233 / card 13328): the
            # SHORT-CIRCUIT GUARD FACT at the ONE fold entry —
            # `!use_fxsr() && save_fsave_header(...)` EVALUATES
            # its RHS only under the guard's truthiness (the
            # shipped `_short_circuit` seam installed and owns
            # the map; every non-local write, opaque call and
            # memory-clobber asm en route KILLS it). The spliced
            # clone's `if (use_fxsr())` answers HERE, the arm
            # carrying `convert_from_fxsr` folds away, and the
            # never-built reference dies — the posture gcc -Os
            # takes on the same short-circuit fact (arch/x86/
            # kernel/fpu/signal.c twin face, banked).
            _v = _w20d_facts.get(n.callee.name)
            if _v is not None:
                return _v
        if (isinstance(n, ast.Call)
                and isinstance(n.callee, ast.Ident)
                and getattr(self, "funcs", None)):
            # M4 W19 CL-5 (MC 13216): the CONST-STUB CALL fold at the ONE
            # codegen fold entry — a call to a TU-static function whose
            # WHOLE body is a single `return <closed constant>;` folds to
            # that constant. gcc -Os splices the disabled-config stubs
            # (`is_vm_hugetlb_page(){return false;}`, debug_object_…, the
            # frontswap/blk-crypto/efi/THP families) and PROPAGATES
            # through them, so the dead arm and its reference to an
            # extern that is NEVER DEFINED in this config (the unit is
            # not even built — `linear_hugepage_index`) vanish; without
            # the fold blcc splices, leaves a runtime test, EMITS the
            # dead arm and carries the reference to a link FAIL the gcc
            # twin cannot produce (vmlinux link, 105-ref class). Guards:
            # a single Return, NO param name of the callee may appear in
            # the returned expression (a param shadowing an enum name
            # never folds — silent-wrong is never shipped), constant-
            # CLOSURE only (this door's own kernel resolves Idents
            # through `self.enums`: a mutable global raises like any
            # non-constant), a DEPTH CAP answers the raise on a stub
            # cycle, and every callee outside the TU's statics keeps the
            # shipped call posture UNMOVED.
            fd = self.funcs.get(n.callee.name)
            if (fd is not None and fd.is_static and fd.body is not None
                    and getattr(self, "_stub_fold", 0) < 6):
                _st = (fd.body.body
                       if isinstance(fd.body, ast.Compound)
                       else (fd.body,))
                # M4 W19 CL-8 (MC 13216): the closed RETURN may be the
                # LAST statement of a body whose PROSEQUENCE all folds
                # dead (see `_stmt_folds_dead`) — the kernel's disabled-
                # config stubs prefix their assert lattice (`VM_BUG_ON_*`
                # = `if (IS_ENABLED(CONFIG_DEBUG_VM) && …)`, folding 0
                # here) before the `return -ENXIO;`. Same guards, widened
                # to every statement of the body: no param name may
                # appear anywhere, depth-capped.
                # Resolution-grounded SHADOW guard: this fold kernel can
                # resolve a bare Ident ONLY through `self.enums` (and the
                # splice-time `_inl_imm`, inert here) — so a param name is
                # DANGEROUS exactly when it names an enum constant too.
                _pnames = {p.name for p in fd.params if p.name} \
                    & set(self.enums)
                if (_st and isinstance(_st[-1], ast.Return)
                        and _st[-1].value is not None
                        and all(self._stmt_folds_dead(s, _pnames)
                                for s in _st[:-1])):
                    # The SHADOW guard binds where a name is RESOLVED:
                    # the folded RETURN (and every folded `if` control,
                    # guarded inside `_stmt_folds_dead`) must not carry a
                    # callee param name (a param shadowing an enum name
                    # never folds); a param appearing ONLY inside a
                    # statement that folds DEAD is never evaluated — the
                    # dead arm and its names drop together, gcc-posture.
                    _free = set()
                    _collect_idents(_st[-1].value, _free)
                    if not _free & _pnames:
                        self._stub_fold = getattr(self, "_stub_fold", 0) + 1
                        try:
                            return self._fold_const(_st[-1].value, at)
                        finally:
                            self._stub_fold -= 1
        if isinstance(n, ast.Unary) and n.op == "~":
            v = self._fold_const(n.operand, at)
            oty = self._fold_ty(n.operand, at)
            if is_i128(oty):           # M4 W-B: 128-wide wrap (measured)
                return self._wrap128(~v, is_unsigned(oty))
            car = self._fold_promo_w(n.operand, at)   # M4 WHG-B COMMIT-2
            if car is not None:
                return self._wrapw(~v, *car)
            v = ~v & 0xFFFFFFFFFFFFFFFF
            return ((v + 2 ** 63) % 2 ** 64) - 2 ** 63
        if isinstance(n, ast.Unary) and n.op in ("-", "+"):
            v = self._fold_const(n.operand, at)
            v = -v if n.op == "-" else v
            # M4 WHG-B COMMIT-2 (MC 12765): `-1U` IS 0xFFFFFFFF — the sign
            # flip happens INSIDE the promoted operand's width, which is the
            # law the emitter's `_convert` applies. Before this row the fold
            # answered -1 and the value was WRONG wherever the fold chose a
            # branch (test_core_m2_lex.py::test_wrap_and_signcompare_run_pairs
            # is the pin: it went RED on the dead-branch fold's first CI run).
            car = self._fold_promo_w(n.operand, at)
            return self._wrapw(v, *car) if car is not None else v
        if isinstance(n, ast.Unary) and n.op == "!":
            return 0 if self._fold_const(n.operand, at) else 1
        if isinstance(n, ast.Sizeof):
            # M2-C5 (§2.6 e1 leg): sizeof may ride an array-size /
            # choose_expr control: `char a[sizeof(__typeof__(1L)) - 8]`.
            # M4 W-V COMMIT-0: the never-completed-extern law stands
            # at THIS door too (it is the fold door for the corpus
            # spelling `int n = sizeof z;` — measured QUIET-8 before).
            self._sizeof_obj_law(n, at or n)
            if n.typ is not None:
                return self._size(n.typ, at or n)
            return self._size(self._ty(n.arg), at or n)
        if isinstance(n, ast.Alignof):
            # M4 W2.5 (MC 12557): alignof folds through the SAME
            # TypeMap._align law the struct layout already computes.
            if n.typ is not None:
                return self._align(n.typ, at or n)
            return self._align(self._ty(n.arg), at or n)
        if isinstance(n, ast.Binary):
            if n.op in ("&&", "||"):
                # M4 W20b D3b (MC 12404.2.231 / card 13255): THE
                # SHORT-CIRCUIT CONSTANT-SIDE IDENTITY. `X && 0` IS 0 and
                # `X || 1` IS 1 whatever the RUNTIME value of X is — the
                # constant side answers, and the shipped short-circuit
                # arms above already walk the same tree when X folds.
                # What X still owes is its EFFECTS, and `_fold_pure` is
                # exactly that question (the SAME bar ROOT-2 ships for
                # `X & 0`; one effect law, no second one). Under an ICE
                # question (`_ice_q`) the identity REFUSES — `X && 0` is
                # not an integer constant expression when X is not one
                # (S6.7.5.2p4), and the LOUD wall the size question owns
                # must answer, not a silent 0. Kernel shape measured at
                # these bytes (mm/memory.c:4732/4764, THP=n):
                # `pmd_none(*vmf.pmd) && __transparent_hugepage_enabled
                # (vma)` — the right side IS 0 (the config-disabled closed
                # stub folds at the shipped CL-5 entry), the left is a
                # pure read through pure static inlines, and the whole
                # guard IS 0: the arm that splices `create_huge_pmd` and
                # carries the `do_huge_pmd_anonymous_page` reference to
                # the vmlinux link never runs. gcc -Os deletes it the
                # same way (twin System.map: no row).
                if not getattr(self, "_ice_q", False):
                    try:
                        r = self._fold_const(n.right, at)
                    except DiagError:
                        r = None
                    if isinstance(r, int) and _fold_pure(n.left, self) \
                            and ((n.op == "&&" and r == 0)
                                 or (n.op == "||" and r != 0)):
                        return 0 if n.op == "&&" else 1
                a = self._fold_const(n.left, at)
                if n.op == "&&" and a == 0:
                    return 0
                if n.op == "||" and a != 0:
                    return 1
                return self._fold_const(n.right, at)
            if n.op in ("<", "<=", ">", ">=", "==", "!="):
                a = self._fold_const(n.left, at)
                b = self._fold_const(n.right, at)
                # M4 WHG-B COMMIT-2: the comparison happens in the COMMON
                # type (`_common_ty` again — `_ex_binary` sets `uns` from it
                # and picks the `_SETCC_U` family), so `0U < -1` is TRUE and
                # `-1 < 0U` is FALSE exactly as gcc answers them; the
                # unsigned re-interpretation of the wrapped negative is what
                # makes the sign-compare class answer right.
                car = self._fold_carry(n)
                if car is not None:
                    w, sgn = car
                    a, b = self._wrapw(a, w, sgn), self._wrapw(b, w, sgn)
                    if not sgn:
                        a, b = a & ((1 << w) - 1), b & ((1 << w) - 1)
                return {
                    "<": lambda: a < b, "<=": lambda: a <= b,
                    ">": lambda: a > b, ">=": lambda: a >= b,
                    "==": lambda: a == b, "!=": lambda: a != b}[n.op]() and 1 or 0
            if n.op in ("&", "|", "^"):
                if n.op == "&" and _and_zero_side(n, self):
                    # M4 W20 DCE-1 ROOT-2 (MC 12404.2.230 / card 13247):
                    # THE AND-WITH-ZERO IDENTITY AT THE ONE FOLD ENTRY.
                    # `mask & ARCH_PAGE_TABLE_SYNC_MASK` is how the kernel
                    # spells a config-disabled arch hook, and the header
                    # says the compiler is the one that must act on it
                    # (include/linux/vmalloc.h: "There is no default
                    # implementation for arch_sync_kernel_mappings(). It is
                    # relied upon the compiler to optimize calls out if
                    # ARCH_PAGE_TABLE_SYNC_MASK is 0.") — with the mask
                    # folded to 0 by the shipped table, `X & 0` is 0 in
                    # EVERY width and signedness, so the OTHER operand is
                    # never evaluated and never asked whether it is
                    # constant: only `_fold_pure` (no call, no inc/dec, no
                    # assignment, no asm, no statement-expression, no
                    # address-of) has to hold, exactly the side-effect
                    # question gcc asks before it deletes the read. This is
                    # the vmlinux link's arch_sync_kernel_mappings family
                    # (mm/vmalloc, mm/memory, mm/ioremap) and, through a
                    # folded stub, the THP/devmap tests that hide
                    # zap_huge_pmd/do_huge_pmd_* behind `||` chains.
                    # NAMED limit: `| 0`/`* 0`/`+ 0` identities are NOT
                    # shipped — no measured blocker in this wave names them.
                    return 0
                a = self._fold_const(n.left, at)
                b = self._fold_const(n.right, at)
                car = self._fold_carry(n)          # M4 WHG-B COMMIT-2
                if car is not None:
                    a, b = self._wrapw(a, *car), self._wrapw(b, *car)
                    v = {"&": lambda: a & b, "|": lambda: a | b,
                         "^": lambda: a ^ b}[n.op]()
                    return self._wrapw(v, *car)
                return {"&": lambda: a & b, "|": lambda: a | b,
                        "^": lambda: a ^ b}[n.op]()
            if n.op in ("<<", ">>"):
                a = self._fold_const(n.left, at)
                b = self._fold_const(n.right, at)
                lty = self._fold_ty(n.left, at)
                if is_i128(lty):       # M4 W-B: 128-bit fold law, 0..127
                    if b < 0 or b > 127:
                        self._err(at or n, "shift amount must be a "
                                  "constant in 0..127 for a 128-bit "
                                  "value (§4)", n.op)
                    v = (a << b) & ((1 << 128) - 1) if n.op == "<<" \
                        else a >> b
                    return self._wrap128(v, is_unsigned(lty))
                if b < 0 or b > 63:
                    self._err(at or n, "shift amount must be a constant in "
                              "0..63 (§4)", n.op)
                # M4 WHG-B COMMIT-2: the shift happens in the promoted LEFT
                # type (`_ex_binary`'s `shlq/sarq` + `_convert(ct)` arm):
                # `1u << 40` wraps to 0 at 32 bits instead of riding 64.
                car = self._fold_promo_w(n.left, at)
                if car is not None and car[0] < 64:
                    w, sgn = car
                    m = (1 << w) - 1
                    v = ((a & m) << b) & m if n.op == "<<" \
                        else (a & m) >> b if not sgn else self._wrapw(a, w, True) >> b
                    return self._wrapw(v, w, sgn)
                v = (a << b) & 0xFFFFFFFFFFFFFFFF if n.op == "<<" else a >> b
                return ((v + 2 ** 63) % 2 ** 64) - 2 ** 63
        if isinstance(n, ast.Cast):
            v = self._fold_const(n.operand, at)
            sty = self._fold_ty(n.operand, at)
            tty = (self._decay(self._untype(n.type))
                   if n.type is not None else None)
            # M4 W21h COMMIT-0 (MC 12404, card 13375): a folded cast
            # answers with the TARGET type's value — the wrap the
            # emitter's `_convert` applies rides EVERY width, not only
            # the 128-boundary crossing. At base `(unsigned short)~0U`
            # answered the operand UNWRAPPED (0xFFFFFFFF), so
            # `USHRT_MAX - 5` folded to 0xfffffffa = -6 and the kernel
            # booted with sysctl_max_map_count = -6 — every file-backed
            # do_mmap died at `map_count(1) > sysctl(-6)` with a silent
            # -ENOMEM
            # ("Failed to execute /init (error -12)", boot-18/-12; dbg9
            # tag `DM-MAPCNT 1 -6`). The i128 law (W-B) is kept verbatim;
            # a target the fold cannot name answers UNWRAPPED like before
            # (the legacy law, no second guess).
            if isinstance(tty, ast.BuiltinType) \
                    and tty.name in TYPE_SIZE and tty.name != "void":
                if is_i128(tty):
                    return self._wrap128(v, is_unsigned(tty))
                return self._wrapw(v, 8 * TYPE_SIZE[tty.name],
                                   not is_unsigned(tty))
            if isinstance(tty, ast.PtrType):
                return self._wrapw(v, 64, False)
            return v
        if isinstance(n, ast.Cond):
            # §1c (MC 12486): constant `?:` folds like C's own constant
            # expression rule — fold the TEST, then ONLY the chosen arm
            # (the dead arm is never folded: `0 ? gv : 1` is a legal
            # constant even when gv is not — C11 6.6 "not both").
            v = self._fold_const(n.test, at)
            if n.gnu:
                return v if v != 0 else self._fold_const(n.arm2, at)
            val = self._fold_const(n.arm1 if v != 0 else n.arm2, at)
            # M4 W20b SOUNDNESS (MC 13255, signmix run-pair RED receipt):
            # the VALUE of `?:` is the taken arm CONVERTED TO THE COMMON
            # TYPE OF BOTH ARMS (C11 6.5.15) — `(ui ? -1 : 1u)` IS
            # 4294967295, not -1. The SHIPPED emitter does this in
            # `_ex_cond`; the fold did not, and at base no accepted
            # condition could reach the gap. The ROOT-3 map (D1) can —
            # the fold now re-wraps through the SAME `_common_ty` the
            # Binary arm rides (the synth node is just its calling
            # convention; nothing evaluates the `+`). A common type the
            # fold cannot name answers UNWRAPPED like before (NAMED: the
            # legacy law, no second guess).
            fn = getattr(self, "_common_ty", None)
            if fn is not None:
                try:
                    synth = ast.Binary(n.file, n.line, n.col, "+",
                                       n.arm1, n.arm2)
                    ct = self._decay(self._untype(fn(synth)))
                    cw = self._fold_w(ct)
                    if cw is not None:
                        val = self._wrapw(val, cw[0], cw[1])
                except DiagError:
                    pass
            return val
        if isinstance(n, ast.Binary) and n.op in ("+", "-", "*", "/", "%"):
            a = self._fold_const(n.left, at)
            b = self._fold_const(n.right, at)
            # M4 WHG-B COMMIT-2 (MC 12765): THE FOLD WIDTH LAW. The shipped
            # emitter converts BOTH operands to the common type, operates and
            # re-wraps (`_ex_binary`); the fold now does the same, so
            # `0xFFFFFFFFU + 1U` answers 0 (32-bit wrap), `*` wraps, and
            # `/`/`%` divide in the UNSIGNED common type (the emitter's
            # `divq` arm) instead of the signed one. A fold that answers a
            # different value than the code it replaces is not a fold, it is
            # a wrong answer — and since this commit the fold CHOOSES
            # BRANCHES, so the wrong answer would pick a branch.
            car = self._fold_carry(n)
            if car is not None:
                a, b = self._wrapw(a, *car), self._wrapw(b, *car)
            res = None
            if n.op == "+":
                res = a + b
            elif n.op == "-":
                res = a - b
            elif n.op == "*":
                res = a * b
            else:
                if b == 0:
                    self._err(at or n, "array size expression divides by "
                              "zero (§4)", n.op)
                if car is not None and not car[1]:      # unsigned common type
                    res = (a // b) if n.op == "/" else (a % b)
                else:
                    q = abs(a) // abs(b)               # C: truncate toward zero
                    if (a < 0) != (b < 0):
                        q = -q
                    res = q if n.op == "/" else a - b * q
            return self._wrapw(res, *car) if car is not None else res
        self._err(at or n, "array size must be a compile-time constant "
                  "expression (§4: literals, enum constants, + - * /)",
                  self._what(n))

    def _arrlen(self, ty: ast.ArrayType, at) -> int:
        n = self._fold_ice(ty.size, at)
        if n < 0:
            self._err(at or ty.size, "array size must be positive (§4)", str(n))
        esz = self._size(ty.inner, at)
        if n > 2 ** 28 or esz * n > 2 ** 31:
            self._err(at or ty.size, "array size exceeds the implementation "
                      "limit of 2^28 elements / 2^31 bytes (§4)", str(n))
        return n

    def _sized_array_decl(self, ty: ast.Node, init, at) -> ast.Node:
        """§4 admits `T a[]` only with an initializer — the DECLARATION then
        takes its size FROM THE INITIALIZER (count x elem; a string array is
        strlen+1 bytes). The `size is None` proxy is legal only for array
        PARAMETERS; leaving an unsized array with storage made _slot emit an
        8-byte frame hole and _ex_ident load array content as a pointer."""
        # M4 W15b (MC 12404.2.214): a QUALIFIED typedef array declares
        # through the marker — `typedef struct match_token match_table_t[];`
        # + `static const match_table_t tokens = {…}` (devpts inode.c:109)
        # arrives Qualified-wrapped, and the shipped count-from-initiator
        # law below only ever saw the UNQUALIFIED shape (codegen passes
        # the declared node at file scope, _untype only at block scope).
        # The wall this reopens: _fill_plan → _arrlen → _fold_const(None)
        # "array size must be a compile-time constant expression" — gcc
        # measures rc0 (the init sizes the array, qualifier or not,
        # C 6.7.9 §32). C 6.7.3 §5 owns the SHAPE: a qualified array is
        # adjusted to an ARRAY OF QUALIFIED ELEMENTS — exactly blcc's
        # storage convention (how `const char s[]` ships), so the sized
        # array re-joins every shipped consumer (decay, size, emit) as
        # one of the thousands of accepted arrays instead of a node no
        # shipped arm ever met. Any OTHER node returns its input
        # UNCHANGED — byte-identical.
        t0 = ty
        quals = []
        while isinstance(ty, ast.Qualified):
            quals.append(ty.qual)
            ty = ty.inner
        if not isinstance(ty, ast.ArrayType) or ty.size is not None or init is None:
            return t0
        n = None
        if isinstance(init, ast.InitList):
            inner = ty.inner
            if isinstance(inner, ast.ArrayType) and init.items and \
                    not all(self._whole_elem(inner, it) for it in init.items):
                cap = self._leaf_cap(inner, at)      # brace-elided flat rows
                n = -(-self._leaf_count(init.items) // cap) if cap \
                    else len(init.items)
            else:
                n = len(init.items)
        elif isinstance(init, ast.StrLit) and isinstance(ty.inner, ast.BuiltinType) \
                and TYPE_SIZE[ty.inner.name] == 1:
            n = len(init.value.encode("utf-8", "surrogateescape")) + 1
        if n is None:
            return t0                       # scalar init: the loud §4 reject owns
        inner = ty.inner
        for q in reversed(quals):           # C 6.7.3 §5: array OF qualified
            inner = ast.Qualified(t0.file, t0.line, t0.col, q, inner)
        return ast.ArrayType(ty.file, ty.line, ty.col, inner,
                             ast.IntLit(ty.file, ty.line, ty.col, n))

    # -- array initializer descent (§6.7.9 brace elision, DA-c3 P0-2) ----------

    def _whole_elem(self, inner, it) -> bool:
        """True when item `it` initializes ONE element of type `inner`
        wholesale: a brace list, or a string literal for a char array row."""
        if isinstance(it, ast.InitList):
            return True
        return isinstance(it, ast.StrLit) and isinstance(inner, ast.ArrayType) \
            and isinstance(inner.inner, ast.BuiltinType) \
            and TYPE_SIZE[inner.inner.name] == 1

    def _leaf_cap(self, ty, at) -> int:
        """Scalar slots one value of `ty` holds (0 = opaque aggregate)."""
        if isinstance(ty, ast.ArrayType):
            return self._arrlen(ty, at) * self._leaf_cap(ty.inner, at)
        return 0 if isinstance(ty, ast.StructType) else 1

    def _leaf_count(self, items) -> int:
        """Scalar values a (possibly nested) initializer stream carries."""
        tot = 0
        for it in items:
            if isinstance(it, ast.InitList):
                tot += self._leaf_count(it.items)
            elif isinstance(it, ast.StrLit):
                tot += len(it.value.encode("utf-8", "surrogateescape")) + 1
            else:
                tot += 1
        return tot

    def _fill_plan(self, ty: ast.ArrayType, items, at):
        """Walk an array's element stream in memory order honoring C brace
        elision (§6.7.9): an element consumes one item (brace list, char-row
        string, scalar) — or, when the element is itself an array and the
        item is not a whole-element init, draws items straight into its
        slots. When items run out the tail is ZERO-filled: partial init is
        legal C and must not inherit frame garbage (local) or exceed the
        object size (global). ty must be SIZED (_sized_array_decl owns that
        upstream). Returns (plan, items_consumed); plan entries are
        ('init', byte_off, elem_ty, item) | ('zero', byte_off, nbytes, None).
        Both blcc.data (byte runs) and blcc.codegen (frame stores) consume
        this — one elision rule, two writers (DA-c3 P0-2)."""
        plan: List[Tuple] = []
        pos = [0]

        def fill_arr(a_ty, base):
            n = self._arrlen(a_ty, at)
            esz = self._size(a_ty.inner, at)
            i = 0
            while i < n:
                off = base + i * esz
                if pos[0] >= len(items):
                    plan.append(("zero", off, esz * (n - i), None))
                    return
                it = items[pos[0]]
                inner = a_ty.inner
                if isinstance(it, ast.ZeroFill):
                    pos[0] += 1                 # §1 row 10 padding
                    plan.append(("zero", off, esz, None))
                    i += 1
                    continue
                if isinstance(inner, ast.ArrayType) \
                        and not self._whole_elem(inner, it):
                    mark = len(plan)
                    fill_arr(inner, off)      # elide: fill this row's slots
                    if len(plan) == mark:
                        return                # stream dry mid-row
                    i += 1
                    continue
                pos[0] += 1
                plan.append(("init", off, inner, it))
                i += 1

        fill_arr(ty, 0)
        return plan, pos[0]

    # -- alignments (P2-2: natural C layout, never a flat 8) ----------------------

    def _tag_attr_list(self, ty):
        return getattr(self, "struct_tag_attrs", {}).get(ty.tag, ())

    def _attr_packed(self, ty) -> bool:
        # M4 W8: packed is the REGISTRY rail ONLY — a NAME `packed` is
        # the gcc-ignored face (m15 warning, no layout), never this read.
        return any(nm == "packed" for nm, _a in self._tag_attr_list(ty))

    def _name_attr_list(self, ty):
        # M4 W8 (card 12976): the NAME rail (typedef-tail attrs on the
        # typedef's StructType node). Reads: ONLY `aligned` has an
        # effect (m15: gcc IGNORES a NAME packed). Mirror of the parser
        # accessor — ONE law, both walks.
        return tuple(getattr(ty, "attrs", ()) or ())

    def _layout_sizing(self):
        # M4 W8: the codegen-walk half of the W-K §2.13 cycle guard (at
        # base this walk ICE'd with a RecursionError on the real cycle —
        # the m03 class; the guard LOUDs naming the tag instead).
        sized = getattr(self, "_sizing_layout", None)
        if sized is None:
            sized = self._sizing_layout = set()
        return sized

    def _natural_key(self):
        return getattr(self, "_natural_layout", None)

    def _fold_natural(self, arg, ty, at):
        """M4 W8: gcc evaluates a NAME-rail attribute ARGUMENT against
        the tag's natural layout — one pass, no fixed point (m01: the
        smp.h:40 shape is rc0 in gcc). Mirror of parser._fold_natural."""
        key = (ty.tag, ty.is_union)
        saved = self._natural_key()
        self._natural_layout = key
        try:
            return self._fold_ice(arg, at or ty)
        finally:
            self._natural_layout = saved

    def _guard_layout(self, ty, at):
        """M4 W8: enter a layout for `ty` under the cycle guard.
        Returns True when this frame OWNS the key (caller must discard
        in a finally); re-entry under the tag's OWN natural pass rides
        unowned (the impl arms skip the raises for `self._natural`);
        any other re-entry is the W-K LOUD — the real cycle (m03/m08,
        the mutual-def pair) keeps its teeth here, in the walk that
        previously ICEd."""
        key = (ty.tag, ty.is_union)
        sized = self._layout_sizing()
        if key in sized:
            if key == self._natural_key():
                return False
            self._err(at or ty,
                      "circular layout dependency: '{}{}' is being sized "
                      "while its 'aligned' attribute argument sizes it "
                      "(§2.13 cycle guard)".format(
                          "union " if ty.is_union else "struct ", ty.tag),
                      ty.tag)
        sized.add(key)
        return True

    def _release_layout(self, ty):
        self._layout_sizing().discard((ty.tag, ty.is_union))

    def _tag_aligned(self, ty, at):
        # M4 W8 (card 12976): the REGISTRY rail = struct-DEFINITION tail
        # (raise + size roundup, every view — UNCHANGED W2.5 law). The
        # NAME rail is `_name_aligned` (REPLACE, align-only); the pow2
        # wall (m07 gcc rc1) judges folded arguments on BOTH rails.
        # Mirror of parser._tag_aligned — ONE law, both walks.
        best = None
        for nm, arg in self._tag_attr_list(ty):
            if nm == "aligned":
                # M4 W2.5 (MC 12557): bare `aligned` (arg None) = the
                # max-fundamental alignment 16 (measured gcc rc0).
                v = 16 if arg is None else self._fold_ice(arg, at or ty)
                if v <= 0:
                    self._err(at or ty, "'aligned' attribute needs a "
                              "positive constant (§1 row 9)", "aligned")
                if v and v & (v - 1):
                    self._err(at or ty, "requested alignment '{}' is not "
                              "a positive power of 2 (§1 row 9, measured "
                              "gcc rc1 twin)".format(v), "aligned")
                best = v if best is None else max(best or 0, v)
        return best

    def _name_aligned(self, ty, at):
        # M4 W8 (card 12976): the NAME rail ov. REPLACE law (m16
        # measured): the attr REPLACES the view's alignment — X_t over a
        # def-aligned(16) struct with name aligned(2) is alignof 2, and
        # aligned(1) may LOWER it (alignof(B_t)==1). `sizeof` never
        # moves (m12); the pow2 wall (m07, gcc rc1) judges the folded
        # argument; bare `aligned` = the max-fundamental 16 (W2.5).
        best = None
        for nm, arg in self._name_attr_list(ty):
            if nm == "aligned":
                v = 16 if arg is None else self._fold_natural(arg, ty, at)
                if v <= 0:
                    self._err(at or ty, "'aligned' attribute needs a "
                              "positive constant (§1 row 9)", "aligned")
                if v and v & (v - 1):
                    self._err(at or ty, "requested alignment '{}' is not "
                              "a positive power of 2 (§1 row 9, measured "
                              "gcc rc1 twin)".format(v), "aligned")
                best = v if best is None else max(best or 0, v)
        return best

    def _mem_raise(self, m, at):
        best = None
        for nm, arg in getattr(m, "attrs", ()):
            if nm == "aligned":
                v = 16 if arg is None else self._fold_ice(arg, at)
                if v <= 0:
                    self._err(at, "'aligned' attribute needs a positive "
                              "constant (§1 row 9)", "aligned")
                best = v if best is None else max(best or 0, v)
        return best

    def _malign(self, m, packed, at):
        """§1 row 9 layout law (M42): packed lowers the member to align
        1; `aligned(N)` RAISES it and, through it, the struct's align.
        The parse-time mirror is blcc.parser.Parser._malign_f."""
        a = 1 if packed else self._align(m.type, at)
        v = self._mem_raise(m, at)
        return max(a, v) if v is not None else a

    def _align(self, ty: ast.Node, at=None) -> int:
        # M4 W8 (card 12976): the §2.13 cycle guard on the codegen walk
        # (see _guard_layout) — non-struct types pass straight through.
        if isinstance(ty, ast.StructType):
            owned = self._guard_layout(ty, at)
            if not owned:
                return self._align_impl(ty, at)
            try:
                return self._align_impl(ty, at)
            finally:
                self._release_layout(ty)
        return self._align_impl(ty, at)

    def _align_impl(self, ty: ast.Node, at=None) -> int:
        """alignof: scalars/pointers by size, arrays by element, structs by
        their widest member (recursive)."""
        if isinstance(ty, ast.BuiltinType):
            return max(TYPE_SIZE[ty.name], 1)
        if isinstance(ty, ast.PtrType):
            return 8
        if isinstance(ty, ast.ArrayType):
            return self._align(ty.inner, at)
        if isinstance(ty, ast.StructType):
            members = self.structs.get(ty.tag)
            # M4 W-S (MC 12716): the DEFINED/INCOMPLETE law keys on
            # `is None` (the registry stores `()` for a DEFINED EMPTY
            # struct — the spinlock_types_up.h:25 `typedef struct { }
            # arch_spinlock_t` class; the falsy test conflated empty-
            # defined with incomplete — gate s02-s07 law table). gcc
            # -Os MEASURED: sizeof(struct {}) = 0, align 1, empty
            # member occupies zero bytes (next member keeps its
            # offset), &empty-member == outer address.
            if members is None:
                self._err(at or ty, "undefined struct '{}' — only fully defined "
                          "structs are in the subset (§4)".format(ty.tag), ty.tag)
            packed = self._attr_packed(ty)
            a = 1
            for m in members:
                if getattr(m, "width", None) is not None:
                    # §1 row 12 (M45): named bitfields align to their
                    # unit; anonymous contribute nothing (measured).
                    # W-F (MC 12621) REPLACES the packed DEFER: under
                    # packed a bitfield contributes ONLY its `aligned`
                    # raise (families measure align 1: desc/idt/tss/
                    # IO_APIC all /1; E6 char aligned(4) -> 4; tag
                    # aligned(8) -> E7 8).
                    u = self._bf_unit(m, packed, at)
                    if m.width == 0 or m.name is None:
                        continue
                    r = self._mem_raise(m, at) or 0
                    a = max(a, (r if packed else max(u, r)))
                    continue
                a = max(a, self._malign(m, packed, at))
            # W8: NAME rail REPLACES the view's align (m16); under the
            # tag's OWN natural pass both raises are skipped (the answer
            # is the natural align).
            nat = (ty.tag, ty.is_union) == self._natural_key()
            if not nat:
                n_ov = self._name_aligned(ty, at)
                if n_ov is not None:
                    return n_ov
                ov = self._tag_aligned(ty, at)
                return max(a, ov or 0)
            return a
        return 8

    def _decay(self, ty: ast.Node) -> ast.Node:
        if isinstance(ty, ast.ArrayType):
            return ast.PtrType(ty.file, ty.line, ty.col, ty.inner)
        if isinstance(ty, ast.FuncType):
            # C 6.7.6.3p7 (M4 W1 1b): a FUNCTION type decays to pointer-to-
            # function — the parameter-position law of the fn-ptr declarator.
            return ast.PtrType(ty.file, ty.line, ty.col, ty)
        return ty

    def _struct_has_fp(self, ty: ast.Node, _seen=None) -> bool:
        # M4 W-M (MC 12670): the SSE-class test for the struct-return
        # door — a float/double ANYWHERE (member, array element, nested
        # struct/union) makes the return SSE/MEMORY class, outside the
        # GP-only subset (§1 row 14; kernel -mno-sse volume 0). A
        # by-value struct cannot legally cycle (C forbids it); the
        # _seen set is belt-and-braces over the tag walk.
        if _seen is None:
            _seen = set()
        if not isinstance(ty, ast.StructType) or ty.tag in _seen:
            return False
        _seen.add(ty.tag)
        for m in self.structs.get(ty.tag) or ():
            mt = self._untype(m.type)
            if (isinstance(mt, ast.BuiltinType)
                    and mt.name in ("float", "double")):
                return True
            if isinstance(mt, ast.ArrayType):
                it = self._untype(mt.inner)
                if (isinstance(it, ast.BuiltinType)
                        and it.name in ("float", "double")):
                    return True
                if isinstance(it, ast.StructType) and \
                        self._struct_has_fp(it, _seen):
                    return True
            if isinstance(mt, ast.StructType) and self._struct_has_fp(mt,
                                                                     _seen):
                return True
        return False

    def _struct_layout(self, ty: ast.StructType, at):
        # M4 W8 (card 12976): the §2.13 cycle guard on the layout walk
        # (see _guard_layout) — ONE law with _align, both codegen arms.
        owned = self._guard_layout(ty, at)
        if not owned:
            return self._struct_layout_impl(ty, at)
        try:
            return self._struct_layout_impl(ty, at)
        finally:
            self._release_layout(ty)

    def _struct_layout_impl(self, ty: ast.StructType,
                            at) -> Tuple[Dict[str, int], int, List]:
        """Returns (flat name->byte-offset WITH promoted anonymous-member
        names, total size, declaration-order slots [(name-or-None, type,
        byte-offset, byte-size, bit-or-None)]).

        Natural C layout (P2-2): each member aligns to its own alignment;
        the struct's align is the widest member's; size rounds to that.
        Anonymous nested members (§1 T+7): the nested aggregate is EMBEDDED
        at the current offset exactly like a named member of that type,
        and its promoted names land at base + inner offset — a nested
        union's names all share the union's base (§2.8).

        M45 §1 row 12 BITFIELDS (gcc 11.4 -std=gnu89 measured law): a
        member with `width` set allocates BITS in bitnumber order inside
        the unit its declared type sizes (x86 little-endian, LSB first):
        the field rides the current aligned unit when it FITS, else moves
        to the next unit; `width 0` (anonymous only) pads to the next
        unit; ANONYMOUS fields consume bits but contribute NO alignment,
        named ones contribute the unit's alignment; a following byte
        member flushes the partial unit. Bitfields land in slots with
        byte-size 0 and a bit descriptor (unit byte-offset, bit-in-unit,
        width, unit type name) as the 5th element — never in the byte
        `offs` map: addressing/offsetof a bitfield stays LOUD (§2.13)."""
        members = self.structs.get(ty.tag)
        # W-S (MC 12716): `()` (defined EMPTY struct) LAYS OUT as size
        # 0/align 1 (gcc -Os measured); only `None` (incomplete) walls.
        if members is None:
            self._err(at or ty, "undefined struct '{}' — only fully defined "
                      "structs are in the subset (§4)".format(ty.tag), ty.tag)
        if not hasattr(self, "_bf_cache"):
            self._bf_cache = {}
        offs: Dict[str, int] = {}
        slots: List = []
        bits: Dict = {}
        packed = self._attr_packed(ty)
        if ty.is_union:
            # §2.8: EVERY member sits at offset 0; size/align = max member
            # (within the §2.13 layout table). M45: a bitfield member's
            # extent is ceil(w/8) at bit 0 (each union member restarts
            # the bit cursor — measured U1 word=9 after a=7,b=9).
            total = 0
            align = 1
            for m in members:
                w = getattr(m, "width", None)
                if w is not None:
                    u = self._bf_unit(m, packed, at or ty)
                    if w == 0:
                        continue
                    if m.name is not None:
                        # W-F: packed bitfields add NO alignment
                        # (measured U4 packed == 4/1; a raise still
                        # joins — U5 aligned(8) packed == 8/8). A
                        # raise NEVER repositions a union member (all
                        # ride bit 0, §2.8).
                        r = self._mem_raise(m, at or ty) or 0
                        mal = r if packed else max(u, r)
                        align = max(align, mal)
                        bits[m.name] = (0, 0, w, m.type.name)
                    slots.append((m.name, m.type, 0, 0, (0, 0, w,
                                                         m.type.name)))
                    total = max(total, (w + 7) // 8)
                    continue
                msz = self._size(m.type, at or ty)
                mal = self._malign(m, packed, at or ty)
                if m.name is None:
                    inner, _isz, _isl = self._struct_layout(m.type,
                                                            at or ty)
                    for n2, o2 in inner.items():
                        offs[n2] = o2
                    for n2, d2 in self._bf_cache.get(m.type.tag,
                                                     {}).items():
                        bits[n2] = (d2[0], d2[1], d2[2], d2[3])
                else:
                    offs[m.name] = 0
                slots.append((m.name, m.type, 0, msz, None))
                total = max(total, msz)
                align = max(align, mal)
            # W8 SIZE arm: the NAME rail never rounds up this node's own
            # size (m12); the natural pass skips every raise.
            ov = (None if (ty.tag, ty.is_union) == self._natural_key()
                  else self._tag_aligned(ty, at or ty))
            align = max(align, ov or 0)
            self._bf_cache[ty.tag] = bits
            return offs, (total + align - 1) // align * align, slots
        bit = 0
        align = 1
        for m in members:
            w = getattr(m, "width", None)
            if w is not None:
                u = self._bf_unit(m, packed, at or ty)
                ub = u * 8
                if w == 0:
                    if bit % ub:
                        bit = (bit // ub + 1) * ub
                    continue
                # W-F cursor law (MC 12621, measured X1/X2/X4/Y1): an
                # `aligned(N)` bitfield member POSITIONS at the next
                # N*8-bit boundary — packed AND unpacked, named AND
                # anonymous. Tip mis-laid the unpacked raised shapes in
                # SILENCE (X2 {u32 x:3; y:1 al4; z:3}: gcc 8, tip 4) —
                # found by the W-F law table, fixed here, pinned by legs.
                r = self._mem_raise(m, at or ty) or 0
                if r:
                    rb = r * 8
                    if bit % rb:
                        bit = (bit // rb + 1) * rb
                if packed:
                    # THE W-F LAW (gcc 11.4 measured, probes shapes.c/
                    # fams.c): the packed unit SHRINKS — the cursor runs
                    # BIT-CONTIGUOUS (fields cross bytes; never relocate
                    # to the next declared unit), named fields add no
                    # alignment, and the struct size is ceil(bits/8) at
                    # align 1 unless `aligned` raises it. Descriptor is
                    # (first byte, bit-in-byte, w, declared type);
                    # ACCESS stays LOUD (_bf_access_guard).
                    if m.name is not None:
                        align = max(align, r)
                        bits[m.name] = (bit // 8, bit % 8, w, m.type.name)
                    slots.append((m.name, m.type, bit // 8, 0,
                                  (bit // 8, bit % 8, w, m.type.name)))
                    bit += w
                    continue
                base = (bit // ub) * ub
                if bit + w > base + ub:
                    bit = base + ub
                    # FIX-G1 (gate C1 TRIGGER 1): the moved field RIDES the
                    # next unit — the descriptor must re-base with the
                    # cursor, else extract/RMW aim at the old unit and the
                    # spill store vanishes (gcc law measured: `movb $-56,
                    # 4+ga(%rip)` for {uint a:28; uint b:8}`).
                    base = bit
                d = (base // 8, bit - base, w, m.type.name)
                if m.name is not None:
                    mal = max(u, r)
                    align = max(align, mal)
                    bits[m.name] = d
                slots.append((m.name, m.type, base // 8, 0, d))
                bit += w
                continue
            if isinstance(m.type, ast.ArrayType) and m.type.fam:
                # §1 row 13 (M46): the flexible member spans ZERO bytes at
                # the header end (offset aligned to the ELEMENT's align,
                # which joins the struct's align — measured FD off 8 al 8,
                # FS off 1 sz 1). Nothing follows a FAM (§1 row 13), so
                # the bit cursor stays; the slot carries the "fam" marker
                # so a SUPPLIED initializer LOUDs (data/codegen §5 wall).
                mal = self._malign(m, packed, at or ty)
                align = max(align, mal)
                off = (bit + 7) // 8
                off = (off + mal - 1) // mal * mal
                if m.name is None:          # defensive: FAM is never anon
                    self._err(at or ty, "flexible array member needs a "
                              "name (§1 row 13)", "flexible array")
                offs[m.name] = off
                slots.append((m.name, m.type, off, 0, ("fam",)))
                continue
            msz = self._size(m.type, at or ty)
            mal = self._malign(m, packed, at or ty)
            align = max(align, mal)
            off = (bit + 7) // 8                     # flush partial bits
            off = (off + mal - 1) // mal * mal
            if m.name is None:
                inner = self._struct_layout(m.type, at or ty)[0]
                for n2, o2 in inner.items():
                    offs[n2] = off + o2
                for n2, d2 in self._bf_cache.get(m.type.tag, {}).items():
                    bits[n2] = (d2[0] + off, d2[1], d2[2], d2[3])
            else:
                offs[m.name] = off
            slots.append((m.name, m.type, off, msz, None))
            bit = (off + msz) * 8
        # W8 SIZE arm (struct half): name rail excluded, natural pass
        # skips raises (see the union arm above).
        ov = (None if (ty.tag, ty.is_union) == self._natural_key()
              else self._tag_aligned(ty, at or ty))
        align = max(align, ov or 0)
        self._bf_cache[ty.tag] = bits
        nbytes = (bit + 7) // 8
        return offs, (nbytes + align - 1) // align * align, slots

    def _bf_unit(self, m, packed, at) -> int:
        """§1 row 12 (M45): the bitfield allocation unit = the SIZE of the
        declared type. M4 W-F COMMIT-1 (MC 12621) REPLACES the packed
        DEFER with the gcc-11.4-measured law: under `packed` the unit
        STILL sizes declared-type-wise (a width-0 member pads to the
        next DECLARED-unit boundary — measured {u16 x:3;:0;u16 y:3}
        packed == 3, {u32 x:3;:0;u32 y:3} == 5) but the FIELDS neither
        relocate to it nor align to it: the cursor runs bit-contiguous
        (S4 {u16 x:12,y:12} == 3, S6 {u8 a;u16 x:9,y:7} == 3, E3 == 2,
        E13 == 5, E4 {u64 x:20} == 3, A4 {__int128 x:4} == 1) and named
        bitfields contribute NO alignment (align stays 1 unless an
        `aligned(N)` member/tag raises — X3/X4/A1/E6/E7). Witnesses:
        .tmp/m4-wf/probes/shapes.c + fams.c (gcc 11.4 -std=gnu89).
        ACCESS codegen stays LOUD (expr_codegen._bf_access_guard)."""
        name = m.type.name if isinstance(m.type, ast.BuiltinType) else None
        if name is None or name not in TYPE_SIZE or name == "void" \
                or name in ("float", "double"):
            self._err(at, "bitfield unit is not a scalar integer type "
                      "(§1 row 12)", "bitfield")
        return TYPE_SIZE[name]

    def _bf_cache_get(self, tag):
        return getattr(self, "_bf_cache", {}).get(tag, {})

    def _bitfield(self, n: ast.Select):
        """Bit descriptor (unit byte-offset, bit-in-unit, width, unit type
        name) for a bitfield member SELECT, else None."""
        base = self._struct_of(n)
        if base.tag not in getattr(self, "_bf_cache", {}):
            self._struct_layout(base, n)
        return self._bf_cache.get(base.tag, {}).get(n.field)

    # M4 W-G COMMIT-0 (MC 12633, W-F gate finding P2-F1/T6): the ACCESS
    # guard's question is which struct DECLARED the resolved bitfield —
    # the descriptor's OWNER — not what the access base is typed as. A
    # descriptor hoisted from an ANON nested packed struct into an
    # UNPACKED outer keeps the packed law's shrunk-unit (byte,
    # bit-in-byte, w) form, and the unit-window codegen then SILENTLY
    # mis-reads a straddling field (measured at 9c84499: probes
    # t6gap2.c gcc exit 0, blcc rc 0 exit 1 — the lost top bit of
    # {p:4; x:29;} read through the outer). One walk, the same ANON
    # promotion path walk_fields yields; the declaring struct answers
    # with its own `packed` attribute (packed never leaks INTO an
    # unpacked nested member, so first-match order is the law).
    def _bf_owner_packed(self, n: ast.Select) -> bool:
        def walk(ty) -> bool:
            for m in self.structs.get(ty.tag) or ():
                if m.name == n.field:
                    if getattr(m, "width", None) is not None:
                        return self._attr_packed(ty)
                elif m.name is None and \
                        getattr(m, "width", None) is None and \
                        isinstance(m.type, ast.StructType):
                    if walk(m.type):
                        return True
            return False
        return walk(self._struct_of(n))


    # -- type-of-expression (only what addressing widths need) --------------------

    def _int(self, n) -> ast.BuiltinType:
        return ast.BuiltinType(n.file, n.line, n.col, "int")

    def _bt(self, n, name: str) -> ast.BuiltinType:
        return ast.BuiltinType(n.file, n.line, n.col, name)

    def _promote(self, ty: ast.Node) -> ast.Node:
        """Integer promotion (§2.2): the narrow types → int (unsigned short
        fits in int on LP64). M4 W2 COMMIT-0 (MC 12545): `_Bool` too —
        measured sizeof(b+1)==4; C11 6.3.1.1 gives it the LOWEST integer
        conversion rank, so the promotion to int is the only context a
        rank could show in, and the RUN-PAIRS pin the widths."""
        if isinstance(ty, ast.BuiltinType) and ty.name in (
                "char", "signed char", "unsigned char", "short",
                "unsigned short", "_Bool"):
            return ast.BuiltinType(ty.file, ty.line, ty.col, "int")
        return ty

    def _uac(self, lt: ast.Node, rt: ast.Node, n) -> ast.BuiltinType:
        """Usual arithmetic conversions (§2.2, gcc 11.4 measured): after
        promotion — same sign: wider rank wins; unsigned rank >= signed
        rank: unsigned of the max rank; else the signed type (on LP64 a
        strictly-higher signed rank represents every value of the lower
        unsigned rank: long ⊇ uint, long long ⊇ ulong)."""
        lt, rt = self._promote(lt), self._promote(rt)
        ln = lt.name if isinstance(lt, ast.BuiltinType) else None
        rn = rt.name if isinstance(rt, ast.BuiltinType) else None
        if ln is None or rn is None or ln == "void" or rn == "void":
            # M4 W-X COMMIT-0 (MC 12756, F6): `void` used to pass this
            # gate (BuiltinType('void') HAS a name) and die one line
            # later at `_RANK['void']` — the §8 catch-all then printed
            # `asm: internal compiler error, found 'KeyError: void'`
            # (kernel_time_clocksource stream). void is non-numeric: the
            # shipped §4 sentence answers (gcc rc1 'invalid use of void
            # expression' twin); the ICE class is REPLACED here.
            self._err(n, "arithmetic on a non-numeric type is not in the "
                      "subset (§4)", self._what(n))
        if ln in ("float", "double") or rn in ("float", "double"):
            self._err(n, "'float' arithmetic is DEFERRED — storage only "
                      "(§1 row 14)", self._what(n))
        if ln == rn:
            return self._bt(n, ln)
        lu, ru = ln in UNSIGNED_NAMES, rn in UNSIGNED_NAMES
        lr, rr = _RANK[ln], _RANK[rn]
        if lu == ru:
            return self._bt(n, ln if lr >= rr else rn)
        un, ur = (ln, lr) if lu else (rn, rr)
        sn, sr = (rn, rr) if lu else (ln, lr)
        return self._bt(n, un if ur >= sr else sn)

    def generic_select(self, n):
        """§2.6d MEASURED selection (gcc 11.4): dup-assoc check FIRST
        (fires regardless of the control — "'_Generic' specifies two
        compatible types"); control undergoes lvalue conversion (top quals
        dropped, array→pointer adjusted); selection is STRICT type
        identity — a key carrying a top-level qualifier matches NOTHING
        (the converted control is never qualified). Returns the chosen
        (key, arm) pair — codegen emits ONLY that arm (untaken arms'
        side effects never run); no match → `default:`; neither → LOUD.

        M4 W10 (MC 12404.2.193 / job 12992): the dup check, the lvalue
        conversion and the match loop are the CompatLawMixin pieces
        (`_generic_dup_law` / `_lvalue_convert` / `_generic_match_law`)
        the light mirror now ALSO runs — same sentences, same order
        (dup BEFORE the control is typed), zero behavior move: the
        battery waf0 leg 3 keeps this arm's edges UNMOVED."""
        if self._generic_dup_law(n):
            self._err(n, "'_Generic' specifies two compatible "
                      "types (§2.6d)", "_Generic")
        cty = self._lvalue_convert(self._ty(n.control))
        pair = self._generic_match_law(n, cty)
        if pair is None:
            self._err(n, "_Generic controlling expression type not "
                      "compatible with any association (§2.6d)", "_Generic")
        return pair

    def _ty(self, n: ast.Node) -> ast.Node:
        if isinstance(n, ast.Overflow):
            # §1 row 16 (M53): the trio answers int 0/1 (gcc measured).
            return self._bt(n, "int")
        if isinstance(n, ast.CompoundLit):
            return self._untype(n.ty)          # §1 row 11
        if isinstance(n, ast.IntLit):
            # §2.1 (M2): the literal's TYPE is the lexer's typed suffix/range
            # answer (hex may take unsigned early; decimal signed-first).
            return self._bt(n, n.itype)
        if isinstance(n, ast.BcpDeferred):
            # M4 W-AK (MC 12404.2.156): the deferred bcp answers int —
            # the SAME §2.11 table answer as the shipped parse-time 0/1
            # IntLit it replaces (the value is the ONLY difference, and
            # codegen answers it where the choose arm is typed).
            return self._bt(n, "int")
        if isinstance(n, ast.CharLit):
            return self._int(n)
        if isinstance(n, ast.FloatLit):
            return self._bt(n, "float" if n.fsize == 4 else "double")
        if isinstance(n, ast.StrLit):
            return ast.PtrType(n.file, n.line, n.col,
                               ast.BuiltinType(n.file, n.line, n.col, "char"))
        if isinstance(n, ast.LabelAddr):
            # §2.6: `&&label` is void* (code address; _THIS_IP_ casts it to
            # unsigned long through the ordinary ptr->int path).
            return ast.PtrType(n.file, n.line, n.col,
                               ast.BuiltinType(n.file, n.line, n.col, "void"))
        if isinstance(n, ast.StmtExpr):
            # §2.4(c): the type of `({…; e;})` is the type of the final
            # expression; `({;})` is void (GCC ext).
            return self._ty_stmtexpr(n)
        if isinstance(n, ast.Sizeof):
            return ast.BuiltinType(n.file, n.line, n.col, "long")
        if isinstance(n, ast.Alignof):
            # M4 W2.5: alignof answers the SAME type as sizeof here
            # (the shipped unsigned-law convention; fx: sizeof of either
            # is 8).
            return ast.BuiltinType(n.file, n.line, n.col, "long")
        if isinstance(n, ast.Ident):
            return self._untype(self._ident_ty(n))
        if isinstance(n, ast.Cast):
            return self._untype(n.type)
        if isinstance(n, ast.Unary):
            if n.op == "&":
                # M4 W-AF {E} (MC 12404.2.144 / job 12831): C
                # 6.5.3.2p1 — `&f` of a FUNCTION is pointer-to-function,
                # ONE pointer. The shipped arm decayed the operand FIRST
                # (_decay: FuncType -> Ptr(FuncType), the parameter-
                # position law) and then wrapped — giving
                # Ptr(Ptr(Func)), which is why the corpus site RE-WALLED
                # at the codegen home once the mirror answered (probe
                # p1: gcc rc0 / shipped posture rc2 §8; card-12825
                # §3 root-cause line). The change surface is the
                # &-operand here ONLY — the data-side spellings are
                # UNMOVED (af31–af34 + the `.get_time = &ktime_get`
                # corpus idiom probe p12, PAIR at tip AND at {TF}).
                # M4 W21d (MC 13375, {N-PCPU-MAP}): the ARRAY operand does
                # NOT decay either — C 6.5.3.2p1: `&arr` for `W arr[2]`
                # is `W (*)[2]`. The shipped arm decayed it to W*, which
                # silently re-typed the per_cpu() expansion's
                # `typeof(*(&(arr)))` cast from W(*)[2] to W**: the deref
                # `*SE` then answered W* (not the W[2] lvalue), the
                # _ex_unary array-decay guard (gcc `&(*p) == p`) missed,
                # and workqueue_init_early loaded the per-cpu array's
                # FIRST WORD as its loop base — boot-14's NULL pool.
                # The `_decay` below stays for everything scalar/ptr
                # (the W-AF FuncType arm above is UNMOVED).
                _ot = self._ty(n.operand)
                if isinstance(_ot, (ast.FuncType, ast.ArrayType)):
                    return ast.PtrType(n.file, n.line, n.col, _ot)
                return ast.PtrType(n.file, n.line, n.col,
                                   self._decay(_ot))
            if n.op == "*":
                base = self._decay(self._ty(n.operand))
                if not isinstance(base, ast.PtrType):
                    self._err(n, "'*' applied to a non-pointer (§4)", n.op)
                return base.inner
            if n.op == "!":
                # M4 W2 VALUES (MC 12545): the W1 twin gate DIED — `!fp`
                # is the NULL/0-test spelling and rides the generic
                # truthiness law (the operand now TYPES to PtrType).
                return self._int(n)
            return self._ty(n.operand)
        if isinstance(n, ast.Binary):
            return self._binary_ty(n)
        if isinstance(n, ast.Cond):
            # §1c AMENDMENT v4.2 (MC 12486): the result type of the
            # runtime conditional — measured gcc 11.4 gnu89 in
            # _cond_ty below.
            return self._cond_ty(n)
        if isinstance(n, ast.Comma):
            # §1c: the comma operator's value is its RIGHT operand.
            return self._ty(n.right)
        if isinstance(n, ast.Call):
            if not isinstance(n.callee, ast.Ident):
                # M4 W3 (MC 12563) §2: the target is a VALUE — the call
                # types as the TARGET's return (`(*fp)(x)`, `o->f(x)`).
                return self._ind_call_ty(n)
            name = n.callee.name
            if (name not in self.sigs and name not in BUILTINS
                    and name not in predef.MEM_FOLDS
                    and name not in predef.MEM_PLAIN
                    and name not in predef.VA_FOLDS
                    and name not in predef.INTRINSIC_FOLDS
                    and not name.startswith("__builtin")):
                # M4 W3: a fn-ptr VARIABLE answers the name — the §2 R1
                # law (the parse gate already LOUDed non-callables).
                return self._ind_call_ty(n)
            if name in BUILTINS and name not in self.sigs:
                # M4 W3 COMMIT-0 (MC 12563) WINNER law: the §6 table
                # answers the UNDECLARED spelling only; a re-declared
                # builtin types from the user prototype below (measured:
                # `int strlen(const char*)` re-decl → the call is an int).
                kind = BUILTINS[name][1]
                return ast.BuiltinType(n.file, n.line, n.col,
                                       "long" if kind == "void" else kind)
            if name == "__builtin_types_compatible_p":
                return ast.BuiltinType(n.file, n.line, n.col, "int")
            if name == "__builtin_va_arg":
                return self._untype(n.args[1])     # §2.7: TYPE argument
            if name in ("__builtin_va_start", "__builtin_va_end",
                        "__builtin_va_copy"):
                return ast.BuiltinType(n.file, n.line, n.col, "void")
            if name in predef.MEM_FOLDS and name not in self.sigs:
                # §2.17: undeclared __builtin mem* still TYPES (fold-side
                # of the builtin posture): void*->void* classes return
                # char*, memcmp returns int. A user declaration wins.
                if name == "__builtin_memcmp":
                    return ast.BuiltinType(n.file, n.line, n.col, "int")
                return ast.PtrType(n.file, n.line, n.col,
                                   ast.BuiltinType(n.file, n.line, n.col,
                                                   "char"))
            if name in predef.INTRINSIC_FOLDS:
                # §1 row 19 TYPE arm (mirror of the codegen folds):
                # bswap16/32 and every ctz/clz spelling return int;
                # bswap64 returns unsigned long; the level-0 frame/return
                # address builtins return void* (gcc's type).
                if name == "__builtin_bswap64":
                    return ast.BuiltinType(n.file, n.line, n.col,
                                           "unsigned long")
                if name in ("__builtin_return_address",
                            "__builtin_frame_address"):
                    return ast.PtrType(n.file, n.line, n.col,
                                       ast.BuiltinType(n.file, n.line,
                                                       n.col, "void"))
                return ast.BuiltinType(n.file, n.line, n.col, "int")
            # M4 W15e (MC 12404.2.219): the call arm rides the SAME
            # materialization the ident-as-value arm has always used
            # ("the ONE arm", M4 W2) — the raw sigs ret node can carry
            # the §1 row 10 Qualified INSIDE the Ptr (`const struct P *`),
            # and `_struct_of` then mislabels the value non-struct
            # (psmouse-base.c:2045:63 found 'name' VERBATIM; the deeper
            # genetlink wall is the same door). GATE IS THE WALL: every
            # object that emitted before answered through the untyped
            # shape or never touched `_struct_of`; the raw node could
            # only ever RAISE here (measured: 903-roll SET-EQUAL both
            # ends, drift 0 re-executed by the harvest).
            return self._untype(self.sigs[name][1])
        if isinstance(n, ast.Generic):            # §2.6d: the type of the SELECTED association's expression.
            return self._ty(self.generic_select(n)[1])
        if isinstance(n, (ast.Assign, ast.AssignOp)):
            return self._ty(n.target)
        if isinstance(n, ast.IncDec):
            return self._ty(n.operand)
        if isinstance(n, ast.Select):
            return self._member_ty(n)
        if isinstance(n, ast.Index):
            base = self._decay(self._ty(n.base))
            if not isinstance(base, ast.PtrType):
                self._err(n, "'[]' applied to a non-pointer/array (§4)", "[]")
            return base.inner
        self._err(n, "cannot type this expression", self._what(n))

    def _ind_call_ty(self, n: ast.Call) -> ast.Node:
        """M4 W3 (MC 12563) §2 R1: type a call through a VALUE. M4 W-AA
        (MC 12780) moved the LAW text to `call_target_ret` (module level,
        the one home the light mirror shares — see its docstring); this
        arm keeps the engine's own §8 twin for the None case (the parse
        gate is the first line; this is the engine's)."""
        ret = call_target_ret(self._ty(n.callee))
        if ret is not None:
            return ret
        # M4 W-AF COMMIT-TF (MC 12404.2.144 / job 12831): the fourth §8
        # home — the sims-named engine twin `types._ind_call_ty`
        # (card-12825 §3; the F-2 verdict text enumerated only the three
        # parse/codegen homes). Reaching it means the target TYPED and
        # still is not callable through the one shared call-law home —
        # a mirror/engine MISMATCH arm whose gcc posture is UNMEASURED
        # per-shape; W-AE gate F-2 law: no oracle tag on an unmeasured
        # refusal. M4 W-AG COMMIT-0 RECONCILE (MC 12404.2.147, gate
        # 12832 DoD-3): the W-AF note here claimed the
        # kernel_events_core.c.i wall (82407:918, the `typeof(_Generic(…))`
        # callee, P3c) answers HERE at {TF} — FALSE at the gate's hands
        # (a marker planted in THIS arm NEVER appeared for the corpus
        # stream nor any of 20 invented shapes; verdict DoD-3). That
        # wall answers at the PARSER arms (W-AF close-row `RECONCILED:`
        # line said so; the CODE comment now says the same). This arm
        # stays the engine's own UNtagged twin for any target that types
        # past the parse gate — UNREACHED by corpus or battery at ship.
        self._err(n, "called object is not a 'function' or a 'function "
                  "pointer' (§8 — blcc-only: the target typed and is "
                  "still not callable through the call-law home; rc1 "
                  "twin UNMEASURED here)", "call")

    def _null_ptr_arm(self, node) -> bool:
        """M4 W15e (MC 12404.2.219): the ENGINE twin of the light
        mirror's `_light_null_ptr_const` (M4 W-Z CH37T) — a NULL
        POINTER CONSTANT is an integer constant expression of value 0
        (C11 6.3.2.3p3), cast or not: C's canonical spellings are the
        casts-to-void of such constants (`((void *) 0)`, NULL). The
        twin test peels casts and asks the literal/enum for 0; it
        never RAISES and never guesses (None-shaped arms answer False,
        the shipped void-wins posture stands)."""
        while isinstance(node, ast.Cast):
            node = node.operand
        if isinstance(node, ast.IntLit):
            return node.value == 0
        if isinstance(node, ast.CharLit):
            return node.value == 0
        if isinstance(node, ast.Ident):
            return self.enums.get(node.name) == 0
        return False

    def _cond_ty(self, n: ast.Cond) -> ast.Node:
        """§1c AMENDMENT v4.2 (MC 12486) — the conditional's result type,
        every row measured against gcc 11.4 -std=gnu89 THIS card
        (sizeof(__typeof__(ternary)) + assignability + run witnesses):
        * both arms the same type -> that type (scalars, pointers,
          structs — sizeof(c?s1:s2)==4 folds; the §5 struct-VALUE wall
          stops only the RUNTIME arm in codegen);
        * void arms (M4 W-AQ {A2-TERN} retarget, MC 12404.2.165 / card
          12898): ANY void arm -> the conditional answers `void`. BOTH
          void is the statement shape (gcc rc0); a MIXED void arm is RUN
          where the value is DISCARDED (t01/t02/t08/t09/t17 exit-encoded
          at gcc 11.4 REC) and REFUSED AT THE USE — the shipped §2.4c
          sentence at the `_ex_cond` use-home (t04/t05/t06/t15/t18/t20
          BOTH-REFUSE, gcc rc1 "void value not ignored as it ought to
          be"); the refusal moved homes, it did not double;
        * pointer arms: void* + T* -> void* (C11 6.5.15p6); T* + a NULL
          POINTER CONSTANT (folded 0) -> T*; two pointers -> the FIRST
          arm's type (gcc WARNS on incompatibility, rc0, and the
          assignability probe measured int*/long* answering int*);
        * pointer + a NON-null integer: gnu89 warning-only (rc0,
          sizeof==8) -> the POINTER arm's type;
        * numeric arms: the USUAL ARITHMETIC CONVERSIONS, the exact law
          the binary family uses (_uac — measured i/u/l/ll matrix incl.
          promotion of char/short); float arms same kind type (4/8),
          mixed kinds LOUD through _uac's row-14 posture.
        * GNU `a ?: b` (arm1 None): the operands are TEST and arm2."""
        lt = self._decay(self._ty(n.test if n.gnu else n.arm1))
        rt = self._decay(self._ty(n.arm2))
        lv = isinstance(lt, ast.BuiltinType) and lt.name == "void"
        rv = isinstance(rt, ast.BuiltinType) and rt.name == "void"
        if lv or rv:
            # M4 W-AQ {A2-TERN} (MC 12404.2.165 / card 12898): the SHIPPED
            # both-void home EXTENDS to a MIXED void arm — the conditional
            # answers `void` (design truth .tmp/evidence/m4-wap-sims.md §2,
            # census-paid: gcc 11.4 REC RUNS the one-void `?:` in
            # discardable positions — t01/t02/t08/t09/t13/t14/t17 — and
            # refuses the VALUE at the USE, t04/t05/t06/t15/t18/t20
            # BOTH-REFUSE). The old LOUD here sat at the WRONG HOME; the
            # refusal is the shipped §2.4c sentence at the `_ex_cond`
            # use-home — NOT a new error family, NOT a second cond-path
            # (the HOME plant legislates that).
            return self._bt(n, "void")
        ls = isinstance(lt, ast.StructType)
        rs = isinstance(rt, ast.StructType)
        if ls or rs:
            if not (ls and rs) or lt.tag != rt.tag:
                self._err(n, "'?:' arms of incompatible 'struct' types are "
                          "not in the subset (§4)", "?:")
            return lt
        lp = isinstance(lt, ast.PtrType)
        rp = isinstance(rt, ast.PtrType)
        if lp and rp:
            # M4 W15e (MC 12404.2.219): the ENGINE twin of the shipped
            # light-mirror law `_light_null_ptr_const` (M4 W-Z CH37T) —
            # a NULL POINTER CONSTANT arm (C11 6.3.2.3p3, the kernel's
            # `((void *)0)`) answers the OTHER arm's pointer type: the
            # rb_entry_safe posture, tcp_input.c:5381:220 found
            # 'truesize' VERBATIM. A REAL void* variable keeps the
            # shipped void*-wins posture (gcc rc1 measured — the r03
            # pair-LOUD face pins it; GATE IS THE WALL).
            if self._null_ptr_arm(n.test if n.gnu else n.arm1):
                return rt
            if self._null_ptr_arm(n.arm2):
                return lt
            if isinstance(lt.inner, ast.BuiltinType) and \
                    lt.inner.name == "void":
                return lt
            if isinstance(rt.inner, ast.BuiltinType) and \
                    rt.inner.name == "void":
                return rt                          # C11 6.5.15p6: void* wins
            return lt                              # gcc posture on mismatch
        if lp or rp:
            # pointer vs scalar: NPC (folded 0) takes the other arm's
            # pointer type (constraint-clean); any other integer is the
            # gnu89 warning class — the pointer type still answers
            # (sizeof(__typeof__(pi?pi:1))==8, pi?1:pi measured likewise).
            return lt if lp else rt
        return self._uac(lt, rt, n)

    def _binary_ty(self, n: ast.Binary) -> ast.Node:
        if n.op in ("==", "!=", "<", "<=", ">", ">=", "&&", "||"):
            # M4 W2 VALUES (MC 12545, plan §2 R10): the fn-ptr compare
            # gate DIED — NULL/0/fn comparisons ride the SHIPPED
            # relational law unchanged (int answers, generic 64-bit
            # compares); no fn-ptr-specific arm survives here.
            return self._int(n)
        lt = self._decay(self._ty(n.left))
        rt = self._decay(self._ty(n.right))
        lp = isinstance(lt, ast.PtrType)
        rp = isinstance(rt, ast.PtrType)
        if n.op in ("+", "-") and (lp or rp):
            if n.op == "-" and lp and rp:
                return self._bt(n, "long")
            if n.op == "+" and lp and rp:
                # M2 fix-g2 (MC 12460): binary p + p was SILENT (scaled add
                # of the two address values). gcc: invalid operands — LOUD.
                self._err(n, "pointer + pointer is not in the subset (§4)",
                          n.op)
            return lt if lp else rt
        if n.op not in ("+", "-") and (lp or rp):
            self._err(n, "'{}' with a pointer operand is not in the subset (§4)"
                      .format(n.op), n.op)
        if n.op in ("<<", ">>"):
            # C: a shift's result type is its promoted LEFT operand alone.
            return self._promote(lt)
        return self._uac(lt, rt, n)

    def _ident_ty(self, n: ast.Ident) -> ast.Node:
        loc = self.fn.locals.get(n.name)
        if loc is not None:
            return loc[1]
        # §1c (MC 12486): a function-scope `static` local SHADOWS the
        # same-name global for the whole function (gcc law, w4 measured).
        st = getattr(self.fn, "statics", None)
        if st is not None and n.name in st:
            return st[n.name][1]
        if n.name in self.enums:
            return self._int(n)
        gd = self.globals.get(n.name)
        if gd is not None:
            return gd.type
        if n.name in self.sigs:
            # M4 W2 VALUES (MC 12545, plan §2 R1): a function name used
            # as a VALUE decays to a pointer to its function type — the
            # SAME _decay W1's type law ships; the sigs table (params,
            # ret, variadic) rebuilds the FuncType. This is the ONE arm:
            # _ty and _ex_ident share it so any context (assign, compare,
            # cast, arg, return) types identically.
            params, ret, variadic = self.sigs[n.name]
            ft = ast.FuncType(n.file, n.line, n.col, self._untype(ret),
                              tuple(params), variadic)
            return ast.PtrType(n.file, n.line, n.col, ft)
        # M3 §3.10: a register-asm bind TYPES as its declared T (the value
        # is C-visible; only its HOME differs — the register or a hidden
        # shadow slot). Resolution lands HERE so _ty and _ex_ident agree.
        ra = getattr(self.fn, "regasms", None)
        if ra is not None and n.name in ra:
            return ra[n.name][3]
        rg = getattr(self, "regasm_global", None)
        if rg is not None and n.name in rg:
            return rg[n.name][1]
        self._err(n, "'{}' undeclared — not a local, parameter, global or "
                     "enum constant".format(n.name), n.name)

    def _member_ty(self, n: ast.Select) -> ast.Node:
        base = self._struct_of(n)
        offsets = self._struct_layout(base, n)[0]
        if n.field not in offsets and n.field not in self._bf_cache_get(
                base.tag):
            self._err(n, "no member '{}' in struct '{}'".format(n.field, base.tag),
                      n.field)
        for name, mtype in walk_fields(self.structs[base.tag], self.structs):
            if name == n.field:
                return self._untype(mtype)   # §2.12 marker never leaks
        self._err(n, "no member '{}' in struct '{}'".format(n.field, base.tag),
                  n.field)

    def _struct_of(self, n: ast.Select) -> ast.StructType:
        base = self._ty(n.base)
        if n.arrow:
            base = self._decay(base)
            if not isinstance(base, ast.PtrType):
                self._err(n, "'->' applied to a non-pointer (§4)", "->")
            base = base.inner
        if not isinstance(base, ast.StructType):
            self._err(n, "'.'/'->' applied to a non-struct value (§4)", n.field)
        return base

    def _member_off(self, n: ast.Select) -> int:
        base = self._struct_of(n)
        offsets = self._struct_layout(base, n)[0]
        if n.field not in offsets:
            if n.field in self._bf_cache_get(base.tag):
                # §1 row 12 (M45): a bitfield has NO address — gcc ERROR
                # "cannot take address of bit-field"; §2.13's offsetof
                # mirror above is the fold sibling of this wall.
                # M4 W-Y COMMIT-BF (MC 12764) says what this sentence
                # ALWAYS meant, now that it is true again: this wall
                # counts the ADDRESS-OF crowd ONLY. Before W-Y the
                # `X++`/`X--` crowd was routed through `_emit_addr` into
                # this gcc-ERROR sentence although gcc ACCEPTS it (19/19
                # corpus witnesses `skb->csum_level++`, sims §3b) — the
                # RMW forms ride §BF (`_bf_incdec`) and never reach here.
                self._err(n, "address of 'bit-field' member '{}' is not in "
                          "the subset (§1 row 12 — taking a bit-field's "
                          "ADDRESS is a gcc ERROR; `{}++`, `{}--` and "
                          "`{} += v` are the §BF read-modify-write, not "
                          "this wall)".format(n.field, n.field, n.field,
                                              n.field), n.field)
            self._err(n, "no member '{}' in struct '{}'".format(n.field, base.tag),
                      n.field)
        return offsets[n.field]


def _collect_idents(node, out):
    """M4 W19 CL-5 helper: every free Ident NAME in an expression subtree
    (const-stub-fold shadow guard). Dataclass-generic; TYPE nodes carry no
    runtime reads — the walk is expression-scoped by construction."""
    if isinstance(node, ast.Ident):
        out.add(node.name)
        return
    if dataclasses.is_dataclass(node) and not isinstance(node, type):
        for f in dataclasses.fields(node):
            v = getattr(node, f.name)
            if isinstance(v, (list, tuple)):
                for x in v:
                    if dataclasses.is_dataclass(x) and not isinstance(x, type):
                        _collect_idents(x, out)
            elif dataclasses.is_dataclass(v) and not isinstance(v, type):
                _collect_idents(v, out)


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


# M4 W20 DCE-1 ROOT-2 (MC 12404.2.230 / card 13247): the side-effect question
# the AND-WITH-ZERO identity asks. `_fold_const` answers 0 for `X & 0` in
# EVERY width and signedness WITHOUT evaluating X — so the only thing that
# may not be true is that dropping X drops an effect. The list is the
# effect-carrying node family, expression-scoped: a CALL (an extern, or a
# static whose body the fold did NOT close — a closed stub folds on its own
# and never reaches here), an assignment or increment/decrement (a WRITE), an
# `asm` (its own effect contract, §2A), a statement-expression (it carries
# statements: writes, loops, asm), `&&label`/computed-goto (a re-entry
# surface the label pre-pass owns) and a compound literal (a materialized
# object). Every one REFUSES: the shipped two-sided raise rides, which is the
# conservative direction (`& 0` then reaches the emitter as today's AND).
# NAMED limit, measured: a `volatile` scalar read inside the dropped operand
# is folded away too — gcc -Os does the same at this shape; no accepted
# corpus stream and no kernel unit in this wave depends on the read surviving
# (`READ_ONCE` is a statement-expression with asm, refused above).
_FOLD_IMPURE = (ast.Call, ast.Assign, ast.AssignOp, ast.IncDec, ast.AsmStmt,
                ast.StmtExpr, ast.LabelAddr, ast.ComputedGoto,
                ast.CompoundLit)


def _fold_pure(node, tm=None, _seen=None) -> bool:
    """May this subtree be dropped without dropping an effect? Dataclass-
    generic like `_fold_unsafe`, and deliberately a SEPARATE question: the
    dead-arm guard protects label/layout facts a LIVE region still reads,
    this one protects EFFECTS a discarded operand owed.

    M4 W20b D3b (MC 12404.2.231 / card 13255): a CALL joins the droppable
    shapes ONLY through the closed static body itself — `tm` given (the
    fold engine answering), the callee a TU-STATIC function with a body,
    no `weak`/asm-name binding on it, and its whole body pure under THIS
    same walk (recursion, cycle-REFUSED by `_seen`): a body the walk
    carries no Assign/AssignOp/IncDec/asm/StmtExpr through simply CANNOT
    write — reads, local temporaries and calls to pure statics inlines
    are all it can hold. An extern answers False like before (an extern
    may write the world); a cycle answers False; a `weak`/asm-bound name
    answers False (the bytes the call reaches may not be this body).
    The callee's ARGUMENTS ride the walk themselves (their dataclass
    fields descend like any other subtree), so an effectful argument
    refuses the whole operand exactly as the shipped bar does."""
    stack = [node]
    while stack:
        cur = stack.pop()
        if isinstance(cur, (list, tuple)):
            stack.extend(cur)
            continue
        if not isinstance(cur, ast.Node):
            continue
        if isinstance(cur, _FOLD_IMPURE):
            if not (isinstance(cur, ast.Call) and tm is not None
                    and _static_body_pure(cur, tm, _seen)):
                return False
        for fld in cur.__dataclass_fields__:
            v = getattr(cur, fld, None)
            if v is not None and v is not cur:
                stack.append(v)
    return True


def _static_body_pure(call, tm, _seen) -> bool:
    """The pure-through-the-closed-body law behind `_fold_pure`'s Call
    arm (M4 W20b D3b). NAME-gated, static-only, cycle-refused, weak-
    refused, asm-name-refused; the body answers through the SAME walk —
    one purity law, one home."""
    import dataclasses as _dc
    callee = getattr(call, "callee", None)
    if not isinstance(callee, ast.Ident):
        return False
    name = callee.name
    funcs = getattr(tm, "funcs", None)
    if not funcs:
        return False
    fd = funcs.get(name)
    if fd is None or not getattr(fd, "is_static", False) \
            or getattr(fd, "body", None) is None:
        return False
    if getattr(fd, "asm_bind", None):
        return False
    if any(k == "weak" for k, _a in getattr(fd, "attrs", ())):
        return False
    seen = _seen or frozenset()
    if name in seen:
        return False                      # cycle: the shipped refusal
    if not isinstance(getattr(fd, "params", ()), (list, tuple)):
        return False
    for p in fd.params:                   # a param pack that is not a
        if not _dc.is_dataclass(p):       # plain decl list: refuse blind
            return False
    return _fold_pure(fd.body, tm, frozenset(seen | {name}))


def _and_zero_side(n, tm) -> bool:
    """Is `ast.Binary(_, '&', _)` an AND with a folded-zero side whose OTHER
    operand may be dropped (so the whole node IS the constant 0)? A side that
    raises is simply not a constant — the caller then runs the shipped
    two-sided path and the LOUD law it carries (never a swallowed raise)."""
    for side, other in ((n.left, n.right), (n.right, n.left)):
        try:
            v = tm._fold_const(side, n)
        except DiagError:
            continue
        if v == 0:
            return _fold_pure(other, tm)
    return False
