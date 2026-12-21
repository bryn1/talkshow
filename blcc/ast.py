# LINES reason: the node inventory is ONE declaration surface — every AST
# shape the grammar and both emitters share; splitting node declarations
# across files would scatter the grammar itself (§3 concern boundary).
"""AST node dataclasses ONLY (ARCHITECTURE.md §3) — no behavior beyond fields.

Every node carries file:line:col (from the Node base). Type nodes are recorded
faithfully so codegen can derive size/width from the §4 size table; sizing is
NOT done here. Plain helper records (Member, Param) are not grammar nodes and
carry no position.
"""
from __future__ import annotations

from dataclasses import dataclass
from typing import Optional, Tuple


# --------------------------------------------------------------------------
# Base
# --------------------------------------------------------------------------

@dataclass(frozen=True)
class Node:
    file: str
    line: int
    col: int


# --------------------------------------------------------------------------
# Types (§4: char short int long void; pointers 8 bytes — codegen's table)
# --------------------------------------------------------------------------

@dataclass(frozen=True)
class BuiltinType(Node):
    name: str          # char | short | int | long | void
    # M6b DOOR-1 (card 13521): the typedef NAME rail, scalar arm. A
    # typedef-tail/spec-position `aligned`/`packed` attr rides the NEW
    # NAME only (the M4 W8 StructType `attrs` channel, same reader
    # `_name_aligned`, same REPLACE-on-alignof law) — the underlying
    # type's own alignof NEVER moves (measured: compat_s64 lowers to 4
    # while `long long` stays 8). Type equality is NAME-keyed
    # (§2.12/§2.17 read `.name`), so the rail never leaks into
    # compatibility: __builtin_types_compatible_p(compat_s64, long
    # long) == 1, gcc 11.4 measured.
    attrs: tuple = ()


@dataclass(frozen=True)
class PtrType(Node):
    inner: Node


@dataclass(frozen=True)
class FuncType(Node):
    # M4 W1 (§1 rows 1a–1f, MC 12541): the FUNCTION TYPE — the thing a
    # fn-ptr points at. It is NEVER an object: it is materialized only as
    # PtrType(FuncType) (the fn-ptr), as a TypedefDecl target (kernel
    # `typedef int wait_bit_action_f(…);`), or decayed in parameter
    # position (C 6.7.6.3p7). params holds Param records with DECAYED
    # types; variadic is the `...` arm. sizeof/arrays of it are LOUD.
    ret: Node
    params: Tuple = ()
    variadic: bool = False
    # M4 W3 COMMIT-0 (MC 12563): OLD-FASHIONED `int f();` — NO parameter
    # information at all (vs `int f(void)`, which says ZERO). The two are
    # compatible with each other and with any list (measured gnu89 rc0);
    # a concrete list must NOT be checked against an empty one. Only the
    # re-declaration law reads this flag.
    no_proto: bool = False


@dataclass(frozen=True)
class ArrayType(Node):
    inner: Node
    size: Optional[Node]   # IntLit; None only for parameters (§4)
    # §1 row 13 (M46): a flexible array member `T v[];` — the LAST member
    # of a struct (never a union, never alone). sizeof(struct) is the
    # header only; the member contributes 0 bytes but its element
    # alignment joins the struct's. This is the incomplete `T v[]`
    # spelling; gcc's legacy `T v[0];` is a COMPLETED zero-size array
    # (size = IntLit(0), sizeof == 0) — a different shape, both pinned.
    fam: bool = False


@dataclass(frozen=True)
class StructType(Node):
    tag: str               # codegen derives layout from the StructDecl by tag
    is_union: bool = False  # §2.8: union members all live at offset 0
    # M4 W8 (card 12976): the NAME rail. gcc attaches a typedef-tail
    # layout attr to the NEW NAME only (m01/m02/m09 measured) — the attr
    # rides the TYPEDEF's type node here and NEVER the struct definition
    # (the registry `struct_tag_attrs` stays the tag-definition-tail rail).
    attrs: tuple = ()


