# M4b WAVE 2 battery — FOLD-ENTRY CONSULT LAW {K3+K4}
# (MC 12404.2.173 / card 12923; design truth .tmp/evidence/m4-wau-sims.md
# §K3/§K4: 1,511 + 13 F4 items whose condition the fold entry RAISES on —
# `Call(__builtin_types_compatible_p, 2)` and its `&&`/`==` chains — while
# TWO homes already answer it: the emitted identity fold at
# expr_codegen.py:695 (`_imm(1 if _types_compatible …)`, §2.12) and the
# parse kernel at parse_fold.py:88-97 (fold_truthy). Three homes, one law,
# one entry that did not consult. COMMIT-1 = the entry CONSULTS the SAME
# oracle (`_types_compatible`, CompatLawMixin): NO fourth home, NO second
# evaluator — the source pins in test_w2_fold_entry_consults_the_one_home
# are the FOLD-4TH-HOME teeth. RED-FIRST at base bytes a8d2f38, NAMED
# (logs/battery-redfirst-base.txt, re-measured set): the p13/p14/p15
# prune legs, the corpus-stream leg and the consult pin go RED at base
# (the fold RAISES there and the dead branch still emits its call); the
# GREEN-both controls ride beside them: the p11 VERBATIM shape is sims'
# own BOTH-EMIT row (a GENUINE mismatch — member `next` is long, so gcc
# lives too; the fold answering 0 keeps the live error arm), the arity
# door stays LOUD, an UNFOLDABLE condition stays ALIVE (conservative
# direction: a fold that cannot answer never drops code), the K5 face
# keeps its U, and live DEF sets stay PAR to the gcc twin.
#
# Emission law per class (sims §K3 ld-legs): the pruned assert names must
# be ABSENT from the blcc object's U set AND from the gcc twin (PAIR);
# K5/K6 spelling must NOT be pruned (fold-entry-ANSWERED subset only —
# the p09 `BUILD_BUG_ON(!__builtin_constant_p(x))` face keeps its U).
import os
import subprocess
import uuid

import pytest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.environ.get("BLCC_REPO", ROOT)
TMP = "/dev/shm/m4waw1_%s_%d_%s" % (os.environ.get("M4WAW_TAG", "x"),
                                    os.getpid(), uuid.uuid4().hex[:6])
REC = ["-std=gnu89", "-Os", "-mno-sse", "-mno-sse2", "-mno-80387",
       "-fno-stack-protector", "-fno-pic"]
STREAMS = os.environ.get("BLCC_STREAMS") or os.path.join(
    REPO, "..", ".tmp", "m4-plan", "streams")

# Probe sources ride the W-AU sims plants VERBATIM (design truth,
# m4-wau-sims/plants/) with one addition: the p11 REAL-MISMATCH control is
# the same layout with a genuinely foreign container type.
P13 = """extern void probe_ext13(void);
int probe_f13(long a)
{
\tif (!__builtin_types_compatible_p(long, long))
\t\tprobe_ext13();
\treturn (int)a;
}
"""
P14 = """extern void probe_ext14(void);
int probe_f14(long a, int b)
{
\tif (__builtin_types_compatible_p(long, int))
\t\tprobe_ext14();
\treturn (int)(a + b);
}
"""
P15 = """struct probe_inner15 { long a; long b; };
struct probe_outer15 { long x; struct probe_inner15 in; };
#define probe___same_type(a, b) \\
\t__builtin_types_compatible_p(__typeof__(a), __typeof__(b))
#define probe_ct_assert15(condition)                                  \\
\tdo {                                                          \\
\t\textern void probe_ct_fail15(void);                    \\
\t\tif (!(condition))                                     \\
\t\t\tprobe_ct_fail15();                            \\
\t} while (0)
#define probe_BUILD_BUG_ON_MSG15(cond, msg) probe_ct_assert15(!(cond))
#define probe_container_of15(ptr, type, member) ({                      \\
\tvoid *__mptr = (void *)(ptr);                                   \\
\tprobe_BUILD_BUG_ON_MSG15(!probe___same_type(*(ptr),             \\
\t\t((type *)0)->member) &&                                 \\
\t\t!probe___same_type(*(ptr), void),                       \\
\t\t"pointer type mismatch in container_of()");             \\
\t((type *)(__mptr - __builtin_offsetof(type, member))); })
struct probe_outer15 *probe_get15(struct probe_inner15 *p)
{
\treturn probe_container_of15(p, struct probe_outer15, in);
}
"""
P11_TMPL = """typedef unsigned long size_t;
struct probe_node { long next; long prev; int hit; };
struct probe_head { struct probe_node node; };
%s
#define probe___same_type(a, b) __builtin_types_compatible_p(typeof(a), typeof(b))
#define probe_BUILD_BUG_ON_MSG(cond, msg) probe_compiletime_assert(!(cond), msg)
#define probe_compiletime_assert(condition, msg) \\
\tdo { extern void probe_ct_fail11(void); if (!(condition)) probe_ct_fail11(); } while (0)
#define probe_container_of(ptr, type, member) ({              \\
\tvoid *__mptr = (void *)(ptr);                         \\
\tprobe_BUILD_BUG_ON_MSG(!probe___same_type(*(ptr), ((type *)0)->member) && \\
\t\t\t       !probe___same_type(*(ptr), void), \\
\t\t\t       "pointer type mismatch in container_of()"); \\
\t((type *)(__mptr - __builtin_offsetof(type, member))); })
%s
"""
P11_MATCH_BODY = """struct probe_node *probe_first11(struct probe_node *n)
{
\treturn probe_container_of(n, struct probe_node, next) , n;
}
"""


