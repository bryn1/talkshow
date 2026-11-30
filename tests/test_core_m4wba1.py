"""M4b WAVE 5 COMMIT-1 (card 12957 / MC 12404.2.181) — INLINE-RETIRE:
the K1a live-closure law EXTENDED to EVERY static spelling, + the K1d
call-site law (a call site SPLICES where the copy retires — the void
value-seam hole closes). SAME mechanism at the SAME seam (`_inl_defer`
/ `_inl_discard` in blcc/inliner.py `_inl_analyze`; the value seam in
blcc/expr_codegen.py `_ex_call`) — NOT a new mechanism beside it.

THE LAW: a file-scope function DEFINITION of ANY static spelling
(`static`, `static inline`, either gnu89 attribute spelling) that
NOTHING LIVE references — no call site in any LIVE body, never
address-taken (bodies AND global initializers), never an alias target,
never `used`-marked, and since this wave never REFERENCED by a
gas-bindable operand (`call/jmp/jcc/lea sym` operands in a LIVE body's
asm template; any token of a file-scope asm string — the SIM-A
over-keep face REFINED at own hands: a flat token scan bootstraps
liveness from mnemonics and `%regs` — the outw/%gs family — so only
forms the assembler can bind to a symbol seed, and the face rides a
FIXED POINT over the live set; a name appearing in a string KEEPS,
never over-drops by silence) — emits NO standalone copy. Universe
(spliceability, variadic-ness, every `_inl_universe` guard) stays
SPLICE law: emission never consulted it and does not start here
(W1 doctrine row b09/w09 unchanged). THE CALL-SITE FACE: a member of
`_inl_map` splices at EVERY site — since this wave also a VOID
return used in value position (the ternary-arm shape
`cond ? native_pgd_clear(pgd) : 0` at mm/memory.c): the body rides
the epilogue exactly as the non-void arm law always did; the value
discarded by the statement context is the SAME whatever the callee
left in %rax, which is what the shipped `call` posture answered. A
call to a DISCARDED copy was the K1d dangling class — the site now
retires ALONGSIDE the copy (retire-or-splice, the inliner owns both
sides; the sims' census-paid correction, m4-way-sims.md §4(1)).

WHAT IT REPLACES: the `static-inline`-only sid universe (W1 K1a) — the
plain-`static` family it excluded is this wave's K1b/K1c mass; and the
W-R value-seam VOID-FALLTHROUGH ("a void return used as a value falls
through") — superseded in place by the splice, its law text rewritten
in expr_codegen.py at the same commit, never kept running beside.

RED-FIRST (own hands at base ab50f9d, BLCC_REPO=the base worktree,
logs/battery-red-base.log): rows b01/b02/b03/b04/b05/b12/b13/b14/b15 are
the NAMED RED legs at base bytes — base EMITS every dead plain-static
copy and CALLS a discarded copy at the value seam. The posture rows
(b06..b12, b16, b17) are green at base and MUST stay green: live
symbols and today's CALL posture (unspliceable callee) must never be
touched by suppression — they are the OVER-REDUCTION plant's shape.

NOTE (named, not chased): `weak`/`constructor` spellings are NOT in
the engine's attrs capture (parser.py:1454 captures `used` only), and
WEAK IS INERT AT INTERNAL LINKAGE (nothing external can bind a
`static`), so the engine's over-keep root set is exactly used +
address-taken + alias-target + asm-string; the battery rows b06/b07/
b10/b11 are those four faces.
"""
import os
import subprocess
import sys

import pytest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)
TMP = os.environ.get("M4WBA_TMP") or "/dev/shm/m4wba1"
GCC_REC = ["-std=gnu89", "-Os", "-mno-sse", "-mno-sse2", "-mno-80387",
           "-fno-stack-protector", "-fno-pic"]


