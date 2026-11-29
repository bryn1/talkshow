"""M4b WAVE 1 (card 12912 / MC 12404.2.172) — K1a ZERO-SITE DEAD-COPY
SUPPRESSION, the EMISSION battery for the live-closure law.

THE LAW (blcc/inliner.py `_inl_analyze`, design truth
.tmp/evidence/m4-wau-sims.md §3 K1a = 22,163 of 24,744 F4 items,
89.57%): a gnu89 `static inline` that NOTHING LIVE references — no call
site in any LIVE body, never address-taken (bodies AND global
initializers), never an alias target, never `used`-marked — emits NO
standalone copy, exactly gcc -Os. "LIVE" is the call-graph closure from
the always-emitted roots: a call site inside an already-dead copy is
itself dead (the chain-uncalled shape). The DEFER seam is EXTENDED, not
re-authored: the same `_inl_defer` set gains the emission face; the
splice law (W-P/W-R) is UNMOVED.

RED-FIRST (own hands at base 352955d, BLCC_REPO=the base worktree,
logs/battery-red-base*.log): rows w01/w02/w09/w10/w12/w14 are the NAMED
RED legs at base bytes — base EMITS every dead copy (the W-Q law this
wave supersedes in-place). The posture-preservation rows (w03/w04/w05/
w06/w13/w07/w08/w11) were green at base and MUST stay green: they are
the live-intact controls — suppression must never eat a live symbol.

The `used` legs (w06/w07/w08) are the OVER-REDUCTION plant's shape:
gcc -Os KEEPS a `used`-marked copy (own-hands nm probe; corpus carries
ZERO used static-inline definitions, so this guard is the LAW and the
plant's witness, not a corpus rescue). Dropping the parser `used`
capture flips w06/w07/w08 RED — nm-side RED on a live-by-declaration
symbol (the fleet gate `m4wav-gate.sh` PLANT-USED leg).
"""
import os
import re
import subprocess
import sys

import pytest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)
# unique tags per tree (fleet flake law, W-AS close): the OVER-REDUCTION
# plant runs a mutated engine CONCURRENTLY with nothing, but the tag is
# still tree-unique so no same-tag collision class applies.
TMP = os.environ.get("M4WAV_TMP") or "/dev/shm/m4wav1"
GCC_REC = ["-std=gnu89", "-Os", "-mno-sse", "-mno-sse2", "-mno-80387",
           "-fno-stack-protector", "-fno-pic"]
MAIN = "int main(void){ return answer(); }\n"


def _sides(name, src, want_link=True):
    """Build BOTH sides from one source: gcc-REC exe (rc, exit) and the
    blcc object (rc, nm sets, linked exit). want_link=False is for the
    rows whose TODAY posture carries a dangling reference (w11)."""
    os.makedirs(TMP, exist_ok=True)
    c = os.path.join(TMP, name + ".c")
    with open(c, "w") as fh:
        fh.write(src + MAIN)
    gexe = os.path.join(TMP, name + ".gcc")
    rg = subprocess.run(["gcc", "-no-pie"] + GCC_REC + [c, "-o", gexe],
                        capture_output=True, text=True)
    gx = None
    if rg.returncode == 0:
        gx = subprocess.run([gexe], capture_output=True,
                            timeout=60).returncode
    o = os.path.join(TMP, name + ".blcc.o")
    rb = subprocess.run([sys.executable, "-m", "blcc", "-c", c, "-o", o],
                        capture_output=True, text=True,
                        env=dict(os.environ, PYTHONPATH=REPO), cwd=REPO)
    bx, syms = None, None
    if rb.returncode == 0:
        if want_link:
            l = subprocess.run(["gcc", "-no-pie", "-o", o + ".bin", o],
                               capture_output=True, text=True)
            assert l.returncode == 0, ("blcc object must link:\n"
                                       + l.stderr[:300])
            bx = subprocess.run([o + ".bin"], capture_output=True,
                                timeout=60).returncode
        nm = subprocess.run(["nm", "-P", o], capture_output=True,
                            text=True).stdout
        syms = {"U": [], "t": [], "T": []}
        for ln in nm.splitlines():
            p = ln.split()
            if len(p) >= 2:
                k = "U" if p[1] == "U" else "t" if p[1] == "t" \
                    else "T" if p[1] in "TDRBVW" else None
                if k:
                    syms[k].append(p[0])
    return rg, gx, rb, bx, syms


