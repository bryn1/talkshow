"""M6d DOOR-3 (card 13538 / MC 12404.21): the ICE RecursionError family —
`__typeof__(expr)` specifiers that MENTION the declaration's own declarator
resolve at the REFERENCE POINT (C 6.2.1p6: the scope of a declared
identifier begins JUST AFTER its declarator — W-AS COMMIT-1's own sentence;
the same home that law already ships for initializers), and every DEFERRED
materialization ride (parser mirror + engine twin) answers a self-cycle with
the shipped LOUD direction, never a raw RecursionError.

THE WALL (defconfig re-census DOOR-1 row, 491 files): kernel 5.10
include/linux/export.h:98 ___EXPORT_SYMBOL opens with

	extern typeof(sym) sym;

— the declarator name IS the typeof reference. gcc 11.4 resolves the
specifier against the OUTER symbol (the declarator is not in scope yet):
`extern typeof(intel_pt_validate_cap) intel_pt_validate_cap;` (exemplar
arch/x86/events/intel/pt.c:81, the exact base wall VERBATIM-pinned in leg
e01) is a legal RE-DECLARATION of the function, rc0. blcc stored the lazy
`ast.TypeOf` node as the var's type; the deferred materializer (the Ident
TypeOf arm of the light mirror, engine twin TypeMap._untype) re-resolved
`ty.expr` against the POST-binding scope, where `sym` looks up to the
self-referential entry — `expr_type(ty.expr)` at parser_core.py:1162
recursed ×980 into `RecursionError: maximum recursion depth exceeded while
calling a Python object` (traceback probe .tmp/m6d-build/logs/probe-tb.txt:
the pure 1-frame cycle; probe-cycle.py names the ident and site). The 706
corpus never exercised the law: the march-tier !CONFIG_MODULES face expands
__EXPORT_SYMBOL to NOTHING (export.h:121-130); defconfig MODULES=y turns
___EXPORT_SYMBOL on — a crash family the corpus never reached.

  MEASURED gcc 11.4 law (this card's probes, .tmp/m6d-build/probes/,
  kernel REC -std=gnu89 -Os -fno-pic -m64):
    exptypeof1 `int f(int);… extern typeof(f) f; int g(int y){return f(y);}`
             rc0 — and the call rides DIRECT (`call f`, probes/m6d-t1
             O0-vs-O0 text pair: no decay, no indirection).
    m6d-t2   data twin: `struct S s; extern typeof(s) s; … s.a` rc0 — the
             §2.8 one-object re-declaration posture UNMOVED.
    m6d-t3   `typeof(f) *p = f;` rc0 — `typeof(f)` IS the function type
             (NO decay); the W2 VALUE law's decay is a different position.
    m6d-t4   mutual self-type `typeof(y) x = 1; typeof(x) y = 2;` LOUD:
             rc1 `'y' undeclared here (not in a function)` — the reference
             point has nothing to resolve; blcc answers rc2 NAMING the
             cycle (pair-LOUD), NEVER an ICE (the W-K doctrine).
    m6d-t5   `typeof(q) v;` (q declared LATER) rc1 — blcc's shipped §8
             wall posture UNMOVED (the wgF08 pinned face family).
    m6d-t6   `__auto_type v = v;` rc1 `'v' undeclared` — blcc pair-LOUD.

Fix shape (ONE class, three homes, no second law): the parser resolves the
REFERENCE-POINT shape at the ONE declarator home (`_typeof_refpoint`,
NARROWED to operands that MENTION the declarator's name — the W-AG
test_core_m4wag1.py array-face plant witness keeps its pinned LAZY face
UNMOVED, the wgF08 over-lax face UNMOVED, operands that do not mention the
declarator never enter the door); the identity-cycle guard rides BOTH
deferred mirror arms (expr + auto) and the engine `_untype`. An operand the
mirror cannot answer at the reference point rides LAZY — §2.12 safe
direction, NEVER a guessed type.
"""
import os
import subprocess
import sys

REPO = os.environ.get("BLCC_REPO") or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def blcc(args):
    e = dict(os.environ, PYTHONPATH=REPO, PYTHONDONTWRITEBYTECODE="1")
    return subprocess.run([sys.executable, "-m", "blcc"] + list(args),
                          capture_output=True, text=True, timeout=600,
                          cwd=REPO, env=e)