def _build(name, src, want_link=True):
    """blcc object + nm sets (+ optional gcc twin and links)."""
    os.makedirs(TMP, exist_ok=True)
    c = os.path.join(TMP, name + ".c")
    with open(c, "w") as fh:
        fh.write(src)
    o = os.path.join(TMP, name + ".blcc.o")
    rb = subprocess.run([sys.executable, "-m", "blcc", "-c", c, "-o", o],
                        capture_output=True, text=True,
                        env=dict(os.environ, PYTHONPATH=REPO), cwd=REPO)
    assert rb.returncode == 0, rb.stderr[:400]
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
    obj = subprocess.run(["objdump", "-dr", o], capture_output=True,
                         text=True).stdout
    gx = bx = None
    if want_link:
        gexe = os.path.join(TMP, name + ".gcc")
        rg = subprocess.run(["gcc", "-no-pie"] + GCC_REC + [c, "-o", gexe],
                            capture_output=True, text=True)
        assert rg.returncode == 0, rg.stderr[:400]
        gx = subprocess.run([gexe], capture_output=True,
                            timeout=60).returncode
        l = subprocess.run(["gcc", "-no-pie", "-o", o + ".bin", o],
                           capture_output=True, text=True)
        assert l.returncode == 0, ("blcc object must link:\n"
                                   + l.stderr[:300])
        bx = subprocess.run([o + ".bin"], capture_output=True,
                            timeout=60).returncode
    return rb, syms, gx, bx, obj


def _check(name, src, posture, syms, obj):
    """posture: (kind, names). GONE: local def absent. PRESENT: local def
    emitted. NOU: name absent from U. NOCALL: no `call <name>` in text."""
    for kind, names in ((posture,) if isinstance(posture, tuple)
                        else posture):
        for nm in names:
            if kind == "GONE":
                assert nm not in syms["t"] and nm not in syms["T"], \
                    (name, "expected %s emitted nowhere, got" % nm, syms)
            elif kind == "PRESENT":
                assert nm in syms["t"] or nm in syms["T"], \
                    (name, "expected %s KEPT, nm:" % nm, syms)
            elif kind == "NOU":
                assert nm not in syms["U"], (name, "%s must not be U" % nm,
                                            syms)
            elif kind == "NOCALL":
                assert ("<" + nm + ">") not in obj and \
                    ("call" + " %s" % nm) not in obj, \
                    (name, "no call edge to %s allowed" % nm)


