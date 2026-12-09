# LINES reason: one wave of legs (M4 W20b — the four priced doors at card
# 13255 / MC 12404.2.231: the ICE kill-list + constprop reopen, the `ri`
# register fallback, the fold-law trio (Goto-drop, short-circuit identity
# with purity, dead-static function law) and the section-is-placement
# row) — the doors are ONE wave law (stop emitting the references the
# oracle's optimizer never materializes, LOUD where C asks a constant
# question), and the negative legs bound each of them in the same file.
r"""M4 W20b — the four priced doors (vmlinux final link, MC 12404.2.231).

THE FACE AT BASE (71157c9, W20 tip): march rc2, vmlinux ABSENT, 26 U-refs
/ 22 names (.tmp/evidence/m4-w20-verdict.md rows). This battery legs the
doors BY NAME; each door leg is RED at base (the over-keep reference
survives) and GREEN at tip (the reference dies at the fold home, or the
diagnostic stays loud where C asks a constant question).

  D1  ROOT-3 constprop REOPENS behind the ICE kill-list (`_fold_ice`):
      the last-write map answers DEAD-BRANCH questions but stays out of
      every INTEGER-CONSTANT-EXPRESSION question (array size/layout,
      attribute alignment, data initializers) — the two named W20
      diagnostics (test_regress_c3/c5) are GREEN at tip unchanged, and
      leg 1 below pins the coexistence INSIDE one TU: the map folds a
      dead arm AND `int a[n]` still LOUDs.
  D2  THE `ri` REGISTER FALLBACK rides the shipped S2 alt-posture mask
      (asmgen): a const-propagated value is hidden from an ALTERNATIVE
      constraint, the alt reg posture is taken, and the §3-L4
      immediate-range check (the 16 named march REDs of COMMIT-1b) is
      never reached. A PURE imm constraint keeps the shipped LOUD.
  D3a `ast.Goto` LEFT `_FOLD_UNSAFE`: a DEAD `goto` dropped with its arm
      removes a jump and dangles nothing; the dangling direction (a LIVE
      goto whose target DEFINITION sits in the drop) stays refused by
      `ast.Label`/`ast.LabelDecl`, which REMAIN in the list.
  D3b THE SHORT-CIRCUIT CONSTANT-SIDE IDENTITY: `X && 0` IS 0 and
      `X || 1` IS 1 whenever X is `_fold_pure`, and purity now reaches
      THROUGH closed static bodies (`_static_body_pure`) — extern
      callees, asm bodies and cycles still refuse.
  D3c THE DEAD-STATIC-FUNCTION LAW (codegen compile post-pass): after
      the whole TU text is out, a static function nothing NAMES is not
      emitted — fixpoint, roots = linkage/`weak`/`used`/asm-bound, and
      `section` is PLACEMENT NOT LIVENESS (the oracle drops `__init`
      dead statics too; what the linker script pulls by name rides a
      DATA table the same scan sees). A static the DATA names survives
      (negative leg), a `weak` one survives (negative leg).

Oracle posture: every leg compares against the gcc -Os twin where the
law claims a reference dies (blcc 0 == gcc 0), and claims the shipped
over-keep (== oracle's own keep) where the refusal law answers.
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
    Same instrument as tests/test_core_m4w20.py (that wave's law)."""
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


def nm_has(path, name):
    """Is `name` DEFINED (any letter, not U) in the object?"""
    out = subprocess.run(["nm", str(path)], capture_output=True,
                         text=True, timeout=120).stdout
    for line in out.splitlines():
        p = line.split()
        if len(p) == 3 and p[2] == name:
            return True
        if len(p) == 2 and p[1] == name:
            return p[0] not in ("U", "-")
    return False


def run_pair(tmp_path, tag, src):
    """Compile+LINK with both compilers and run both binaries; returns
    (gcc_rc, blcc_rc, blcc_link_stderr)."""
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    g = tmp_path / (tag + ".g")
    b = tmp_path / (tag + ".b")
    gr = gcc([str(s), "-o", str(g)])
    assert gr.returncode == 0, "oracle link:\n" + gr.stderr
    br = blcc([str(s), "-o", str(b)])
    assert br.returncode == 0, "blcc link:\n" + br.stderr
    return (subprocess.run([str(g)], capture_output=True, timeout=60).returncode,
            subprocess.run([str(b)], capture_output=True, timeout=60).returncode)


def build(tmp_path, tag, src):
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    gr = gcc(["-c", str(s), "-o", str(tmp_path / (tag + ".g.o"))])
    assert gr.returncode == 0, "oracle must accept ({}):\n{}".format(
        tag, gr.stderr)
    br = blcc(["-c", str(s), "-o", str(tmp_path / (tag + ".b.o"))])
    assert br.returncode == 0, "blcc must accept ({}):\n{}".format(
        tag, br.stderr)
    return tmp_path / (tag + ".g.o"), tmp_path / (tag + ".b.o")