def gcc(args):
    return subprocess.run(["gcc", "-std=gnu89", "-Os", "-fno-pic", "-m64"]
                          + list(args),
                          capture_output=True, text=True, timeout=120)


def twin(tmp_path, tag, src):
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    gr = gcc(["-c", str(s), "-o", str(tmp_path / (tag + ".g.o"))])
    assert gr.returncode == 0, "oracle must accept ({}):\n{}".format(tag, gr.stderr)
    br = blcc(["-c", str(s), "-o", str(tmp_path / (tag + ".b.o"))])
    assert br.returncode == 0, "blcc must accept ({}):\n{}".format(tag, br.stderr[:400])


def loud_pair(tmp_path, tag, src, frag, gcc_must="reject"):
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    gr = gcc(["-c", str(s), "-o", str(tmp_path / (tag + ".g.o"))])
    if gcc_must == "reject":
        assert gr.returncode != 0, "oracle must reject ({}):\n{}".format(tag, gr.stderr)
    else:
        assert gr.returncode == 0, "oracle must accept ({}):\n{}".format(tag, gr.stderr)
    br = blcc(["-c", str(s), "-o", str(tmp_path / (tag + ".b.o"))])
    assert br.returncode == 2 and frag in br.stderr, \
        "blcc must LOUD naming '{}' ({}):\n{}".format(frag, tag, br.stderr[:400])


# -- freestanding run-pair (test_asm_m1 §"exit IS the answer" idiom, local copy)
RUNTIME_S = """    .text
    .globl _start
_start:
    call main
    movl %eax, %edi
    jmp _sys_exit
    .globl _sys_write
_sys_write:
    movl $1, %eax
    syscall
    ret
    .globl _sys_exit
_sys_exit:
    movl $60, %eax
    syscall
    hlt
"""


def _fresh(tag):
    d = os.path.join(REPO, ".tmp", "itest_m6d")
    os.makedirs(d, exist_ok=True)
    return os.path.join(d, "{}.{}.out".format(tag, len(os.listdir(d))))


def _write(path, text):
    with open(path, "w") as fh:
        fh.write(text)
    return path


def blcc_asm_text(src_text, tag, compile_only=False):
    # m1 law: --emit-asm prints the asm on STDOUT (-o takes the binary).
    src = _write(_fresh(tag) + ".c", src_text)
    out = _fresh(tag)
    args = [sys.executable, "-m", "blcc"]
    if compile_only:
        args.append("-c")
    e = dict(os.environ, PYTHONPATH=REPO, PYTHONDONTWRITEBYTECODE="1")
    r = subprocess.run(args + [src, "-o", out, "--emit-asm"], cwd=REPO,
                       capture_output=True, text=True, timeout=600, env=e)
    assert r.returncode in (0, 3), \
        "blcc rc={}:\n{}".format(r.returncode, r.stderr[:600])
    return r.stdout


def _as(asm_text, tag):
    p = _fresh(tag) + ".S"
    _write(p, asm_text)
    o = _fresh(tag) + ".o"
    r = subprocess.run(["as", "--64", p, "-o", o], capture_output=True,
                       text=True, timeout=60)
    assert r.returncode == 0, "as failed:\n" + r.stderr
    return o


def _as_file(text, tag, ext=".S"):
    p = _fresh(tag) + ext
    _write(p, text)
    o = _fresh(tag) + ".o"
    r = subprocess.run(["as", "--64", p, "-o", o], capture_output=True,
                       text=True, timeout=60)
    assert r.returncode == 0, "as failed:\n" + r.stderr
    return o


def blcc_run(asm_text, tag, extra_objs=()):
    objs = [_as(asm_text, tag)] + list(extra_objs)
    out = _fresh(tag)
    r = subprocess.run(["ld", "-static", "-e", "_start", "-o", out] + objs,
                       cwd=REPO, capture_output=True, text=True, timeout=60)
    assert r.returncode == 0, "ld failed (blcc side):\n" + r.stderr
    p = subprocess.run([out], capture_output=True, text=True, timeout=60)
    return p.stdout, p.returncode


