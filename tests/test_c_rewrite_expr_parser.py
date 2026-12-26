r"""M8 T5b (MC 13792 / card 13832) — the C EXPRESSION PARSER differential.

Port surface: blcc/expr_parser.py (934 gate-measured LOC) →
c/include/blcc/parser.h + c/src/expr_parser.c; the harness face is
test_main.c's `expr` mode (fixture hooks stand in for the parser_core
HOST knowledge that lands at T5c — the same seam T5a pinned for types).

MECHANISM: ONE script feeds BOTH faces — the era oracle (blcc.parser.
Parser over a fresh one-line SourceLine per `E` case, file "e.c", the
T3 lexer face) and the C face (`c/build/test_main expr`). The python
side serializes the oracle tree (kind, line, col, kid-count, per-kind
payload = the ast.py FIELD order); the C side serializes the C tree
under the same law. stdout AND the §8 stderr bytes must match exactly —
positions, child order, folds, and every LOUD sentence, byte for byte.

CENSUS — expr_parser.py ranges this corpus drives:
  19-43     PREC + COMPOUND_ASSIGN tables (full chain, left-assoc, every op)
  108-171   _callable_view/_callable_ty/_twin_measured (the §8 law, twin arms)
  175-267   entry law/cond/comma/binary (?: entry, gnu ?:, W-G promotion,
            right-assoc =)
  271-362   unary/casts/sizeof/alignof (cast forms, sizeof arms incl. the
            W-G `(a,b)` arm, all three alignof words)
  366-506   postfix + builtin intercepts (va_arg incl. the registered-
            typedef arm, types_compatible_p, bcp incl. DEFER, the offsetof
            DOOR, extract_return_addr, object_size walls, overflow trio,
            expect fold, choose fold + both windows)
  508-623   call law both classes + [ . -> ++ -- (Index comma arm, Select
            arrow, lvalue walls)
  628-653   call args (variadic wall)
  656-701   primary (literals, Ident, _Generic, &&-label, `(`, the `({`
            DOOR, invalid primaries)
  703-727   _parse_type_args (§2.12 TYPE wall)
  730-771   _fold_offsetof first-arg TYPE wall (the fold = DEFERRED below)
  773-803   _fold_gnu_builtin + the save/restore windows (M4 W-AK)
  805-851   _parse_generic (assocs, default, multi-default, non-type key)
  853-882   _check_lvalue plain wall (assignment/++/-- LOUDs)
  932-934   _struct_type (struct comparison/assignment walls)
  blcc/types/what.py  the found= face behind every diagnostic

DEFERRED (fixture hook faces; the corpus EXCLUDES fold arms, INCLUDES the
doors where the era itself answers through the same wall):
  ({...}) stmt-expr + _se_transparent/_se_lvalue_law (T5d — parse_stmt
  hook absent, `({` answers "expected an expression" at the door, the
  era bare-unit face); compound literals `(T){...}` incl. the sizeof arm
  (T5c parse_init); __builtin_offsetof FOLD arm + object_size VALID-arg
  FOLD arm (T5e tables — the walls around them are covered); FloatLit
  bits storage (§4.2 C Tok.imm law — corpus FP-free); the merged-string
  backslash corner (T3-disclosed); the host arms of expr_type/
  is_typename/callable_known (BUILTINS table, predefined __int128_t etc.)
  are fixture-mirrored only for what the corpus registers — that host
  face pins at T5c. fold_truthy: the fixture folds LITERALS only (era
  fold family = T5e); every fold control in the corpus is a literal.
Hygiene: c/src/expr_parser.c carries its reason line naming the
post-T5 split wave (the law header); test_main.c stays the pinned seam
(split scheduled with the same wave — adding checks is the allowed face).
"""
import os
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)
from blcc import ast                                                 # noqa: E402
from blcc.lexer import DiagError, Lexer, SourceLine                  # noqa: E402
from blcc.parser import Parser                                       # noqa: E402

C_DIR = os.path.join(REPO, "c")
TEST_MAIN = os.path.join(C_DIR, "build", "test_main")

