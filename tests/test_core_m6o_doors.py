# LINES reason: one wave of legs (M6o — the four link-census engine doors at
# card 13713 / MC 12404.32). Each door is ONE law over its measured home(s);
# the negative legs bound each door in the same file.
r"""M6o — the four link-census doors, measured walls (MC 13713).

THE FACE AT BASE (8eb15e9, m6n tip): defconfig link rc!=0, 26 U-symbol
occurrences over 8 carrier objects (.tmp/evidence/m4-m6n-verdict.md census +
own-hands replays .tmp/m6o-build/red/). This battery legs the MEASURED wall
behind each carrier class BY NAME — the attribution differs from the m6n
census class labels where the real-TU study proved a different mechanism.

  A   WEAK DECLARATIONS BIND THEIR REFS WEAK (codegen compile() post-pass):
      an `extern T x __attribute__((weak));` (the `__weak` spelling) that
      this TU REFERENCES but does not define must answer `w` at nm, not `U`
      — the measured gcc form is a trailing `.weak x` line, ONE per
      referenced weak symbol, NONE for an unreferenced one (probe w2 at
      $S/red: gcc twin `w addr` + `w num`, unused weak absent; blcc U both).
      Home: kernel/kallsyms.c's eight `__weak` extern arrays (kallsyms_*),
      whose definitions live in the NOT-BUILT generated .s — 8 U rows at
      base; the link silently resolves weak-undefined to 0 (the kernel's
      override model, W-LINK-1's other side). NEGATIVES: an unreferenced
      weak decl emits NO `.weak` row (parity); a STRONG undefined ref keeps
      `U` (the door never over-weakens); a weak DEFINITION keeps the
      W-LINK-1 `.weak name` definition form unchanged.

  B   STATIC FUNCTIONS ADDRESSED IN FILE-SCOPE INITIALIZERS ARE EMITTED
      (codegen compile(): the dead-static fixpoint's text gains the
      ANONYMOUS compound-literal text): W20b D3c/W20c D-B answer "who still
      NAMES you" over fn blocks + data blocks, but the §1-row-11 anonymous
      compound literals (`&(struct T){…}` hoisted to `_blcc_clit_N`) were
      EMITTED AFTER the fixpoint — a static function named only inside
      such an initializer died, then the literal's `.quad` named it: a
      SELF-INFLICTED undefined. Home: net/ipv6/addrconf_core.c
      `&(struct ipv6_stub){ .ipv6_dst_lookup_flow = eafnosupport_… }` —
      10 U rows at base. The fixpoint text now includes the anon-literal
      lines BEFORE the fixpoint runs (no second liveness model).
      NEGATIVES: an unreferenced static function is still NOT emitted
      (W20b D3c unMOVED); a named-struct static initializer already
      answered through the data fixpoint (regression leg).

  C   `break`/`continue` END A STATEMENT SEQUENCE UNCONDITIONALLY
      (codegen `_ends_unconditional`): W19 CL-6's tail law counts
      return/goto; the kernel's guard idiom `if (!stub()) break;` with the
      closed stub folded to 0 ends the sequence at the surviving arm's
      `break` too — gcc emits NOTHING for the tail (measured twins), blcc
      carried it. Homes: net/mac80211/{rx,iface}.o's `if
      (!ieee80211_vif_is_mesh(&sdata->vif)) break;` + mesh tail
      (`vif_is_mesh` folds — the call NEVER appears in blcc's asm — only
      the TAIL survives), and kernel/trace/trace_output.o's IF_ASSIGN
      chain: the MATCHING arm's `break` kills the `__ftrace_bad_type();`
      tail (the compatible_p(typeof(x), T *) fold at the ONE entry ALREADY
      answers — base d_typesof shows the fold landing; the wall is the
      tail law, not the identity law). NEGATIVES: a runtime guard keeps
      the tail; a tail holding a later `case` MARKER keeps UNMOVED (CL-7);
      a live guard `if (x) break;` keeps the tail.

  D   A DEAD ARM'S ASSEMBLY DROPS WITH THE ARM (types._fold_unsafe): the
      WHG-B guard list refuses to drop any arm carrying `AsmStmt` — built
      for the asm-goto splice family, it also refuses the PLAIN asm the
      WARN/BUG tables carry: `if (0) { …of_reconfig_notifier_register(
      &i2c_of_notifier)…asm… }` never executes, gas never sees the text,
      the gcc twin emits nothing for it (measured .i + twins), yet blcc
      kept the runtime-zero test and the reference. The walk now answers
      AsmStmt PRECISELY: an arm asm whose goto-labels are not referenced
      LIVE outside the drop drops; the flat refusal rides when the fold
      runs WITHOUT the function's label-reference view (the parse-side
      door keeps the sealed WHG-B posture). Homes: drivers/i2c/
      i2c-core-base.o `i2c_of_notifier` (x2 sites). NEGATIVE: asm in a
      KEPT arm emits unchanged; asm-goto labels with a LIVE `goto` user
      still refuse.

  E   A DEAD ARM'S PRIVATE LABEL DROPS WITH THE ARM (same walk): the
      guard also refuses any arm DEFINING a `Label`/`LabelDecl` — sound
      against a live `goto`/`&&label` user, but the kernel's huge-guard
      idiom keeps its `out:` label AND all its users INSIDE the arm:
      `ptl = pmd_trans_huge_lock(...); if (ptl) { … pmdp_test_and_clear_
      young(...); out: spin_unlock(ptl); return 0; }` with the closed
      NULL stub folded — the W20d constprop ALREADY folds `if (ptl)`,
      the label refusal alone carried the refs. The walk answers PRE-
      CISELY: drop iff every label the drop defines has NO reference
      (goto/&&label/asm-goto) outside the drop within the function —
      computed once per function (the emitted-text-only proof rides the
      W20b law). Home: fs/proc/task_mmu.o `pmdp_test_and_clear_young`.
      NEGATIVE: a live `goto` into the arm keeps the shipped over-keep
      (blcc rc0, the reference rides — the gcc twin CANNOT compile that
      shape: `label used but not defined`; the refusal is pinned against
      blcc's OWN posture).
      ComputedGoto stays on the flat list (the label-values table class).

Oracle posture: every positive leg compares the blcc face against the
gcc -Os twin (run-pair: same C, `nm`/`objdump -dr` relocation faces
equal); refusal legs pin blcc's OWN shipped posture where the twin has
no compiling spelling.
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
    comparison on the field after the relocation type (never substring)."""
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