def gcc_run(src_text, tag, extra_srcs=()):
    src = _write(_fresh(tag) + ".c", src_text)
    rt = _as_file(RUNTIME_S, tag + "_rt")
    objs = [rt] + [_as_file(t, tag + "_t%d" % i)
                   for i, t in enumerate(extra_srcs)]
    out = _fresh(tag)
    r = subprocess.run(["gcc", "-O0", "-w", "-static", "-nostdlib",
                        "-ffreestanding", "-e", "_start",
                        "-o", out, src] + objs,
                       cwd=REPO, capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, "gcc link failed:\n" + r.stderr
    p = subprocess.run([out], capture_output=True, text=True, timeout=60)
    return p.stdout, p.returncode


def pair_exit(src_text, tag, want):
    """run-pair with exit-code law: both engines run, stdout byte-equal,
    exit codes equal EACH OTHER and equal the measured `want`."""
    asm = blcc_asm_text(src_text, tag)
    b_out, b_rc = blcc_run(asm, tag)   # blcc's own §6 runtime is emitted
    g_out, g_rc = gcc_run(src_text, tag)
    assert b_out == g_out, "stdout diverge:\nblcc={!r}\ngcc={!r}".format(b_out, g_out)
    assert b_rc == g_rc == want, "exit blcc={} gcc={} want={}".format(b_rc, g_rc, want)


# ---------------------------------------------------------------------------
# e01: THE door — the ___EXPORT_SYMBOL first line VERBATIM as export.h:98
# spells it, over a real function, plus the later call (pt.c:73-88 shape:
# `extern typeof(intel_pt_validate_cap) intel_pt_validate_cap;` at :81 is
# the base ICE site, the pt_pmu-less call at :86 is what typed it). At base
# this leg is RED with the EXACT census sentence (logs/door3-red-at-base.txt
# pins rc2 + "parse: internal compiler error, found 'RecursionError:
# maximum recursion depth exceeded while calling a Python object'").

EXPORT_TWIN = """
typedef unsigned int u32;
enum caps { CAP_A, CAP_B };
extern u32 table[8];
u32 the_cap(u32 *caps, enum caps capability)
{
	return caps[capability];
}
extern typeof(the_cap) the_cap;
u32 hw_cap(enum caps cap)
{
	return the_cap(table, cap);
}
"""


def test_m6d_e01_export_symbol_twin_accepts(tmp_path):
    twin(tmp_path, "m6d_e01", EXPORT_TWIN)


def test_m6d_e02_call_rides_direct_pair(tmp_path):
    # the VALUE law at run time: the call through the exported symbol lands
    # on the function (both engines exit 7); the TEXT face pins `call f`
    # DIRECT — gcc's face at probes/m6d-t1, no indirection, no decay.
    src = """
int f(int x) { return x + 3; }
extern typeof(f) f;
int main(void) { return f(4); }
"""
    pair_exit(src, "m6d_e02", 7)
    asm = blcc_asm_text(src, "m6d_e02t", compile_only=True)
    assert "call f" in asm, "the call moved off DIRECT form:\n" + asm


def test_m6d_e03_data_reexport_twin(tmp_path):
    # the DATA twin (EXPORT_SYMBOL of an object): `extern typeof(s) s;`
    # over a defined struct is the §2.8 one-object RE-DECLARATION — the
    # engine's shipped `extern … continue` arm rides UNMOVED (m6d-t2 rc0).
    twin(tmp_path, "m6d_e03", """
struct S { int a; } s;
extern typeof(s) s;
int use(void) { return s.a; }
""")


def test_m6d_e04_typeof_fn_no_decay(tmp_path):
    # `typeof(f)` IS the function type (m6d-t3): the pointer declarator
    # `typeof(f) *p = f;` and the assignment face ride; NO decay happened
    # at the specifier (a decayed spelling would make *p a pointer-to-
    # pointer and gcc rc1's the init — rc0 here is the no-decay witness).
    twin(tmp_path, "m6d_e04", """
int f(void) { return 1; }
typeof(f) *p = f;
int (*q)(void);
int init(void) { q = f; return q(); }
""")


def test_m6d_e05_runpair_value_through_export(tmp_path):
    # the VALUE law after the re-export (m6d-t10 measured rc0): `q = f;`
    # still DECAYS through the shipped sigs arm — the fn symbol must NOT
    # be clobbered by an object entry (the RED-at-refpoint-only family:
    # with a ("var", FuncType) bind this ride compiled to a SEGFAULT at
    # run, caught by this very leg). At base the ident typed the lazy
    # self-TypeOf and the mirror ICE'd. Pair: both engines exit 1.
    pair_exit("""
int f(void) { return 1; }
extern typeof(f) f;
int (*q)(void);
int main(void) { q = f; return q(); }
""", "m6d_e05", 1)


def test_m6d_e06_local_extern_twin(tmp_path):
    # the same shape spelled INSIDE a function body (the extern-declarator
    # home; the W-AS define gate excludes externs, so the post-binding
    # scope never carries the self entry — honest both-ends posture).
    twin(tmp_path, "m6d_e06", """
int h(int x) { return x; }
int use(void)
{
    extern typeof(h) h;
    return h(2);
}
""")


# -- e07..e10: postures the law must NOT move (or moves pair-LOUD).
def test_m6d_e07_mutual_cycle_pair_loud(tmp_path):
    # m6d-t4: gcc rc1 `'y' undeclared here (not in a function)` — the
    # reference point has nothing to resolve. RED at base: this ride DIED
    # in the engine `_untype` RecursionError (the 'asm:'-phase ICE). Now
    # PAIR-LOUD NAMING the cycle.
    loud_pair(tmp_path, "m6d_e07", """
typeof(y) x = 1;
typeof(x) y = 2;
int use(void) { return y; }
""", "circular typeof dependency")


def test_m6d_e08_forward_typeof_wall_unmoved(tmp_path):
    # m6d-t5: `typeof(q)` over a LATER declaration — gcc rc1, blcc's
    # shipped §8 wall sentence UNMOVED (the wgF08 pinned face family;
    # honest both-ends GREEN — the posture the fix must not touch).
    loud_pair(tmp_path, "m6d_e08", """
typeof(q) v;
int q(void) { return 1; }
int use(void) { return v(); }
""", "no declaration for callable")


def test_m6d_e09_self_auto_pair_loud(tmp_path):
    # m6d-t6: `__auto_type v = v;` — gcc rc1 `'v' undeclared`; the guard
    # answers the shipped undeclared LOUD, never an ICE.
    loud_pair(tmp_path, "m6d_e09", """
int m(void) { __auto_type v = v; return v; }
""", "'v' undeclared")


def test_m6d_e10_array_expr_face_stays_lazy(tmp_path):
    # THE one-home plant witness (test_core_m4wag1.py) at M6d bytes: the
    # EXPR form over an ARRAY operand whose declarator name is DIFFERENT
    # (v10a vs a10x) never enters the reference-point door — the pinned
    # refusal sentence rides UNMOVED. If the fix ever widens past the
    # self-mentioning shape, this row goes RED beside its wag1 twin.
    src = ("typedef unsigned long u64;\n"
           "static u64 a10x[4];\n"
           "__typeof__(a10x) v10a = { 1, 2, 3, 4 };\n"
           "int answer(void){ return (int)(v10a[2] == 3 && v10a[0] == 1 "
           "? 3 : 4); }\n")
    s = tmp_path / "m6d_e10.c"
    s.write_text(src)
    br = blcc(["-c", str(s), "-o", str(tmp_path / "m6d_e10.o")])
    assert br.returncode == 2 and "cannot load a 32-byte value" in br.stderr, \
        "the array EXPR face MOVED (rc=%d):\n%s" % (br.returncode,
                                                    br.stderr[:300])


def test_m6d_e11_later_extern_self_pair_loud(tmp_path):
    # the DEFERRED self face with NO outer symbol: `extern typeof(z) z;`
    # where z stands for nothing (gcc rc1 'z undeclared here'). At base the
    # materializer self-recursed (RED, 'parse:'-phase ICE); now the guard
    # answers the shipped §8 LOUD (the mirror cannot type the operand →
    # §2.12 safe direction → the call gate walls pair-LOUD).
    loud_pair(tmp_path, "m6d_e11", """
extern typeof(z) z;
int use(void) { return z(); }
""", "no declaration for callable")


def test_m6d_e12_reexport_unchanged_pair(tmp_path):
    # the plain §2.8 twin WITHOUT typeof (`extern int v;` over a defined
    # int) rides UNMOVED — the re-declaration law this fix must not
    # disturb; value pairs at run (2 + 40 = 42).
    pair_exit("""
int v = 2;
extern int v;
int main(void) { return v + 40; }
""", "m6d_e12", 42)