# The §3 row's T5b file set + the wiring the lead's brief allows.
NAMED = [
    "c/include/blcc/parser.h", "c/src/expr_parser.c",
    "c/include/blcc/parser_int.h",
    "c/src/expr_what.c", "c/src/expr_lvalue.c", "c/src/expr_callable.c",
    "c/src/expr_unary.c", "c/src/expr_postfix.c", "c/src/expr_builtin.c",
    "c/src/expr_generic.c", "c/src/expr_ts.c", "c/src/expr_arith_light.c",
    "c/src/expr_type_light.c",
    "tests/test_c_rewrite_expr_parser.py", "c/Makefile",
    # HY3 (card 13843): the T1 harness seam is the mode-face family now.
    "c/include/blcc/harness_int.h", "c/src/test_main.c",
    "c/src/test_foundation.c", "c/src/test_lexer.c", "c/src/test_pp.c",
    "c/src/test_types.c", "c/src/test_ser.c", "c/src/test_expr.c",
    "c/src/test_decl.c", "c/src/test_stmt.c", "c/src/test_fold.c",
]
GREP_SET = ["c/include/blcc/parser.h", "c/src/expr_parser.c",
            "c/src/expr_what.c", "c/src/expr_lvalue.c", "c/src/expr_callable.c",
            "c/src/expr_unary.c", "c/src/expr_postfix.c", "c/src/expr_builtin.c",
            "c/src/expr_generic.c", "c/src/expr_ts.c", "c/src/expr_arith_light.c",
            "c/src/expr_type_light.c"]

# Registry rows (shared script lines; the python side replays them into
# Parser scopes exactly as the C fixture registers them).
REG = [
    "T myint_t b int",
    "T myuint_t b unsigned+int",
    "T sptr_t p s S",
    "V q b int",
    "V r b unsigned+int",
    "V a s S",
    "V b s S",
    "V p p b void",
    "V pc q const p b char",
    "F f",
]


def _build():
    r = subprocess.run(["make", "-C", C_DIR], capture_output=True,
                       text=True, timeout=300)
    assert r.returncode == 0, "c/Makefile build FAILED:\n" + r.stdout + r.stderr


def _mk_ty(a, i):
    """The tyexpr prefix grammar, shared with the C fx_ty_build face.
    Registered nodes carry the pinned synthetic position 0:0 both sides."""
    if a[i] == "b":
        return ast.BuiltinType("<fx>", 0, 0, a[i + 1].replace("+", " ")), i + 2
    if a[i] in ("s", "u"):
        return ast.StructType("<fx>", 0, 0, a[i + 1], a[i] == "u"), i + 2
    if a[i] == "p":
        inner, j = _mk_ty(a, i + 1)
        return ast.PtrType("<fx>", 0, 0, inner), j
    if a[i] == "q":
        inner, j = _mk_ty(a, i + 2)
        return ast.Qualified("<fx>", 0, 0, a[i + 1], inner), j
    raise AssertionError("bad tyexpr %r" % (a[i:],))


def _registry(script):
    tys, vars_, fns = [], [], []
    for ln in script:
        if ln.startswith("#") or not ln.strip():
            continue
        a = ln.split(" ")
        if a[0] == "E":
            continue
        if a[0] in ("T", "V"):
            ty, _ = _mk_ty(a, 2)
            (tys if a[0] == "T" else vars_).append((a[1], ty))
        elif a[0] == "F":
            fns.append(a[1])
    return tys, vars_, fns


def _kids(n):
    k = type(n).__name__
    if k in ("Unary", "IncDec", "Select", "BcpDeferred"):
        return [n.operand if k != "Select" else n.base] if k != "BcpDeferred" \
            else [n.arg]
    if k == "Binary":
        return [n.left, n.right]
    if k in ("Assign", "AssignOp"):
        return [n.target, n.value]
    if k == "Cast":
        return [n.type, n.operand]
    if k in ("Sizeof", "Alignof"):
        return [n.typ] if n.typ is not None else [n.arg]
    if k == "Overflow":
        return [n.a, n.b, n.ptr]
    if k == "Cond":
        return [n.test] + ([n.arm1] if n.arm1 is not None else []) + [n.arm2]
    if k == "Comma":
        return [n.left, n.right]
    if k == "Call":
        return [n.callee] + list(n.args)
    if k == "Index":
        return [n.base, n.index]
    if k == "Generic":
        out = [n.control]
        for ty, ex in n.assocs:
            out += [ty, ex]
        if n.default is not None:
            out.append(n.default)
        return out
    if k == "PtrType":
        return [n.inner]
    if k == "Qualified":
        return [n.inner]
    if k in ("BuiltinType", "StructType", "Ident", "LabelAddr", "IntLit",
             "CharLit", "StrLit", "WStrLit"):
        return []
    raise AssertionError("unserialized node %s" % k)


def _m64(v):
    v &= (1 << 64) - 1
    return v - (1 << 64) if v >= (1 << 63) else v