def nm_face(path):
    """`nm` face as symbol->letter dict INCLUDING weak-undefined (`w`)
    rows — the shipped test helper's 2-field arm only reads `U`; the A
    door's letter IS `w`, so this face reads both spellings."""
    out = subprocess.run(["nm", str(path)],
                         capture_output=True, text=True, timeout=120).stdout
    rows = {}
    for line in out.splitlines():
        p = line.split()
        if len(p) == 3:
            rows[p[2]] = p[1]
        elif len(p) == 2 and p[0] in ("U", "w", "v", "V"):
            rows[p[1]] = p[0]
    return rows


def pair(tmp_path, name, c):
    src = tmp_path / (name + ".c")
    src.write_text(c)
    go = tmp_path / (name + "-g.o")
    bo = tmp_path / (name + "-b.o")
    g = gcc(["-c", str(src), "-o", str(go)])
    assert g.returncode == 0, g.stderr
    b = blcc(["-c", str(src), "-o", str(bo)])
    assert b.returncode == 0, b.stderr
    return go, bo


# -- A: weak decls bind their refs weak -------------------------------------

A_SRC = r"""
extern long addr __attribute__((weak));
extern long unused_weak __attribute__((weak));
long wf(void) __attribute__((weak));
extern long strong_undef(void);
long get(void) { return addr + wf() + strong_undef(); }
"""


def test_a1_weak_refs_answer_w(tmp_path):
    go, bo = pair(tmp_path, "m6oa1", A_SRC)
    g = nm_face(go)
    b = nm_face(bo)
    assert g["addr"] == "w" and g["wf"] == "w" and g["strong_undef"] == "U"
    assert "unused_weak" not in g            # the twin emits nothing unreferenced
    assert b["addr"] == "w" and b["wf"] == "w"
    assert b["strong_undef"] == "U"          # no over-weakening
    assert "unused_weak" not in b


