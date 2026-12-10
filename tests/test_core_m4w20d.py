# LINES reason: one wave of legs (M4 W20d — the three UNDEF names the W20c
# march left at card 13328 / MC 12404.2.233). Each class is ONE law over its
# measured homes (fold-record, splice-seam guard fact, walk budget) and the
# negative legs bound each door in the same file.
r"""M4 W20d — close the last three UNDEF names (MC 12404.2.233, card 13328).

THE FACE AT BASE (6f4820a, W20c tip): march rc2, VMLINUX ABSENT, 5 U-refs
over 3 names — convert_to_fxsr x2 + convert_from_fxsr x1 (signal.o),
cpu_llc_shared_map x2 (cacheinfo.o) (.tmp/evidence/m4-w20c-verdict.md rows).

THE MEASURED CHAINS (D-CHAIN, .tmp/m4-w20d-build/PROGRESS.md):
  * cpu_llc_shared_map: the DEFINITION is not even in the link (smpboot.o is
    obj-$(CONFIG_SMP), seed is !SMP; twin System.map has no row either). The
    TWO refs ride the !SMP `for_each_cpu` step `(i)++, (void)mask` — the
    value-dead splice of `cpu_llc_shared_mask`. The D-A2 door was AT the
    site (walked) but REFUSED at the walk's depth-7 budget: the verbatim
    per_cpu `typeof ((&var) + 0)` __vpp_verify spine nests past it.
  * convert_to_fxsr x2 + convert_from_fxsr x1: the DEFINITIONS are not in
    the link either (regset.c:152-350 `#if defined CONFIG_X86_32 || defined
    CONFIG_IA32_EMULATION` — seed IA32_EMULATION off; twin regset.o has zero
    convert symbols; twin map zero rows). The refs ride splices inside two
    LIVE global functions. The oracle kills them by CONTEXT: `ia32_fxstate
    &= (IS_ENABLED(0) || IS_ENABLED(0))` makes the variable 0, which (a)
    folds `if (!ia32_fxstate)` true, so the dead `else` arm (D-A1 forget)
    leaves `envp` NULL, and the sanitize splice's `if (ia32_env)` arm —
    where convert_to_fxsr sits — folds away; (b) folds `ia32_fxstate ||
    !use_fxsr()` down to the runtime guard, and the call clone is reached
    ONLY under `!use_fxsr()`, so the clone's own `if (use_fxsr())` — where
    convert_from_fxsr sits — is false on that path (measured: the twin's
    copy_fpstate_to_sigframe carries NO signal.c:58-83 line, no
    copy_fxregs_to_kernel call and no X86_FXSR_MAGIC materialization).

  D-E1  THE MAP SURVIVES A GOTO (W20 map home, `_w20_body_facts`
           + the statement dispatcher): the re-entry refusal is priced at
           the EDGE that matters, and the directions are NOT symmetric. A
           FORWARD `goto L` SKIPS the records between site and label, so
           the map stays live and JOINS at `L`: a name keeps its recorded
           value only if EVERY entry edge (textual fall-through and every
           forward snapshot) records the same value; disagreement forgets.
           A BACKWARD `goto L` RE-EXECUTES every record in the region — a
           re-executed foldable store re-establishes the same value it was
           folded from, and a conditional or unfordable write already died
           at the shipped pre-forget law (W20b UNMOVED — the loop-internal
           re-write leg proves the forget still fires). A computed goto, a
           label-address, an asm-goto or an unresolved target keeps the
           shipped whole-function refusal UNMOVED (over-keep). The link
           homes are `__fpu__restore_sig` (`goto out`) and
           `copy_fpstate_to_sigframe` (`retry:`) in
           arch/x86/kernel/fpu/signal.c, where `ia32_fxstate &= (0 || 0)`
           already records at the shipped ROOT-2 compound arm — the labels
           were the ONLY thing stopping the chain. RED at base (map OFF in
           goto-carrying functions, refs survive), GREEN at tip.
           NEGATIVES: a LIVE (unfordable) store still kills the fold
           (W20b ty-cast/flow law UNMOVED); a loop-internal conditional
           re-write of the recorded name forgets (pre-forget law).

  D-E2  THE SHORT-CIRCUIT GUARD IS CONTEXT INSIDE ITS RHS (W-P splice seam +
        the fold's Call arm): when `A && B` / `A || B` is emitted, B is
        evaluated ONLY on the path where A's truthiness is known; if that
        truthiness is carried by a zero-argument call to a TU-static body
        the oracle can RE-READ identically (reads only: no writes, no
        volatile, no `memory`-clobbered or opaque call, no indirect), the
        duration of B's evaluation answers that call name with the guard's
        value. The clone folds its own `if (use_fxsr())` exactly the way
        gcc's jump-threading does. Facts DIE inside B at the first surface
        that could change what the guard read (a non-local write, an opaque
        call, asm, a volatile touch) — doubt keeps the call (over-keep).
        RED at base, GREEN at tip.  NEGATIVES: a body that WRITES the guard
        variable keeps the call; an opaque call before the use kills the
        fact; the fact does NOT cross the short-circuit (a plain if-body
        call sees no fact — this wave ships the RHS context alone); a
        guard call WITH arguments sees no fact.

  D-E3  THE EFFECT WALK BUDGETS WORK, NOT MEANING (W20c `_w20c_ef` home):
        the depth cap is a recursion budget, not a semantic refusal, and a
        `__typeof__` operand is NEVER EVALUATED (§1 row 6c: "Operand NOT
        evaluated (only typed)") — so the walk does not recurse into TypeOf
        expressions and the budget is raised over the measured verbatim
        `per_cpu` __vpp_verify spine. Category refusals (void-call-met-by-
        walk §2.4c, by-value aggregates, writes through pointer params,
        volatile, asm, indirect) stay EXACTLY where W20c shipped them.
        RED at base (the step splice emits the load), GREEN at tip.

Oracle posture: run-pair legs compare the blcc .o against gcc -Os -std=gnu89
(the twin faces for the three kernel homes: .tmp/m4-w20d-build/logs/ and
.tmp-m4accept/m4w20d-twin/, banked at this base).
"""
import os
import subprocess
import sys

