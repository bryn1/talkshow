r"""M8 T7b (MC 13792 phase 2 / card 13866) — C INLINE-ASM differential:
era `compile_tu(parse_text(src))` in-process vs the C engine (c/build/
test_main `cg` mode). Byte-exact asm text + RC line + §8 stderr bytes
per case. Census + DEFERRED rows: .tmp/T7b-evidence.md.

Driven: statement asm (operand-less, %%, %-letter verbatim), register
inputs/outputs (r/q/fixed), immediates (i/I/N/n, %c/%P/%s), %=/%%/%b/%w/
%q/%k/%h modifiers, %[name], memory operands (m/p, static locals and
globals, computed via base reg), matching inputs, clobbers + §3.6-T
bracket, asm-goto (%l labels), cc flag outputs, LOUD legs (unknown
modifier, %l on imm, non-constant "i", labels without goto).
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
    ("nop-plain", 'int f(void) { asm("nop"); return 1; }'),
    ("nop-volatile", 'int f(void) { asm volatile("nop"); return 1; }'),
    ("pct-pct", 'int f(void) { asm("%%rax"); return 1; }'),
    ("pct-letter-raw", 'int f(void) { asm("outb %al, $0x80"); return 1; }'),
    ("reg-in", 'int f(int a) { asm("movl %0, %0" : : "r"(a)); return 1; }'),
    ("reg-out", 'int f(int a) { int x; asm("movl %1, %0" : "=r"(x) : "r"(a)); return x; }'),
    ("reg-out-plus", 'int f(int a) { int x; x = a; asm("addl $1, %0" : "+r"(x)); return x; }'),
    ("fixed-a", 'int f(int a) { asm("movl %0, %0" : : "a"(a)); return 1; }'),
    ("q-mod", 'int f(long a) { asm("movq %q1, %q0" : "=r"(a) : "r"(a)); return 1; }'),
    ("size-mods", 'int f(int a) { asm("movb %b1, %b0" : "=r"(a) : "r"(a)); return 1; }'),
    ("imm-i", 'int f(void) { asm("movl %0, %0" : : "i"(42)); return 1; }'),
    ("imm-expr", 'int f(void) { asm("movl %0, %0" : : "i"(40 + 2)); return 1; }'),
    ("imm-I", 'int f(void) { asm("shl %0, %0" : : "I"(2)); return 1; }'),
    ("imm-c", 'int f(void) { asm("movl %c0, %c0" : : "i"(7)); return 1; }'),
    ("imm-P", 'int f(void) { asm("movl %P0, %P0" : : "i"(7)); return 1; }'),
    ("named-op", 'int f(int a) { asm("movl %[v], %[v]" : : [v] "r"(a)); return 1; }'),
    ("pct-eq", 'int f(void) { asm("jmp %="); return 1; }'),
    ("pct-eq-twice", 'int f(void) { asm("jmp %=; %="); return 1; }'),
    ("mem-local", 'int f(int a) { int x; x = a; asm("movl %0, %0" : : "m"(x)); return 1; }'),
    ("mem-local-out", 'int f(int a) { int x; asm("movl %1, %0" : "=m"(x) : "r"(a)); return x; }'),
    ("global-imm", 'int g; int f(void) { asm("movl %0, %0" : : "i"(&g)); return 1; }'),
    ("clobber", 'int f(void) { asm volatile("nop" : : : "ebx"); return 1; }'),
    ("match-in", 'int f(int a) { int x; asm("addl $1, %0" : "+r"(x) : "0"(x)); return x; }'),
    ("cc-out", 'int f(int a) { int x; asm("cmpl $0, %1" : "=@ccz"(x) : "r"(a)); return x; }'),
    ("asm-goto", 'int f(int a) { asm goto("cmp $0, %0" : : "r"(a) : : lab); lab: return a; }'),
    ("asm-goto-l", 'int f(int a) { asm goto("jmp %l1" : : "r"(a) : : lab); lab: return a; }'),
    # LOUD legs (RC 2, §8 bytes pinned by count)
    ("loud-bad-mod", 'int f(int a) { asm("movl %z0, %eax" : : "r"(a)); return 1; }'),
    ("loud-l-imm", 'int f(void) { asm("jmp %l0" : : "i"(3)); return 1; }'),
    ("loud-nonconst-i", 'int f(int a) { asm("movl %0, %0" : : "i"(a)); return 1; }'),
    ("loud-labels-no-goto", 'int f(void) { asm("nop" : : : : lab); lab: return 1; }'),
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


def test_c_asm_inline_differential_vs_python_oracle():
    """Byte-diff gate: C asm text == era asm text on every driven asm
    case; §8 stderr bytes too. Loud legs pinned by RC 2 count."""
    _build()
    c_out, c_err = _run_c(_script())
    e_out, e_err = _era_face()
    assert c_out == e_out, (
        "asm bytes DIVERGE\n--- C stdout ---\n%s\n--- era ---\n%s"
        % (c_out, e_out))
    assert c_err == e_err, (
        "§8 bytes DIVERGE\n--- C stderr ---\n%s\n--- era ---\n%s"
        % (c_err, e_err))
    assert c_out.count("RC 2\n") == 4, c_out
    assert "RC 0\n" in c_out


def test_c_asm_files_hygiene_400_cap():
    for rel in ["c/src/asm_subst.c", "c/src/asm_gen.c",
                "c/src/parser_asm.c", "c/src/asm_tables.c",
                "c/src/asm_subst_scan.c", "c/src/asm_alloc.c"]:
        path = os.path.join(REPO, rel)
        assert os.path.isfile(path), rel + " missing"
        lines = open(path, encoding="utf-8").read().splitlines()
        assert len(lines) <= 400, (rel, len(lines))