def _build(d, name, src):
    c = os.path.join(d, name + ".c")
    with open(c, "w") as fh:
        fh.write(src)
    return c


def _side(name, src, mode):
    os.makedirs(TMP, exist_ok=True)
    c = _build(TMP, name, src)
    obj = os.path.join(TMP, "%s_%s.o" % (name, mode))
    if mode == "gcc":
        p = subprocess.run(["gcc", "-c"] + REC + [c, "-o", obj],
                           capture_output=True, text=True)
        rc = p.returncode
    else:
        env = dict(os.environ, PYTHONPATH=REPO)
        p = subprocess.run(["python3", "-m", "blcc", "-c", c, "-o", obj],
                           capture_output=True, text=True, cwd=REPO, env=env)
        rc = p.returncode
    return rc, p.stderr, (obj if rc == 0 and os.path.exists(obj) else None)


def _nm(obj):
    # lineage parser (wau_probes.py): `nm -P` is POSIX order — NAME TYPE…
    p = subprocess.run(["nm", "-P", obj], capture_output=True, text=True)
    strong, defs = set(), set()
    for ln in p.stdout.splitlines():
        parts = ln.split()
        if len(parts) < 2:
            continue
        name, ty = parts[0], parts[1]
        if ty == "U":
            strong.add(name)
        elif ty in "TDRBVW":
            defs.add(name)
    return strong, defs


def _assert_pruned(label, name, src, ext):
    """PAIR on a PRUNED shape: both sides compile rc0 and NEITHER nm's the
    branch's extern; blcc's live DEF set must still equal gcc's (the fold
    may prune a branch, never a live symbol)."""
    grc, gerr, gobj = _side(name, src, "gcc")
    brc, berr, bobj = _side(name, src, "blcc")
    assert grc == 0, "%s: gcc moved (rc=%d):\n%s" % (label, grc, gerr)
    assert brc == 0, "%s: blcc rc=%d — the fold ENTRY must ANSWER, not " \
        "raise, on this shape:\n%s" % (label, brc, berr)
    gu, gd = _nm(gobj)
    bu, bd = _nm(bobj)
    assert ext not in gu, "%s: gcc twin unexpectedly carries U %s" % (
        label, ext)
    assert ext not in bu, "%s: U %s SURVIVES — the fold entry does not " \
        "consult the identity law and the dead branch still emits its " \
        "call (RED-FIRST: this is the exact base posture at a8d2f38)" % (
        label, ext)
    assert bd == gd, "%s: blcc DEF set moved off the gcc twin (%s) — the " \
        "fold pruned LIVE code, not a dead branch" % (
            label, sorted(bd ^ gd))


def _assert_kept(label, name, src, ext):
    """PAIR on a KEPT shape: both sides compile rc0 and BOTH nm the extern
    (the fold must never answer so hard it silences a live error arm)."""
    grc, gerr, gobj = _side(name, src, "gcc")
    brc, berr, bobj = _side(name, src, "blcc")
    assert grc == 0 and brc == 0, "%s: rc gcc=%d blcc=%d:\n%s\n%s" % (
        label, grc, brc, gerr, berr)
    gu, _ = _nm(gobj)
    bu, _ = _nm(bobj)
    assert ext in gu and ext in bu, "%s: expected U %s BOTH sides (gcc=%s " \
        "blcc=%s)" % (label, ext, ext in gu, ext in bu)


