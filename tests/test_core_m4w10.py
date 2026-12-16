# LINES reason: one wave (M4 W10 MC 12992): the §2.6d light-mirror door,
# its refusal edges and the one-home text guard are ONE contract; the
# run-pair rows are the measured law table and stay beside their gate.
"""M4 W10 law battery (MC 12404.2.193 / job 12992) — THE WALK WALL.

THE LAW. The sealed walk wall `kernel/events/core.c:9122:584 … found 'call'`
and its three net twins (sock.c:3282, af_inet.c:750, tcp.c:3503 — probe
names, §8 same sentence) are ALL the READ_ONCE spine:
`READ_ONCE(fn-ptr)(args)` / `READ_ONCE(ptr)->member(args)` — the callee's
value is `*(const volatile typeof(_Generic(x, …)) *)&x`. The parse-side
gate types callees with the light mirror `Parser.expr_type`; the mirror
answered None for the `typeof(_Generic(…))` TYPE (af12/af13 NAMED limit:
no Generic arm, EXPR-TypeOf lazy under the cast wrapper) and the gate
LOUDed the §8 blcc-only sentence while the engine typed the SAME program
all along (`_untype` recurses + `generic_select` + `_ty(Generic)` all
shipped) — the two-homes defect, THIRD instance of the sims-vs-builder
evidence hierarchy (W-Z verdict §8-GATE row pinned the contradiction; the
sims' "full dst_entry/sk_buff LAYOUT resolution" inference stays REFUTED
by these pairs: NOTHING here resolves a layout — a TYPE view was missing).

ONE HOME (binding, the W-AA `call_target_ret` posture on a second law):
the §2.6d selection law text — dup check, lvalue conversion, strict match
— lives in CompatLawMixin (`_generic_dup_law` / `_lvalue_convert` /
`_generic_match_law`); `TypeMap.generic_select` and this mirror's Generic
arm BOTH run it. Host policies differ at REFUSAL edges only: the engine
keeps its measured §2.6d LOUD sentences; the mirror answers None (the
§2.12 safe direction) so NO new LOUD face exists at parse time and every
existing §8 sentence rides UNMOVED (rows r06/r07 pin the faces, waf0/wag0
re-run BY NAME unmoved — wag0 leg 3 retargeted, teeth INVERTED per waf1).
"""
import os
import subprocess

import pytest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)

import sys  # noqa: E402
sys.path.insert(0, HERE)

from test_core_m4w1 import STREAMS               # noqa: E402  (SHIPPED)
from test_core_m4w25b import _clean_i            # noqa: E402  (SHIPPED)

REC_GCC = ["gcc", "-std=gnu89", "-Os", "-mno-sse", "-mno-sse2",
           "-mno-80387", "-fno-stack-protector", "-fno-pic"]
MAIN = "\nint answer(void);\nint main(void) { return answer(); }\n"

# the .i spine lifted VERBATIM from kernel_events_core.c.i :82407 with the
# kernel typedefs scalarized (wag0 s15 precedent — the Deref(Cast(typeof(
# _Generic(…)))) call spine rides, the arm list keeps the char..long-long
# crowd so the DEFAULT arm is what answers, exactly as in the corpus).
RO = ("(*(const volatile typeof( _Generic(({CTRL}), char: (char)0, "
      "unsigned char: (unsigned char)0, signed char: (signed char)0, "
      "unsigned short: (unsigned short)0, signed short: (signed short)0, "
      "unsigned int: (unsigned int)0, signed int: (signed int)0, "
      "unsigned long: (unsigned long)0, signed long: (signed long)0, "
      "unsigned long long: (unsigned long long)0, signed long long: "
      "(signed long long)0, default: ({CTRL}))) *)&({CTRL}))")

