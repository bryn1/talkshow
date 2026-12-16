# LINES reason: one wave (M4 W11 MC 13019): the VOID-VALUE drop law, its
# value-door refusals and the one-home text guard are ONE contract; the
# run-pair rows are the measured law table and stay beside their gate.
"""M4 W11 law battery (MC 12404.2.195 / job 13019) — THE VOID-VALUE DROP.

THE LAW. The probe walls `lib/iov_iter.c:619 …(§1c), found '?:'` plus the
seven ipv6 twins (exthdrs/icmp/ip6_input/ip6_output/ipv6_frag.h/tcp_ipv6/udp,
§2.4c, found 'statement expression') are ONE seam: gnu89 lifts a group's
semicolon tail into the group's VALUE slot (the max_t law — UNMOVED), and when
that tail is itself VOID (a nested `({…do{}while(0);})` — the percpu /
__IP6_*_STATS spine; or a `?:` with a void arm — iterate_and_advance/copyout)
while the CALLER DROPS the value (statement position), gcc runs the void thing
as a STATEMENT. blcc shipped the W-V drop only for a group whose OWN value is
None, so the void tail rode the value door and spoke the §2.4c/§1c sentence
blcc-only — the WAQ header's named over-refusals (volume 1 lib_iov_iter;
icmp + ip6_output = the W10-gate +2 behind the W7 paste wall).

ONE HOME (binding): the drop law extends the shipped `_discarded_parent`
view at `_ex_stmtexpr` (blcc/codegen.py) through the shipped `_se_run` value
arm (`discard_value`) — the SAME one-level inheritance W-V e19 ships for
conditional arms. Type answers ride SHIPPED views only: `_ty_stmtexpr` (void
for a value-None group), `_cond_ty` (W-AQ), the call return type. No parse
change, no second cond path, no second group path. The value DOORS are
untouched: without the discard context the §2.4c wall above and the §1c home
(expr_codegen `_ex_cond`) keep firing — the BOTH-REFUSE rows f01-f03 pin it
(WAQ e20-e22 UNMOVED; its t19 LOOSE pin untouched — this law opens NOTHING
where a value is owed).
"""
import os
import subprocess
import sys

import pytest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)

REC_GCC = ["gcc", "-std=gnu89", "-Os", "-mno-sse", "-mno-sse2",
           "-mno-80387", "-fno-stack-protector", "-fno-pic"]

CNT = "static int hits;\nstatic void bump(void) { hits = hits + 1; }\n"

ROWS = {
    # r01 THE DOOR verbatim: the nested void group in DISCARDED position
    # (percpu __this_cpu_* spine scalarized; M10 own-hands face).
    "r01_nested_void_group": (CNT + """
int main(void)
{
	({ ({ do { bump(); } while (0); }); });
	return hits + 40;
}
""", 41),
    # r02 the __IP6_INC_STATS spine through REAL macros: a group whose
    # lifted tail is an inner void group, in statement position (M3 face).
    "r02_stats_macro_spine": ("""
static long counters[4];
static void add(long *p, long v) { *p += v; }
#define INC(p, f)		({ add((p), (f)); })
#define _DEVINC(p, f)						\\
({								\\
	long *_id = (p);					\\
	if (_id != (void *)0)					\\
		INC(_id, f);					\\
	INC(p, f);						\\
})
int main(void)
{
	_DEVINC(&counters[0], 1);
	return counters[0] == 2 ? 42 : 7;
}
""", 42),
    # r03 the §1c face: a `?:` with a VOID arm lifted as the group tail,
    # group in DISCARDED position (iov_iter.c:619 / copyout shape).
    "r03_void_ternary_tail": (CNT + """
int main(void)
{
	int c = 1;
	({ c ? bump() : 0; });
	return hits + 41;
}
""", 42),
    # r04 recursion depth 3 (the chain runs once per level, no doubling):
    # hits must be EXACTLY 1 — a double emission breaks the witness.
    "r04_triple_nest_single_run": (CNT + """
int main(void)
{
	({ ({ ({ do { bump(); } while (0); }); }); });
	return hits == 1 ? 40 : 1;
}
""", 40),
    # r05 the gnu89 semicolon-tail VALUE law UNMOVED (max_t rides it): a
    # non-void lifted tail still answers the value door at both ends.
    "r05_nonvoid_tail_held": ("""
int main(void)
{
	int v = ({ int a = 4; a * 2; });
	return v == 8 ? 42 : 7;
}
""", 42),
    # r06 THE `(void)(STEP)` SPINE verbatim (COMMIT-1b): lib/iov_iter.c:619
    # _copy_to_iter — iterate_iovec/bvec/kvec wrap every STEP in a
    # cast-to-void, which consumes the W-V one-level context before the
    # void-tailed group/ternary ever sees it. The cast-to-void drops the
    # value BY TYPE LAW, so the discard context inherits through it.
    # RED-FIRST @base: §1c wall (the NAMED volume-1 over-refusal).
    "r06_castvoid_ternary_spine": (CNT + """
int main(void)
{
	int c = 1;
	(void)({ c ? bump() : 0; });
	return hits + 41;
}
""", 42),
    # r07 cast-to-void over the nested void GROUP tail (the §2.4c twin of
    # the same spine level): delegation rides the arm, the bump runs ONCE.
    "r07_castvoid_nested_group": (CNT + """
int main(void)
{
	(void)(({ ({ do { bump(); } while (0); }); }));
	return hits == 1 ? 40 : 1;
}
""", 40),
    # r08 the for-STEP void-ternary (COMMIT-1c): the exact lib/iov_iter
    # :619 posture (for_each_bvec's step holds the inlined advance clone
    # ending in a BCE ternary with VOID arms). Step values die by grammar
    # (§6.8.5.3) — RED-FIRST @base: §1c wall. Three steps → hits=3.
    "r08_forstep_void_ternary": (CNT + """
int main(void)
{
	int c = 1, i = 0;
	for (i = 0; i < 3; i = i + 1, c ? bump() : 0)
		;
	return hits + 40;
}
""", 43),
    # r09 for-INIT expression statement + for-STEP void GROUP (the §2.4c
    # twin at the same grammar level): init runs once, step twice.
    "r09_forinit_step_void_groups": (CNT + """
int main(void)
{
	for (({ ({ bump(); }); }); hits < 3; ({ ({ bump(); }); }))
		;
	return hits + 40;
}
""", 43),
}

