"""M6e DOOR-4 (card 13552 / MC 12404.22): the called-object §8 family —
a declarator whose LAZY `__typeof__(expr)` specifier names a KNOWN
FUNCTION resolves to that function's FuncType at the reference point, and
the function-typed declarator then DECLARES A FUNCTION, never an object
(C 6.7.6.3p8 — the m6d law, COMPLETED at its new-name face); `&f` of a
function answers ONE pointer-to-function on BOTH walks (C 6.5.3.2p1).

THE WALL (defconfig re-census DOOR-1/TOP row, 356 files, exemplar
arch/x86/entry/vsyscall/vsyscall_64.o): the 5.10.274 static_call backport
in include/linux/tracepoint.h opens

	extern typeof(__traceiter_##name) __SCT__tp_func_##name;
	...
	static_call(tp_func_##name)(__data, proto);

which preprocesses (with CONFIG_TRACING) to the trampoline spelling

	({ static void * __UNIQUE_ID.. = (void *)&__SCK__..;
	   (&__SCT__tp_func_x); })(__data, nr);

— calling through the ADDRESS of a NEW name declared under a function-
typed `typeof(fn)` specifier. gcc 11.4 compiles the whole family rc0
(probes m6e-t1..t8, .tmp/m6e-build/probes/): the declarator is a
function, `&` of it is one pointer-to-function, the group value is a
call target. blcc walled EVERY face at the parse gate with the census
sentence VERBATIM —

  sema: called object is not a 'function' or a 'function pointer'
  (§8 — blcc-only: the light mirror cannot prove this target callable;
  measured rc1 twins ride the concrete scalar/struct/union/array class
  only), found 'call'

(logs/leg2-exemplar.txt — the exemplar recipe at base; RED-at-base
battery face MEASURED logs/door4-red-at-base.txt: base face 10F/3P — the
eight door legs e01..e06/e12 FAIL with the census sentence VERBATIM (×7
in the log), the collision/init twins e07/e08 and the mint-home leg e13
FAIL (the tip texts do not exist yet — the W17b RED marker shape), and
the three teeth/hold legs e09/e10/e11 are honest-GREEN both ends). Root
cause, three chained
gaps, ONE missing law (the function DESIGNATOR never had a typed view
where a TYPE was needed):
  * `_typeof_refpoint` (m6d's home) resolved ONLY operands mentioning the
    declarator's own name — `typeof(f) g` (new name) stayed LAZY, so
    `_fn_redecl_nop` (m6d's landing side, which DECLARES-A-FUNCTION for a
    resolved FuncType) never fired and the name bound as a var-with-lazy-
    TypeOf (instrument probe: scope dump after parse — logs/probe-scope.txt);
  * the light mirror's Unary-& arm types its operand through `expr_type`,
    which answers function designators None by design (the W17b doc), so
    `&f` answered None even for an ordinary `extern int f();` (measured:
    tf-af25, pinned-as-refuse at W-AF: `(&f)()` walled at base — gcc rc0);
  * the engine's `&` arm (W-AF {E}, ONE-pointer law) never sees the
    FuncType guard for a sigs designator — `_ty` of a function name rides
    the W2 VALUE arm, which ALREADY decays to Ptr(FuncType) — so the wrap
    minted Ptr(Ptr(FuncType)) and `_ind_call_ty` re-walled (face: the
    same §8 sentence, blcc-only, "target typed ... rc1 twin UNMEASURED").

Fix shape (ONE law, FOUR homes, no parallel mechanism — the brief's
W17b mirror-home lever): the reference-point home generalizes its shipped
fn-designator arm from the own-name shape to ANY plain Ident naming a
known function (the W15e/W17b slot read, index 2, at the ONE define home
— now a named helper `_define_fn_symbol` both declarator paths ride);
`_fn_redecl_nop` completes at its new-name face (loud twin for a same-
scope non-fn collision — gcc "redeclared as different kind of symbol"
MEASURED probes/m6e-t11/t12; compat law + fn_decls ride `_fn_redecl_law`
UNMOVED); the var-declarator EMIT face sends a resolved FuncType spine to
the shipped ast.FuncDecl path (the engine's ONE sigs/funcs registration);
the mirror's Unary-& arm and the engine's Unary-& arm gain the designator
face (mirror reads slot 2 — the W17b witness names it, reads count SHUT;
engine re-turns the already-decayed VALUE — `_designator_fn` mirrors
`_ident_ty`'s shadow order). An m6d RETARGET rides in the same commit,
disclosed: the W-AF battery rows tf-af25/tf-af02 MOVE refuse→pair (the
file's OWN {TF} clause: "the refusal itself stands until the {TF} mirror
arms of this same wave land"); the m6d "new name binds NOTHING" residual
retires; the W17b one-home witness names the third reader home (2+2+2
reads, define via the single helper).
"""
import os
import re
import subprocess
import sys