ROWS = {
    # r01 THE DOOR verbatim — StmtExpr callee (events/core :9122 shape).
    "r01_readonce_caller": ("""
typedef int (*handler_t)(int, void *, void *);
static int h(int e, void *d, void *r) { (void)d; (void)r; return e + 1; }
typedef struct { handler_t overflow_handler; } ev_t;
int answer(void)
{
	ev_t e; e.overflow_handler = h;
	return (({ do { } while (0); """ + RO.replace("{CTRL}", "e.overflow_handler") + """; }))(41, 0, 0);
}
""" + MAIN, 42),
    # r02 the SAME cast chain WITHOUT the group (sock/af_inet/tcp ride the
    # Select face; this row isolates the type-view arm from the StmtExpr
    # arm — the W-AF {T1} group typing already shipped).
    "r02_cast_chain": ("""
typedef int (*fp_t)(int);
static int f(int x) { return x + 1; }
int answer(void)
{
	fp_t fp = f;
	return (""" + RO.replace("{CTRL}", "fp") + """)(41);
}
""" + MAIN, 42),
    # r03 the net-3 door: member call THROUGH the loaded pointer
    # (sock.c:3282 `READ_ONCE(sk->sk_prot)->getsockopt(...)` verbatim).
    "r03_select_through": ("""
typedef struct { int (*getsockopt)(int); } proto_t;
static int gso(int x) { return x + 7; }
int answer(void)
{
	proto_t p; p.getsockopt = gso;
	proto_t *pp = &p;
	return (""" + RO.replace("{CTRL}", "pp") + """)->getsockopt(35);
}
""" + MAIN, 42),
    # r04 the rvalue face — the load WITHOUT the call (READ_ONCE volume
    # today, accepted streams): compiles at BASE too; the pin is the
    # no-regression + the same value answer.
    "r04_rvalue_still_loads": ("""
typedef int (*fp_t)(int);
static int f(int x) { return x + 1; }
int answer(void)
{
	fp_t fp = f;
	fp_t v = (""" + RO.replace("{CTRL}", "fp") + """);
	return v(41);
}
""" + MAIN, 42),
}

REFUSALS = {
    # r05 the twin face: a GENERIC that TYPES to int, still a non-callable
    # target — the rc1-twin TAG must be WORN at ship (the mirror now
    # TYPES the target, so _twin_measured answers through the measured
    # concrete class). At base the mirror answered None (un-typeable face)
    # and the UNtagged sentence rode — RED-FIRST witness for the new type.
    "r05_twin_tag_worn": ("""
int answer(void)
{
	int x = 5;
	return (""" + RO.replace("{CTRL}", "x") + """)(1);
}
""" + MAIN, "gcc rc1 twin"),
    # r06 dup-association generic behind the call gate: the engine's
    # §2.6d LOUD must NOT be re-emitted by the MIRROR (no new parse-time
    # loud face — the safe None keeps the shipped §8 sentence). Both
    # eras ride the mirror sentence: this row is the plant witness that
    # a fix sharing the LOUD path gets caught BY NAME.
    "r06_dup_assoc_stays_mirror": ("""
int answer(void)
{
	int k = 1;
	return (""" + RO.replace("{CTRL}", "k")
        .replace("signed char: (signed char)0, ",
                 "int: (int)0, int: (int)0, signed char: "
                 "(signed char)0, ") + """)(1);
}
""" + MAIN, "cannot prove this target callable"),
    # r07 no-match-no-default: struct control, int keys only — mirror
    # None (no guessed arm), the §8 mirror sentence; the engine's §2.6d
    # sentence stays unreachable at this gate.
    "r07_no_match_stays_mirror": ("""
struct s { int n; };
int answer(void)
{
	struct s v;
	return ((*(const volatile typeof( _Generic((v), char: (char)0,
	 unsigned char: (unsigned char)0, signed int: (signed int)0)))
	 &v))(1);
}
""" + MAIN, "cannot prove this target callable"),
    # r08 the W-Z layout-contradiction witness row, SHIPPED: an
    # INCOMPLETE-struct callee target. The sims' retired theory said the
    # §8 door needs FULL LAYOUT RESOLUTION at the gate; the builder's
    # k24/k25 contradiction (W-Z verdict §8-GATE) says NO — this row
    # answers with the §8 MIRROR sentence at base AND ship (the door
    # resolves no layout: nothing here knows `cb`). Any gate-side
    # layout-fabricating mutant turns rc0 and is caught BY NAME.
    "r08_incomplete_struct_no_layout": ("""
struct s;
extern struct s *sp;
static int (*cb)(int);
int answer(void)
{
	return sp->cb(1);
}
""" + MAIN, "cannot prove this target callable"),
}