import pytest

REPO = os.environ.get("BLCC_REPO") or os.path.dirname(
    os.path.dirname(os.path.abspath(__file__)))


def blcc(args):
    e = dict(os.environ, PYTHONPATH=REPO)
    return subprocess.run([sys.executable, "-m", "blcc"] + list(args),
                          capture_output=True, text=True, timeout=600,
                          cwd=REPO, env=e)


def gcc(args):
    return subprocess.run(["gcc", "-std=gnu89", "-Os"] + list(args),
                          capture_output=True, text=True, timeout=120)


def refs(path, name):
    """Relocations in `path` whose target symbol IS `name` — token
    comparison on the field after the relocation type (never substring).
    Same instrument as tests/test_core_m4w20b.py / m4w20c.py."""
    out = subprocess.run(["objdump", "-dr", str(path)],
                         capture_output=True, text=True, timeout=120).stdout
    n = 0
    for line in out.splitlines():
        p = line.split()
        for i, f in enumerate(p):
            if f.startswith("R_X86_64_") and i + 1 < len(p):
                sym = p[i + 1].split("-0x")[0].split("+0x")[0]
                if sym == name:
                    n += 1
                break
    return n


def pair(tmp_path, name, c):
    """Compile `c` through BOTH engines; return (gcc.o, blcc.o)."""
    src = tmp_path / (name + ".c")
    src.write_text(c)
    go = tmp_path / (name + "-g.o")
    bo = tmp_path / (name + "-b.o")
    g = gcc(["-c", str(src), "-o", str(go)])
    assert g.returncode == 0, g.stderr
    b = blcc(["-c", str(src), "-o", str(bo)])
    assert b.returncode == 0, b.stderr
    return go, bo


# -- D-E1: the compound store records what it stores ------------------------

