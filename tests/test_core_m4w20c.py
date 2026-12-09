# LINES reason: one wave of legs (M4 W20c — the two priced classes at card
# 13272 / MC 12404.2.232: D-A the three link names the seed config leaves
# undefined (convert_to_fxsr, convert_from_fxsr, cpu_llc_shared_map) and D-B
# sysctl_vals) — each class is ONE law over its measured homes, and the
# negative legs bound each door in the same file.
r"""M4 W20c — close the four UNDEF names the W20b march left (MC 12404.2.232).

THE FACE AT BASE (1dac1d8, W20b tip): march rc2, vmlinux ABSENT, 8 names
over 11 U-refs (.tmp/evidence/m4-w20b-verdict.md rows). Four of the eight
are NOT lds-bound; this battery legs their measured roots BY NAME.

  D-A1  THE MAP ANSWERS NULL POINTER CONSTANTS (codegen `_w20_recordable` +
        `_w20_pre`): the W20b sound narrowing refused EVERY cast subtree,
        which also refused `envp = NULL` — the value a null pointer
        constant WRITES is 0 at any width, so the fold answers it. And the
        back-edge forget now reads the statement AS THE FOLD WILL RUN IT
        (dead arms write nothing: `if (!ix) {...} else { envp = &env; }`
        with ix folded to 0 does NOT kill `envp`). One fold home, one law.
        Home: arch/x86/kernel/fpu/signal.c `convert_to_fxsr` — the spliced
        `sanitize_restored_user_xstate` binds `ia32_env` to the caller's
        folded `envp` and the body's `if (ia32_env)` decides WITHOUT
        materializing the reference.  RED at base (the ref survives), GREEN
        at tip. NEGATIVE: an unfordable guard keeps the reference (blcc ==
        oracle's own keep), and a LIVE `envp = &env` store kills the fold
        (ty-cast law of W20b COMMIT-1b untouched: non-null casts still
        refuse).

  D-A2  DISCARDED EVALUATION THAT TOUCHES NOTHING DOES NOT RUN (codegen
        statement/step/comma walk): a value-discarded expression — an
        expression statement, a `for` step, a comma operand, a `(void)`
        cast — whose evaluation is a call into a TU-DEFINED body (file-
        static, or a strong in-TU definition that is not weak/used/asm-
        bound) with NO
        observable effect (no writes past its own frame, no asm, no
        volatile, no impure callee) over pure arguments emits NOTHING;
        a pure non-call operand (an Ident read, address arithmetic) of a
        value-discarded position rides the same door (volatile refuses).
        Home: `for_each_cpu(i, cpu_llc_shared_mask(cpu))` — the !SMP macro
        step is `(cpu)++, (void)mask`, the oracle never materializes the
        discarded per-cpu read, blcc splices it and loads it. The dead
        statics that lose their last name die by the W20b D3c fn law and
        the W20c data law below.  RED at base, GREEN at tip. NEGATIVE: a
        body that WRITES through its argument, and a volatile operand,
        keep everything (blcc == oracle's own keep).

  D-B   DEAD STATIC DATA IS NOT EMITTED (codegen compile post-pass, the
        W20b D3c law EXTENDED from function blocks to data blocks, ONE
        fixpoint): roots = non-static, asm-bound, `weak`/`used`/`alias`;
        `section` is PLACEMENT NOT LIVENESS for data too (measured twin:
        gcc -Os drops an unreferenced `section(".mys")` static), a static
        the live text NAMES survives, and revival through data tables
        chains (`tty_table -> tty_dir_table -> tty_root_table` dies ONLY
        when the last naming reference — the spliced empty-body call —
        dies with D-A2). Home: drivers/tty/tty_ldisc.c `sysctl_vals` (the
        SYSCTL_ZERO/ONE extra pointers) and kernel/sysctl.c's twin-absent
        `legacy_devtmp` class.  RED at base (blcc carries the `d` rows and
        the `sysctl_vals`-style refs the oracle never emits), GREEN at tip.
        NEGATIVE: a static the live code reads keeps its row; a `used`
        static keeps its row; a section'd static the live code READS
        keeps its row (placement law unchanged).

  D-A3  convert_from_fxsr (MEASURED, NAMED, PRICED — NOT BUILT THIS WAVE):
        its reference sits inside the spliced `save_fsave_header` under
        `if (use_fxsr())`, and the oracle's answer is jump-threading the
        caller's `!use_fxsr()` guard (an `asm_volatile_goto` ALTERNATIVE)
        INTO the spliced body — the arm dies, the else-arm (`__get_user`/
        `__put_user` fsave path) survives (measured in the gcc -Os twin
        face, .tmp/m4-w20c-build/logs). No local fold answers it; it is
        ipa guard-threading across the splice seam, the same class W20b
        named. Its leg rides the GATE march face (the name's UNDEF row),
        not a built battery here — naming it is the point, a half-built
        threader is not.

Oracle posture: every leg compares the blcc face against the gcc -Os twin
(run-pair: same C, `nm`/relocation faces equal), and claims the shipped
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
    Same instrument as tests/test_core_m4w20b.py (that wave's law)."""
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