def _dump(n, out):
    k = type(n).__name__
    s = "N %s %d %d %d" % (k, n.line, n.col, len(_kids(n)))
    if k in ("Unary", "Binary", "AssignOp", "Overflow"):
        s += " " + n.op
    elif k == "IncDec":
        s += " %s %d" % (n.op, int(n.prefix))
    elif k in ("Ident", "LabelAddr", "BuiltinType"):
        s += " " + n.name
    elif k == "Qualified":
        s += " " + n.qual
    elif k == "Select":
        s += " %d %s" % (int(n.arrow), n.field)
    elif k == "IntLit":
        s += " %d %s" % (_m64(n.value), n.itype)
    elif k == "CharLit":
        s += " %d" % n.value
    elif k in ("StrLit", "WStrLit"):
        s += " " + n.value.encode("latin-1").hex()
    elif k == "Cond":
        s += " %d" % int(n.gnu)
    elif k == "StructType":
        s += " %s %d" % (n.tag, int(n.is_union))
    out.append(s)
    for kid in _kids(n):
        _dump(kid, out)


def _oracle(script):
    """Replay the script through the era Parser face (fixture hooks =
    the parser's OWN host methods; registration mirrors the C fixture)."""
    tys, vars_, fns = _registry(script)
    out, err = [], []
    for ln in script:
        if ln.startswith("#") or not ln.strip() or not ln.startswith("E"):
            continue
        parts = ln[2:].split(" ", 1)
        eid = parts[0]
        src = parts[1] if len(parts) > 1 else ""
        out.append("E %s" % eid)
        try:
            p = Parser(Lexer([SourceLine("e.c", 1, src)]).tokenize())
            for name, ty in tys:
                p.scopes[0][name] = ("typedef", ty)
            for name, ty in vars_:
                p.scopes[0][name] = ("var", ty)
            for name in fns:
                p.scopes[0][name] = ("fn", ast.BuiltinType("<fx>", 0, 0,
                                                           "int"))
            # Fixture face (the T5c host knowledge is ABSENT, exactly as
            # in the C fixture): no statement hook (the `({` door answers
            # "expected an expression" both sides), no init hook (no
            # compound literals until T5c).
            p.expr.parse_stmt_expr = None
            p.expr.parse_init = None
            p.expr.norm_init = None
            node = p.expr.parse_comma_expression()
            t = p.s.peek()
            if t.kind != "eof":
                raise DiagError("parse", t.file, t.line, t.col,
                                "expected end of expression", t.text)
        except DiagError as ex:
            err.append(str(ex))
            out.append("RC 2")
            continue
        _dump(node, out)
        out.append("RC 0")
    return ("\n".join(out) + "\n").encode(), \
        ("\n".join(err) + "\n").encode() if err else b""


def _diff(script):
    """The gate: run BOTH faces on the SAME script bytes, compare bytes."""
    _build()
    want_out, want_err = _oracle(script)
    r = subprocess.run([TEST_MAIN, "expr"],
                       input=("\n".join(script) + "\n").encode(),
                       capture_output=True, timeout=120)
    got_out, got_err = r.stdout, r.stderr
    if got_out != want_out or got_err != want_err:
        import difflib
        d = "\n".join(difflib.unified_diff(
            want_out.decode().splitlines(), got_out.decode().splitlines(),
            "oracle", "C", lineterm=""))
        e = "\n".join(difflib.unified_diff(
            want_err.decode().splitlines(), got_err.decode().splitlines(),
            "oracle-err", "C-err", lineterm=""))
        raise AssertionError("expr differential RED:\n%s\n%s" % (d, e))


def _cases(*sources):
    return REG + ["E c%d %s" % (i + 1, s) for i, s in enumerate(sources)]


# ---- the legs -------------------------------------------------------------

def test_files_exist():
    for rel in NAMED:
        assert os.path.isfile(os.path.join(REPO, rel)), rel


def test_precedence_tables():
    _diff(_cases(
        "1+2*3-4/5%6<<7&8|9^10==11!=12<13>14<=15>=16&&17||18",
        "1-2-3", "100/5/2", "1<<2<<3", "1+2+3+4", "a=1?2:3"))


def test_entry_law_assign_cond():
    _diff(_cases(
        "q=1", "q=q=2", "q+=1", "q-=1", "q*=1", "q/=1", "q%=1", "q&=1",
        "q|=1", "q^=1", "q<<=1", "a=b", "a+=b", "a==b", "a!=b", "1 = 2",
        "q = a ? b : c", "a ? b : c"))


def test_cond_arms():
    _diff(_cases(
        "a?b:c", "q ? : r", "q ? r = 3 : r", "a ? b : c = d",
        "q ? r ? 1 : 2 : 3", "q = 1 ? 2 : 3", "(q ? r : q)(1)"))