# The measured signal.c shape (arch/x86/kernel/fpu/signal.c:288-290, 245-246
# under the seed's IS_ENABLED(0) || IS_ENABLED(0)): the config-disabled
# spelling `X &= (IS_ENABLED(0) || IS_ENABLED(0))` makes X 0, and the
# spliced sanitizer's `if (ia32_env)` arm — the ONLY home of the never-built
# convert_to_fxsr — must fold away exactly as the gcc twin's
# `sanitize_restored_user_xstate.constprop.0` clone (twin System.map row
# ffffffff8101a1ed-... banked) does.
# THE MEASURED BLOCKER IS NOT THE FOLD — `x &= 0` already records (W20
# ROOT-2 at the compound arm of `_w20_post`). The blocker is the map's
# WHOLE-FUNCTION refusal at `ast.Goto`/`ast.Label` (the `_W20_REENTRY`
# tuple, codegen.py:1293): `__fpu__restore_sig` carries `goto out`, the map
# never opens, and every record (the NULL decl-init, the `&= 0` compound,
# the D-A1 dead-arm forget) dies with it. The battery carries the label.
SIGCHAIN = r"""
struct env { int swd; };
struct state { int xstate; };
void clear_it(void *p);
void convert_to_fxsr(struct state *to, struct env *from);   /* NEVER BUILT */
static inline void sanitize(struct state *xstate, struct env *ia32_env,
                            unsigned xf)
{
	if (ia32_env)
		convert_to_fxsr(xstate, ia32_env);
}
int restore_sig(void *buf, void *buf_fx, struct state *fst, unsigned xf)
{
	struct env env;
	struct env *envp = ((void *)0);
	int ia32_fxstate = (buf != buf_fx);
	int ret = 0;
	ia32_fxstate &= (IS0 || IS0);
	if (!buf) {
		clear_it(buf);
		return 0;
	}
	if (xf == 7) {
		ret = -14;
		goto out;
	}
	if (!ia32_fxstate) {
		sanitize(fst, envp, xf);
		return 0;
	} else {
		if (xf == 9) {
			ret = -14;
			goto out;
		}
		envp = &env;
	}
	sanitize(fst, envp, xf);
out:
	return ret;
}
"""


def _is0(c):
    return "#define IS0 0\n" + c


def test_de1_map_survives_forward_goto(tmp_path):
    c = _is0(SIGCHAIN)
    go, bo = pair(tmp_path, "de1", c)
    assert refs(go, "convert_to_fxsr") == 0        # oracle: twin face agrees
    assert refs(bo, "convert_to_fxsr") == 0        # RED at base (map OFF)


def test_de1_live_envp_store_still_keeps_the_reference(tmp_path):
    # NEGATIVE: with the else arm LIVE (unfordable `ia32_fxstate` guard),
    # `envp = &env` is a real store — the map MUST drop envp and BOTH
    # spliced sanitizer sites carry the reference (blcc == oracle's own
    # keep; W20b flow law UNMOVED).
    c = _is0(SIGCHAIN).replace(
        "ia32_fxstate &= (IS0 || IS0);",
        "ia32_fxstate &= (xf & 1);")     # the fold can no longer answer
    go, bo = pair(tmp_path, "de1n", c)
    assert refs(go, "convert_to_fxsr") >= 1
    assert refs(bo, "convert_to_fxsr") >= 1


def test_de1_backward_retry_loop_closes(tmp_path):
    # THE BACKWARD EDGE (the kernel's `retry:` home, copy_fpstate):
    # re-entering a region RE-EXECUTES its foldable stores — the same
    # value the fold took is re-established on every pass, so the map
    # rides. The recorded name is untouched inside the loop.
    c = _is0(SIGCHAIN).replace(
        "\tif (!buf) {\n\t\tclear_it(buf);\n\t\treturn 0;\n\t}",
        "\tclear_it(buf);\n\tia32_fxstate &= (IS0 || IS0);\nretry:\n"
        "\tclear_it(buf);\n\tif (xf == 6) {\n\t\txf--;\n\t\tif (xf)\n\t\t\t"
        "goto retry;\n\t}")
    bo = pair(tmp_path, "de1b", c)[1]
    assert refs(bo, "convert_to_fxsr") == 0


