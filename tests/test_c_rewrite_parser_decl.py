r"""M8 T5c (MC 13792 / card 13834) — the C DECLARATION differential.

Port surface: blcc/parser/parser_core.py (5,130 gate-measured LOC) slice
A — specifiers / declarations / declarators + the initializer
normalization the declarator loop rides → c/src/parser.c +
c/src/parser_decl.c; parser.h EXTENDED. The parser_core.py:87-94 hook
inject is now the REAL host (scopes, typedefs, tags, the fn-redecl
ledger, BUILTINS + predefined typedefs __builtin_va_list /
__int128_t / __uint128_t, parse_type, the parse_init/norm_init
compound-literal hosts — the T5b carry-over list).

MECHANISM (stateful): ONE script feeds BOTH faces THROUGH ONE SESSION —
one era Parser and one C BlccParser replay it in order. `D` lines loop
parse_decl to eof (the statement-walker role); `S +`/`S -` push/pop a
scope pair; `E` lines run parse_comma_expression through the REAL hooks.
stdout (preorder rows; decl nodes ride the ast.py FIELD order,
Param/Member/enum-constants the P/M/K pseudo-rows) AND the §8 stderr
bytes must match EXACTLY. The C face folds LITERALS (+ negated
literals — ml10/bf5 pin it) only; every corpus fold control is one, so
era and C agree (expression folds DEFER to T5e). Full CENSUS + DEFERRED
ranges ride .tmp/T5c-evidence.md; function `{` bodies ride T5d.
"""
import os
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)
TEST_MAIN = os.path.join(REPO, "c", "build", "test_main")
from blcc import ast                                               # noqa: E402
from blcc.lexer import DiagError, Lexer, SourceLine, TokenStream   # noqa: E402
from blcc.parser import Parser                                     # noqa: E402