def _build(src, tag, kind, tmp_path):
    c = os.path.join(str(tmp_path), tag + ".c")
    with open(c, "w") as fh:
        fh.write(src)
    if kind == "gcc":
        exe = os.path.join(str(tmp_path), tag + ".gcc")
        cmd = REC_GCC + ["-no-pie", c, "-o", exe]
        env = None
    else:
        exe = os.path.join(str(tmp_path), tag + ".blcc")
        cmd = [sys.executable, "-m", "blcc", c, "-o", exe]
        env = {"PYTHONPATH": REPO, "PATH": "/usr/bin:/bin", "LC_ALL": "C"}
    r = subprocess.run(cmd, capture_output=True, text=True, cwd=REPO,
                       env=env, timeout=600)
    return r, exe


@pytest.mark.parametrize("name", sorted(ROWS))
def test_w10_run_pairs(name, tmp_path):
    src, expect = ROWS[name]
    rg, gexe = _build(src, name, "gcc", tmp_path)
    assert rg.returncode == 0, "gcc twin must compile %s: %s" % (name,
                                                                 rg.stderr[:400])
    gr = subprocess.run([gexe], capture_output=True, text=True)
    assert gr.returncode == expect, "%s gcc witness exit %s" % (name,
                                                                gr.returncode)
    rb, bexe = _build(src, name, "blcc", tmp_path)
    assert rb.returncode == 0, "%s: blcc REFUSED (the W10 door):\n%s" % (
        name, (rb.stdout + rb.stderr)[:400])
    br = subprocess.run([bexe], capture_output=True, text=True)
    assert br.returncode == expect, "%s: blcc witness exit %s != %s" % (
        name, br.returncode, expect)


@pytest.mark.parametrize("name", sorted(REFUSALS))
def test_w10_refusal_faces(name, tmp_path):
    src, frag = REFUSALS[name]
    rg, _ = _build(src, name, "gcc", tmp_path)
    assert rg.returncode != 0, "gcc twin must refuse %s" % name
    rb, _ = _build(src, name, "blcc", tmp_path)
    assert rb.returncode != 0, "%s: blcc must keep the refusal (silent " \
        "accept here is the disarm)" % name
    err = rb.stdout + rb.stderr
    assert frag in err, "%s: refusal face moved (want %r):\n%s" % (name,
                                                                    frag,
                                                                    err[:400])
    if name in ("r06_dup_assoc_stays_mirror", "r07_no_match_stays_mirror"):
        assert "§2.6d" not in err, "%s: the mirror grew a §2.6d LOUD face " \
            "— parse-time louds are the engine's homes:\n%s" % (name,
                                                                err[:400])