ROWS = {
    # --- the NEW law: dead copies emit NOTHING (RED at base) ----------
    "w01_zero_site_plain_gone": (
        """static inline int dead1(int a){ return a + 1; }
int answer(void){ return 4; }""",
        ("GONE", ["dead1"])),
    "w02_chain_uncalled_gone": (  # outer calls inner — BOTH dead
        """static inline int in2(void){ return 2; }
static inline int out2(void){ return in2() + 1; }
int answer(void){ return 4; }""",
        ("GONE", ["in2", "out2"])),
    "w09_out_of_universe_gone": (  # struct param: unspliceable, dead
        """struct s9 { int a; };
static inline int out9(struct s9 *p){ return p->a; }
int answer(void){ return 4; }""",
        ("GONE", ["out9"])),
    "w10_variadic_dead_gone": (
        """static inline int var10(int a, ...){ return a; }
int answer(void){ return 4; }""",
        ("GONE", ["var10"])),
    "w12_dead_data_ref_gone": (  # THE F4 mechanism at stub scale (p08)
        """extern unsigned long ext_data;
static inline unsigned long rd12(void){ return ext_data; }
int answer(void){ return 4; }""",
        ("NOU", ["ext_data"])),
    "w14_shadowed_name_gone": (  # the amd_bus FAMILY (ship harvest-1's
        # 32 survivors): a PARAMETER of another body shares the helper's
        # name — the local mention is NOT an address-taken reference to
        # the global copy. Kept-live by a shadow = copies gcc DCEs.
        """static inline int sh14(void){ return 14; }
int use14(unsigned int sh14){ return sh14 + 1; }
int answer(void){ return use14(3); }""",
        ("GONE", ["sh14"])),
    # --- live-intact controls (green at base, green at ship) ----------
    "w03_addr_taken_kept": (
        """static inline int t3(int a){ return a; }
int (*tbl3[1])(int) = { t3 };
int answer(void){ return 4; }""",
        ("KEPT", ["t3"])),
    "w04_live_caller_pair": (  # the splice law rides UNMOVED
        """static inline int use4(int a){ return a + 1; }
int answer(void){ return use4(3); }""",
        ("PAIR",)),
    "w05_globl_init_taken_kept": (  # the shipped `taken` walk, init face
        """static inline int t5(void){ return 5; }
int (*tp5)(void) = t5;
int answer(void){ return (*tp5)(); }""",
        ("KEPT", ["t5"], ("PAIR",))),
    # --- the `used`-forced face: gcc forces the copy (plant shape) ----
    "w06_used_forced_kept": (
        """__attribute__((used)) static inline int u6(void){ return 6; }
int answer(void){ return 4; }""",
        ("KEPT", ["u6"])),
    "w07_used_plus_i_loud": (  # the defer sentinel answers the FORCED
        # copy; gcc with `used` must EMIT it and then refuses the '+i'
        # (impossible-constraint rc1) — the oracle leg pins that too.
        """__attribute__((used)) static __inline__ void u7(unsigned bit)
{\tasm volatile("" : "+i"(bit));
}
int answer(void){ return 9; }""",
        ("LOUD1", "operand is not a compile-time constant")),
    "w08_used_local_operand_loud": (  # param-derived local: gcc ALSO
        # refuses this forced form (non-const 'i'); blcc stays LOUD on
        # the named param-anchoring sentence.
        """__attribute__((used)) static __inline__ int u8(unsigned bit)
{\tint x = bit + 1;
\tint r = 0;
\tasm("movl %1, %0" : "=r"(r) : "i"(x));
\treturn r;
}
int answer(void){ return 5; }""",
        ("LOUD1", "constraint 'i' operand is not a compile-time "
                   "constant")),
    "w13_used_const_local_loud": (  # ai17 twin: x=5 — gcc BUILDS the
        # forced copy (i(5) folds), so blcc's refusal on the SAME shape
        # is the param-anchoring teeth pure: deferral-by-BODY would
        # turn this SILENT rc0 (the r3_paramblind law at the forced
        # face).
        """__attribute__((used)) static __inline__ int u13(void)
{\tint x = 5;
\tint r = 0;
\tasm("movl %1, %0" : "=r"(r) : "i"(x));
\treturn r;
}
int answer(void){ return 5; }""",
        ("LOUD", 5, "constraint 'i' operand is not a compile-time "
                    "constant")),
    # --- the FORBIDDEN door rides UNMOVED (p05 posture) ---------------
    "w11_extern_inline_posture": (  # p05 verbatim law twin
        """extern inline int ei11(int x){ return x + 1; }
int answer(void){ return ei11(4); }""",
        ("EIDAN", "ei11")),
}