REPO = os.environ.get("BLCC_REPO") or os.path.dirname(
    os.path.dirname(os.path.abspath(__file__)))

CENSUS_SENTENCE = (
    "called object is not a 'function' or a 'function pointer' "
    "(\u00a78 \u2014 blcc-only: the light mirror cannot prove this target "
    "callable; measured rc1 twins ride the concrete scalar/struct/union/"
    "array class only), found 'call'")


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
    assert gr.returncode == 0, \
        "oracle must accept ({}):\n{}".format(tag, gr.stderr)
    br = blcc(["-c", str(s), "-o", str(tmp_path / (tag + ".b.o"))])
    assert br.returncode == 0, \
        "blcc must accept ({}):\n{}".format(tag, br.stderr[:400])


def loud_pair(tmp_path, tag, src, frag, gcc_must="reject"):
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    gr = gcc(["-c", str(s), "-o", str(tmp_path / (tag + ".g.o"))])
    if gcc_must == "reject":
        assert gr.returncode != 0, \
            "oracle must reject ({}):\n{}".format(tag, gr.stderr)
    else:
        assert gr.returncode == 0, \
            "oracle must accept ({}):\n{}".format(tag, gr.stderr)
    br = blcc(["-c", str(s), "-o", str(tmp_path / (tag + ".b.o"))])
    assert br.returncode == 2 and frag in br.stderr, \
        "blcc must LOUD naming '{}' ({}):\n{}".format(frag, tag,
                                                      br.stderr[:400])


# ---- freestanding run-pair (the m1 "exit IS the answer" idiom) ----------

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
    d = os.path.join(REPO, ".tmp", "itest_m6e")
    os.makedirs(d, exist_ok=True)
    return os.path.join(d, "{}.{}.out".format(tag, len(os.listdir(d))))


def _write(path, text):
    with open(path, "w") as fh:
        fh.write(text)
    return path


def blcc_asm_text(src_text, tag):
    src = _write(_fresh(tag) + ".c", src_text)
    out = _fresh(tag)
    e = dict(os.environ, PYTHONPATH=REPO, PYTHONDONTWRITEBYTECODE="1")
    r = subprocess.run([sys.executable, "-m", "blcc", src, "-o", out,
                        "--emit-asm"], cwd=REPO, capture_output=True,
                       text=True, timeout=600, env=e)
    assert r.returncode in (0, 3), \
        "blcc rc={}:\n{}".format(r.returncode, r.stderr[:600])
    return r.stdout


def _as_file(text, tag, ext=".S"):
    p = _fresh(tag) + ext
    _write(p, text)
    o = _fresh(tag) + ".o"
    r = subprocess.run(["as", "--64", p, "-o", o], capture_output=True,
                       text=True, timeout=60)
    assert r.returncode == 0, "as failed:\n" + r.stderr
    return o


def blcc_run(asm_text, tag, extra_objs=()):
    objs = [_as_file(asm_text, tag)] + list(extra_objs)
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
                        "-o", out, str(src)] + objs,
                       cwd=REPO, capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, "gcc link failed:\n" + r.stderr
    p = subprocess.run([out], capture_output=True, text=True, timeout=60)
    return p.stdout, p.returncode


def pair_exit(src_text, tag, want):
    """run-pair with exit-code law (m6d house idiom): both engines run,
    exit codes equal EACH OTHER and equal the measured `want`. The e05
    doctrine leg-shape: a TYPE-law move that would load a function slot
    instead of its address diverges HERE, not at the type gate."""
    asm = blcc_asm_text(src_text, tag)
    b_out, b_rc = blcc_run(asm, tag)   # blcc's own §6 runtime is emitted
    g_out, g_rc = gcc_run(src_text, tag)
    assert b_out == g_out, "stdout diverge:\nblcc={!r}\ngcc={!r}".format(
        b_out, g_out)
    assert b_rc == g_rc == want, "exit blcc={} gcc={} want={}".format(
        b_rc, g_rc, want)

# ---- legs ------------------------------------------------------------

# e01 THE door, MINIMAL (m6e-t1): new-name typeof declarator called
# through its address. RED at base with the census sentence VERBATIM
# (logs/door4-red-at-base.txt e01 row).
E01 = """
int f(int a, int b) { return a + b; }
extern typeof(f) g;
int h(int b) { return (&g)(1, b); }
"""


def test_m6e_e01_new_name_amp_call_twin(tmp_path):
    twin(tmp_path, "m6e_e01", E01)