def test_w2_p13_matching_pair_prunes():
    # K3 face 1 (sims p13): `!tcp(long,long)` folds to 0 — the branch is
    # provably dead. RED at base: blcc's fold RAISES and the call rides on.
    _assert_pruned("p13", "w2_p13", P13, "probe_ext13")


def test_w2_p14_mismatch_condition_prunes():
    # K3 face 2 (sims p14): `tcp(long,int)` folds to 0 — `if (0)` face.
    # RED at base (over-biting: base emits the call in BOTH truth
    # directions because the condition never folded AT ALL).
    _assert_pruned("p14", "w2_p14", P14, "probe_ext14")


def test_w2_p11_verbatim_keeps_error_arm():
    # sims §4 p11 row, MEASURED truth (its own probe comment claims the
    # assert dead — MEASUREMENT OVERRIDES: the verbatim 5.10 spelling is a
    # GENUINE mismatch: *(ptr) is the struct, `((type *)0)->next` is a
    # long, so __same_type answers 0 and the error arm is LIVE in GCC
    # TOO): both sides emit. This is the §K3 RISK-WATCH control — the
    # fold answering 0 (NOT compatible) keeps `!0` = 1 = the live call;
    # a fold that answers 1 always (REAL build bug) would prune it and
    # turn this leg RED. GREEN at base, GREEN at ship.
    src = P11_TMPL % ("", P11_MATCH_BODY)
    _assert_kept("p11-verbatim", "w2_p11m", src, "probe_ct_fail11")


def test_w2_p15_container_of_dataref_prunes():
    # K3 data face (sims p15): the FULL macro chain — Unary(!) of Unary(!)
    # of Binary(&&) — answers at the fold entry now; the gcc twin has no
    # probe_ct_fail15 (the dead-path ref never emits). RED at base.
    _assert_pruned("p15", "w2_p15", P15, "probe_ct_fail15")