# --------------------------------------------------------------------------
# Helper records (no position: they are fields, not grammar nodes)
# --------------------------------------------------------------------------

@dataclass(frozen=True)
class Member:
    name: str
    type: Node
    attrs: Tuple[tuple, ...] = ()   # §1 row 9 layout attrs: (name, arg)
    # M45 §1 row 12: bitfield width (gnu89 `name : w ;`). None = ordinary
    # byte member. 0 = anonymous padding bitfield (gcc gnu89: a NAMED
    # `x : 0` is an ERROR, rejected at the parse hook). The declared type
    # IS the allocation unit (measured gcc 11.4 -std=gnu89 layout law).
    width: Optional[int] = None


@dataclass(frozen=True)
class Param:
    name: Optional[str]
    type: Node


# --------------------------------------------------------------------------
# Declarations / translation unit
# --------------------------------------------------------------------------

@dataclass(frozen=True)
class TopAsm(Node):
    """M4 W-N COMMIT-3 (MC 12687): a file-scope `asm("…")` block — the
    merged string literal text, emitted VERBATIM inside #APP/#NO_APP
    (measured gcc law; operands/volatile are rc1 and never reach this
    node)."""

    text: str


@dataclass(frozen=True)
class TranslationUnit(Node):
    decls: Tuple[Node, ...]


@dataclass(frozen=True)
class StructDecl(Node):
    tag: str
    members: Optional[Tuple[Member, ...]]   # None = forward declaration only
    is_union: bool = False
    attrs: Tuple[tuple, ...] = ()  # tag-tail layout attrs (§1 row 9)

@dataclass(frozen=True)
class EnumDecl(Node):
    constants: Tuple[Tuple[str, int], ...]  # int-valued (§4)


@dataclass(frozen=True)
class TypedefDecl(Node):
    name: str
    type: Node


@dataclass(frozen=True)
class FuncDecl(Node):
    name: str
    ret_type: Node
    params: Tuple[Param, ...]
    body: Optional[Node]     # Compound; None = prototype only
    is_static: bool = False
    variadic: bool = False   # §1 row 17 / §2.7: a trailing `...`
    inline_kind: str = ""    # §2.8 gnu89: "", "inline", "static-inline",
                             # "extern-inline" (LINKAGE only — blcc never
                             # inlines; it has no DCE either)
    alias_of: Optional[str] = None   # M4 W2 §6 nm-corner (MC 12545):
                             # `__attribute__((alias("tgt")))` on a body-less
                             # fn declaration — codegen emits `.set name,tgt`
                             # (measured gcc form); None = ordinary fn.
    attrs: Tuple[tuple, ...] = ()    # M4 W2.5 (MC 12557): CAPTURED decl-
                             # bound layout/placement attrs — ("aligned",
                             # expr|None) / ("section", name); codegen
                             # honors them (§6 emission law).


@dataclass(frozen=True)
class VarDecl(Node):
    name: str
    type: Node
    init: Optional[Node]     # None = no initializer
    is_static: bool = False  # file scope AND (since §1c, MC 12486)
                             # function-scope `static` locals
    is_extern: bool = False  # §2.8: `extern T x;` re-decl — never emits
    asm_bind: Optional[str] = None   # M3 §3.10 (L10): register-asm var —
                             # the raw asm("binding") string of a
                             # `register` declarator; None = plain object
    attrs: Tuple[tuple, ...] = ()    # M4 W2.5 (MC 12557): CAPTURED decl-
                             # bound layout/placement attrs — ("aligned",
                             # expr|None) / ("section", name); the data
                             # layer and the frame slot honor them.
    alias_of: Optional[str] = None   # M6j (MC 12404.27 / card 13633):
                             # the OBJECT 'alias' attribute — target name
                             # from the extern spelling; the SHIPPED §6
                             # function-alias ledger and its `.set`
                             # emitter are ONE mechanism (see
                             # codegen_core), never a second one.