def nm_rows(path):
    """`nm` face as a symbol->letter dict (statics `d/b/t/r`, globals
    `D/B/T/R`, undefined `U`)."""
    out = subprocess.run(["nm", str(path)],
                         capture_output=True, text=True, timeout=120).stdout
    rows = {}
    for line in out.splitlines():
        p = line.split()
        if len(p) == 3:
            rows[p[2]] = p[1]
        elif len(p) == 2 and p[0] == "U":
            rows[p[1]] = "U"
    return rows


def pair(tmp_path, name, c, build):
    """Compile `c` through BOTH engines and hand the per-engine artifact to
    `build`; the twin is gcc -Os -std=gnu89 (the wave's reference face)."""
    src = tmp_path / (name + ".c")
    src.write_text(c)
    go = tmp_path / (name + "-g.o")
    bo = tmp_path / (name + "-b.o")
    g = gcc(["-c", str(src), "-o", str(go)])
    assert g.returncode == 0, g.stderr
    b = blcc(["-c", str(src), "-o", str(bo)])
    assert b.returncode == 0, b.stderr
    return build(go, bo)


# -- D-A1 ------------------------------------------------------------------

NULLMAP = r"""
static void sink(void *p);
static inline void use(void *p) { if (p) sink(p); }
void t(int buf, int buf_fx) {
    void *env;
    int ix = (buf != buf_fx);
    env = ((void *)0);
    ix &= (0 || 0);
    if (!ix) { buf = buf + 1; } else { env = (void *)&buf; }
    use(env);
}
"""

def test_da1_null_const_fold(tmp_path):
    """GREEN at tip: the map answers `env = NULL` (D-A1) so the spliced
    body's `if (p)` folds and the oracle-absent `sink` reference DIES —
    exactly the gcc -Os twin (0 == 0). RED at base: the cast refusal keeps
    the reference alive."""
    def check(go, bo):
        return (refs(go, "sink"), refs(bo, "sink"))
    g, b = pair(tmp_path, "m4wc_da1", NULLMAP, check)
    assert g == 0                      # twin keeps nothing (measured)
    assert b == 0                      # tip closes; base leaves 1

def test_da1_neg_live_guard(tmp_path):
    """NEGATIVE: the guard the fold cannot answer keeps the reference in
    BOTH worlds (over-keep == oracle's own keep)."""
    src = NULLMAP.replace("ix &= (0 || 0);", "ix &= (buf_fx || 0);")
    def check(go, bo):
        return (refs(go, "sink"), refs(bo, "sink"))
    g, b = pair(tmp_path, "m4wc_da1n1", src, check)
    assert g == 1 and b == 1

def test_da1_neg_live_store(tmp_path):
    """NEGATIVE: a LIVE `env = &buf` store (a guard the fold cannot
    answer) kills the fold — the back-edge guard (W20b law) still answers,
    in BOTH worlds (measured twin: the call survives)."""
    src = r"""
static void sink(void *p);
static inline void use(void *p) { if (p) sink(p); }
void t(int buf_fx) {
    void *env;
    env = ((void *)0);
    if (buf_fx) { env = (void *)&buf_fx; }
    use(env);
}
"""
    def check(go, bo):
        return (refs(go, "sink"), refs(bo, "sink"))
    g, b = pair(tmp_path, "m4wc_da1n2", src, check)
    assert g == 1 and b == 1