SRC = {
    # ---- NEW law: dead plain-static copies emit NOTHING (RED at base)
    "b01_dead_plain_static_gone": (
        """static int dead1(void){ return 1; }
int answer(void){ return 4; }
int main(void){ return answer(); }""",
        ("GONE", ["dead1"]), True),
    "b02_f4_mechanism_stub_scale": (   # dead plain static READING undef
        """extern unsigned long ext_data2;
static int rd2(void){ return (int)ext_data2; }
int answer(void){ return 4; }
int main(void){ return answer(); }""",
        ("NOU", ["ext_data2"]), True),
    "b03_chain_uncalled_plain": (       # outer calls inner — BOTH dead
        """static int in3(void){ return 2; }
static int out3(void){ return in3() + 1; }
int answer(void){ return 4; }
int main(void){ return answer(); }""",
        [("GONE", ["in3", "out3"])], True),
    "b04_dead_plain_calls_undef": (     # THE K1b item face
        """extern void ext_fn4(void);
static int u4(void){ ext_fn4(); return 0; }
int answer(void){ return 4; }
int main(void){ return answer(); }""",
        ("NOU", ["ext_fn4"]), True),
    "b05_mixed_spellings_gone": (       # ONE law, BOTH spellings
        """static inline int si5(void){ return 5; }
static int pl5(void){ return 5; }
int answer(void){ return 4; }
int main(void){ return answer(); }""",
        ("GONE", ["si5", "pl5"]), True),
    "b13_dead_recursive_plain": (       # recursion is dead-chain, not a
        # reason to keep: SPLICE law owns cycles, NOT emission
        """static int rec13(int n){ return n ? rec13(n-1) : 0; }
int answer(void){ return 4; }
int main(void){ return answer(); }""",
        ("GONE", ["rec13"]), True),
    # ---- the over-keep roots (live-by-declaration, green at base) ----
    "b06_used_plain_static_kept": (
        """__attribute__((used)) static int u6(void){ return 6; }
int answer(void){ return 4; }
int main(void){ return answer(); }""",
        ("PRESENT", ["u6"]), True),
    "b07_addr_taken_kept": (            # fnptr in a GLOBAL initializer
        """static int f7(void){ return 7; }
int (*p7)(void);
int answer(void){ p7 = f7; return p7(); }
int main(void){ return answer(); }""",
        ("PRESENT", ["f7"]), True),
    "b08_live_chain_kept": (            # root -> A -> B, plain statics
        """static int b8(void){ return 8; }
static int a8(void){ return b8(); }
int answer(void){ return a8(); }
int main(void){ return answer(); }""",
        ("PRESENT", ["a8", "b8"]), True),
    "b09_asm_template_mention_kept": (  # SIM-A string law: a name in an
        # asm template KEEPS (over-keep, never silence-drops)
        """static int h9(void){ return 9; }
int use9(void){ __asm__ volatile("call h9" ::: "memory"); return 0; }
int answer(void){ return use9() + 4; }
int main(void){ return answer(); }""",
        ("PRESENT", ["h9"]), False),  # twin DROPS h9 (over-keep is blcc law)
    "b10_topasm_mention_kept": (
        """static int h10(void){ return 10; }
int answer(void){ return 4; }
int main(void){ return answer(); }
__asm__(".globl h10");""",
        ("PRESENT", ["h10"]), False),  # twin DROPS h10 (over-keep is blcc law)
    "b11_alias_target_kept": (          # alias TARGET needs its body
        """static int a11(void){ return 11; }
static int al11(void) __attribute__((alias("a11")));
int answer(void){ return 4; }
int main(void){ return answer(); }""",
        ("PRESENT", ["a11"]), True),
    # ---- universe stays SPLICE law (emission does not consult it) ----
    "b12_variadic_dead_gone": (
        """static int v12(int a, ...){ return a; }
int answer(void){ return 4; }
int main(void){ return answer(); }""",
        ("GONE", ["v12"]), True),
    # ---- K1d: the call site retires ALONGSIDE the copy (RED at base) -
    "b14_void_value_seam_splices": (    # ternary-arm void call (the
        # kernel's discarded-`?:` shape, twin-compiles rc0): splice, no
        # call edge, BOTH arms answer runtime like the twin
        """static inline void v14(void){ }
int st14;
int f14(int c){ (c ? v14() : 0); return 14; }
int answer(void){ return f14(st14); }
int main(void){ return answer(); }""",
        [("NOCALL", ["v14"]), ("GONE", ["v14"]), ("NOU", ["v14"])],
        True),
    "b15_void_call_to_discarded_copy": (  # THE K1d item face at stub
        # scale: void inline whose BODY refs an undef symbol, in value
        # position; base CALLS the discarded copy -> dangling U; the
        # fix splices, and the undef ref rides the live site ONLY if
        # the site is live — here the reader is live so ext_data15
        # stays legitimately U (gcc twin agrees), while the COPY is
        # gone: the pair (no call edge + no standalone copy) is the
        # wave law; base shows `call v15` against a discarded copy.
        """extern unsigned long ext_data15;
static inline void v15(void){ ext_data15 = 1; }
unsigned long st15;
int f15(int c){ (c ? v15() : 0); return 1; }
int answer(void){ return f15(1); }
int main(void){ return answer(); }""",
        [("NOCALL", ["v15"]), ("GONE", ["v15"]), ("NOU", ["v15"])],
        False),
    # ---- controls: today's posture UNTOUCHED where the site cannot
    #      splice (universe MISS keeps call+copy — never a silent wall)
    "b16_void_unspliceable_keeps_call": (  # struct-BY-VALUE param: the
        # sret door stays the CALL law — copy AND call stay (never a
        # silent rewrite of an uncovered posture).
        """struct s16 { int a; };
static inline void v16(struct s16 p){ (void)p; }
int f16(struct s16 q){ v16(q); return 16; }
int answer(void){ struct s16 s; s.a = 1; return f16(s); }
int main(void){ return answer(); }""",
        ("PRESENT", ["v16"]), True),
    "b17_k1a_regression_zero_site_inline": (  # W1 law unchanged
        """static inline int z17(void){ return 17; }
int answer(void){ return 4; }
int main(void){ return answer(); }""",
        ("GONE", ["z17"]), True),
}


@pytest.mark.parametrize("row", sorted(SRC))
def test_w5_retire(row):
    src, posture, want_link = SRC[row]
    rb, syms, gx, bx, obj = _build(row, src, want_link)
    _check(row, src, posture, syms, obj)
    if want_link:
        assert gx == bx, (row, "exit-code parity vs gcc-REC twin",
                          gx, bx)