WEAKDEF_SRC = r"""
long __attribute__((weak)) wdef(void) { return 1; }
long use(void) { return wdef(); }
"""


def test_a2_weak_definition_form_unchanged(tmp_path):
    go, bo = pair(tmp_path, "m6oa2", WEAKDEF_SRC)
    g, b = nm_face(go), nm_face(bo)
    assert g["wdef"] in ("W", "w") and b["wdef"] in ("W", "w")
    asm = bo.with_suffix(".s")
    r = blcc(["--emit-asm", "-c", str(bo.parent / "m6oa2.c"), "-o", str(bo)])
    assert r.returncode == 0
    text = open(str(bo) + ".s").read()
    assert ".weak wdef" in text


# -- B: statics addressed in file-scope compound literals --------------------

B_SRC = r"""
struct stub { long (*route)(int); long (*mtu)(int); };
static long eafnosupport_route(int x) { return -101; }
static long eafnosupport_mtu(int x) { return -13; }
const struct stub *stub_p = &(struct stub){
    .route = eafnosupport_route, .mtu = eafnosupport_mtu };
long call(int y) { return stub_p->route(y); }
"""


def test_b1_compound_literal_address_taken_statics_emitted(tmp_path):
    go, bo = pair(tmp_path, "m6ob1", B_SRC)
    g, b = nm_face(go), nm_face(bo)
    for n in ("eafnosupport_route", "eafnosupport_mtu"):
        assert n in g and n not in ("U",) and g[n] == "t"
        assert n not in b or b[n] != "U"     # the self-inflicted ref is gone
        assert b[n] == "t"                   # defined, local, like the twin


B2_SRC = r"""
static long gonefn(void) { return 1; }
long keep(void) { return 0; }
"""


def test_b2_unreferenced_static_still_dropped(tmp_path):
    go, bo = pair(tmp_path, "m6ob2", B2_SRC)
    g, b = nm_face(go), nm_face(bo)
    assert "gonefn" not in g and "gonefn" not in b   # W20b D3c unMOVED
    assert b["keep"] == "T"


B3_SRC = r"""
struct t2 { long (*f)(void); };
static long sf(void) { return 2; }
const struct t2 tbl = { .f = sf };
long use2(void) { return tbl.f ? tbl.f() : 0; }
"""


def test_b3_named_struct_init_regression(tmp_path):
    go, bo = pair(tmp_path, "m6ob3", B3_SRC)
    g, b = nm_face(go), nm_face(bo)
    assert g["sf"] == "t" and b["sf"] == "t"


# -- C: break/continue end the sequence -------------------------------------

C1_SRC = r"""
struct A { int x; }; struct B { char *y; };
extern void __ftrace_bad_type(void);
extern void good(void);
void f(struct A *var, void *ent) {
	do {
		void *entry = ent;
		if (__builtin_types_compatible_p(typeof(var), struct A *))
			{ var = (struct A *)(entry); good(); break; }
		if (__builtin_types_compatible_p(typeof(var), struct B *))
			{ break; }
		__ftrace_bad_type();
	} while (0);
}
"""


def test_c1_trace_assign_break_tail(tmp_path):
    go, bo = pair(tmp_path, "m6oc1", C1_SRC)
    assert refs(go, "__ftrace_bad_type") == 0
    assert refs(bo, "__ftrace_bad_type") == 0     # the tail dies like the twin
    assert refs(bo, "good") == 1                   # the matched arm survives


C2_SRC = r"""
struct vif { int type; };
static inline int is_mesh(struct vif *v) { return 0; }
void mesh_work(void);
void handle(struct vif *v, int k) {
	switch (k) {
	case 3:
		if (!is_mesh(v))
			break;
		mesh_work();
		break;
	default:
		break;
	}
}
"""


def test_c2_mesh_break_tail(tmp_path):
    go, bo = pair(tmp_path, "m6oc2", C2_SRC)
    assert refs(go, "mesh_work") == 0
    assert refs(bo, "mesh_work") == 0