@dataclass(frozen=True)
class InitList(Node):
    items: Tuple[Node, ...]


@dataclass(frozen=True)
class Desig(Node):
    """§1 row 10: designator run + value, as written (the parser
    NORMALIZES every InitList before consumers see it)."""
    desigs: Tuple[tuple, ...]   # ('f',name) | ('i',expr) | ('r',lo,hi)
    value: Node


@dataclass(frozen=True)
class CompoundLit(Node):
    """§1 row 11: `(TYPE){init}` — auto storage in a function, static
    storage at file scope (M55)."""
    ty: Node
    init: Node


@dataclass(frozen=True)
class ZeroFill(Node):
    """normalization padding — the C rule 'every subobject an initializer
    does not mention is ZERO'. data.py emits its zero bytes; codegen
    pre-zeros whole objects and skips it."""


# --------------------------------------------------------------------------
# Statements (§4)
# --------------------------------------------------------------------------

@dataclass(frozen=True)
class Compound(Node):
    body: Tuple[Node, ...]


@dataclass(frozen=True)
class ExprStmt(Node):
    expr: Optional[Node]


@dataclass(frozen=True)
class If(Node):
    cond: Node
    then: Node
    orelse: Optional[Node]


@dataclass(frozen=True)
class While(Node):
    cond: Node
    body: Node


@dataclass(frozen=True)
class DoWhile(Node):
    body: Node
    cond: Node


@dataclass(frozen=True)
class For(Node):
    init: Optional[Node]     # VarDecl | ExprStmt | None
    cond: Optional[Node]
    step: Optional[Node]
    body: Node


@dataclass(frozen=True)
class Break(Node):
    pass


@dataclass(frozen=True)
class Continue(Node):
    pass


@dataclass(frozen=True)
class Return(Node):
    value: Optional[Node]


@dataclass(frozen=True)
class Switch(Node):
    control: Node
    body: Tuple[Node, ...]   # statements incl. Case/Default markers


@dataclass(frozen=True)
class Qualified(Node):
    # §2.12/§2.6d: a TYPE-level qualifier marker. blcc ignores qualifiers
    # for LAYOUT (everything resolves through _untype); the marker is kept
    # ONLY where the oracle makes qualifiers significant — the pointee of
    # `__builtin_types_compatible_p` and the association types of
    # `_Generic`. qual ∈ {"const","volatile","restrict"}.
    qual: str
    inner: Node


@dataclass(frozen=True)
class Generic(Node):
    # §1 row 6e: _Generic(control, TYPE: expr, …, default: expr).
    # assocs: tuple of (ty_node, expr) — ty_node may be Qualified-wrapped.
    control: Node
    assocs: Tuple[Tuple[Node, Node], ...]
    default: Optional[Node]


@dataclass(frozen=True)
class StmtExpr(Node):
    # §1 row 6 / §2.4: GNU statement-expression `({ stmts… final; })`.
    # stmts run at that point; value = final ExprStmt's expression (None =
    # void, `({;})`). FILE scope is a mirror-reject (§2.4d) in data.py.
    stmts: Tuple[Node, ...]
    value: Optional[Node]


@dataclass(frozen=True)
class TypeOf(Node):
    # §1 row 6c / §2.6: __typeof__(expr|type) — a TYPE node that stands for
    # its operand's type; resolved by TypeMap._untype (§2A M2-C5 leg 3).
    # Exactly one of expr / typ is set. Operand NOT evaluated (only typed).
    # M4 W-H (MC 12645): `auto=True` marks the __auto_type FORM — same
    # node, same materialization, PLUS the MEASURED value-conversion law
    # (arrays/fns DECAY, TOP-level quals DROP, pointee quals KEEP;
    # probes .tmp/m4-wh/probes: the measured difference vs plain typeof).
    expr: Optional[Node]
    typ: Optional[Node]
    auto: bool = False