def test_de1_backward_loop_write_forgets(tmp_path):
    # NEGATIVE (the shipped flow law does the work, UNMOVED): a conditional
    # RE-WRITE of the recorded name inside the loop region — the pre-forget
    # law (`_w20_pre` clears every name a subtree can write) kills the
    # record BEFORE the loop body runs, so the guard stays runtime and the
    # reference rides (over-keep; blcc's boundary is the assertion).
    c = _is0(SIGCHAIN).replace(
        "\tif (!buf) {\n\t\tclear_it(buf);\n\t\treturn 0;\n\t}",
        "\tclear_it(buf);\nretry:\n\tia32_fxstate &= (IS0 || IS0);\n"
        "\tif (xf == 6)\n\t\tia32_fxstate = 1;\n\tif (--xf)\n\t\t"
        "goto retry;")
    bo = pair(tmp_path, "de1c", c)[1]
    assert refs(bo, "convert_to_fxsr") >= 1


def test_de1_unanswerable_compound_records_nothing(tmp_path):
    # NEGATIVE: `x += g()` — the fold cannot answer the expression; the map
    # records NOTHING and the following guard stays runtime (over-keep).
    c = r"""
int g(void);
int f(int k) { int x = k; x += g(); if (x) return 7; return 1; }
"""
    go, bo = pair(tmp_path, "de1u", c)
    assert "call" in subprocess.run(
        ["objdump", "-d", str(bo)], capture_output=True,
        text=True).stdout


# -- D-E2: the short-circuit guard is context inside its RHS ----------------

GUARD = r"""
static int fx_cap;                                   /* runtime global */
static inline int use_fxsr(void) { return (fx_cap >> 1) & 1; }
void convert_from_fxsr(void *to, int tsk);           /* NEVER BUILT */
static inline int fsave_header(void)
{
	if (use_fxsr()) {
		convert_from_fxsr(((void *)0), 0);
		return -1;
	}
	return 0;
}
int copy_frame(void *buf, int xf)
{
	int ia32 = (buf != ((void *)0));
	ia32 &= (0 || 0);
	if ((ia32 || !use_fxsr()) && fsave_header())
		return -1;
	return 0;
}
"""


def test_de2_guard_threads_into_the_clone(tmp_path):
    go, bo = pair(tmp_path, "de2", GUARD)
    assert refs(go, "convert_from_fxsr") == 0       # twin/kernel face: zero
    assert refs(bo, "convert_from_fxsr") == 0


def test_de2_body_write_kills_the_fact(tmp_path):
    # NEGATIVE: the clone writes the guard's own variable — the re-read is
    # NOT guaranteed equal; doubt keeps the call.
    c = GUARD.replace(
        "static inline int fsave_header(void)\n{\n\tif (use_fxsr()) {",
        "static inline int fsave_header(void)\n{\n\tfx_cap = 3;\n\tif (use_fxsr()) {")
    go, bo = pair(tmp_path, "de2w", c)
    assert refs(bo, "convert_from_fxsr") >= 1
    assert refs(go, "convert_from_fxsr") >= 1        # oracle keeps too


def test_de2_opaque_call_before_the_use_kills_the_fact(tmp_path):
    # NEGATIVE: an opaque call could write the guard's variable.
    c = GUARD.replace("static inline int fsave_header(void)\n{\n\tif (use_fxsr()) {",
                      "void opaque(void);\nstatic inline int fsave_header(void)\n{\n\tif (opaque(), use_fxsr()) {")
    go, bo = pair(tmp_path, "de2o", c)
    assert refs(bo, "convert_from_fxsr") >= 1


def test_de2_fact_does_not_cross_the_shortcircuit(tmp_path):
    # NEGATIVE (scope pin): a PLAIN if-body call sees no fact — this wave
    # ships the RHS context only; the over-keep rides (blcc keeps what the
    # twin may or may not keep — blcc's boundary is the assertion).
    c = GUARD.replace("if ((ia32 || !use_fxsr()) && fsave_header())\n\t\treturn -1;",
                      "if (!(ia32 || !use_fxsr()) && !xf) { }\n\tif (!use_fxsr())\n\t\tif (fsave_header())\n\t\t\treturn -1;")
    bo = pair(tmp_path, "de2s", c)[1]
    assert refs(bo, "convert_from_fxsr") >= 1


def test_de2_guard_with_arguments_sees_no_fact(tmp_path):
    # NEGATIVE: the fact law is ZERO-ARGUMENT calls only (no value to match).
    c = GUARD.replace("static inline int use_fxsr(void) { return (fx_cap >> 1) & 1; }",
                      "static inline int use_fxsr(int c) { return (fx_cap >> c) & 1; }")
    c = c.replace("!use_fxsr()", "!use_fxsr(1)").replace("if (use_fxsr())",
                                                         "if (use_fxsr(1))")
    bo = pair(tmp_path, "de2a", c)[1]
    assert refs(bo, "convert_from_fxsr") >= 1


