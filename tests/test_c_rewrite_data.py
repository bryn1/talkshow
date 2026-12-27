r"""M8 T6c (MC 13792 phase 2 / record card 13863) — the C DATA-EMISSION
differential: file-scope objects (scalars, arrays, structs, unions,
strings), the aggregate layout + padding laws, reloc-in-data (.quad
label / label+off, decay, member chains), the .rodata/.data/.bss bucket
law + section placement, the T6a handoff rows (revival-via-data-.quad
and the datablocks/file-scope-object family), and the §8 LOUD tier —
era `compile_tu(parse_text(src))` in-process vs the C engine (c/build/
test_main `cg` mode, DESIGN §3 CODEGEN-TEXT row, §4.4 blcc_compile_tu).

MECHANISM (the T5d/T6a/T6b session face): one script line per TU
(`C <id> <source>`); each row runs the FULL pipeline and the asm text
must match BYTE-EXACTLY, then the RC line and the §8 stderr bytes.
Expression positions inside initializers fold through the DATA fold
engine (T5e fold kernel + the data-home arms); initializer shapes that
need the T7 general expression face are NOT in this corpus (the census
row in .tmp/T6c-evidence.md names the DEFERRED families — bitfield
initializers, raw-designator placement, §1c function-scope statics,
wide strings, NULL-anchored offset chains, function-alias objects,
compound literals inside non-scalar slots).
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
    # MAKE TRAP (kb-stored): c/Makefile has NO header-dep tracking —
    # a clean rebuild is the law.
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


# The driven corpus (era bytes pinned by the probe run recorded in
# .tmp/T6c-evidence.md). Function bodies stay T6b-green shapes.
CASES = [
    # ---- scalar objects + the bucket law -------------------------------
    ("scalar", "int g = 5;"),
    ("bss", "int g;"),
    ("const", "const int g = 5;"),
    ("bool7", "_Bool b = 7;"),
    ("ullmax", "unsigned long long u = 18446744073709551615UL;"),
    ("charval", "signed char c = 200;"),
    ("neg", "long L = -7;"),
    ("ptrint", "int *pp = (int *)5;"),
    ("brace0", "int g = {0};"),
    ("bracenest", "int g = {{7}};"),
    ("bool-outer", "const _Bool vb = 1;"),
    # ---- registration law (§2.8 one-object family) ---------------------
    ("tentdef", "int g; int g = 3;"),
    ("extafter", "int g = 3; extern int g;"),
    ("extfirst", "extern int g; int g = 4;"),
    ("extonly", "extern int g; int f(void){return 0;}"),
    ("stat-two-tent", "static int s; static int s; int f(void){return 0;}"),
    ("used-root", "static int s __attribute__((used)) = 1; int f(void){return 0;}"),
    # ---- arrays + the padding/zero laws ---------------------------------
    ("arr-unsized", "int a[] = {1,2,3};"),
    ("arr-partial", "int a[4] = {1};"),
    ("arr-str", 'char s[] = "ab";'),
    ("arr-strfit", 'char t[2] = "ab";'),
    ("arr-nested", "int a[2][2] = {{1},{2}};"),
    ("arr-neststr", 'char m[2][3] = {"ab", "c"};'),
    ("arr-elide", "int a[2][2] = {1,2,3,4};"),
    ("zero-size", "int g[0];"),
    ("i128-align", "__int128_t q;"),
    ("char2val", "short a[] = {1, 2};"),
    # ---- designated init shapes REACHING data (normalized stream) ------
    ("desig-arr", "int a[4] = {[2] = 9};"),
    ("desig-range", "int a[4] = {[0 ... 2] = 5};"),
    ("desig-fn", "void fa(void); void fb(void); void (*fp)(void) = fb;"),
    ("desig-outer", "int a[2] = { [0] = 1, [1] = 2 };"),
    # ---- structs/unions: aggregate layout + padding --------------------
    ("struct-pad", "struct P { char c; long x; }; struct P p = {1, 2};"),
    ("struct-nested", "struct Q { int a; struct { int x; int y; } b; }; "
                      "struct Q q = { .b.y = 2 };"),
    ("struct-desig", "struct S { int a; int b[2]; }; struct S s = { .a = "
                     "7, .b[1] = 8 };"),
    ("struct-bf-zero", "struct B { int x : 3; int y; }; struct B b;"),
    ("empty-struct", "struct E { }; struct E e;"),
    ("union-val", "union U { char c; int i; }; union U u = {7};"),
    ("union-desig", "union U { char c; int i; }; union U u = {.i = 7};"),
    ("fam-init", "struct F { int n; char v[]; }; struct F f = { 1, {2,3} };"),
    # ---- reloc-in-data: the .quad family -------------------------------
    ("quad-addr", "int g; int *p = &g;"),
    ("quad-decay", "int a[2]; int *p = a;"),
    ("quad-fn", "int fn(void); int (*fp)(void) = fn;"),
    ("quad-negoff", "int a[2]; int *p = &a[-1];"),
    ("quad-cast", "long lp = (long)&a; int a;"),
    ("quad-member", "struct M { int a; int b[2]; }; struct M m0; int *p = "
                    "&m0.b[1];"),
    ("quad-two-slots", "long z[2] = {&z2, 0}; int z2;"),
    ("quad-scale", "int a[4]; int *p = a + 2;"),
    ("quad-strptr", 'const char *m1 = "ab"; const char *m2 = "ab";'),
    ("quad-cond", "void fa(void); void fb(void); void (*fp)(void) = 0 ? fa"
                  " : fb;"),
    ("quad-labdiff", "int a[2]; long d = (long)&a[1] - (long)&a[0];"),
    # ---- section placement + alignment ----------------------------------
    ("sec-data", '__attribute__((section(".mydata"))) int m = 1;'),
    ("sec-ro", '__attribute__((section(".myro"))) const int m = 1;'),
    ("sec-twice", '__attribute__((section(".mydata"))) int m = 1; '
                  '__attribute__((section(".mydata"))) int n = 2;'),
    ("sec-std", '__attribute__((section(".data"))) int m = 1;'),
    ("aligned16", "__attribute__((aligned(16))) int m = 1;"),
    ("aligned-bare", "__attribute__((aligned)) int m = 1;"),
    # ---- weak law --------------------------------------------------------
    ("weak-obj", "__attribute__((weak)) int w = 1;"),
    # ---- T6a HANDOFF: revival via data .quad + dead data ---------------
    ("revive-fn", "static int f(void){ return 1; } int (*q)(void) = f;"),
    ("revive-data", "static int s; int *p = &s;"),
    ("dead-data", "static int s = 5; int f(void){return 0;}"),
    ("dead-chain", "static int a; static int *b = &a; int f(void){return 0;}"),
    ("revive-chain", "static int a; static int *b = &a; int *c = &b[0];"),
    # ---- multi-parse isolation (globals/anons reset per TU) -------------
    ("iso-a", "int gs = 1; const char *as1 = \"hi\";"),
    ("iso-b", "int gs = 2;"),
    # ---- the §8 LOUD tier ------------------------------------------------
    ("loud-double-def", "int g = 1; int g = 2;"),
    ("loud-str-long", 'char t[1] = "ab";'),
    ("loud-scalar-init", "extern int xv; int g = xv;"),
    ("loud-call", "int ff(void); int g = ff();"),
    ("loud-brace-empty", "int g = {};"),
    ("loud-arr-scalar", "int a[] = 5;"),
    ("loud-too-many", "int a[1] = {1,2};"),
    ("loud-struct-scalar", "struct E2 { int x; }; struct E2 e = 5;"),
    ("loud-quad-4byte", "int g; short sp = &g;"),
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


def test_data_differential_vs_python_oracle():
    """The byte-diff gate: C asm text == era asm text, byte for byte, on
    every driven data case; §8 stderr bytes too."""
    _build()
    c_out, c_err = _run_c(_script())
    e_out, e_err = _era_face()
    assert c_out == e_out, (
        "data bytes DIVERGE\n--- C stdout ---\n%s\n--- era ---\n%s"
        % (c_out, e_out))
    assert c_err == e_err, (
        "§8 bytes DIVERGE\n--- C stderr ---\n%s\n--- era ---\n%s"
        % (c_err, e_err))
    # a vacuous green is RED: the LOUD tier must have fired
    assert "RC 0\n" in c_out and c_out.count("RC 2\n") == 9
    # the multi-parse isolation leg: iso-b carries NO anon-static of
    # iso-a (the .quad gs / _blcc_clit families reset per TU)
    blocks = dict()
    cur = None
    for line in c_out.splitlines(True):
        if line.startswith("C "):
            cur = line[2:].strip()
            blocks[cur] = ""
        elif cur:
            blocks[cur] += line
    assert "_blcc_clit" not in blocks["iso-b"], "iso-b carried iso-a's anon"


def test_c_files_hygiene_400_cap():
    hygien = ["c/src/data.c", "c/src/data_const.c", "c/src/data_bytes.c",
              "c/src/data_fill.c",
              "c/src/codegen_tu.c", "c/src/codegen_scan.c",
              "c/include/blcc/codegen.h", "c/include/blcc/codegen_int.h"]
    for rel in hygien:
        path = os.path.join(REPO, rel)
        assert os.path.isfile(path), rel + " missing"
        lines = open(path, encoding="utf-8").read().splitlines()
        if len(lines) <= 400:
            continue
        head = "\n".join(lines[:5])
        assert "reason" in head, (
            "%s is %d lines with no header reason line (hygiene law)"
            % (rel, len(lines)))


def test_inprocess_harness_green():
    # c/build/test_main's exit code IS its verdict (T1 harness law);
    # the default face must stay green with the T6c wiring in.
    _build()
    r = subprocess.run([TEST_MAIN], capture_output=True, timeout=120)
    out = r.stdout.decode("utf-8", "replace")
    assert r.returncode == 0, "C harness FAILED:\n" + out
    assert "TEST_MAIN-OK\n" in out, "harness OK marker missing:\n" + out