@dataclass(frozen=True)
class Goto(Node):
    name: str


@dataclass(frozen=True)
class ComputedGoto(Node):
    target: Node                     # M4 W16 (§1 row 4c CLOSED, owner
    # ruling "A" per m4-w16-owner-brief.md): `goto *expr` — the indirect
    # jump of the labels-as-values family. The ADDRESS half (`&&label`)
    # already shipped (§2.6 LabelAddr); this is the JUMP half.


@dataclass(frozen=True)
class Label(Node):
    name: str
    stmt: Node


@dataclass(frozen=True)
class LabelDecl(Node):
    names: Tuple[str, ...]         # __label__ a, b;  (§1 row 4d)


@dataclass(frozen=True)
class LabelAddr(Node):
    name: str                      # &&label  (§2.6; _THIS_IP_ shape)


@dataclass(frozen=True)
class BcpDeferred(Node):
    arg: Node                      # M4 W-AK (MC 12404.2.156): a
    # '__builtin_constant_p' whose answer HANGS on a choose arm the
    # parser could not type (§2.11 x §2.6 seam). The parser DEFERS —
    # answers neither 0 nor 1; expr_codegen `_ex_bcpdeferred` asks the
    # SHIPPED `_fold_const` where the arm IS typed (fold answers -> 1,
    # fold refuses -> the honest 0). types.py answers int (§2.11 table).


@dataclass(frozen=True)
class Case(Node):
    value: int               # compile-time constant (§4)
    stmt: Optional[Node]


@dataclass(frozen=True)
class CaseRange(Node):
    lo: int                  # gnu89 `case lo ... hi:` (§1 row 4b; measured
    hi: int                  # IN in this gcc; reversed range = empty,
    stmt: Optional[Node]     # gcc accepts it silently)


@dataclass(frozen=True)
class Default(Node):
    stmt: Optional[Node]


@dataclass(frozen=True)
class AsmOperand(Node):
    # M3 inline asm (plan-m3-asm v3.1 §3 L0): one operand of an asm
    # statement. name = the [nm] spelling or None; constraint = the raw
    # constraint STRING (parsed by asmstmt, never here); expr = the
    # parenthesized C expression; folded = parse-time constant fold
    # (fold_truthy) or None.
    name: Optional[str]
    constraint: str
    expr: Node
    folded: Optional[int] = None


@dataclass(frozen=True)
class AsmStmt(Node):
    # M3 inline asm statement. volatile = volatile/__volatile__ seen (and
    # anything asm_volatile_goto expanded into); goto_ = the `goto`
    # keyword (asm goto); tmpl = the ONE merged template literal;
    # outs/ins = AsmOperand tuples (numbered outputs-then-inputs, GCC's
    # %N order, §3 L1); clobbers = raw clobber-section STRINGS (§3.2-N
    # normalization happens at codegen, never silently dropped); labels =
    # the labels-section C identifiers (asm goto).
    volatile: bool
    goto_: bool
    tmpl: str
    outs: Tuple[Node, ...]
    ins: Tuple[Node, ...]
    clobbers: Tuple[str, ...]
    labels: Tuple[str, ...]


# --------------------------------------------------------------------------
# Expressions (§4 operators)
# --------------------------------------------------------------------------

@dataclass(frozen=True)
class IntLit(Node):
    value: int
    itype: str = "int"       # §2.1 typed literal kind (lexer suffix/range)


@dataclass(frozen=True)
class CharLit(Node):
    value: int


@dataclass(frozen=True)
class FloatLit(Node):
    # §1 row 14 (M2): IEEE-754 BITS for double/float STORAGE. Any FP
    # arithmetic/cast/conversion is a LOUD sema wall (DEFER).
    bits: int
    fsize: int = 8


@dataclass(frozen=True)
class StrLit(Node):
    value: str               # decoded; bytes are .rodata's concern (§4)