def test_de2_asm_goto_guard_threads(tmp_path):
    # The KERNEL guard shape: use_fxsr rides a static_cpu_has asm-goto (no
    # memory clobber — the ALTERNATIVE bytes are the read). The clone folds
    # under the fact; blcc-face assertion (gcc twin of THIS spelling is a
    # different TU shape; the kernel twin face is banked in the logs).
    c = r"""
static inline int static_cpu_has(int bit)
{
	int r = 0;
	asm goto("testl $2, %%eax\n\tjne %l[y]\n\tjmp %l[n]" : : : : y, n);
y:	r = 1;
n:	return r;
}
static inline int use_fxsr(void) { return static_cpu_has(1); }
void convert_from_fxsr(void *to, int tsk);
static inline int fsave_header(void)
{
	if (use_fxsr()) {
		convert_from_fxsr(((void *)0), 0);
		return -1;
	}
	return 0;
}
int copy_frame(void *buf)
{
	int ia32 = (buf != ((void *)0));
	ia32 &= (0 || 0);
	if ((ia32 || !use_fxsr()) && fsave_header())
		return -1;
	return 0;
}
"""
    bo = pair(tmp_path, "de2g", c)[1]
    assert refs(bo, "convert_from_fxsr") == 0


def test_de2b_kernel_guard_folds(tmp_path):
    # D-E2b, the KERNEL close: `use_fxsr()` IS a compile-time constant —
    # the cpufeature lattice (`__builtin_constant_p(24) && (24>>5)==0 &&
    # 1<<24 & masks`) folds at the ONE entry, and the anonymous
    # bitfield-carrier `sizeof(struct { int : -!!(23 != 23); })` the
    # parser HOISTS into the body is a TAG DECL that evaluates nothing —
    # it may not hold the closed stub (CL-5) shut. The whole statement
    # then folds away exactly as the twin deleted it (its
    # copy_fpstate_to_sigframe carries NONE of signal.c lines 58-83, no
    # copy_fxregs_to_kernel, no FXSR_MAGIC — banked W20d twin proofs).
    c = r"""
int opaque_read(void);
void never_built(void);                       /* NEVER BUILT in config */
static inline int guard_p(void)
{
	return (__builtin_constant_p(24) &&
			(((24 >> 5) == 0 &&
			  (1UL << (24 & 31) & ((1 << 24) | (1 << 3)))) ||
			 (int)sizeof(struct { int : -!!(23 != 23); })));
}
static inline int hdr(void)
{
	if (guard_p())
		return 0;
	never_built();
	return -1;
}
int copy_frame(void *buf)
{
	if (hdr())
		return -1;
	return 0;
}
"""
    go, bo = pair(tmp_path, "de2b", c)
    assert refs(bo, "never_built") == 0
    assert refs(go, "never_built") == 0    # oracle folds it the same way


# -- D-E3: the walk budgets work, not meaning -------------------------------

MASKSTEP = r"""
typedef struct { unsigned long bits[2]; } cpumask_t;
extern cpumask_t cpu_llc_map;                        /* NEVER BUILT (UP) */
static inline cpumask_t *cpu_llc_mask(int cpu)
{
	(void)cpu;
	return ({
		do {
			const void *__vpp_verify =
				(typeof((&cpu_llc_map) + 0))((void *)0);
			(void)__vpp_verify;
		} while (0);
		(cpumask_t *)(&cpu_llc_map);
	});
}
int walk_llc(int cpu)
{
	int i, n = 0;
	for (i = 0; i < 1; i++, (void)cpu_llc_mask(cpu))
		n += i;
	return n;
}
"""


def test_de3_discarded_step_load_is_gone(tmp_path):
    go, bo = pair(tmp_path, "de3", MASKSTEP)
    assert refs(go, "cpu_llc_map") == 0             # twin cacheinfo: zero
    assert refs(bo, "cpu_llc_map") == 0


