r"""M8 T6a (MC 13792 phase 2 / card 13844) — the C STATEMENT-EMITTER
differential: function prologue/epilogue + the no-expression statement
face, asm TEXT bytes, era `compile_tu(parse_text(src))` in-process vs
the C engine (c/build/test_main `cg` mode, DESIGN §3 CODEGEN-TEXT row,
§4.4 blcc_compile_tu).

MECHANISM (the T5d session face, extended): one script line per TU
(`C <id> <source>`); each face runs the FULL pipeline for that source
(lexer → parser → codegen) and the asm text must match BYTE-EXACTLY,
then the RC line and the §8 stderr bytes. Every program is function-
only (data emission rides T6c), and expression positions are empty
(expression emit rides T7): the driven face is the prologue/frame laws
(GP ladder, >6 spill, the §2.7 variadic save area, the hidden-pointer
slot, the 16-byte frame law, the §4.9-b T3g i128 slot bump), the label-
naming law (.L<what>_<k>, per-TU counter, epilogue minted FIRST), the
section-placement laws (flags at FIRST mention, plain re-select, the
`.text` return, the dead-drop flag upgrade), the DEAD-STATIC-FUNCTION
fixpoint (roots: non-static, used/weak; text-proof revival), the §2.8
gnu89 inline postures, and the W19 CL-6 UNREACHABLE-TAIL law.
Full CENSUS + DEFERRED ranges (codegen_core.py line ranges → T6b/T6c/
T7): .tmp/T6a-evidence.md.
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
    # MAKE TRAP (kb-stored): c/Makefile has NO header-dep tracking and
    # T6a grows BlccNode (attrs vector) — a clean rebuild is the law.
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


# The driven corpus. Function-only TUs; expression positions empty
# (T7); data emission absent (T6c); no C labels / calls / switch (T6b).
CASES = [
    # prologue + epilogue, the 16-byte frame law (temp area reserves 8)
    ("empty", "int f0(void) { }"),
    ("one-param", "int f1(int a) { }"),
    ("nulls", "void f2(void) { ; ; }"),
    ("empty-block", "void f3(void) { { } }"),
    ("local-slot", "void f4(void) { int x; }"),
    ("array-full-size", "void f5(void) { char b[10]; }"),
    # void Return: movq $0 + jmp epilogue; fallthrough still pays movq $0
    ("void-return", "void f6(void) { return; }"),
    # for(;;): the THREE labels minted in order, break/continue jump law
    ("for-break", "void f7(void) { for (;;) { break; } }"),
    ("for-nested", "void f8(void) { for (;;) { for (;;) { break; } "
                   "break; } }"),
    ("for-continue", "void f9(void) { for (;;) { continue; } }"),
    ("for-break-deep", "void w0(void) { for (;;) { { { break; } } } "
                       "int t[9]; }"),
    # W19 break-tail law: break ends the sequence; the dead run dies
    ("break-tail", "void bt(void) { for (;;) { break; int x[16]; } }"),
    # the ONE GP ladder: scalars, the >6 W-L stack read-back, the pair law
    ("seven-params", "int g0(int a,int b,int c,int d,int e,int f,int g) {}"),
    ("mixed-params", "void gg(long x, char *p, unsigned int u) { }"),
    ("byval-small", "struct V4 { int a; }; void bv(struct V4 v) { }"),
    ("byval-pair", "struct V8 { long a; int b; }; void bp(struct V8 v, "
                   "int tail) { }"),
    # §2.7 variadic: the 48-byte save area FIRST, spill BEFORE params
    ("variadic1", "int g1(int a, ...) { }"),
    ("variadic2", "void ff(int a, int b, ...) { }"),
    # §4.9 T3g i128 slot law: the 16-byte object bumps the frame to 16
    ("i128-alone", "void i1(void) { __int128_t v; }"),
    ("i128-after", "void i2(void) { int a; __int128_t v; }"),
    # W-M hidden pointer: MEMORY-class return reserves the LOWEST slot
    ("sret-small", "struct P { int a; }; struct P sp(void) { }"),
    ("sret-hidden", "struct Q { long a; long b; long c; }; struct Q sq("
                    "void) { }"),
    ("sret-16", "struct R { long a; long b; }; struct R sr16(void) { }"),
    # layout bridge: file-scope struct + block-scope struct locals
    ("struct-local", "struct S { long a; int b; }; void sf(void) { "
                     "struct S s; }"),
    ("union-local", "union U { long a; }; void uf(void) { union U u; "
                    "char c[1][1]; }"),
    ("block-struct", "void bs(void) { struct L { int a; char b; }; "
                     "struct L z; }"),
    ("self-ref", "void lk(void) { struct E { struct E *n; }; "
                 "struct E e; }"),
    ("fwd-then-def", "struct A; struct B { struct A *p; }; struct A "
                     "{ int x; }; void fz(void) { struct B b; }"),
    ("type-matrix", "void bb(void) { { char c; short s; long l; void *p;"
                     " _Bool b; char arr[3][5]; } }"),
    ("volatile-local", "void vv(void) { volatile int v; int n; }"),
    # block-scope slot scoping: names die, the FRAME never rolls back
    ("frame-no-rollback", "void l0(void) { { { int deep; } } }"),
    ("two-blocks", "void two(int a) { { int x; } int y; }"),
    # W19 CL-6 UNREACHABLE-TAIL: after return the dead tail emits
    # NOTHING — not even a frame slot; a for-loop does NOT end the run
    ("tail-after-return", "void t1(void) { return; int x[16]; }"),
    ("tail-after-forever", "void dd(void) { for (;;) { break; } int tail"
                           "[16]; }"),
    # section placement (the sealed-corpus shapes: boot/init .i streams)
    ("section-first", '__attribute__((section(".init.text"))) void i0('
                      'void) { } int i1(void) { }'),
    ("section-twice", '__attribute__((section(".init.text"))) void i2('
                      'void) { } __attribute__((section(".init.text")))'
                      ' void i3(void) { }'),
    ("section-text", 'void ii(void) { } __attribute__((section(".init.'
                     'text"))) void i4(void) { } __attribute__((section'
                     '(".text"))) void i5(void) { }'),
    ("proto-section-merge", '__attribute__((section(".init.text"))) void'
                            ' pm(void); void pm(void) { }'),
    # the dead-drop flag upgrade (io_delay law): the dropped fn was the
    # FIRST mention; the survivor's plain line gains the flags
    ("dead-flag-upgrade", '__attribute__((section(".init.text"))) static '
                          'void sd(void) { } __attribute__((section(".init.'
                          'text"))) void se(void) { }'),
    # DEAD-STATIC-FUNCTION fixpoint (roots + text proof)
    ("dead-static", "static void s0(void) { } void e0(void) { }"),
    ("used-root", "__attribute__((used)) static void u1(void) { }"),
    ("weak-def", "__attribute__((weak)) void w0(void) { }"),
    # §2.8 gnu89 inline postures: extern inline compiles, emits nothing
    ("extern-inline", "extern inline void q0(void) { int y; }"),
    ("inline-plain", "__inline void si(void) { }"),
    ("static-inline-dead", "static inline void sk(void) { int z; }"),
    # definition order, prototypes excluded
    ("decl-order", "int proto(int); int use(int a); void mm(void) { }"
                   " int proto(int z) { return; }"),
    ("empty-tu", ""),
    ("typedef-only", "typedef int myint; myint tp(myint z) { return; }"),
    # the §4/§6/asm LOUD sentences on this slice's face
    ("loud-break", "void bad(void) { break; }"),
    ("loud-continue", "void bad2(void) { for(;;){ continue; } continue; }"),
    ("loud-ret-struct", "struct T { int a; }; struct T sb2(void) { "
                        "return; }"),
    ("loud-i128-param", "void ip(__int128_t v) { }"),
    ("loud-i128-ret", "__int128_t ir(void) { }"),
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


def test_cg_differential_vs_python_oracle():
    """The byte-diff gate: C asm text == era asm text, byte for byte,
    on every driven prologue/statement case; §8 stderr bytes too."""
    _build()
    script = _script()
    c_out, c_err = _run_c(script)
    e_out, e_err = _era_face()
    assert c_out == e_out, (
        "asm bytes DIVERGE\n--- C stdout ---\n%s\n--- era ---\n%s"
        % (c_out, e_out))
    assert c_err == e_err, (
        "§8 bytes DIVERGE\n--- C stderr ---\n%s\n--- era ---\n%s"
        % (c_err, e_err))
    # the corpus must have DRIVEN: a vacuous (empty) green is RED;
    # five LOUD legs are pinned below (loud-break/-continue/-ret-struct/
    # i128 param/i128 ret)
    assert "RC 0\n" in c_out and c_out.count("RC 2\n") == 5


def test_c_files_hygiene_400_cap():
    hygien = ["c/include/blcc/codegen.h", "c/include/blcc/codegen_int.h",
              "c/src/codegen.c", "c/src/codegen_ty.c",
              "c/src/codegen_scan.c", "c/src/codegen_prologue.c",
              "c/src/codegen_tu.c", "c/src/codegen_stmt.c",
              "c/src/test_codegen.c"]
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
    # the default face must stay green with the T6a wiring in.
    _build()
    r = subprocess.run([TEST_MAIN], capture_output=True, timeout=120)
    out = r.stdout.decode("utf-8", "replace")
    assert r.returncode == 0, "C harness FAILED:\n" + out
    assert "TEST_MAIN-OK\n" in out, "harness OK marker missing:\n" + out