# e02 the kernel trampoline shape (m6e-t2 + the AF26 asm law): the group
# callee `({…; (&tramp);})()` through an ASM-defined function — the exact
# tracepoint static_call carrier, run-pair at the exit.
E02 = """
int myfn(void);
extern typeof(myfn) tramp;
asm(".text\\n\\t.globl tramp\\ntramp:\\n\\tmov $33, %eax\\n\\tret\\n");
int myfn(void) { return 0; }
int answer(void)
{
	return ({ static void *u = (void *)0; (void)u; (&tramp); })();
}
int main(void) { return answer() == 33 ? 0 : 1; }
"""


def test_m6e_e02_trampoline_group_run_pair(tmp_path):
    pair_exit(E02.replace('int main(void) { return answer() == 33 ? 0 : 1; }',
                          'int main(void) { return answer() == 33 ? 0 : 1; }'),
              "m6e_e02", 0)


# e03 DIRECT call of the new name (m6d's disclosed residual at gcc rc0,
# volume NOW): pair-compile, then run through the asm-defined tramp.
E03 = """
int myfn(void);
extern typeof(myfn) tramp;
asm(".text\\n\\t.globl tramp\\ntramp:\\n\\tmov $33, %eax\\n\\tret\\n");
int myfn(void) { return 0; }
int answer(void) { return tramp(); }
int main(void) { return answer() == 33 ? 0 : 1; }
"""


def test_m6e_e03_new_name_direct_run_pair(tmp_path):
    pair_exit(E03, "m6e_e03", 0)


# e04 the plain-function address-of call (m6e-t7/t8; the W-AF tf-af25
# stub face): a plain `extern int f();` called through `&f` and through
# the group spelling — RUN pair, real function, args at RUN.
E04 = """
extern int f(int a, int b);
int f(int a, int b) { return a * 100 + b; }
int main(void)
{
	int r1 = (&f)(2, 3);
	int r2 = ({ (void)0; (&f); })(4, 5);
	return (r1 == 203 && r2 == 405) ? 0 : 1;
}
"""


def test_m6e_e04_plain_amp_call_run_pair(tmp_path):
    pair_exit(E04.replace("int main(void)\n{\n", "int main(void)\n{\n"),
              "m6e_e04", 0)


# e05 THE e05 doctrine leg: VALUE through the new-name typeof symbol at
# RUN (m6e-t1 m6d-e05 family): taking `&g` where g SHARES nothing with
# f's storage — a wrong-code regression (loading the function bytes)
# diverges HERE. The group returns the tramp ADDRESS; calling it runs the
# REAL f body through the function-typed declarator.
E05 = """
int f(int a, int b);
extern typeof(f) g;
asm(".text\\n\\t.globl g\\n\\t.set g, f\\n");
int f(int a, int b) { return a * 7 + b; }
int use(int b)
{
	return ({ (void)0; (&g); })(3, b);
}
int main(void) { return use(4) == 25 ? 0 : 1; }
"""


def test_m6e_e05_value_through_new_name_run_pair(tmp_path):
    pair_exit(E05, "m6e_e05", 0)


# e06 the address-of-global ride (m6e-t4): `&g` in a static initializer —
# the `.static_call_tramp = &__SCT__…` carrier shape.
E06 = """
int f(int a, int b) { return a + b; }
extern typeof(f) g;
struct k { void *tramp; void *iter; };
struct k key = { .tramp = &g, .iter = f };
int h(int b) { return ({ (void)0; (&g); })(1, b); }
int use(void) { return key.tramp != 0 && key.iter != 0; }
"""


def test_m6e_e06_address_in_static_init_twin(tmp_path):
    twin(tmp_path, "m6e_e06", E06)


# e07 same-scope collision (m6e-t11/t12 MEASURED gcc rc1): the
# redeclared-as-different-kind twin LOUDs, gcc-reject side pinned.
E07 = """
int g;
int f(int a, int b) { return a + b; }
extern typeof(f) g;
int k(void) { return g; }
"""


def test_m6e_e07_different_kind_collision_pair_loud(tmp_path):
    loud_pair(tmp_path, "m6e_e07", E07, "redeclared as different kind")


# e08 an initializer on the function declarator (m6e-t10 MEASURED gcc
# rc1 "function 'g' is initialized like a variable") — LOUD twin.
E08 = """
int f(int a, int b) { return a + b; }
extern typeof(f) g = 3;
"""


def test_m6e_e08_fn_initialized_pair_loud(tmp_path):
    loud_pair(tmp_path, "m6e_e08", E08, "initialized like a variable")


# e09 TEETH (designator judge): a fn-PTR VARIABLE's address keeps the
# TWO-pointer posture — `(&fp)(…)` is NOT a call (gcc rc1 "called object
# type is not a function or pointer to function"); a softened designator
# test would accept it rc0.
E09 = """
int f(void) { return 3; }
int answer(void)
{
	int (*fp)(void) = f;
	return (&fp)();
}
"""


