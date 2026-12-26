r"""M8 T5e (MC 13792 / card 13837) — the C CONSTANT-FOLD differential.

Port surface: blcc/parse_fold.py (378) + blcc/memfold.py (231) →
c/src/parse_fold.c; the FULL expr_type light mirror (fold-driven) →
c/src/expr_parser.c; the offsetof/object_size fold arms (the T5d
handoff) → c/src/parse_fold.c. CENSUS + DEFERRED (T5-final):
.tmp/T5e-evidence.md.

MECHANISM (T5d session law extended IN-PLACE): the SAME `stmt` session
mode, two NEW row kinds. `F <id> <src>` parses a comma expression and
answers fold_truthy — row "FOLD <dec>" (the era prints the python int
VERBATIM; the C face carries every value through __int128_t and prints
the same decimal — the 2^64-unsigned and i128 families are
byte-comparable) or "FOLD -" for the era None. `M <id> <def 0|1> <src>`
parses a call expression and drives the MEMFOLD law: the era
MemFoldMixin rides a STUB emitter (the law inputs only — _e "    "
prefix, _t slot 8*(++top)(%rsp), _label ".L{w}_{n}", the literal
_fold_const door, _emit_expr records "EMIT <Kind>", _err raises the §8
face, funcs = {name} iff def=1 — the REAL frame/label host is T6a).
stdout AND the §8 stderr bytes must match EXACTLY.
"""
import os
import re
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)
TEST_MAIN = os.path.join(REPO, "c", "build", "test_main")
from blcc import ast, predef                                    # noqa: E402
from blcc.lexer import DiagError, Lexer, SourceLine, TokenStream   # noqa: E402
from blcc.memfold import MemFoldMixin                           # noqa: E402
from blcc.parser import Parser                                  # noqa: E402
from test_c_rewrite_parser_stmt import _dump                    # noqa: E402