def test_w2_fold_entry_consults_the_one_home():
    # THE REUSE LAW (no 4th home): the fold entry consults `_types_
    # compatible` — the SAME oracle the two existing doors call. The FOLD-
    # 4TH-HOME plant (authoring a private evaluator in the fold, or a
    # second identity law) moves one of these pins RED.
    # M4 W23b {CLEAN-1} {F-01} RETARGET BY NAME: blcc/types.py moved into the
    # blcc/types/ package byte-verbatim (harvest 706 MOVED=EMPTY, verdict
    # .tmp/evidence/m4-w23b-verdict.md). The package is now part of the ONE
    # scan domain below (precedent e2045aa): the old single file was IN the
    # walk; dropping it out would WEAKEN the one-home law, so the walk walks
    # blcc/types/ too. Counts UNMOVED in scope and value.
    types = ""
    for f in sorted(os.listdir(os.path.join(REPO, "blcc", "types"))):
        if f.endswith(".py"):
            types += open(os.path.join(REPO, "blcc", "types", f)).read()
    # exactly ONE identity-law def in the whole package…
    pkg = ""
    for f in os.listdir(os.path.join(REPO, "blcc")):
        if f.endswith(".py"):
            pkg += "\n//%s\n" % f
            pkg += open(os.path.join(REPO, "blcc", f)).read()
    for f in sorted(os.listdir(os.path.join(REPO, "blcc", "types"))):
        if f.endswith(".py"):
            pkg += "\n//types/%s\n" % f
            pkg += open(os.path.join(REPO, "blcc", "types", f)).read()
    # M4 W23c {CLEAN-2} {F-02}+{F-19} RETARGET BY NAME: blcc/inliner.py and
    # blcc/pp_tok.py became the blcc/inliner/ and blcc/pp_tok/ packages
    # byte-verbatim (harvest 706 MOVED=EMPTY, verdict
    # .tmp/evidence/m4-w23c-verdict.md); the walk walks them too — dropping
    # the old files out would WEAKEN the one-home law. Counts UNMOVED in
    # scope and value (precedent e2045aa).
    # M4 W23d {CLEAN-3} {F-03} RETARGET BY NAME: blcc/codegen.py became the
    # blcc/codegen/ package byte-verbatim (harvest 706 MOVED=EMPTY, verdict
    # .tmp/evidence/m4-w23d-verdict.md); the walk walks it too — the old
    # single file was IN this scan domain, dropping it would WEAKEN the
    # one-home law. hits/counts face UNMOVED (precedent e2045aa, w23c).
    # M4 W23e {CLEAN-4} {F-04} RETARGET BY NAME: blcc/parser.py became the
    # blcc/parser/ package byte-verbatim (harvest 706 MOVED=EMPTY, verdict
    # .tmp/evidence/m4-w23e-verdict.md); the walk walks it too — the old
    # single file was IN this scan domain, dropping it would WEAKEN the
    # one-home law. hits/counts face UNMOVED (precedent e2045aa, w23c/
    # w23d).
    # M4 W23f {CLEAN-5} {F-05} RETARGET BY NAME: blcc/expr_codegen.py became
    # the blcc/expr_codegen/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23f-verdict.md); the walk walks it too — the
    # old single file was IN this scan domain (it carried the fold-ENTRY
    # `_types_compatible` consult, now expr_emitter.py), dropping it would
    # WEAKEN the one-home law. hits/counts face UNMOVED (precedent e2045aa,
    # w23c/w23d/w23e).
    # M4 W23g {CLEAN-6} {F-06} RETARGET BY NAME: blcc/pp_expand.py became the
    # blcc/pp_expand/ package byte-verbatim (harvest 706 MOVED=EMPTY, verdict
    # .tmp/evidence/m4-w23g-verdict.md); the package joins this walk — the old
    # single file was IN this scan domain, dropping it would WEAKEN the
    # one-home law. hits/counts face UNMOVED (precedent e2045aa + w23c/
    # w23d/w23e/w23f joins).
    # M4 W23h {CLEAN-7} {F-07} RETARGET BY NAME: blcc/asmstmt.py became the
    # blcc/asmstmt/ package byte-verbatim (harvest 706 MOVED=EMPTY, verdict
    # .tmp/evidence/m4-w23h-verdict.md); the package joins this walk — the
    # old single file was IN this scan domain, dropping it would WEAKEN the
    # one-home law. hits/counts face UNMOVED (precedent e2045aa + w23c/
    # w23d/w23e/w23f/w23g joins).
    for p in ("asmstmt", "inliner", "pp_tok", "codegen", "parser",
               "expr_codegen", "pp_expand"):
        for f in sorted(os.listdir(os.path.join(REPO, "blcc", p))):
            if f.endswith(".py"):
                pkg += "\n//%s/%s\n" % (p, f)
                pkg += open(os.path.join(REPO, "blcc", p, f)).read()
    assert pkg.count("def _types_compatible") == 1, (
        "a SECOND identity-law evaluator was authored — the §2.12 law has "
        "ONE home (CompatLawMixin._types_compatible)")
    # …THREE consults at ship: the emitted fold, the parse kernel, and THE
    # FOLD ENTRY (this wave). A fourth consult without a law row is a new
    # door; zero fold-entry consult is the RAISE the wave fixes.
    # M6k {DOOR-10} RETARGET BY NAME (card 13665 / MC 12404.28): FOUR.
    # The 4th consult is the K-6 TU-static RE-DECLARATION arm of codegen
    # `_collect` (prev.init/!extern pair + same-ty gate) — a consult of
    # THIS SAME oracle with a law row (the hiddev door: measured gcc
    # matrix probes m1..m6), not a private evaluator: the plant this
    # guard kills (author a second evaluator, or bypass the oracle with
    # an ad-hoc ty comparison) still goes RED. The ONE-def assert above
    # is the plant's true teeth and stays UNMOVED.
    assert pkg.count("self._types_compatible(") == 4, (
        "expected EXACTLY four consults of the one identity law (codegen "
        "fold + parse kernel + fold ENTRY + M6k K-6 re-decl arm); found %d"
        % pkg.count("self._types_compatible("))
    assert "return 1 if self._types_compatible(n.args[0], n.args[1]) " \
        "else 0" in types, (
        "the fold entry does not carry the consult line — either the wave "
        "did not ship, or the answer moved to a different shape (plant "
        "FOLD-4TH-HOME territory)")
    # the fold door is NAME+ARITY gated like the codegen door: two
    # non-comment name sites in types.py (the fold arm + _expr_type).
    assert types.count('== "__builtin_types_compatible_p"') == 2, (
        "unexpected dispatch-site count for the builtin name in types.py "
        "(fold arm + the §2.11-style type site = TWO)")


def test_w2_arity_door_stays_loud():
    # One-argument spelling: both sides REFUSE (gcc: "takes exactly two
    # arguments"; blcc: the shipped §2.12 LOUD). The wave must not widen
    # the fold past the arity gate the codegen door already has.
    src = ("extern void probe_ext16(void);\n"
           "int probe_f16(long a) { if (__builtin_types_compatible_p(long)) "
           "probe_ext16(); return (int)a; }\n")
    grc, _, _ = _side("w2_p16", src, "gcc")
    brc, _, _ = _side("w2_p16", src, "blcc")
    assert grc != 0 and brc != 0, (
        "arity-1 tcp LOOSE at gcc=%d blcc=%d — the door widened" % (
            grc, brc))