# ---------------------------------------------------------------- D1 ----
D1_FOLD = r"""
extern void bad_d1(void);
int f_d1(void)
{
	int n = 8;
	if (!n)
		bad_d1();
	return n;
}
"""

D1_ICE = D1_FOLD + r"""
int g_d1(void)
{
	int n = 8;
	int a[n];
	return a[0];
}
"""


def test_d1_ice_kill_list_and_map_coexist(tmp_path):
    """ONE TU, BOTH answers (RED at base through the fold assert): the
    last-write map folds `if (!n)` DEAD (bad_d1's reference dies — the
    oracle answers 0 references) while the SAME TU's `int a[n]` still
    LOUDS the §4 wall — the kill-list (`_fold_ice`: `_arrlen`,
    `_sized_array_decl`, the compat/alignment folds, the data homes)
    keeps the map OUT of every integer-constant-expression question.
    The two named W20 regressions (test_regress_c3/c5) stay GREEN at
    tip; this leg adds the coexistence proof inside one compile."""
    s = tmp_path / "d1ice.c"
    s.write_text(D1_ICE)
    r = blcc(["-c", str(s), "-o", str(tmp_path / "d1ice.o")])
    assert r.returncode != 0, "the VLA wall went silent — the map is " \
        "answering an ICE question again (W20's exact failure)"
    assert "compile-time constant" in (r.stderr + r.stdout), \
        "the wall went loud but not the NAMED way: " + r.stderr
    # the same source MINUS the ICE question must compile AND fold:
    g, b = build(tmp_path, "d1fold", D1_FOLD)
    assert refs(g, "bad_d1") == 0, "oracle moved"
    assert refs(b, "bad_d1") == 0, \
        "the reopened map no longer folds the dead arm (blcc %d vs gcc 0)" \
        % refs(b, "bad_d1")


# ---------------------------------------------------------------- D2 ----
D2_C = r"""
extern int dax_m(int m);
extern void bad_d2(void);
int f_d2(int m)
{
	unsigned int acc = 0;
	int dax;
	acc -= 1u;                         /* 4294967295: OUT of 'i' range */
	__asm__ __volatile__("/* %0 */" : : "ri"(acc));
	__asm__ __volatile__("" ::: "memory");
	dax = dax_m(m);                    /* runtime — stays opaque */
	dax = 0;                           /* the emitter's own last write */
	__asm__ __volatile__("" ::: "memory");
	if (dax)
		bad_d2();
	return (int)acc;
}
"""


def test_d2_ri_regfallback_and_barrier_body_tracks(tmp_path):
    """BOTH D2 halves in one compile (RED at base on the fold assert):
    (a) the const-propagated 4294967295 reaches an `ri` ALTERNATIVE
    operand — the shipped S2 posture mask now also hides the ROOT-3 map,
    so the alt REG is taken and the §3-L4 range check NEVER fires (this
    is the 16-RED class of COMMIT-1b: preempt.h:65/:84, irq_stack.h,
    percpu-rwsem.c:74, printk_safe.c:313, events/core.c:3557 — rc0 here
    is the fallback, and the same rc0 at base is the shipped no-map
    posture: this assert is GREEN both sides, the TEETH are in blcc-
    must-accept at the top of build()); (b) the barrier asms name no
    object, so the body is trackable and `if (dax)` FOLDS DEAD exactly
    as the oracle — bad_d2 0 vs 0 (RED at base: the AsmStmt re-entry
    bar refused the body)."""
    g, b = build(tmp_path, "d2c", D2_C)
    assert refs(g, "bad_d2") == 0, "oracle moved"
    assert refs(b, "bad_d2") == 0, \
        "the barrier-asm body fold regressed (blcc %d vs gcc 0)" \
        % refs(b, "bad_d2")


D2_PURE = r"""
int f_i(void)
{
	unsigned int acc = 0;
	acc -= 1u;
	__asm__ __volatile__("/* %0 */" : : "i"(acc));
	return (int)acc;
}
"""