def test_c3_runtime_guard_keeps_tail(tmp_path):
    src = C2_SRC.replace("if (!is_mesh(v))", "if (!k)")
    go, bo = pair(tmp_path, "m6oc3", src)
    assert refs(go, "mesh_work") == 1
    assert refs(bo, "mesh_work") == 1             # no fold: shipped emission


C4_SRC = r"""
void deadfn(void); void livefn(void);
void s(int k) {
	switch (k) {
	case 1:
		if (1)
			break;
		deadfn();
	case 2:
		livefn();
	}
}
"""


def test_c4_dead_run_ends_at_case_marker(tmp_path):
    # M6o D-C2: the dead run BEFORE the first marker emits nothing (the
    # twin agrees — measured); the marker and its chain ride UNMOVED
    # (livefn's relocation survives, the `je` target is intact).
    go, bo = pair(tmp_path, "m6oc4", C4_SRC)
    assert refs(go, "deadfn") == 0
    assert refs(bo, "deadfn") == 0
    assert refs(bo, "livefn") == 1


C5_SRC = r"""
static inline int yes(void) { return 1; }
void dead3(void);
void g(int a) {
	while (a) {
		if (yes())
			continue;
		dead3();
	}
}
"""


def test_c5_continue_tail(tmp_path):
    go, bo = pair(tmp_path, "m6oc5", C5_SRC)
    assert refs(bo, "dead3") == 0


# -- C-3: the SET_PTR `*(&x) = v` idiom is a plain write, NOT an address
#    escape. fs/proc/task_mmu.c clear_refs_pte_range: `ptl =
#    pmd_trans_huge_lock(...)` (a closed NULL stub at !THP) folds ptl to 0,
#    the `if (ptl)` arm (with the `pmdp_test_and_clear_young` call and its
#    `out:` label) drops — EXCEPT the body also runs the pte-lock macro's
#    `*(&ptl) = __ptl` LATER, which the coarse address-taken law blacklisted
#    from the const map, keeping the guard live and carrying the ref to the
#    link. The `&ptl` there is formed and immediately dereferenced (it never
#    aliases), so it is not an escape (codegen `_w20_body_facts`, M6o). The
#    twin emits NOTHING for the dead arm. A read of `ptl` AFTER that write
#    must stay LIVE (the write-forget law `_w20_written` is UNMOVED) — the
#    second half of this leg pins it.

C6_PRE_SRC = r"""
typedef struct { int s; } spinlock_t;
struct pmdu { unsigned long val; };
typedef struct pmdu pmd_t;
static inline __attribute__((__gnu_inline__)) __attribute__((__unused__))
    spinlock_t *tl(pmd_t *p, void *v) { return ((void *)0); }
extern spinlock_t *lockptr(void *mm, pmd_t *p);
extern int pmtc(void *a, unsigned long b, pmd_t *p);
extern void unlock(spinlock_t *l);
struct mmu { int x; };
int cr(pmd_t *p, unsigned long a, struct mmu *v) {
	spinlock_t *ptl;
	ptl = tl(p, v);
	if (ptl) {
		pmtc(v, a, p);
out:
		unlock(ptl);
		return 0;
	}
	{ spinlock_t *__p = ({ spinlock_t *q = lockptr(v, p);
			       *(&ptl) = q; q; }); (void)__p; }
	return -1;
}
"""

C6_POST_SRC = r"""
typedef struct { int s; } spinlock_t;
struct pmdu { unsigned long val; };
typedef struct pmdu pmd_t;
static inline __attribute__((__gnu_inline__)) __attribute__((__unused__))
    spinlock_t *tl(pmd_t *p, void *v) { return ((void *)0); }
extern spinlock_t *lockptr(void *mm, pmd_t *p);
extern int usesl(spinlock_t *l);
int cr2(pmd_t *p, void *mm) {
	spinlock_t *ptl;
	ptl = tl(p, 0);
	{ spinlock_t *__p = ({ spinlock_t *q = lockptr(mm, p);
			       *(&ptl) = q; q; }); (void)__p; }
	if (ptl)
		return usesl(ptl);      /* MUST stay live: ptl was overwritten */
	return 0;
}
"""