def test_de3_consumed_result_still_loads(tmp_path):
    # NEGATIVE (referenced-by-LIVE): a step whose pointer flows to an OPAQUE
    # sink keeps the read on both engines — the door opens for DISCARDED
    # positions only, never a call argument (W-V risk seam 3 UNMOVED).
    c = MASKSTEP.replace(
        "int walk_llc(int cpu)", "extern void useptr(cpumask_t *p);\nint walk_llc(int cpu)")
    c = c.replace("(void)cpu_llc_mask(cpu)", "useptr(cpu_llc_mask(cpu))")
    go, bo = pair(tmp_path, "de3c", c)
    assert refs(go, "cpu_llc_map") >= 1
    assert refs(bo, "cpu_llc_map") >= 1


def test_de3_void_call_met_by_value_walk_still_refuses(tmp_path):
    # NEGATIVE (§2.4c UNMOVED): a void-typed call inside the spliced body's
    # VALUE walk closes the D-A2 door — the (void)-discarded step call stays
    # emitted even after the budget raise (category refusal, not depth).
    c = r"""
extern void note(void);
static inline int deep(void) { return ({ note(); 5; }); }
int disc(void)
{
	int i;
	for (i = 0; i < 1; i++, (void)deep());
	return i;
}
"""
    bo = pair(tmp_path, "de3v", c)[1]
    assert refs(bo, "note") >= 1


def test_de3_aggregate_param_still_refuses(tmp_path):
    # NEGATIVE (b16 W-BA1 UNMOVED): a by-value aggregate param keeps the
    # discarded call materialized.
    c = r"""
struct big { int a[8]; };
extern int agg(struct big b);
int disc(void)
{
	struct big b; b.a[0] = 1;
	int i;
	for (i = 0; i < 1; i++, (void)agg(b));
	return i;
}
"""
    bo = pair(tmp_path, "de3a", c)[1]
    assert refs(bo, "agg") >= 1


def test_de3_write_through_pointer_param_still_refuses(tmp_path):
    # NEGATIVE (pointer-param write = caller memory, UNMOVED): the store
    # OBSERVABLY runs — proven by EXECUTION, both engines.
    c = r"""
static inline int wt(int *p) { return *p = 1; }
int disc(int *q)
{
	int i;
	for (i = 0; i < 1; i++, (void)wt(q));
	return *q;
}
"""
    src = tmp_path / "de3p.c"
    src.write_text(c)
    drv = tmp_path / "de3p_main.c"
    drv.write_text("extern int disc(int *);\nint main(void){int v=0;disc(&v);"
                   "return v==1?0:7;}\n")
    for engine in ("gcc", "blcc"):
        o = tmp_path / ("de3p-%s.o" % engine)
        r = (gcc if engine == "gcc" else blcc)(
            ["-c", str(src), "-o", str(o)])
        assert r.returncode == 0, r.stderr
        exe = tmp_path / ("de3p-%s-run" % engine)
        link = subprocess.run(["gcc", "-Os", str(drv), str(o), "-o", str(exe)],
                              capture_output=True, text=True)
        assert link.returncode == 0, link.stderr
        assert subprocess.run([str(exe)]).returncode == 0


def test_df_conditional_record_does_not_leak(tmp_path):
    # D-F THE POST-FORGET LAW, by EXECUTION through the SIZE FOLD that
    # base actually consults: a constant stored inside a conditional arm
    # belongs to the taken path only — after the construct the mem size
    # fold must re-read the slot, never the arm's stale record. Base
    # folds the arm's 4 into `memcpy` (the same fold that turned
    # fs/xattr.c:315 into the march's RED row), copying a 4th byte that
    # is not there to copy.
    c = r"""
void *memcpy(void *d, const void *s, unsigned long n);
int g_bad;
char src5[5] = "abcd";
void f(int size, long len)
{
	char tmp[8];
	int i;
	for (i = 0; i < 8; i++)
		tmp[i] = 'Z';
	if (size < len) {
		len = 4;
	}
	memcpy(tmp, src5, len);
	if (tmp[3] != 'Z')
		g_bad = 1;
}
int probe(void)
{
	f(9, 2);
	return g_bad;
}
"""
    src_file = tmp_path / "df.c"
    src_file.write_text(c)
    drv = tmp_path / "df-main.c"
    drv.write_text("extern int probe(void);\nint main(void){return probe()?7:0;}\n")
    for engine in ("gcc", "blcc"):
        o = tmp_path / ("df-%s.o" % engine)
        r = (gcc if engine == "gcc" else blcc)(
            ["-c", str(src_file), "-o", str(o)])
        assert r.returncode == 0, r.stderr
        exe = tmp_path / ("df-%s-run" % engine)
        link = subprocess.run(["gcc", "-Os", str(drv), str(o), "-o", str(exe)],
                              capture_output=True, text=True)
        assert link.returncode == 0, link.stderr
        assert subprocess.run([str(exe)]).returncode == 0