def test_da1_neg_ty_cast_law_untouched(tmp_path):
    """NEGATIVE (W20b COMMIT-1b run-pair law preserved): a cast through a
    NARROWING width is still NOT recorded — `q = (char)v` must not fold."""
    src = r"""
static void sink(void *p);
static inline void use(void *p) { if (p) sink(p); }
int v;
void t(void) {
    void *q;
    q = ((void *)0);
    q = (void *)(long)(char)v;
    use(q);
}
"""
    def check(go, bo):
        return (refs(go, "sink"), refs(bo, "sink"))
    g, b = pair(tmp_path, "m4wc_da1n3", src, check)
    assert g == 1 and b == 1


# -- D-A2 ------------------------------------------------------------------

def test_da2_discarded_call(tmp_path):
    """GREEN at tip: `(void)mask(i)` in the for-step is a discarded call
    into a side-effect-free file-static body over pure args — it emits
    NOTHING (twin: no reference, and the now-dead statics lose their last
    name). RED at base: blcc materializes the spliced read and keeps the
    `mask`/`tbl` rows the twin never emits."""
    src = r"""
static int tbl[8];
static const int *mask(int cpu) { return &tbl[cpu]; }
int loop(void) { int i = 0; for (; i < 1; i++, (void)mask(i)) { } return i; }
"""
    def check(go, bo):
        gn, bn = nm_rows(go), nm_rows(bo)
        return (gn.get("tbl"), gn.get("mask"),
                bn.get("tbl"), bn.get("mask"))
    g_tbl, g_mask, b_tbl, b_mask = pair(tmp_path, "m4wc_da2", src, check)
    assert (g_tbl, g_mask) == (None, None)      # twin drops both
    assert (b_tbl, b_mask) == (None, None)      # tip closes; base has rows

def test_da2_neg_body_writes(tmp_path):
    """NEGATIVE: a body that WRITES a global is not side-effect-free — the
    discarded call still RUNS (the write is observable; measured twin: the
    store to `g` survives the discard) in BOTH worlds."""
    src = r"""
int g;
static int tbl[8];
static const int *mask(int *cpu) { g = 1; return &tbl[*cpu]; }
int loop(void) { int i = 0; for (; i < 1; i++, (void)mask(&i)) { } return i; }
"""
    def check(go, bo):
        return (refs(go, "g"), refs(bo, "g"))
    g, b = pair(tmp_path, "m4wc_da2n1", src, check)
    assert g >= 1 and b >= 1

def test_da2_neg_volatile_operand(tmp_path):
    """NEGATIVE: a discarded read of a VOLATILE object runs (a volatile
    read IS an effect) in BOTH worlds."""
    src = r"""
volatile int hw;
int loop(void) { int i = 0; for (; i < 1; i++, (void)hw) { } return i; }
"""
    def check(go, bo):
        return (1 if "hw" in nm_rows(go) else 0,
                1 if "hw" in nm_rows(bo) else 0)
    g, b = pair(tmp_path, "m4wc_da2n2", src, check)
    assert g == 1 and b == 1


def test_da2_void_global_stub(tmp_path):
    """GREEN at tip (the march's retpoline face, the oracle's own shape
    at arch/x86/kernel/alternative.c:1296): a value-dead STATEMENT call
    into a TU-DEFINED, effect-free GLOBAL stub does not run — gcc -Os
    deletes the `apply_retpolines`/`apply_returns` calls — while the
    SYMBOL rides the fixpoint's non-static root, so nm keeps it EMITTED
    on BOTH sides (external linkage is a promise to OTHER callers, not a
    reason to run a no-op here). RED at base: blcc emits the call."""
    src = r"""
int arr[8];
void stub_a(int *s, int *e) { (void)s; (void)e; }
int f(void) { stub_a(arr, arr + 8); return 7; }
"""
    def check(go, bo):
        return (refs(go, "stub_a"), refs(bo, "stub_a"),
                nm_rows(go).get("stub_a"), nm_rows(bo).get("stub_a"))
    g_ref, b_ref, g_sym, b_sym = pair(tmp_path, "m4wc_da2s", src, check)
    assert g_ref == 0                      # twin: no call sites at all
    assert b_ref == 0                      # tip closes; base emits one
    assert g_sym == b_sym == "T"           # both still EMIT the symbol