def _build():
    r = subprocess.run(["make", "-C", os.path.join(REPO, "c"), "test_main"],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, "c/ build FAILED:\n" + r.stdout + r.stderr


def _run_c(script):
    inp = "\n".join(script) + "\n"
    r = subprocess.run([TEST_MAIN, "decl"], input=inp.encode(),
                       capture_output=True, timeout=120)
    return r.stdout.decode("utf-8", "replace"), r.stderr.decode("utf-8", "replace")


# The serializer law (row format shared by BOTH faces, verbatim; the
# expression-face branches ride the T5b pinned rows untouched).
def _lit_idx(n):
    return str(_m64(n.value)) if type(n).__name__ == "IntLit" else "!"


def _kids(n):
    # The expression branches are the corpus's reachable set (the full
    # face rides tests/test_c_rewrite_expr_parser.py, unchanged).
    k = type(n).__name__
    if k == "Binary":
        return [n.left, n.right]
    if k == "Comma":
        return [n.left, n.right]
    if k in ("Sizeof", "Alignof"):
        return [n.typ] if n.typ is not None else [n.arg]
    if k == "PtrType" or k == "Qualified":
        return [n.inner]
    if k == "ArrayType":
        return [n.inner] + ([n.size] if n.size is not None else [])
    if k == "FuncType":
        return [n.ret] + [p.type for p in n.params]
    if k == "VarDecl":
        return [n.type] + ([n.init] if n.init is not None else [])
    if k == "TypedefDecl":
        return [n.type]
    if k == "FuncDecl":
        return ([n.ret_type] + [p.type for p in n.params]
                + ([n.body] if n.body is not None else []))
    if k == "StructDecl":
        return [m.type for m in n.members] if n.members is not None else []
    if k in ("EnumDecl", "ZeroFill", "BuiltinType", "StructType", "Ident",
             "IntLit", "CharLit", "StrLit", "WStrLit"):
        return []
    if k == "InitList":
        return list(n.items)
    if k == "Desig":
        return [n.value]
    if k == "CompoundLit":
        return [n.ty, n.init]
    raise AssertionError("unserialized node %s" % k)


def _m64(v):
    v &= (1 << 64) - 1
    return v - (1 << 64) if v >= (1 << 63) else v


def _dump(n, out):
    k = type(n).__name__
    s = "N %s %d %d %d" % (k, n.line, n.col, len(_kids(n)))
    if k == "Binary":
        s += " " + n.op
    elif k == "BuiltinType":
        s += " " + n.name
    elif k == "Qualified":
        s += " " + n.qual
    elif k == "IntLit":
        s += " %d %s" % (_m64(n.value), n.itype)
    elif k in ("StrLit", "WStrLit"):
        s += " " + n.value.encode("latin-1").hex()
    elif k == "StructType":
        s += " %s %d" % (n.tag, int(n.is_union))
    elif k == "ArrayType":
        s += " %d" % int(n.fam)
    elif k == "FuncType":
        s += " %d %d" % (int(n.variadic), int(n.no_proto))
    elif k == "VarDecl":
        s += " %s %d %d" % (n.name, int(n.is_static), int(n.is_extern))
    elif k == "TypedefDecl":
        s += " " + n.name
    elif k == "FuncDecl":
        s += " %s %d %d %s" % (n.name, int(n.is_static), int(n.variadic),
                               n.inline_kind or "-")
    elif k == "StructDecl":
        s += " %s %d %d" % (n.tag, int(n.is_union),
                            int(n.members is not None))
    elif k == "Desig":
        parts = []
        for d in n.desigs:
            if d[0] == "f":
                parts.append("f:" + d[1])
            elif d[0] == "i":
                parts.append("i:" + _lit_idx(d[1]))
            else:
                parts.append("r:%s-%s" % (_lit_idx(d[1]), _lit_idx(d[2])))
        s += " " + "|".join(parts)
    out.append(s)
    if k == "FuncType" or k == "FuncDecl":
        _dump(n.ret if k == "FuncType" else n.ret_type, out)
        for p in n.params:
            out.append("P %s" % (p.name or "-"))
            _dump(p.type, out)
        if k == "FuncDecl" and n.body is not None:
            _dump(n.body, out)
        return
    if k == "StructDecl":
        if n.members is not None:
            for m in n.members:
                out.append("M %s %d" % (m.name or "-",
                                        -1 if m.width is None else m.width))
                _dump(m.type, out)
        return
    if k == "EnumDecl":
        for cname, val in n.constants:
            out.append("K %s %d" % (cname, _m64(val)))
        return
    for kid in _kids(n):
        _dump(kid, out)


def _err(err, exc):
    err.append("!! %s: %s" % (type(exc).__name__, exc))


def _oracle(script):
    """Replay the script through ONE era Parser (the REAL host face — no
    fixture nulls on this face; the parse_stmt_expr hook stays the era
    callable, but no corpus line enters the `({` door)."""
    out, err = [], []
    p = Parser(Lexer([SourceLine("e.c", 1, "int _seed;")]).tokenize())
    depth = 0
    for ln in script:
        if ln.startswith("#") or not ln.strip():
            continue
        kind, rest = ln[0], ln[2:]
        if kind == "S":
            if rest == "+":
                p.scopes.append({})
                p._tag_scopes.append({})
                depth += 1
            else:
                p._tag_scopes.pop()
                p.scopes.pop()
                depth -= 1
            continue
        cid, _, src = rest.partition(" ")
        out.append("%s %s" % (kind, cid))
        toks = Lexer([SourceLine("e.c", 1, src)]).tokenize()
        p.s = TokenStream(toks)
        p.expr.s = p.s
        try:
            if kind == "D":
                # The statement-walker role: a D line may hold several
                # `;`-terminated declarations (the era walk loops until
                # eof; the C face mirrors this loop).
                while p.s.peek().kind != "eof":
                    for node in p.parse_decl(depth == 0):
                        _dump(node, out)
            else:
                node = p.expr.parse_comma_expression()
                t = p.s.peek()
                if t.kind != "eof":
                    raise DiagError("parse", t.file, t.line, t.col,
                                    "expected end of expression", t.text)
                _dump(node, out)
            out.append("RC 0")
        except DiagError as exc:
            _err(err, exc)
            out.append("RC 2")
    return out, err


def _diff(script):
    """Byte-differential: oracle rows == C rows (stdout AND stderr)."""
    _build()
    exp, exp_err = _oracle(script)
    got, got_err = _run_c(script)
    assert got == "\n".join(exp) + "\n", (
        "C decl face diverged:\n--- expected ---\n%s\n--- got ---\n%s"
        % ("\n".join(exp), got))
    assert got_err == "".join(e + "\n" for e in exp_err), (
        "stderr bytes differ:\n--- expected ---\n%s\n--- got ---\n%s"
        % ("".join(e + "\n" for e in exp_err), got_err))
    # Legs assert on the MERGED face (stdout rows + the §8 sentences).
    return "\n".join(exp) + "\n" + "".join(e + "\n" for e in exp_err)


def test_scalar_specifiers():
    out = _diff([
        "D sc01 int x;",
        "D sc02 unsigned long long y;",
        "D sc03 long z, *w;",
        "D sc04 signed char c;",
        "D sc05 unsigned short us;",
        "D sc06 _Bool b;",
        "D sc07 typedef unsigned char U8;",
        "D sc08 unsigned U8 v;",
        "D sc09 long l1 l2;",
        "D sc10 long double ld;",
        "D sc11 int;",
        "D sc12 void va[4];",
        "D sc13 float fv; ",
        "D sc14 unsigned int cq;",
    ])
    assert "unsigned long long" in out
    assert out.count("RC 2") == 4           # sc09..sc12
    assert "expected ';', found 'l2'" in out
    assert "array of 'voids'" in out


def test_qualifiers_storage():
    out = _diff([
        "D q01 const int kq;",
        "D q02 int const *volatile *pv;",
        "D q03 const volatile int cv;",
        "D q04 static int s1;",
        "D q05 static int s1;",
        "D q06 static int sm; extern int sm;",
        "D q07 static static int dup;",
        "D q08 volatile const int cv2;",
        "D q09 unsigned x __attribute__((aligned(8)));",
        "D q10 unsigned x2 __attribute__((aligned(3)));",
        "D q11 int xs __attribute__((section(\"s\")));",
        "D q12 int xs2 __attribute__((alias(\"xs\")));",
        "D q13 extern int xa __attribute__((alias(\"xs\")));",
        "D q14 int xv __attribute__((aligned(2), unused, weak));",
    ])
    assert "N Qualified 1" in out
    assert out.count("RC 2") == 3           # q07 dup word, q10 pow2, q12 alias
    assert "duplicate 'static' declaration specifier" in out
    assert "definition and an 'alias'" in out


def test_attr_decl_static_assert():
    out = _diff([
        "D sa1 _Static_assert(1, \"ok\");",
        "D sa2 _Static_assert(0, \"boom\");",
        "D sa3 _Static_assert(b, \"x\");",
        "D sa4 _Static_assert(1);",
        "D sa5 __attribute__((unused));",
        "D sa6 __attribute__((fallthrough));",
        "S +",
        "D sa7 __attribute__((fallthrough));",
        "D sa8 int af;",
        "D sa9 __attribute__((fallthrough));",
        "S -",
        "D sa10 __attribute__((mode(SI)));",
    ])
    assert out.count('static assertion failed: "boom"') == 1
    assert out.count("static assertion is not constant") == 1
    assert out.count("RC 2") == 4           # sa2 sa3 + the gate pair sa7 sa9
    assert out.count("invalid use of attribute 'fallthrough'") == 2


def test_struct_decls():
    out = _diff([
        "D st01 struct P { int x; int y; };",
        "D st02 struct P p;",
        "D st03 union U { char b; long l; };",
        "D st04 struct Nest { struct P p; int t; };",
        "D st05 struct An { struct { int a; int b; }; long z; };",
        "D st06 struct Dup { int f; int f; };",
        "D st07 struct Empty { };",
        "D st08 struct Unclosed { int a;",
        "D st09 struct Re { int a; }; struct Re { int b; };",
        "D st10 struct PtrM { struct P *p; int (*fn)(int, char); };",
        "D st11 struct CA { int a, b, *c[2]; };",
        "D st12 struct S { int n; } sinst;",
        "S +",
        "D st13 struct An2 { struct { int a; } ; int z; };",
        "D st14 struct An3 { struct { int a; }; int a; };",
        "S -",
    ])
    assert out.count("N StructDecl") >= 8
    assert "struct/union 'Re' is already defined" in out
    assert out.count("RC 2") == 4           # st06, st08 (eof), st09, st14
    assert out.count("duplicate member") == 2


def test_bitfields_fam():
    out = _diff([
        "D bf1 struct BF { unsigned a : 3; unsigned : 2; signed b : 4; };",
        "D bf2 struct BZ { int : 0; char z; };",
        "D bf3 struct BN { int x : 0; };",
        "D bf4 struct BX { char x : 9; };",
        "D bf5 struct Neg { int x : -1; };",
        "D bf6 struct FAM { int n; char v[]; };",
        "D bf7 struct FAMB { char v[]; int n; };",
        "D bf8 union F { char v[]; };",
        "D bf9 struct PA { char c; int n __attribute__((aligned(8))); };",
    ])
    assert "M a 3" in out and "M - 2" in out
    assert "M n -1" in out
    assert out.count("RC 2") == 5           # bf3 bf4 bf5 bf7 bf8
    assert "'v' is not at the end" in out
    assert "flexible array member in a union" in out
    assert "negative width '-1' for bit-field" in out


def test_enum_decls():
    out = _diff([
        "D en01 enum E1 { A, B, C };",
        "D en02 enum E1 e1;",
        "D en03 enum E2 { X = 5, Y, Z = 1 };",
        "D en04 enum E3 { Q = -3 };",
        "D en05 enum E4 { R = big };",
        "D en06 enum Only;",
        "D en07 enum Pack { P1, P2 } __attribute__((packed));",
        "D en08 enum Pack pp;",
        "D en09 enum E5 { A1, };",
        "D en10 enum E6 { D1 = 1 D2 };",
    ])
    assert "K A 0" in out and "K Y 6" in out
    assert "K Q -3" in out
    assert out.count("RC 2") == 2           # R = big; D1 D2 punct
    assert "K P1 0" in out
    assert "'enum' initializer must be an integer constant" in out


def test_declarators_arrays():
    out = _diff([
        "D dc01 int *p1;",
        "D dc02 int (*fp1)(void);",
        "D dc03 int *fnp(int a, char b);",
        "D dc04 int a2[] = {1, 2, 3};",
        "D dc05 int a3[2][3];",
        "D dc06 int bad[2] = {1, 2, 3};",
        "D dc07 char s1[] = \"hi\";",
        "D dc08 char s2[3] = \"hi\";",
        "D dc09 char s3[2] = \"hi\";",
        "D dc10 const char *msg = \"abc\";",
        "D dc11 int vt[];",
        "D dc12 extern int exv[];",
        "D dc13 int (*volatile fp3)(void);",
        "D dc14 int fnptrret_bad(void) (void);",
        "D dc15 int arr_of_fn_bad(void); int af(void); int aof[1];",
    ])
    assert "N FuncType" in out and "N ArrayType" in out
    assert out.count("RC 2") == 1           # only dc14 (the era NEVER
    #   checks positional-array/declared-string OVERFLOWS at parse —
    #   the walk stopper is the data layer, the census DEFERRED row)
    assert "'function' returning a 'function' is a gcc ERROR" in out
    assert "N IntLit 1 8 0 3 int" in out    # s1[] = "hi" → size 3


def test_params_law():
    out = _diff([
        "D pm01 int f2(int a, ...);",
        "D pm02 int f3();",
        "D pm03 int f4(int);",
        "D pm04 int f5(void);",
        "D pm05 int f6(register int a);",
        "D pm06 int f7(int a, );",
        "D pm07 int f8(int a; );",
        "D pm08 int fa(int p[], char *q[2]);",
        "D pm09 void fb(void (*)(void));",
        "D pm10 int fc(int a __attribute__((aligned(8))));",
    ])
    assert "N FuncType 1" in out
    assert out.count("RC 2") == 3   # pm06 (abstract at ')'), pm07, pm10
    assert "P -" in out                     # unnamed param
    assert "alignment may not be specified for 'a'" in out


def test_typedef_laws():
    out = _diff([
        "D td01 typedef unsigned char u8;",
        "D td02 u8 v1;",
        "D td03 u8 *v2;",
        "D td04 typedef int arr_t[8];",
        "D td05 arr_t at;",
        "D td06 typedef int ff(void);",
        "D td07 ff *fg;",
        "D td08 typedef ff *fh(void);",
        "D td09 typedef struct Node { int v; } Node;",
        "D td10 Node n1;",
        "D td11 typedef __int128_t i128;",
        "D td12 i128 iv;",
        "D td13 typedef int __int128_t;",
        "D td14 __int128_t kw;",
        "D td15 __builtin_va_list vl;",
    ])
    assert "N TypedefDecl" in out
    assert out.count("RC 2") == 0
    #   td08 `typedef ff *fh(void);` is RC0: inside-out composition
    #   folds ptr FIRST (fh is a fn returning a fn-POINTER — legal).
    assert "N TypedefDecl 1" in out
    assert "__int128" in out                # td11/td12 the predefined name


def test_redecl_laws():
    out = _diff([
        "D rd01 void fv1(int a);",
        "D rd02 void fv1(int b);",
        "D rd03 void fv1(void);",
        "D rd04 static void fv1(void);",
        "D rd05 static int sf1(void);",
        "D rd06 static int sf1(void);",
        "D rd07 char *strchr(const char *s, long c);",
        "D rd08 unsigned int strlen;",
        "D rd09 typedef int strlen2;",
        "D rd10 int ff1;",
        "D rd11 long ff1;",
    ])
    #   rd07 rides the fn branch (define is guarded for typedef/var
    #   spellings ONLY — M6j): RC0. rd08 var spelling: RC0.
    assert out.count("RC 2") == 2           # rd03, rd04
    assert "conflicting types for 'fv1'" in out
    assert "static declaration of 'fv1' follows non-static" in out


def test_init_scalar_array():
    out = _diff([
        "D is01 int q1 = 5;",
        "D is02 int ia1[5] = { [2] = 7, [0] = 1 };",
        "D is03 int ia2[4] = { [1 ... 2] = 9 };",
        "D is04 int ia3[] = { [3] = 1 };",
        "D is05 int ia4[2] = { [0 ... 5] = 1 };",
        "D is06 int id1[3] = { 1, [1] = 2, 3 };",
        "D is07 int empty1 = {};",
        "D is08 int arr_empty[] = {};",
        "D is09 int m1[2][2] = { {1}, {2} };",
        "D is10 static const char tbl[] = { 1, 2 };",
    ])
    assert "N ZeroFill" in out
    assert out.count("RC 2") == 1           # only ia4 (era sizes []
    #   from an EMPTY brace list as 0 — RC0, quirk pinned row is08)
    assert "too many initializers for 2 elements" in out
    assert "N StrLit" not in out


def test_init_designated():
    out = _diff([
        "D id01 struct P { int x; int y; };",
        "D id02 struct P pa = { .y = 5 };",
        "D id03 struct P pb = { 1, .x = 9 };",
        "D id04 struct P pc = { [0] = 1 };",
        "D id05 struct N2 { struct P p; int t; };",
        "D id06 struct N2 nd1 = { .p.y = 4 };",
        "D id07 struct P pdup = { .x = 1, .x = 2 };",
        "D id08 struct P pex = { 1, 2, 3 };",
        "D id09 struct N2 nd2 = { .t = 1, .p = { 7, 8 } };",
        "D id10 struct FAM { int n; char v[]; };",
        "D id11 struct FAM fmv = { .v = { 1 } };",
        "D id12 struct N2 nd3 = {};",
    ])
    assert "N Desig" in out
    assert out.count("RC 2") == 1           # id04 ONLY (id08 excess is
    #   an era RC0: positional runs reach the data layer unchecked)
    assert "'[index]' designator in a struct/union initializer" in out


def test_init_char_rows():
    out = _diff([
        "D cr01 struct W { char a[4]; char b[4]; };",
        "D cr02 struct W w1 = { .a = \"abc\", \"def\" };",
        "D cr03 char crows[4][3] = { \"ab\", [1] = \"cd\" };",
        "D cr04 char cbad[2][2] = { [1] = \"abc\" };",
        "D cr05 struct W w2 = { \"xyz\", \"w\" };",
        "D cr06 const unsigned short ws[] = L\"ab\";",
    ])
    assert out.count("RC 2") == 0           # cbad: declared sizes are
    #   NOT length-checked at parse (era truth; the data layer owns it)
    assert "N StrLit" in out
    assert "N WStrLit 1" in out             # cr06 the wide arm


def test_compound_literals():
    out = _diff([
        "D cl01 struct P { int x; int y; };",
        "D cl02 typedef unsigned char u8;",
        "E cl03 (struct P){1, 2}",
        "E cl04 (int){7}",
        "E cl05 sizeof((int){7})",
        "E cl06 (struct P){.y = 3}",
        "E cl07 (u8){3}",
        "E cl08 1 + (int){2}",
        "E cl09 (struct P){1, 2}, (int){5}",
        "E cl10 (struct P){1}",
    ])
    assert "N CompoundLit" in out
    assert out.count("RC 0") == 10          # 2 decls + 8 E-cases green


def test_malformed_loud():
    out = _diff([
        "D ml01 int",
        "D ml02 int = 5;",
        "D ml03 int x",
        "D ml04 struct X5 { int };",
        "D ml05 enum E9 { = 5 };",
        "D ml06 typedef;",
        "D ml07 static;",
        "D ml08 int )x;",
        "D ml09 unsigned unsigned int uu;",
        "D ml10 int neg __attribute__((aligned(-2)));",
        "D ml11 struct;",
    ])
    assert out.count("RC 2") == 11          # ml09: unsigned×2 is LOUD
    assert "expected ';', found '<eof>'" in out
    assert "expected a type, found ';'" in out
    assert "needs a positive power-of-two constant" in out


FILES = ["c/src/parser.c", "c/src/parser_decl.c", "c/include/blcc/parser.h",
         "c/include/blcc/parser_int.h",
         "c/src/parser_msg.c", "c/src/parser_tag.c", "c/src/parser_fn.c",
         "c/src/parser_layout.c",
         "c/src/parser_decl_tok.c", "c/src/parser_decl_spec.c",
         "c/src/parser_decl_attr.c", "c/src/parser_decl_cast.c",
         "c/src/parser_decl_type.c", "c/src/parser_decl_tag.c",
         "c/src/parser_decl_member.c", "c/src/parser_decl_declarator.c",
         "c/src/parser_decl_param.c", "c/src/parser_decl_init.c",
         "c/src/parser_decl_slots.c", "c/src/parser_decl_norm.c",
         "c/src/parser_decl_complete.c", "c/src/parser_decl_typedef.c",
         "c/src/parser_decl_wire.c"]
# HY3 (card 13843): the T1 harness seam named here is the mode-face
# family now (the split of c/src/test_main.c; DESIGN §3 C-SKELETON row).
_HARNESS = ["c/include/blcc/harness_int.h", "c/src/test_main.c",
            "c/src/test_foundation.c", "c/src/test_lexer.c",
            "c/src/test_pp.c", "c/src/test_types.c", "c/src/test_ser.c",
            "c/src/test_expr.c", "c/src/test_decl.c", "c/src/test_stmt.c",
            "c/src/test_fold.c"]
GREP_SET = FILES + _HARNESS


def test_files_exist():
    for rel in FILES:
        assert os.path.isfile(os.path.join(REPO, rel)), "%s missing" % rel


def test_c_subset_no_libc_greps():
    banned = ("#include <stdlib", "#include <stdio", "#include <string",
              "#include <stdint", "#include <ctype", "malloc", "free(",
              "unsigned char *", "unsigned int", "unsigned long",
              "_Bool", "for (int ", "static inline")
    for rel in FILES:
        text = open(os.path.join(REPO, rel), encoding="utf-8").read()
        for b in banned:
            assert b not in text, "%s uses %r" % (rel, b)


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
    # the default face must stay green with the T5c wiring in.
    _build()
    r = subprocess.run([TEST_MAIN], capture_output=True, timeout=120)
    out = r.stdout.decode("utf-8", "replace")
    assert r.returncode == 0, "C harness FAILED:\n" + out
    assert "TEST_MAIN-OK\n" in out, "harness OK marker missing:\n" + out