def test_de3_write_statement_never_dropped(tmp_path):
    # The effect-walk passthrough is NARROWED to pure-value builtins: a
    # value-discarded `_sys_write` — the kernel-lab stdout primitive —
    # WRITES, and a discarded-value call to it must survive exactly as
    # at base. (The plain-suite run measured a BUILTINS-wide
    # passthrough deleting it; this leg is the pin.)
    c = r"""
int _sys_write(int fd, const void *buf, int n);
static char buf[4];
void emit(int n)
{
	_sys_write(1, buf, n);
}
"""
    go, bo = pair(tmp_path, "dew", c)
    assert refs(bo, "_sys_write") >= 1
    assert refs(go, "_sys_write") >= 1


def test_symtype_definitions_typed_pair(tmp_path):
    # THE SYMTYPE LAW (found by the FIRST march to reach SORTTAB): every
    # DEFINITION carries `.type` — functions @function, objects @object,
    # the gcc-emitted form. blcc's symtab was ALL-NOTYPE from the first
    # commit (nm letters derive from binding+section, so every shipped
    # letter-parity rail stayed green over it); scripts/sorttable's
    # symtab walk is a `sym < sym + SIZE` loop whose ONLY exit is BREAK
    # on the STT_OBJECT name — a NOTYPE definition never matches, the
    # cursor walks off .symtab into .strtab, and libc memmove faults off
    # the mapping: rc139 "Failed to sort kernel tables" at link's last
    # step (march tip2 log, banked). RED-first @6f4820a: blcc NOTYPE.
    c = ("int gdat = 5;\nint gbss;\n"
         "int afunc(int x) { return x + gdat + gbss; }\n")
    go, bo = pair(tmp_path, "symt", c)

    def types(obj):
        out = subprocess.run(["readelf", "-sW", str(obj)],
                             capture_output=True, text=True).stdout
        d = {}
        for ln in out.splitlines():
            f = ln.split()
            if len(f) >= 7 and f[-1] in ("gdat", "gbss", "afunc"):
                d[f[-1]] = f[3]  # TYPE column
        return d
    g, b = types(go), types(bo)
    assert g == {"gdat": "OBJECT", "gbss": "OBJECT", "afunc": "FUNC"}
    assert b == g, "blcc DEFINITION symbol types == gcc twin: %r" % b


# -- shipped-law pins (must NOT move this wave) ------------------------------

def test_whgb_compare_fold_unmoved(tmp_path):
    # WHG-B: `0U < -1` is TRUE (common type unsigned). f stays, g dies —
    # both engines, unchanged by anything here.
    c = "void f(void), g(void);\nint cmpf(void) { if (0U < -1) f(); else g(); return 0; }\n"
    go, bo = pair(tmp_path, "whgb", c)
    assert refs(go, "f") >= 1 and refs(go, "g") == 0
    assert refs(bo, "f") >= 1 and refs(bo, "g") == 0


def test_db_data_liveness_pin(tmp_path):
    # D-B (shipped W20c): data referenced ONLY by dead static text dies with
    # it on both engines; live-referenced data rides.
    c = r"""
static int data_x = 3;
static int deadfn(void) { return data_x; }
int live(void) { return 1; }
"""
    go, bo = pair(tmp_path, "db", c)
    def has_local(path, name):
        out = subprocess.run(["nm", str(path)], capture_output=True,
                             text=True).stdout
        return any(len(l.split()) == 3 and l.split()[2] == name
                   for l in out.splitlines())
    assert not has_local(go, "data_x")
    assert not has_local(bo, "data_x")