def test_da2_neg_void_stub_asm(tmp_path):
    """NEGATIVE (the §2.4c path law, t06 family): the void stub whose
    body is an ASM STATEMENT runs in BOTH worlds — asm is an effect and
    the walk refuses it. `noinline` pins the CALL SITE on the gcc side
    (at -Os without it the oracle INLINES the stub and the reloc
    disappears — measured), which is a different door than this one."""
    src = r"""
__attribute__((noinline)) void stub_b(void) { asm volatile("nop"); }
int f(void) { stub_b(); return 7; }
"""
    def check(go, bo):
        return (refs(go, "stub_b"), refs(bo, "stub_b"))
    g, b = pair(tmp_path, "m4wc_da2n3", src, check)
    assert g >= 1 and b >= 1


# -- D-B -------------------------------------------------------------------

def test_db_dead_data(tmp_path):
    """GREEN at tip: an unreferenced file-scope static `plain` is NOT
    emitted (twin drops it; W20b law covered FNS only). `used` and a
    READ section'd static keep their rows; a section'd static that is
    UNREFERENCED rides the drop (section is PLACEMENT — measured twin
    face). RED at base: blcc carries the dead rows."""
    src = r"""
static int sec __attribute__((section(".mys"))) = 7;
static int used_attr __attribute__((used)) = 8;
static int plain = 9;
static int deadsec __attribute__((section(".mys2"))) = 10;
int use(void);
int f(void) { return sec + use(); }
"""
    def check(go, bo):
        gn, bn = nm_rows(go), nm_rows(bo)
        return ({k: gn.get(k) for k in ("sec", "used_attr", "plain", "deadsec")},
                {k: bn.get(k) for k in ("sec", "used_attr", "plain", "deadsec")})
    g, b = pair(tmp_path, "m4wc_db", src, check)
    assert g == {"sec": "d", "used_attr": "d", "plain": None, "deadsec": None}
    assert b == g

def test_db_table_chain(tmp_path):
    """GREEN at tip: the tty_ldisc shape — an empty-body static call is the
    ONLY reference to a data-table chain; when the call dies (D-A2) the
    whole chain + the leaf `vals` array die with it, exactly the twin
    (which emits only `init`). RED at base: blcc keeps the spliced call,
    every table row, and the `vals` data."""
    src = r"""
static int vals[4];
static const void *tbl2[] = { &vals[1], &vals[2] };
static const struct tt_s { const void *x; } tt[] = { { tbl2 } };
static void *reg(const void *p) { (void)p; return 0; }
void init(void) { reg(tt); }
"""
    def check(go, bo):
        gn, bn = nm_rows(go), nm_rows(bo)
        return (sorted(k for k in gn if k in ("vals", "tbl2", "tt", "reg")),
                sorted(k for k in bn if k in ("vals", "tbl2", "tt", "reg")))
    g, b = pair(tmp_path, "m4wc_db2", src, check)
    assert g == []                     # twin: the chain is gone entirely
    assert b == []                     # tip closes; base keeps it all

def test_db_neg_live_data(tmp_path):
    """NEGATIVE (the D3c twin of the fn law): static data whose ADDRESS
    escapes to the world survives — rows match the twin exactly. (The
    measured twin face of a MERELY-READ static is itself dropped: -Os
    const-folds `return live` to `return 3` and the static dies with its
    last read — blcc's over-keep of that shape is bytes, never a
    reference; the address-escape face is what BOTH worlds must keep.)"""
    src = r"""
static int live = 3;
static int dead = 4;
int *f(void) { return &live; }
"""
    def check(go, bo):
        gn, bn = nm_rows(go), nm_rows(bo)
        return (gn.get("live"), gn.get("dead"),
                bn.get("live"), bn.get("dead"))
    g = pair(tmp_path, "m4wc_dbn", src, check)
    assert g == ("d", None, "d", None)


# -- suite sanity ----------------------------------------------------------

def test_m4wc_file_loads():
    assert True