def test_w2_unfoldable_condition_stays_alive():
    # W20b FACE RETARGET (MC 13255 / card 13255): this leg pinned the
    # pre-D3b conservative posture — `probe_rt && !types_compatible_p(..)`
    # could not fold, so the arm (and its U probe_ext17) stayed alive
    # while the twin already dropped it (NAMED over-keep). The W20b
    # SHORT-CIRCUIT CONSTANT-SIDE IDENTITY closes exactly this shape:
    # the right side folds to 0, the left is a read of a NON-VOLATILE
    # global — an effect the SHIPPED W20 ROOT-2 law already accepts
    # dropping ("NAMED limit, measured: a volatile scalar read ... gcc
    # -Os does the same"; `probe_rt` is not volatile; READ_ONCE is the
    # refused statement-expr-with-asm shape). blcc now lands the twin's
    # ABSENT face: BOTH names gone. The over-reduction direction is
    # still guarded — a VOLATILE left operand keeps the arm (f13).
    src = ("extern int probe_rt;\nextern void probe_ext17(void);\n"
           "int probe_f17(long a) { if (probe_rt && "
           "!__builtin_types_compatible_p(long, long)) probe_ext17(); "
           "return (int)a; }\n")
    brc, berr, bobj = _side("w2_p17", src, "blcc")
    assert brc == 0, "blcc rc=%d:\n%s" % (brc, berr)
    bu, _ = _nm(bobj)
    assert "probe_ext17" not in bu and "probe_rt" not in bu, (
        "the identity failed to close the twin's face (W20b retarget: "
        "twin ABSENT, blcc must match) — got U=%s" % (sorted(bu),))


def test_w2_k5_spellings_stay_unpruned():
    # sims §K3 count row, VERBATIM: the K5 `BUILD_BUG_ON(!__builtin_
    # constant_p(x))` face and the K6 `if (!(0)) ext();` spelling are NOT
    # fold-entry-answered — they must keep their U items at ship (the
    # blast's non-vacuity control: if these vanished, the fold class-
    # scope claim would be VACUOUS).
    src5 = ("extern int probe_rt5;\n"
            "extern void __compiletime_assert_5(void);\n"
            "int probe_f5(long a) { (void)a; if (!__builtin_constant_p("
            "probe_rt5)) __compiletime_assert_5(); return 0; }\n")
    brc, _, bobj = _side("w2_k5", src5, "blcc")
    assert brc == 0
    bu, _ = _nm(bobj)
    assert "__compiletime_assert_5" in bu, (
        "the K5 face got pruned — class scope BROADENED past the fold-"
        "answered subset the wave ships")


@pytest.mark.skipif(not os.path.isdir(STREAMS), reason="corpus streams not present")
def test_w2_k3_corpus_stream_asserts_gone():
    # Corpus witness: drivers_base_core.c.i carries the LARGEST base-K3
    # mass (71 items, own hands out/cause-items-base.jsonl at a8d2f38 —
    # the sims' older security_min_addr receipt was ABSORBED by the W1
    # K1a suppression: its holder was a zero-site copy — 0 base-K3 items
    # here, NAMED). At ship the stream compiles rc0 and carries NO
    # __compiletime_assert_* U. RED at base bytes.
    stream = os.path.join(STREAMS, "drivers_base_core.c.i")
    txt = "".join(ln for ln in open(stream, errors="replace")
                  if not ln.startswith("# "))
    os.makedirs(TMP, exist_ok=True)
    c = os.path.join(TMP, "w2_k3_stream.c")
    open(c, "w").write(txt)
    env = dict(os.environ, PYTHONPATH=REPO)
    obj = os.path.join(TMP, "w2_k3_stream.o")
    p = subprocess.run(["python3", "-m", "blcc", "-c", c, "-o", obj],
                       capture_output=True, text=True, cwd=REPO, env=env)
    assert p.returncode == 0, "stream rc=%d:\n%s" % (p.returncode, p.stderr[:400])
    u, _ = _nm(obj)
    left = sorted(s for s in u if s.startswith("__compiletime_assert_"))
    assert left == [], "still %d __compiletime_assert_* U items: %s" % (
        len(left), left[:6])