def test_comma_wg():
    _diff(_cases(
        "q, r", "(q, r)", "q = (1, 2)", "sizeof (q, r)", "a[0, 1]",
        "(a, b, q)"))


def test_unary_casts_sizeof_alignof():
    _diff(_cases(
        "(int)q", "(unsigned int)r", "(char *)p", "(void *)0",
        "(struct S *)p", "(const char *)p", "(myint_t)q", "(int)(long)q",
        "sizeof int", "sizeof(long)", "sizeof q", "sizeof *p",
        "sizeof q + 1", "sizeof(a, b)", "__alignof__ q", "_Alignof(long)",
        "__alignof q", "sizeof(struct S)", "(int)1L", "- -1", "!~q",
        "*&q", "&q", "1++", "--1", "++q", "q++"))


def test_call_law():
    _diff(_cases(
        "f(1, 2)", "f()", "g(1)", "q(1)", "1(2)", "(int)q(1)", "p(1)",
        "f(1, ...)", "f(a, b, q)(2)"))


def test_builtins():
    _diff(_cases(
        "__builtin_expect(q, 1)", "__builtin_expect(q, 1, 2)",
        "__builtin_expect(q)", "__builtin_choose_expr(1, q, g())",
        "__builtin_choose_expr(0, g(), q)", "__builtin_choose_expr(q, 1, 2)",
        "__builtin_choose_expr(1, 1)", "__builtin_constant_p(1)",
        "__builtin_constant_p(q)", '__builtin_constant_p("s")',
        "__builtin_constant_p(__builtin_choose_expr(1, q, 0))",
        "__builtin_constant_p(__builtin_choose_expr(1, g(), 0))",
        "__builtin_constant_p(1, 2)",
        "__builtin_types_compatible_p(int, long)",
        "__builtin_types_compatible_p(int, q)",
        "__builtin_types_compatible_p(myint_t, unsigned int)",
        "__builtin_va_arg(ap, int)", "__builtin_va_arg(ap, myint_t)",
        "__builtin_va_arg(ap, q)", "__builtin_va_arg(ap)",
        "__builtin_offsetof(x, y)", "__builtin_object_size(p)",
        "__builtin_object_size(p, q)", "__builtin_object_size(p, 9)",
        "__builtin_add_overflow(q, 1, p)", "__builtin_add_overflow(q, 1)",
        "__builtin_mul_overflow(q, r, p)", "__builtin_extract_return_addr(p)"))


def test_generic():
    _diff(_cases(
        "_Generic(q, int: 1, default: 2)", "_Generic(q, myint_t: 1)",
        "_Generic((q, r), int: 5, default: 0)",
        "_Generic(q, default: g(), int: 1)",
        "_Generic(q, default: 1, default: 2)", "_Generic(q, foo: 1)",
        "_Generic(q, const int: 1, struct S: 2)", "_Generic(q, default: 1)"))


def test_primary_doors():
    _diff(_cases(
        "&&done", "1 + &&lbl", "({ 1 })", "1 +", "((q)", "a . 1", "1 2",
        "int x", "; 1", "'c' + 1", '"hi" [0]', '"a\\nb"',
        "0xffffffffffffffffULL", "1UL", "q->f", "q.f"))


def test_c_subset_no_libc_greps():
    banned = ("#include <", "malloc", "calloc", "realloc", "free(",
              "float ", "double ", "memcmp", "memcpy(", "__int128 ")
    for rel in GREP_SET:
        path = os.path.join(REPO, rel)
        if not os.path.isfile(path):
            continue  # the existence test reports the miss; no double-fail
        text = open(path, encoding="utf-8").read()
        for bad in banned:
            assert bad not in text, "%s uses out-of-subset %r" % (rel, bad)


def test_c_file_hygiene_400_cap():
    for rel in GREP_SET:
        path = os.path.join(REPO, rel)
        if not os.path.isfile(path):
            continue
        lines = open(path, encoding="utf-8").read().splitlines()
        if len(lines) <= 400:
            continue
        head = "\n".join(lines[:5])
        assert "reason" in head, (
            "%s is %d lines with no header reason line (hygiene law)"
            % (rel, len(lines)))


def test_inprocess_harness_green():
    # c/build/test_main's exit code IS its verdict (T1 harness law);
    # the default face must stay green with the T5b wiring in.
    _build()
    r = subprocess.run([TEST_MAIN], capture_output=True, timeout=120)
    out = r.stdout.decode("utf-8", "replace")
    assert r.returncode == 0, "C harness FAILED:\n" + out
    assert "TEST_MAIN-OK\n" in out, "harness OK marker missing:\n" + out