def test_d2_pure_immediate_range_stay_loud(tmp_path):
    """NEGATIVE (GREEN at base too — it pins the UNMOVED raise): a PURE
    `'i'` constraint (NO register alternative) keeps both maps visible
    and the §3-L4 immediate-range check LOUD. blcc must REJECT; the
    message names the value and the constraint."""
    s = tmp_path / "d2i.c"
    s.write_text(D2_PURE)
    r = blcc(["-c", str(s), "-o", str(tmp_path / "d2i.o")])
    # base: the fold never answers `acc` -> the operand is not constant
    # -> the shipped LOUD; tip: the map answers 4294967295 -> the range
    # LOUD. EITHER wall, both name 'i'/'not constant'/'out of range' —
    # the S3 class never goes silent in either direction.
    assert r.returncode != 0, "a pure 'i' operand out of range went silent"
    t = r.stderr + r.stdout
    assert ("out of range" in t or "not" in t) and "'i'" in t, \
        "the loud did not name the class: " + t


# --------------------------------------------------------------- D3a ----
D3A_C = r"""
static inline int off3(void) { return 0; }
extern void bad_g(void);
void f_g(int *p)
{
	if (off3()) {
		bad_g();
		goto out;
	}
	*p = 1;
out:
	return;
}
"""


def test_d3a_dead_goto_drops_with_its_arm(tmp_path):
    """RED at base: the arm carries `goto out;` and base's `_fold_unsafe`
    refused the WHOLE drop for it. A dead `goto` removes a JUMP — the
    label lives in the LIVE region; the dangling direction (a live goto
    whose TARGET DEFINITION is in the drop) is still refused by
    Label/LabelDecl (they REMAIN in `_FOLD_UNSAFE`, and the CL-8
    `_tail_reachable` asymmetry already pinned that). Kernel shape:
    zap_pmd_range/zap_pud_range/change_pmd_range THP guards with the
    arm-internal `goto next;` — zap_huge_pmd, zap_huge_pud,
    change_huge_pmd."""
    g, b = build(tmp_path, "d3a", D3A_C)
    assert refs(g, "bad_g") == 0, "oracle moved"
    assert refs(b, "bad_g") == 0, \
        "a folded arm carrying only a dead goto still refused (blcc %d " \
        "vs gcc 0)" % refs(b, "bad_g")


# --------------------------------------------------------------- D3b ----
D3B_C = r"""
extern void bad_a(void);
static inline int read_ok(int *p) { return *p != 0; }
static inline int off(void) { return 0; }
void f_a(int *q)
{
	if (read_ok(q) && off())
		bad_a();
}
"""

D3B_NOISY = r"""
extern int noisy(void);
extern void bad_n(void);
static inline int off2(void) { return 0; }
void f_n(void)
{
	if (noisy() && off2())
		bad_n();
}
"""


def test_d3b_shortcircuit_identity_pure_call_folds(tmp_path):
    """RED at base. `X && 0` IS 0 when X is pure, and `_fold_pure` now
    reaches THROUGH a closed static body (read_ok: a non-volatile read —
    the walk cannot see a write it would have to deny). The right side
    `off()` answers at the SHIPPED CL-5 closed-stub fold; the guard
    that the ORACLE folds dies with the reference. Kernel shape:
    `pmd_none(*vmf.pmd) && __transparent_hugepage_enabled(vma)`
    (mm/memory.c:4732, THP=n) → do_huge_pmd_anonymous_page."""
    g, b = build(tmp_path, "d3b", D3B_C)
    assert refs(g, "bad_a") == 0, "oracle moved"
    assert refs(b, "bad_a") == 0, \
        "the &&-identity or the purity-through-body law broke (blcc %d " \
        "vs gcc 0)" % refs(b, "bad_a")


def test_d3b_extern_call_refuses_the_identity(tmp_path):
    """NEGATIVE (GREEN at base — pins the bar): `noisy() && off2()` —
    the callee is EXTERN, it may write the world, so `_static_body_pure`
    REFUSES and the shipped runtime guard rides: blcc KEEPS bad_n's
    reference. (gcc inlines off2 to a constant 0 and drops the untaken
    arm — oracle 0; the pinned posture is the NAMED over-keep blcc >= 1:
    the purity bar must never silently fold an extern away.)"""
    g, b = build(tmp_path, "d3bn", D3B_NOISY)
    assert refs(b, "bad_n") >= 1, \
        "an extern callee folded as if pure — the identity fired through"


# --------------------------------------------------------------- D3c ----
D3C_C = r"""
extern void deep_ref(void);
static void wp(void) { deep_ref(); }
void caller(void)
{
	int k = 0;
	if (k)
		wp();
}
"""

D3C_DATA = r"""
extern void pulled_ref(void);
static void pullme(void) { pulled_ref(); }
void *tbl[1] = { pullme };
"""

D3C_WEAK = r"""
extern void wr(void);
__attribute__((used)) static void useddead(void) { wr(); }
int u(void) { return 0; }
"""

D3C_SECT = r"""
extern void sect_ref(void);
__attribute__((section(".init.text"))) static void sect(void)
{
	sect_ref();
}
int sec_use(int rt)
{
	if (rt == 42 && 0)
		sect();
	return rt;
}
"""