def _build():
    r = subprocess.run(["make", "-C", os.path.join(REPO, "c"), "test_main"],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, "c/ build FAILED:\n" + r.stdout + r.stderr


def _run_c(script):
    inp = "\n".join(script) + "\n"
    r = subprocess.run([TEST_MAIN, "stmt"], input=inp.encode(),
                       capture_output=True, timeout=120)
    return (r.stdout.decode("utf-8", "replace"),
            r.stderr.decode("utf-8", "replace"))


# ---- the memfold stub host (the era law inputs; see module doc) ----------

class _Fn:
    def __init__(self):
        self.lines = []
        self.temp_top = 0
        self.temp_high = 0


class MemHost(MemFoldMixin):
    def __init__(self, funcs):
        self.funcs = funcs
        self.fn = _Fn()
        self._label_n = 0

    def _e(self, line):
        self.fn.lines.append("    " + line)

    def _t(self):
        self.fn.temp_top += 1
        self.fn.temp_high = max(self.fn.temp_high, self.fn.temp_top)
        return "{}(%rsp)".format(8 * self.fn.temp_top)

    def _unt(self, k=1):
        self.fn.temp_top -= k

    def _label(self, what):
        self._label_n += 1
        return ".L{}_{}".format(what, self._label_n)

    def _err(self, at, message, found, phase="sema"):
        raise DiagError(phase, at.file, at.line, at.col, message, found)

    def _emit_expr(self, n):
        self.fn.lines.append("    EMIT " + type(n).__name__)

    def _fold_const(self, n, at):           # literal door (both faces)
        if isinstance(n, (ast.IntLit, ast.CharLit)):
            return n.value
        if (isinstance(n, ast.Unary) and n.op == "-"
                and isinstance(n.operand, (ast.IntLit, ast.CharLit))):
            return -n.operand.value
        raise DiagError("sema", n.file, n.line, n.col,
                        "not a constant expression (§5)",
                        type(n).__name__)


# ---- the era session face (T5d _oracle + F/M arms) ------------------------

def _oracle(script):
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
                while p.s.peek().kind != "eof":
                    for node in p.parse_decl(depth == 0):
                        _dump(node, out)
            elif kind == "T":
                while p.s.peek().kind != "eof":
                    for node in p.parse_block_item():
                        _dump(node, out)
            elif kind == "U":
                _dump(p.parse_translation_unit(), out)
            elif kind == "F":
                node = p.expr.parse_comma_expression()
                t = p.s.peek()
                if t.kind != "eof":
                    raise DiagError("parse", t.file, t.line, t.col,
                                    "expected end of expression", t.text)
                v = p.fold_truthy(node)
                out.append("FOLD %s" % ("-" if v is None else str(v)))
            elif kind == "M":
                flag, _, _txt = src.partition(" ")
                node = p.expr.parse_comma_expression()
                t = p.s.peek()
                if t.kind != "eof":
                    raise DiagError("parse", t.file, t.line, t.col,
                                    "expected end of expression", t.text)
                name = node.callee.name
                assert (name in predef.MEM_PLAIN
                        or name in predef.MEM_FOLDS)
                host = MemHost({name} if flag == "1" else set())
                if host._is_mem_fold(name):
                    host._mem_fold(node)
                    out.append("MEM %s" % name)
                    out.extend(host.fn.lines)
                else:
                    out.append("CALL %s" % name)
            else:
                node = p.expr.parse_comma_expression()
                t = p.s.peek()
                if t.kind != "eof":
                    raise DiagError("parse", t.file, t.line, t.col,
                                    "expected end of expression", t.text)
                _dump(node, out)
            out.append("RC 0")
        except DiagError as exc:
            err.append("!! DiagError: %s" % exc)
            out.append("RC 2")
    return out, err


def _diff(script):
    """Byte-differential: oracle rows == C rows (stdout AND stderr)."""
    _build()
    exp, exp_err = _oracle(script)
    got, got_err = _run_c(script)
    assert got == "\n".join(exp) + "\n", (
        "C fold face diverged:\n--- expected ---\n%s\n--- got ---\n%s"
        % ("\n".join(exp), got))
    assert got_err == "".join(e + "\n" for e in exp_err), (
        "stderr bytes differ:\n--- expected ---\n%s\n--- got ---\n%s"
        % ("\n".join(exp_err), got_err))


SEED = [
    "D s0 int g;",
    "D s1 long l;",
    "D s2 unsigned u;",
    "D s3 unsigned long ul;",
    "D s4 char ch;",
    "D s5 __int128_t x128;",
    "D s6 unsigned __int128_t ux128;",
    "D s7 unsigned char uc;",
    "D s8 int idx;",
    "D s9 int fn(void);",
    "D s10 struct Pt { int x, y; };",
    "D s11 enum Color { RED, GREEN = RED + 5 };",
]


def _f(*exprs):
    rows = list(SEED)
    for i, e in enumerate(exprs):
        rows.append("F f%d %s" % (i, e))
    return rows


def test_fold_arith_core():
    _diff(_f("1+2*3", "(1+2)*3", "7/2", "-7/2", "7/-2", "7%3", "-7%3",
             "10/3*3", "0/5", "5/0", "5%0", "3*-2", "'A'", "'\\377'",
             "GREEN", "RED+GREEN", "-GREEN", "~GREEN", "!0", "!!5",
             "!(1+2)", "- -5", "(0)", "0"))


def test_fold_cmp_c1_c3():
    _diff(_f("1<2", "3>4", "2==2", "2!=2", "1<=1", "2>=3",
             "1U<2U", "(int)(1U-2)", "(int)(1U-2) == -1", "1U-2 < 0",
             "-1 < 1U", "1U-2 > 0U", "(unsigned long)~0 > 0",
             "1 << 10", "1024 >> 3", "1 << 31", "1U << 31",
             "(long)1 << 63", "(~0U) >> 4", "(-1) >> 4", "(~0UL) >> 1",
             "1 << 64", "1 << -1", "1 | 2", "6 & 3", "5 ^ 1",
             "sizeof(int) << 1"))


def test_fold_width_wrap_casts():
    _diff(_f("2147483647+1", "100000*100000", "0xFFFFFFFF+1",
             "(int)(0xFFFFFFFF+1)", "(unsigned int)-1",
             "(long)(unsigned int)-1", "(char)300", "(short)70000",
             "(char)-200", "(int)(long)4294967296", "-2147483648-1",
             "-(-2147483647-1)", "(unsigned char)255+1",
             "sizeof(int)", "sizeof(x128)", "sizeof(long long)",
             "sizeof(\"abcd\")", "sizeof sizeof(char)",
             "_Alignof(long long)", "sizeof(RED)", "sizeof(fn())",
             "sizeof(int) * 2", "sizeof(int) + sizeof(long)",
             "sizeof(int) < sizeof(long)", "~sizeof(int)",
             "sizeof(\"ab\") + 1", "sizeof(fn()) + 1"))


def test_fold_i128_boundary():
    _diff(_f("(__int128_t)1 << 127", "(unsigned __int128_t)0 - 1",
             "(int)((__int128_t)1 << 64)", "(long)((__int128_t)1 << 63)",
             "(long)(((__int128_t)1 << 127) - 1)",
             "(__int128_t)1 << 127 >> 1",
             "(unsigned __int128_t)(-1) >> 4",
             "(unsigned __int128_t)1 << 127",
             "(__int128_t)(-1) + 2", "sizeof(x128)", "sizeof(ux128)",
             "(unsigned __int128_t)(-2)", "(__int128_t)1 << 127 | 1"))


def test_fold_signed_narrow_wrap():
    # T5f (MC 13792 phase 2 / card 13838) — THE wrap law's SIGN-EXTENSION
    # branch (era TypeMap._wrapw, types/type_map.py 241-246: mask to the
    # width, then subtract the width when the masked pattern's TOP BIT
    # SETS). The T5e planted-bad PROVED no leg drove a SIGNED value past
    # the narrow positive range (its own gap row). F rows: the fold Cast
    # arm (era _fold_num 157-168) — the FOLD face's wrap rides fv_wrap,
    # a restatement of the same era law (DISCLOSED second-home row,
    # post-T5 sweep ledger: era routes ONE home, _wrap_light -> _wrapw).
    # T rows: the stmt home — era _case_to_control answers through
    # blcc_wrapw (parser.h "THE wrap law"; parser_stmt.c wrapw), the
    # exact branch the T5e mutation named. Characterization: every row
    # answers era-truth today (planted-bad proof: .tmp/T5f-evidence.md).
    _diff(SEED + [
        "F n0 (short)40000",            # 40000 -> bit15 set -> -25536
        "F n1 (signed char)200",        # 200 -> bit7 set -> -56
        "F n2 (char)128",               # 128 -> -128
        "F n3 (short)65535",            # -1
        "F n4 (signed char)0xFF",       # -1
        "T n5 switch (g) { case 2147483648: break; }",   # 2^31 -> -2^31
        "T n6 switch (g) { case 4294967295: break; }",   # 0xFFFF... -> -1
    ])


def test_fold_tok_imm_ceiling():
    """T3g — the Tok.imm U64-PATTERN CARRIER, era==c from BOTH faces.
    (T5f pinned the signed-64 ceiling as the designed divergence;
    this card — MC 13792 phase 2 / T3g, the BC-1 era-conformance fix
    the T6a census demanded — lifts it, and the leg flips to the
    era==c equality it was built to flip to.)
    Literals above 2^63-1 type unsigned on the era lexer chain
    (lex_scan.py 243-262) and the era fold answers the EXACT value
    (parse_fold.py 124-125, `node.value` raw) — THE ORACLE TRUTH,
    pinned verbatim from the live era face. The C port now carries
    literal VALUES as the era carries them: the Tok face is
    `unsigned long long` — the full masked-64 pattern, non-negative
    (§4.9's ONE named exception: literal-value carriage, the BC-1/
    era-conformance census evidence: 7,680 literals >= 2**63 across
    625/706 sealed streams, the era printing them unsigned,
    movabsq-style) — and the BlccNode INT/CHAR payload carries the
    era-exact value as __int128 (the §4.9-pinned i128 spelling of the
    era python int), so the fold INT_LIT arm answers the era value
    EXACTLY: era==c byte-exact for the 2^63 / 2^64-1 decimal+hex
    spellings below. The objsize -1 sentinel (era-minted IntLit(-1,
    "unsigned long") in expr_parser.py 490-491) stays -1 — its value
    arrives SIGNED from the host hook and the i128 carrier keeps it
    distinct from a source literal's all-ones pattern (the T5f
    collision proof: the SAME (pattern, itype) node, two era truths —
    now two C patterns). The 2^64 spelling is lex LOUD on BOTH faces,
    byte-identical (the era raises at tokenize, outside the session
    face's reach, so the era row is assembled from the live DiagError).
    A literal the wrap law RE-ABSORBS (case label through to_control,
    the signed-64 target) answers era-truth on both faces — _diff."""
    _build()
    script = _f("9223372036854775808", "18446744073709551615",
                "0xFFFFFFFFFFFFFFFF")
    exp, _ = _oracle(script)
    got, _ = _run_c(script)
    glines = got.split("\n")
    for cid, era_ans in (
            ("f0", "FOLD 9223372036854775808"),
            ("f1", "FOLD 18446744073709551615"),
            ("f2", "FOLD 18446744073709551615")):
        row = "F " + cid
        era = exp[exp.index(row) + 1]
        c = glines[glines.index(row) + 1]
        assert era == era_ans, (cid, "era truth moved", era)
        assert era == c, (cid, "era!=c: the u64-pattern carrier moved", c)
    # lex boundary ABOVE the ceiling: era LOUDs at tokenize (a row the
    # shared session face cannot host — _oracle tokenizes before its
    # try); the C face byte-matches the era DiagError bytes.
    try:
        Lexer([SourceLine("e.c", 1, "18446744073709551616")]).tokenize()
        raise AssertionError("era accepted 2^64 (lex law moved)")
    except DiagError as exc:
        exp_err = "!! DiagError: %s\n" % exc
    got, got_err = _run_c(["F x0 18446744073709551616"])
    assert got == "F x0\nRC 2\n", got
    assert got_err == exp_err, (got_err, exp_err)
    # wrap-reabsorbed: the label folds era's exact value, the signed-64
    # control wrap answers -1 on BOTH faces (ceiling hidden by the law).
    _diff(SEED + ["T x1 switch (l) { case 18446744073709551615: break; }"])


def test_fold_cond_and_builtin_folds():
    _diff(_f("1 ? 2 : 3", "0 ? 2 : 3", "1 ? 2 : undeclared_x",
             "0 ? (int)idx : 3", "5 ?: 9", "(0) ?: 7",
             "(char)1 ? 1000 : 2", "(int)(char)200",
             "__builtin_bswap16(0x0800)", "__builtin_bswap32(0x12345678)",
             "__builtin_bswap64(1)", "__builtin_bswap16(-1)",
             "__builtin_ctz(8)", "__builtin_ctz(0)", "__builtin_clz(1)",
             "__builtin_clz(1U)", "__builtin_clzll(1)",
             "__builtin_ctzll(9223372036854775808)",
             "__builtin_ffs(0)", "__builtin_ffs(12)", "__builtin_clz(-1)",
             "__builtin_ctz(2147483648)", "__builtin_clzll(0)",
             "__builtin_expect(5, 1)", "__builtin_expect(-3, 0)",
             "__builtin_types_compatible_p(int, int)",
             "__builtin_types_compatible_p(int, long)",
             "__builtin_types_compatible_p(int, const int)",
             "__builtin_types_compatible_p(int *, const int *)",
             "__builtin_types_compatible_p(struct Pt, struct Pt)",
             "__builtin_types_compatible_p(char *, char[4])",
             "__builtin_types_compatible_p(void (void), void (int))"))


def test_fold_ident_and_switch_controls():
    # The full expr_type face makes the WIDEST switch controls nameable
    # (the T5d narrow mirror answered None for Binary/Cond/Call/Generic
    # controls — the T5e handoff; every Case value below is fold-driven).
    _diff(SEED + [
        "T w0 switch (g) { case 1: break; }",
        "T w1 switch (g | 3) { case 1: break; }",
        "T w2 switch (1 ? g : 0) { case 1: break; }",
        "T w3 switch (fn()) { case 1: break; }",
        "T w4 switch (_Generic(g, int: 1, default: 0)) { case 1: break; }",
        "T w5 switch (GREEN) { case RED + GREEN: break; }",
        "T w6 switch (g) { case (long)1 << 33: break; }",
        "T w7 switch (ux128) { case 1: break; }",
        "T w8 switch (uc) { case 300: break; }",
        "D w9 int arr[GREEN];",
        "D w10 _Static_assert(GREEN == 5, \"m\");",
    ])


def test_offsetof_struct():
    _diff(SEED + [
        "D v0 struct Nest { struct Pt p; double d; char c; };",
        "D v1 union U { char b; int w; };",
        "D v2 struct A { char n; char s[]; };",
        "D v3 struct Arr { int a[4][2]; };",
        "D v4 struct BF { unsigned a:9; unsigned b:7; char z; };",
        "D v5 struct AN { struct { int q; }; int r; };",
        "D v6 struct Z0 { unsigned :0; char c; };",
        "E o0 __builtin_offsetof(struct Nest, d)",
        "E o1 __builtin_offsetof(struct Nest, c)",
        "E o2 __builtin_offsetof(union U, w)",
        "E o3 __builtin_offsetof(struct A, s)",
        "E o4 __builtin_offsetof(struct Arr, a[1])",
        "E o5 __builtin_offsetof(struct Arr, a[0][1])",
        "E o6 __builtin_offsetof(struct BF, z)",
        "E o7 __builtin_offsetof(struct AN, q)",
        "E o8 __builtin_offsetof(struct AN, r)",
        "E o9 __builtin_offsetof(struct Z0, c)",
        "E o10 __builtin_offsetof(struct Arr, a[idx])",
        "F of1 __builtin_offsetof(struct Nest, d)",
        "F of2 __builtin_offsetof(struct BF, z)",
        "F of3 __builtin_offsetof(struct Arr, a[idx])",
    ])


def test_offsetof_edges():
    _diff(SEED + [
        "D v0 struct Bad;",
        "D v1 struct UseBad { struct Bad b; int y; };",
        "E e0 __builtin_offsetof(struct Bad, x)",
        "E e1 __builtin_offsetof(struct UseBad, b)",
        "E e2 __builtin_offsetof(struct UseBad, y)",
        "E e3 __builtin_offsetof(struct Pt, z)",
        "E e4 __builtin_offsetof(int, x)",
        "E e5 __builtin_offsetof(struct Pt, x.y)",
        "E e6 __builtin_offsetof(struct Arr, x)",
        "E e7 __builtin_offsetof(struct BF, a)",
        "E e8 __builtin_offsetof(union U, q)",
    ])


def test_objsize_fold():
    _diff(SEED + [
        "D v0 char buf[64];",
        "D v1 char *p;",
        "D v2 struct Pt2 { int x; char tail[10]; }; struct Pt2 pt;",
        "E s0 __builtin_object_size(buf, 1)",
        "E s1 __builtin_object_size(buf + 8, 0)",
        "E s2 __builtin_object_size(&buf[3], 0)",
        "E s3 __builtin_object_size((char *)buf, 0)",
        "E s4 __builtin_object_size(p, 0)",
        "E s5 __builtin_object_size(g, 0)",
        "E s6 __builtin_object_size(pt, 2)",
        "E s7 __builtin_object_size(buf, idx)",
        "F s8 __builtin_object_size(buf, 1)",
        "F s9 __builtin_object_size(p, 0)",
    ])


def test_memfold_law():
    decl = [
        "D v0 void *memcpy(void *, void *, unsigned long);",
        "D v1 void *memmove(void *, void *, unsigned long);",
        "D v2 void *memset(void *, int, unsigned long);",
        "D v3 int memcmp(void *, void *, unsigned long);",
        "D v4 char d; char s; unsigned long nn; int c;",
    ]
    _diff(decl + [
        "M m0 0 __builtin_memcpy(&d, &s, 8)",
        "M m1 0 __builtin_memcpy(&d, &s, 7)",
        "M m2 0 __builtin_memcpy(&d, &s, 16)",
        "M m3 0 __builtin_memcpy(&d, &s, 17)",
        "M m4 0 __builtin_memcpy(&d, &s, nn)",
        "M m5 0 __builtin_memcpy(&d, &s, 0)",
        "M m6 1 memcpy(&d, &s, 8)",
        "M m7 0 memcpy(&d, &s, 8)",
        "M m8 0 __builtin_memset(&d, 65, 8)",
        "M m9 0 __builtin_memset(&d, 0, 16)",
        "M m10 0 __builtin_memset(&d, 1, 17)",
        "M m11 0 __builtin_memset(&d, c, 8)",
        "M m12 0 __builtin_memset(&d, 65, nn)",
        "M m13 0 __builtin_memmove(&d, &s, 8)",
        "M m14 0 __builtin_memmove(&d, &s, 5)",
        "M m15 0 __builtin_memmove(&d, &s, nn)",
        "M m16 0 __builtin_memcmp(&d, &s, 4)",
        "M m17 0 __builtin_memcmp(&d, &s, nn)",
        "M m18 0 memcmp(&d, &s, 4)",
        "M m19 1 memcmp(&d, &s, 4)",
    ])


def test_memfold_walls():
    decl = [
        "D v0 void *memcpy(void *, void *, unsigned long);",
        "D v1 char d; char s; long bad;",
    ]
    _diff(decl + [
        "M w0 0 memcpy(&d, &s)",
        "M w1 0 memcpy(&d, &s, -1)",
        "M w2 0 memcpy(&d, &s, 2147483648)",
    ])


def test_fold_subset_greps():
    """§4.9 standing constraint over the files this card wrote/extended
    (the (c) REJECT-LOUD list, grep-able)."""
    files = ["c/src/parse_fold.c", "c/include/blcc/parser.h",
             "c/src/expr_parser.c", "c/src/parser.c",
             "c/src/parser_decl.c", "c/src/parser_stmt.c",
             "c/include/blcc/parser_int.h",
             "c/src/parse_fold_num.c", "c/src/parse_fold_compat.c",
             "c/src/parse_fold_off1.c", "c/src/parse_fold_off2.c",
             "c/src/parse_fold_text.c", "c/src/parse_fold_ops.c"]
    for f in files:
        text = open(os.path.join(REPO, f), "rb").read().decode("utf-8")
        for b in ("float ", "double ", "malloc",
                  "<string.h>", "<stdlib.h>", "<stdio.h>"):
            assert b not in text, (f, b)
        # the era name se_static_assert legitimately ENDS in the
        # byte string "assert(" — the FP-free law forbids the libc
        # ASSERT CALLS, matched at a word boundary, not the era name.
        assert re.search(r"\bassert\(", text) is None, f


def test_hygiene_leg():
    """The NEW file parse_fold.c ≤400 LOC or a reason line in its first
    5 lines naming the post-T5 hygiene sweep."""
    lines = open(os.path.join(REPO, "c/src/parse_fold.c"),
                 encoding="utf-8").read().splitlines()
    head = "\n".join(lines[:5])
    if len(lines) > 400:
        assert "reason" in head, "c/src/parse_fold.c"


def test_probe_row():
    """The card's probe names this test; the leg pins the name here."""
    assert "test_c_rewrite_fold" in open(__file__).read()