def test_m6e_e09_fnptr_var_amp_still_refuses(tmp_path):
    loud_pair(tmp_path, "m6e_e09", E09, "not a 'function'")


# e10 TEETH (shadow law): a LOCAL fn-ptr named like the global function
# is NOT a designator — `&f` inside answers the local (gcc rc1 at the
# call); the engine `_designator_fn` shadow test is what keeps this loud.
E10 = """
int f(void) { return 1; }
int answer(void)
{
	int (*f)(void);
	return (&f)();
}
"""


def test_m6e_e10_shadowed_local_not_designator(tmp_path):
    loud_pair(tmp_path, "m6e_e10", E10, "not a 'function'")


# e11 the m6d export twin UNMOVED (e05-card posture): `extern typeof(f) f;`
# keeps the m6d shape — and the call still rides the DIRECT call text
# (m6d-t1 law), NOT the new FuncDecl detour: assert the emitted asm calls
# `call f`, never an indirect `call *`.
E11 = """
int f(int x) { return x + 1; }
extern typeof(f) f;
int g(int y) { return f(y); }
"""


def test_m6e_e11_export_twin_rides_direct(tmp_path):
    twin(tmp_path, "m6e_e11", E11)
    asm = blcc_asm_text(E11 + "\nint main(void){return 0;}\n", "m6e_e11a")
    lines = asm.splitlines()
    in_g = False
    direct = False
    for ln in lines:
        if ln.startswith("g:"):
            in_g = True
        elif in_g and ln and not ln[0].isspace() and ln.endswith(":"):
            in_g = False
        elif in_g and re.search(r"\bcall\b", ln):
            assert "call *" not in ln, \
                "the export twin went INDIRECT (m6d-t1 law):\n" + asm
            assert re.search(r"\bcall\s+f\b", ln), \
                "the direct call text moved:\n" + asm
            direct = True
    assert direct, "no call in g() at all:\n" + asm


# e12 the census sentence must NEVER reappear for the door shapes: the
# exemplar's own tracepoint carrier, distilled to one function — the
# VERBATIM sentence pinned as a NEGATIVE on stderr (RED-at-base face).
E12 = """
struct tracepoint_func { void *func; void *data; int prio; };
struct tracepoint { const char *name; struct tracepoint_func *funcs; };
extern struct tracepoint __tracepoint_emulate_vsyscall;
int __traceiter_emulate_vsyscall(void *__data, int nr);
extern typeof(__traceiter_emulate_vsyscall) __SCT__tp_func_emulate_vsyscall;
int trace_emulate_vsyscall(int nr)
{
	struct tracepoint_func *it_func_ptr;
	void *__data;
	it_func_ptr = ({ (void)0;
		((struct tracepoint_func *)((void *)&__tracepoint_emulate_vsyscall)); });
	if (!it_func_ptr)
		return 0;
	while (1) {
		__data = it_func_ptr->data;
		({ static void *addr = (void *)0; (void)addr;
		   (&__SCT__tp_func_emulate_vsyscall); })(__data, nr);
		it_func_ptr++;
		if (!it_func_ptr->func)
			break;
	}
	return 1;
}
int main(void) { return trace_emulate_vsyscall(2) == 1 ? 0 : 1; }
"""


def test_m6e_e12_tracepoint_carrier_no_census_wall(tmp_path):
    s = tmp_path / "m6e_e12.c"
    s.write_text(E12)
    br = blcc(["-c", str(s), "-o", str(tmp_path / "m6e_e12.b.o")])
    assert CENSUS_SENTENCE not in br.stderr, \
        "the census wall sentence REAPPEARED for the door shape:\n" \
        + br.stderr[:500]
    assert br.returncode == 0, \
        "the door carrier moved off rc0 (different face?):\n" \
        + br.stderr[:500]
    gr = gcc(["-c", str(s), "-o", str(tmp_path / "m6e_e12.g.o")])
    assert gr.returncode == 0, "oracle: " + gr.stderr[:400]


# e13 ONE-HOME guard: the widened fn symbol's tuple mints in the named
# helper `_define_fn_symbol` only (the W17b witness pins readers and the
# call-shape; this leg pins the MINT itself for the door's declarator
# path). Text-level, like the m6d one-homes.
def test_m6e_e13_define_mint_one_home():
    src = open(os.path.join(REPO, "blcc", "parser", "parser_core.py"),
               encoding="utf-8").read()
    assert src.count('self.define(name, ("fn"') == 1, \
        "the widened fn-symbol tuple must MINT at ONE home; more than " \
        "one `self.define(name, (\"fn\"...` text is the two-homes plant"
    helper = src.split("def _define_fn_symbol", 1)[1]
    helper = helper.split("\n    def ", 1)[0]
    assert 'self.define(name, ("fn", fty.ret, fty), pos)' in helper, \
        "the single mint is the named helper's body"