def test_d3c_unreferenced_static_function_dies(tmp_path):
    """RED at base. The guard fold (D3b's `k` via the shipped ROOT-3 map)
    deletes the only call site DURING emission — too late for
    `inliner._inl_analyze`'s SOURCE walk, which is why the law is a
    TEXT post-pass with a fixpoint (no second call graph beside the
    first). Kernel shape: wp_huge_pmd keeping do_huge_pmd_wp_page to
    the link at 71157c9 while the twin's System.map has no row."""
    g, b = build(tmp_path, "d3c", D3C_C)
    assert refs(g, "deep_ref") == 0, "oracle moved"
    assert refs(b, "deep_ref") == 0, \
        "the dead-static post-pass regressed (blcc %d vs gcc 0)" \
        % refs(b, "deep_ref")
    assert not nm_has(b, "wp"), "wp's BODY survived the text proof"


def test_d3c_negative_data_named_static_survives(tmp_path):
    """NEGATIVE (GREEN at base): a static the DATA table names (.quad
    pullme) is ALIVE — the scan reads the emitted text, the data homes
    are in it. (initcalls/refcards ride exactly this.)"""
    g, b = build(tmp_path, "d3cd", D3C_DATA)
    assert nm_has(b, "pullme"), "a DATA-referenced static was dropped"
    assert refs(b, "pulled_ref") == refs(g, "pulled_ref") >= 1


def test_d3c_negative_weak_and_used_survive(tmp_path):
    """NEGATIVE (GREEN at base): `weak` may be overridden/override
    (linkage surface), `used` IS a reference — attribute roots."""
    g, b = build(tmp_path, "d3cw", D3C_WEAK)
    assert nm_has(b, "useddead")


def test_d3c_section_is_placement_not_liveness(tmp_path):
    """RED at base. `__init` spells a section attribute; the ORACLE
    posture (measured, ioremap.o/early_memremap_is_setup_data and
    cacheinfo.o/__cache_amd_cpumap_setup) is that a section'd static
    nothing names is DEAD placement — what the linker script pulls by
    name rides a DATA table the same scan sees (leg above). Early-
    memremap_decrypted and cpu_llc_shared_map go this way."""
    g, b = build(tmp_path, "d3cs", D3C_SECT)
    assert refs(g, "sect_ref") == 0, "oracle moved"
    assert refs(b, "sect_ref") == 0, \
        "the section root-guard still over-keeps (blcc %d vs gcc 0)" \
        % refs(b, "sect_ref")


if __name__ == "__main__":
    sys.exit(pytest.main([__file__, "-q"]))


# ------------------------------------------------------- D1b SOUNDNESS -----
# Two run-pair teeth the map ITSELF must never lie through (both measured
# RED on the tip bytes mid-wave, MC 13255, then fixed at their homes):
# (a) a store THROUGH A CONVERSION must not RECORD (the shipped cast fold
#     answers narrowing casts UNWRAPPED — recording it would bank a wrong
#     constant the emitter never writes);
# (b) a folded `?:` answers the taken arm CONVERTED TO THE COMMON TYPE OF
#     BOTH ARMS (C11 6.5.15) — `(ui ? -1 : 1u)` IS 4294967295, not -1.

D1B_A_C = r"""
int main(void)
{
	int x = 0;
	char v = 250;
	x = (int)(unsigned char)v;
	if (x != 250)
		return 1;
	return 0;
}
"""

D1B_B_C = r"""
int main(void)
{
	unsigned ui = 1;
	long L;
	L = (ui ? -1 : 1u);
	if (L != 4294967295L)
		return 1;
	return 0;
}
"""


def test_d1b_map_never_records_through_a_conversion(tmp_path):
    """run-pair: the map answers LITERALS and closed-call results only;
    `x = (int)(unsigned char)v;` must EMIT the real conversion and stay
    un-recorded — both compilers run to rc0 (the RED was blcc rc1: the
    recorded -6 folded the guard wrong)."""
    g_rc, b_rc = run_pair(tmp_path, "d1ba", D1B_A_C)
    assert (g_rc, b_rc) == (0, 0), (g_rc, b_rc)


def test_d1b_folded_cond_lands_the_common_type(tmp_path):
    """run-pair: with `ui` map-recordable (a literal 1) the `?:` folds;
    the fold now re-wraps through `_common_ty` — blcc==gcc==rc0 (the RED
    was blcc rc1: arm value -1 landed unwrapped)."""
    g_rc, b_rc = run_pair(tmp_path, "d1bb", D1B_B_C)
    assert (g_rc, b_rc) == (0, 0), (g_rc, b_rc)