def test_c6_set_ptr_is_a_write_not_an_escape(tmp_path):
    # pre-write guard FOLDS (dead arm, incl. pmtc + unlock, drops):
    go, bo = pair(tmp_path, "m6oc6a", C6_PRE_SRC)
    assert refs(go, "pmtc") == 0 and refs(go, "unlock") == 0   # twin agrees
    assert refs(bo, "pmtc") == 0, \
        "the SET_PTR *(&ptl)= later in the body must not blacklist the " \
        "guard that runs BEFORE it (M6o C-3, `_w20_body_facts`)"
    # post-write guard STAYS LIVE (write-forget UNMOVED): a fold here would
    # be a miscompile (ptl now holds `q`, not 0) — twin keeps the test.
    go2, bo2 = pair(tmp_path, "m6oc6b", C6_POST_SRC)
    assert refs(go2, "usesl") == 1
    assert refs(bo2, "usesl") == 1, \
        "a read of ptl AFTER the *(&ptl)= write must not fold (soundness)"


# -- D: a dead arm's asm drops with the arm --------------------------------

D1_SRC = r"""
extern int reg(void *p);
struct nb { long (*notifier)(void *p); };
struct nb target_nb;
int f(void) {
	if (0) {
		int w = !!reg(&target_nb);
		if (w)
			asm volatile("1:\t.byte 0x0f, 0x0b");
	}
	if (1) {
		int w = !!reg(&target_nb);
		if (w)
			asm volatile("2:\t.byte 0x0f, 0x0b");
	}
	return 0;
}
"""


def test_d1_dead_arm_asm_drops_live_arm_ride(tmp_path):
    go, bo = pair(tmp_path, "m6od1", D1_SRC)
    assert refs(go, "target_nb") == 1          # twin: ONLY the live arm's ref
    assert refs(bo, "target_nb") == 1          # dead arm's ref + asm text gone


D2_SRC = r"""
extern struct nb2;
int g2(void) {
	while (0)
		asm volatile("ud2" : : "r" (&nb2));
	return 0;
}
"""


def test_d2_dead_while_body_asm_drops(tmp_path):
    src = D2_SRC.replace("extern struct nb2;", "extern long nb2;")
    go, bo = pair(tmp_path, "m6od2", src)
    assert refs(go, "nb2") == 0
    assert refs(bo, "nb2") == 0


# -- E: a dead arm's private label drops with the arm ----------------------

E1_SRC = r"""
struct ptl;
static inline struct ptl *trans_lock(void *a, void *b) { return ((void *)0); }
extern int pmdp_clear(void *a, unsigned long b, void *c);
extern void unlock(struct ptl *l);
extern void act(void);
int range(void *pmd, void *vma, unsigned long addr) {
	struct ptl *ptl;
	ptl = trans_lock(pmd, vma);
	if (ptl) {
		pmdp_clear(vma, addr, pmd);
		act();
out:
		unlock(ptl);
		return 0;
	}
	return -1;
}
"""


def test_e1_private_label_dies_with_the_arm(tmp_path):
    go, bo = pair(tmp_path, "m6oe1", E1_SRC)
    for n in ("pmdp_clear", "act", "unlock"):
        assert refs(go, n) == 0
        assert refs(bo, n) == 0


E2_SRC = r"""
extern void foo(void);
int f(int x) {
	if (0) {
	out:
		foo();
		return 1;
	}
	if (x)
		goto out;
	return 0;
}
"""


def test_e2_live_goto_into_arm_keeps_shipped_refusal(tmp_path):
    # The gcc twin CANNOT compile this shape (`label used but not
    # defined` — its dead-if elimination drops the definition FIRST);
    # the pin is blcc's OWN over-keep: rc 0 and the reference rides.
    src = tmp_path / "m6oe2.c"
    src.write_text(E2_SRC)
    bo = tmp_path / "m6oe2-b.o"
    b = blcc(["-c", str(src), "-o", str(bo)])
    assert b.returncode == 0, b.stderr
    assert refs(bo, "foo") == 1                # refusal unMOVED