@dataclass(frozen=True)
class WStrLit(Node):
    # M6k K-5 (card 13665 / MC 12404.28): an L-prefixed wide string
    # literal at the kernel -fshort-wchar law (Makefile:506): wchar_t
    # IS 2 bytes, `L"DUMMY"` IS short[6] with the 2-byte LE per-char
    # payload (gcc 11.4 measured, probes p3.c/p4.c: sizeof IS 12, the
    # .rodata bytes ARE 440055004d004d0059000000). The u16/short
    # element array ACCEPTS it (rc0); element sizes other than 2 keep
    # the named §4 LOUD. ONE node for the two spellings' family: the
    # char StrLit law above is UNMOVED.
    value: str


@dataclass(frozen=True)
class Ident(Node):
    name: str


@dataclass(frozen=True)
class Unary(Node):
    op: str                  # - + ! ~ & *
    operand: Node


@dataclass(frozen=True)
class Binary(Node):
    op: str
    left: Node
    right: Node


@dataclass(frozen=True)
class Assign(Node):
    target: Node
    value: Node


@dataclass(frozen=True)
class AssignOp(Node):
    op: str                  # += -= *= /= %= &= |= ^= <<= >>=
    target: Node
    value: Node


@dataclass(frozen=True)
class IncDec(Node):
    op: str                  # ++ | --
    operand: Node
    prefix: bool


@dataclass(frozen=True)
class Cast(Node):
    type: Node
    operand: Node


@dataclass(frozen=True)
class Sizeof(Node):
    typ: Optional[Node]      # exactly one of typ/arg is set (§4 forms)
    arg: Optional[Node]


@dataclass(frozen=True)
class Alignof(Node):
    """M4 W2.5 (MC 12557): the GCC `__alignof__`/`__alignof`/`_Alignof`
    operator — the SAME two forms as Sizeof (§4), folded through the
    EXISTING layout mirror (parser._calign / TypeMap._align), never a
    second layout: a constant wherever sizeof is one."""
    typ: Optional[Node]      # exactly one of typ/arg is set (§4 forms)
    arg: Optional[Node]


@dataclass(frozen=True)
class Overflow(Node):
    """§1 row 16 (M53): `__builtin_{add,sub,mul}_overflow(a, b, &r)` —
    op in {"add","sub","mul"}. The store through PTR is a SIDE EFFECT,
    so the node NEVER folds; codegen answers the gcc-law width matrix
    (test_core_m2_oflo pins every leg). Result type is int (0/1)."""
    op: str
    a: Node
    b: Node
    ptr: Node


@dataclass(frozen=True)
class Cond(Node):
    """§1c AMENDMENT v4.2 (MC 12486): the RUNTIME conditional
    `test ? arm1 : arm2`. gnu=True is the GCC extension `test ?: arm2`
    (arm1 is None; the true-side value is TEST itself — evaluated ONCE;
    gcc 11.4 gnu89 measured SUPPORT, result type = UAC of the operands)."""
    test: Node
    arm1: Optional[Node]
    arm2: Node
    gnu: bool = False


@dataclass(frozen=True)
class Comma(Node):
    """The comma operator. §1c (MC 12486) admitted it ONLY at the
    conditional's MIDDLE operand; M4 W-G COMMIT-1 (MC 12633) ships the
    full C `expression` nonterminal — parenthesized primaries, control
    conditions, for clauses, subscript, statement, return (the
    spinlock.h:117 `(((void)(lock), 0))` cast-left class, 492 streams).
    Value = RIGHT operand, LEFT fully evaluated first (sequenced)."""
    left: Node
    right: Node


@dataclass(frozen=True)
class Call(Node):
    callee: Node
    args: Tuple[Node, ...]


@dataclass(frozen=True)
class Select(Node):
    base: Node
    field: str
    arrow: bool              # True = ->, False = .


@dataclass(frozen=True)
class Index(Node):
    base: Node
    index: Node