REFUSALS = {
    # f01 the VALUE door stays LOUD: same nested void group, but the value
    # is OWED (assign-RHS) — gcc rc1, blcc speaks §2.4c (VOID-VALUE-FALSE-
    # GREEN teeth: a law that opens the value door dies on this row).
    "f01_assign_rhs_held": (CNT + """
int main(void)
{
	int x = ({ ({ do { bump(); } while (0); }); });
	return x + 40;
}
""", "void value not ignored as it ought to be (§2.4c)"),
    # f02 §1c value use: void ternary tail used WHERE A VALUE IS OWED —
    # both-REFUSE (WAQ t04-family, row UNMOVED).
    "f02_cond_value_held": (CNT + """
int main(void)
{
	int x = ({ 1 ? bump() : 0; });
	return x + 40;
}
""", "void value not ignored as it ought to be (§1c)"),
    # f03 call-arg posture is a value door (risk seam 3, W-V e21): the
    # discard context never opens there — wall UNMOVED.
    "f03_call_arg_held": (CNT + """
static void sink(int v) { hits += v; }
int main(void)
{
	sink(({ ({ do { bump(); } while (0); }); }));
	return 42;
}
""", "void value not ignored as it ought to be (§2.4c)"),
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
def test_w11_run_pairs(name, tmp_path):
    src, expect = ROWS[name]
    rg, gexe = _build(src, name, "gcc", tmp_path)
    assert rg.returncode == 0, "gcc twin must compile %s: %s" % (name,
                                                                 rg.stderr[:400])
    gr = subprocess.run([gexe], capture_output=True, text=True)
    assert gr.returncode == expect, "%s gcc witness exit %s" % (name,
                                                                gr.returncode)
    rb, bexe = _build(src, name, "blcc", tmp_path)
    assert rb.returncode == 0, "%s: blcc REFUSED (the W11 wall):\n%s" % (
        name, (rb.stdout + rb.stderr)[:400])
    br = subprocess.run([bexe], capture_output=True, text=True)
    assert br.returncode == expect, "%s: blcc witness exit %s != %s" % (
        name, br.returncode, expect)


@pytest.mark.parametrize("name", sorted(REFUSALS))
def test_w11_refusal_faces(name, tmp_path):
    src, frag = REFUSALS[name]
    rg, _ = _build(src, name, "gcc", tmp_path)
    assert rg.returncode != 0, "gcc twin must refuse %s" % name
    rb, _ = _build(src, name, "blcc", tmp_path)
    assert rb.returncode != 0, "%s: blcc must keep the refusal (silent " \
        "accept here is the VOID-VALUE-FALSE-GREEN disarm)" % name
    err = rb.stdout + rb.stderr
    assert frag in err, "%s: refusal face moved (want %r):\n%s" % (name,
                                                                   frag,
                                                                   err[:400])


def test_w11_one_home_guard():
    # The §2.4c sentence has ONE speaker (the group use-home; the as_addr
    # refusal arm included — the W11 law did NOT author a second path),
    # §1c keeps its single speaker at `_ex_cond`, and `discard_value`
    # exists ONLY as the shipped `_se_run` arm + its one caller.
    # M4 W23d {CLEAN-3} {F-03} RETARGET BY NAME: blcc/codegen.py moved into
    # the blcc/codegen/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23d-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c m4w16 join).
    cg = "".join(open(os.path.join(REPO, "blcc", "codegen", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                        "codegen")))
                if f.endswith(".py"))
    # M4 W23f {CLEAN-5} {F-05} RETARGET BY NAME: blcc/expr_codegen.py moved
    # into the blcc/expr_codegen/ package byte-verbatim (harvest 706
    # MOVED=EMPTY, verdict .tmp/evidence/m4-w23f-verdict.md); the joined
    # package is the SAME scan domain — every count below is UNMOVED in
    # scope and value (precedent e2045aa + w23c/w23d/w23e joins).
    ec = "".join(open(os.path.join(REPO, "blcc", "expr_codegen", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                    "expr_codegen")))
                if f.endswith(".py"))
    assert cg.count("void value not ignored as it ought to be") == 2, \
        "§2.4c text grew a second home in codegen.py"
    assert ec.count("void value not ignored as it ought to be") == 1, \
        "§1c text grew a second home in expr_codegen.py"
    assert cg.count("discard_value") == 3, \
        "the drop law escaped its ONE home (def + arm + caller)"