def _run_row(name):
    src, post = ROWS[name]
    want_link = post[0] != "EIDAN"
    if post[0] == "GONE" and name == "w12_dead_data_ref_gone":
        want_link = False   # AT BASE this row carries the dangling ref
    rg, gx, rb, bx, syms = _sides(name, src, want_link)
    kind = post[0]
    if kind == "GONE":
        assert rb.returncode == 0, (
            "%s: TU refused — the never-compiled law must land rc0:\n%s"
            % (name, (rb.stdout + rb.stderr)[:300]))
        assert gx == 4 and (bx is None or bx == 4), "%s: exit moved g=%s b=%s" % (
            name, gx, bx)
        for fn in post[1]:
            assert not re.search(r"(?m)^%s t " % re.escape(fn),
                                 _nmtxt(syms)), \
                "%s: dead copy %s is BACK (suppression died)" % (
                    name, fn)
    elif kind == "NOU":
        assert rb.returncode == 0
        for s in post[1]:
            assert s not in syms["U"], \
                "%s: the dead copy's UNDEFINED reference %s survived — " \
                "this is the F4 item mechanism itself" % (name, s)
    elif kind == "KEPT":
        assert rb.returncode == 0, (
            "%s: TU refused:\n%s" % (name, (rb.stdout + rb.stderr)[:300]))
        for fn in post[1]:
            assert re.search(r"(?m)^%s [tT] " % re.escape(fn),
                             _nmtxt(syms)), \
                "%s: LIVE symbol %s vanished — OVER-REDUCTION" % (
                    name, fn)
        if len(post) > 2 and post[2][0] == "PAIR":
            assert gx == bx == 5, "%s: exit pair %s %s" % (name, gx, bx)
    elif kind == "PAIR":
        assert rg.returncode == 0, rg.stderr[:300]
        assert rb.returncode == 0, (
            "%s: blcc refused a PAIR shape:\n%s"
            % (name, (rb.stdout + rb.stderr)[:300]))
        assert bx == gx, "%s: SILENT divergence b=%s g=%s" % (
            name, bx, gx)
    elif kind == "LOUD":
        _, g_exit, sentence = post
        assert rg.returncode == 0 and gx == g_exit, \
            "%s: gcc moved (rc=%d exit=%s)" % (name, rg.returncode, gx)
        assert rb.returncode == 2, (
            "%s: LOUD face moved (rc=%d exit=%s) — the used-forced copy "
            "must still compile through the defer sentinel" % (name,
                                                               rb.returncode, bx))
        assert sentence in (rb.stdout + rb.stderr), \
            "%s: rc2 but NOT the named sentence:\n%s" % (
                name, (rb.stdout + rb.stderr)[:300])
    elif kind == "LOUD1":
        # gcc FORCES emission of a `used` copy and the forced body is
        # the refuse side of the oracle (measured own hands at -Os:
        # '+i'(param) / 'i'(bit+1) = impossible-constraint rc1 — the
        # face blcc must ALSO refuse, with ITS named sentence.
        sentence = post[1]
        assert rg.returncode != 0, (
            "%s: gcc BUILT the forced refuse face — oracle moved, "
            "re-measure before believing" % name)
        assert rb.returncode == 2, (
            "%s: LOUD face moved (rc=%d) — the used-forced copy must "
            "still compile through the defer sentinel" % (name,
                                                          rb.returncode))
        assert sentence in (rb.stdout + rb.stderr), \
            "%s: rc2 but NOT the named sentence:\n%s" % (
                name, (rb.stdout + rb.stderr)[:300])
    elif kind == "EIDAN":
        fn = post[1]
        assert rg.returncode == 0 and gx == 5, \
            "%s: gcc moved off rc0 exit5 (rc=%d exit=%s) — p05 oracle" % (
                name, rg.returncode, gx)
        assert rb.returncode == 0, \
            "%s: blcc refused the extern-inline door — p05 posture moved" \
            % name
        assert fn in syms["U"], \
            "%s: the dangling call ref %s is GONE — the extern-inline " \
            "law (FORBIDDEN this wave, 0 items) moved" % (name, fn)
        assert fn not in syms["T"] and fn not in syms["t"], \
            "%s: blcc EMITS the extern-inline symbol — §2.8 law moved" \
            % name
    else:
        raise AssertionError("unknown posture")


def _nmtxt(syms):
    return "\n".join("%s %s " % (n, k) for k in ("U", "t", "T")
                    for n in syms[k])


@pytest.mark.parametrize("name", sorted(ROWS))
def test_wav_k1a_law(name):
    _run_row(name)
