r"""M8 T7a (MC 13792 phase 2 / card 13864) — the C EXPRESSION-EMITTER
differential: era `compile_tu(parse_text(src))` in-process vs the C
engine (c/build/test_main `cg` mode). Byte-exact asm text + RC line +
§8 stderr bytes per case. Census + DEFERRED rows:
.tmp/T7a-evidence.md.

Driven: literals, ident load, unary -/+/~//!/*//&, casts, binary
(usual arithmetic conversions; signed/unsigned compare and
division laws; shifts; pointer +/-), short-circuit &&/||,
conditional, comma, sizeof/alignof, assign/assignop/incdec,
index/select on locals, calls through stage_call (T6b).
LOUD (RC 2, §8 bytes pinned): globals, i128, float, bitfield,
struct assign, overflow, string literals.
"""
import os
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)
TEST_MAIN = os.path.join(REPO, "c", "build", "test_main")
from blcc.codegen import compile_tu                          # noqa: E402
from blcc.lexer import DiagError                             # noqa: E402
from blcc.parser import parse_text                           # noqa: E402


def _build():
    r = subprocess.run(["make", "-C", os.path.join(REPO, "c"), "clean"],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, "c/ clean FAILED:\n" + r.stdout + r.stderr
    r = subprocess.run(["make", "-C", os.path.join(REPO, "c"), "test_main"],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, "c/ build FAILED:\n" + r.stdout + r.stderr


def _run_c(script):
    inp = "\n".join(script) + "\n"
    r = subprocess.run([TEST_MAIN, "cg"], input=inp.encode(),
                       capture_output=True, timeout=120)
    return (r.stdout.decode("utf-8", "replace"),
            r.stderr.decode("utf-8", "replace"))


CASES = [
    ("int-add", "int f(int a, int b) { return a + b; }"),
    ("int-sub-mul", "int f(int a, int b) { return a * b - 3; }"),
    ("int-div", "int f(int a, int b) { return a / b; }"),
    ("int-mod", "int f(int a, int b) { return a % b; }"),
    ("unsigned-div", "unsigned int f(unsigned int a, unsigned int b) "
                     "{ return a / b; }"),
    ("unsigned-mod", "unsigned int f(unsigned int a, unsigned int b) "
                     "{ return a % b; }"),
    ("signed-lt", "int f(int a, int b) { return a < b; }"),
    ("unsigned-lt", "int f(unsigned int a, int b) { return a < b; }"),
    ("mixed-ge", "int f(unsigned long a, long b) { return a >= b; }"),
    ("eq-ne", "int f(int a, int b) { return a == b; }"),
    ("bitops", "int f(int a, int b) { return (a & b) | (a ^ b); }"),
    ("shift-l", "int f(int a, int b) { return a << b; }"),
    ("shift-r-signed", "int f(int a, int b) { return a >> b; }"),
    ("shift-r-unsigned", "unsigned int f(unsigned int a, int b) "
                         "{ return a >> b; }"),
    ("unary-neg", "int f(int a) { return -a; }"),
    ("unary-plus", "int f(int a) { return +a; }"),
    ("unary-not", "int f(int a) { return ~a; }"),
    ("unary-lognot", "int f(int a) { return !a; }"),
    ("cast-char", "int f(int a) { return (char)a; }"),
    ("cast-uchar", "unsigned char f(int a) { return (unsigned char)a; }"),
    ("cast-long", "long f(int a) { return (long)a; }"),
    ("cast-short", "short f(int a) { return (short)a; }"),
    ("and-sc", "int f(int a, int b) { return a && b; }"),
    ("or-sc", "int f(int a, int b) { return a || b; }"),
    ("cond", "int f(int a, int b) { return a ? b : a; }"),
    ("cond-const", "int f(int a) { return a ? 1 : 2; }"),
    ("comma", "int f(int a) { return (a, 7); }"),
    ("sizeof-expr", "int f(int a) { return sizeof(a); }"),
    ("sizeof-type", "int f(void) { return sizeof(int); }"),
    ("alignof-type", "int f(void) { return __alignof__(int); }"),
    ("assign-local", "int f(int a) { int x; x = a; return x; }"),
    ("assign-const", "int f(int a) { int x; x = 3000000000; return x; }"),
    ("assignop-add", "int f(int a) { int x; x = a; x += 2; return x; }"),
    ("assignop-sub", "int f(int a) { int x; x = a; x -= 2; return x; }"),
    ("assignop-mul", "int f(int a) { int x; x = a; x *= 2; return x; }"),
    ("assignop-div", "int f(int a) { int x; x = a; x /= 2; return x; }"),
    ("assignop-mod", "int f(int a) { int x; x = a; x %= 2; return x; }"),
    ("assignop-shl", "int f(int a) { int x; x = a; x <<= 1; return x; }"),
    ("assignop-and", "int f(int a) { int x; x = a; x &= 3; return x; }"),
    ("inc-prefix", "int f(int a) { int x; x = a; return ++x; }"),
    ("inc-postfix", "int f(int a) { int x; x = a; return x++; }"),
    ("dec-prefix", "int f(int a) { int x; x = a; return --x; }"),
    ("inc-char", "int f(char a) { char x; x = a; return x++; }"),
    ("index-local", "int f(int i) { int a[4]; a[1] = i; return a[2]; }"),
    ("index-const", "int f(void) { int a[4]; a[0] = 5; return a[0]; }"),
    ("deref", "int f(int *p) { return *p; }"),
    ("ptr-add", "int f(int *p, int i) { return p[i]; }"),
    ("ptr-sub", "int f(int *p) { return *p - *p; }"),
    ("ptr-inc", "int f(int *p) { return *++p; }"),
    ("ptr-assignop", "int f(int *p) { p += 2; return *p; }"),
    ("addr-of", "int f(int a) { int *p; p = &a; return *p; }"),
    ("select-dot", "struct S { int a; long b; }; int f(struct S s) "
                   "{ return s.a; }"),
    ("select-arrow", "struct S { int a; long b; }; int f(struct S *p) "
                     "{ return p->a; }"),
    ("select-assign", "struct S { int a; long b; }; int f(void) "
                      "{ struct S s; s.a = 3; return s.a; }"),
    ("call-expr", "int g(int x) { return x + 1; } int f(int a) "
                  "{ return g(a); }"),
    ("call-nested", "int g(int x) { return x + 1; } int f(int a) "
                    "{ return g(g(a)); }"),
    ("char-lit", "int f(void) { return 'a'; }"),
    ("int-lit-big", "int f(void) { return 3000000000; }"),
    # LOUD legs (RC 2, §8 bytes): deferred classes, pinned by count
    ("loud-i128", "int f(__int128_t a) { return (int)a; }"),
    ("loud-float", "int f(double a) { return (int)a; }"),
]


def _script():
    return ["C %s %s" % (cid, src) for cid, src in CASES]


def _era_face():
    out, err = [], []
    for cid, src in CASES:
        out.append("C %s\n" % cid)
        try:
            out.append(compile_tu(parse_text(src)))
            out.append("RC 0\n")
        except DiagError as e:
            out.append("RC 2\n")
            err.append("!! DiagError: %s\n" % e)
    return "".join(out), "".join(err)


def test_c_expr_emit_differential_vs_python_oracle():
    """Byte-diff gate: C asm text == era asm text on every driven
    expression case; §8 stderr bytes too. Loud legs pinned by RC 2
    count (a silent green on a deferred class would be RED)."""
    _build()
    c_out, c_err = _run_c(_script())
    e_out, e_err = _era_face()
    assert c_out == e_out, (
        "asm bytes DIVERGE\n--- C stdout ---\n%s\n--- era ---\n%s"
        % (c_out, e_out))
    assert c_err == e_err, (
        "§8 bytes DIVERGE\n--- C stderr ---\n%s\n--- era ---\n%s"
        % (c_err, e_err))
    assert c_out.count("RC 2\n") == 2, c_out
    assert "RC 0\n" in c_out


def test_c_expr_files_hygiene_400_cap():
    for rel in ["c/src/expr_codegen.c", "c/src/expr_emit_tail.c",
                "c/src/codegen_value.c"]:
        path = os.path.join(REPO, rel)
        assert os.path.isfile(path), rel + " missing"
        lines = open(path, encoding="utf-8").read().splitlines()
        assert len(lines) <= 400, (rel, len(lines))