def test_w10_one_home_selection_texts():
    # The two-homes catcher (waa0 posture): the selection law text lives
    # in CompatLawMixin ONLY — the parser mirror must NOT re-derive it
    # (no engine typing, no second generic_select) and must NOT reach the
    # data-side `_untype` walker from the gate side.
    # M4 W23e {CLEAN-4} {F-04} RETARGET BY NAME: blcc/parser.py moved into
    # the blcc/parser/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23e-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c/w23d joins).
    src = "".join(open(os.path.join(REPO, "blcc", "parser", f), encoding="utf-8").read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                       "parser")))
                if f.endswith(".py"))
    assert "def generic_select" not in src, "a SECOND generic_select home " \
        "was authored in parser.py — the law has ONE home (Mixin)"
    assert "_untype(" not in src, "the parser side reaches the data-side " \
        "_untype walker — the mirror law is `_light_type_view`"
    m = "".join(open(os.path.join(REPO, "blcc", "types", f),
                     encoding="utf-8").read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                        "types")))
                if f.endswith(".py"))
    # M4 W23b {CLEAN-1} {F-01} RETARGET BY NAME (parity receipt: blcc/types.py
    # was split into the blcc/types/ package byte-verbatim — harvest 706
    # MOVED=EMPTY, verdict .tmp/evidence/m4-w23b-verdict.md; the SAME joined
    # domain is scanned, so the one-home count below is UNMOVED in scope and
    # value; the Mixin's home is now blcc/types/compat_law.py, TypeMap's
    # blcc/types/type_map.py; precedent e2045aa).
    assert m.count("def _generic_dup_law") == 1 \
        and m.count("def _generic_match_law") == 1 \
        and m.count("def _lvalue_convert") == 1, "the selection law " \
        "pieces must exist EXACTLY ONCE in the Mixin home (TypeMap rides)"


@pytest.mark.skipif(not (os.environ.get("KERNEL_510")
                         and os.path.isdir(STREAMS)),
                    reason="kernel tier + pinned streams corpus required")
def test_w10_events_core_queue_leg(tmp_path):
    # THE corpus unit of the wave, MEASURED posture: the sealed §8 wall
    # FALLS (9122:584) and the stream RE-WALLS ONE DOOR LATER at the §4
    # global-data initializer crowd (`.i :80688` `static struct
    # perf_callchain_entry __empty_callchain = { .nr = 0, };` — source
    # 7243:56, the W24-class queue... — SUPERSEDED-M4-W15b (MC 12404.2.214
    # / card 13128): THAT door is now open: the W15b designated-run
    # placement folds the brace AT the WALK-PIN site, the stream ACCEPTS
    # (kernel_events_core.c.i is a NEW-OBJECT receipt of
    # accepted-666-shas.json), and the LEDGER walk-pin moved with it (the
    # WALK-REANCHOR row rides W15b COMMIT-2). RED-FIRST of this retarget:
    # THIS leg, verbatim in the COMMIT-1 bytes, FAILED BY NAME at the W15b
    # tip battery (`events/core first wall moved off the §4 queue face` —
    # logs/battery-tip-redfirst-2.txt); the §8 law above stays a law: the
    # sentence may NEVER re-appear as this stream's first refusal without
    # the W10 door being moved back.
    clean = _clean_i(os.path.join(STREAMS, "kernel_events_core.c.i"),
                     tmp_path, "w10deep")
    gr = subprocess.run(["gcc", "-std=gnu89", "-Os", "-mno-sse",
                         "-mno-sse2", "-mno-80387", "-fno-stack-protector",
                         "-fno-pic", "-c", str(clean),
                         "-o", str(tmp_path / "w10deep.gcc.o")],
                        capture_output=True, text=True)
    assert gr.returncode == 0, "gcc precondition broke (wag0 face)"
    o = tmp_path / "w10deep.o"
    r = subprocess.run([sys.executable, "-m", "blcc", "-c", str(clean),
                        "-o", str(o)],
                       capture_output=True, text=True, cwd=REPO,
                       env=dict(os.environ, PYTHONPATH=REPO))
    err = r.stdout + r.stderr
    first = next((ln for ln in err.splitlines() if ln.strip()), "(silent)")
    assert "§8" not in err, "the sealed §8 wall came BACK — the W10 " \
        "door (light Generic arm + light type-view) moved back:\n" + first
    assert r.returncode == 0 and o.exists() and o.stat().st_size > 0, \
        "events/core must LAND at W15b (the W24-class global-init queue " \
        "is this card's door) — first wall:\n" + first
