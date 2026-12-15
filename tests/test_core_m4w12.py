# LINES reason: one wave (M4 W12 MC 13052): the aggregate-init copy law,
# its refusal faces and the F-2 mutant witnesses are ONE contract; the
# run-pair rows are the measured law table and stay beside their gate.
"""M4 W12 law battery (MC 12404 / job 13052) — the AGGREGATE-INIT COPY LAW
(the cannot-load-16 struct-copy class, sims W12 row QUOTED VERBATIM in the
LEDGER ship row).

THE LAW. `struct frag_v6_compare_key key = { .saddr = hdr->saddr, … }`
(net/ipv6/reassembly.c:88:16 — the W11-NAMED W12 wall) and the class units'
siblings die `cannot load a 16-byte value (§4), found 'load'`: a brace-
initializer element whose MEMBER TYPE is an aggregate was evaluated through
the VALUE door — `_emit_expr` + `_store` — and the §4 load table has no row
for a 16/24/52-byte struct. ASSIGNMENT already ships the measured law
(W-H COMMIT-2 `_assign_copy`, MC 12645): the source is an ADDRESS
(`_emit_addr`), the bytes move through the ONE block-copy home `_copy_block`
(chunked GPR ≤ 16, `rep movsb` beyond, ZERO libcalls). THIS commit extends
that SAME family to the init slot in `_init_item` — one home, no second copy
law, no width-specific codegen arm (the width table is `_copy_block`'s,
measured and UNMOVED). THE GATE IS THE WALL: only widths the §4 load table
CANNOT answer (sz > 8) take the copy path; sz <= 8 (incl. the EMPTY struct,
W-S MC 12716) keeps the SHIPPED value-door path UNMOVED, so every object
that compiled at base compiles BYTE-IDENTICAL (brief law "prior entries
drift=0"; the first-try gate was measured moving 5 accepted objects and was
tightened to the dead widths — NAMED in the LEDGER COMMIT-1b row). The init
source answers through the SHIPPED `_emit_addr` address door only — a
struct-RETURNING call rides the shipped W-M call-temp (i08); anything
`_emit_addr` cannot address keeps its existing refusal (the arm invents NO
hidden return, NO second path).

WIDTHS (measured-not-guessed, brief law): the base face of the ten class
units (sims 8 + route.c W7-gate + reassembly W11 move) carries the 16-byte
carrier; 24/52 are sims-priced with NO base-face carrier at the class units
(NAMED OUT, no claim minted). The mechanism is width-generic through
`_copy_block`; the battery claims ONLY what the units measure.

F-2 WITNESSES (W11 gate routing, card 12404.2.196): x01 feeds the for-INIT
grammar slot a VOID-TERNARY (the INIT-arm home; the m4 mutant anchor), x02
feeds the discarded-position adjudication a NON-VOID-tailed group whose tail
contains the VOID-CAST level (the voidness-arm adjudication; the m2 mutant
anchor), x03 RE-TARGETS r09 to a construct that dies under the W11 VOID-OFF
plant (cast-to-void over a void ternary at the for-STEP grammar level — the
COMMIT-1b home), witness-first: each RED on the mutant bytes, GREEN shipped.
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

# The 16-byte carriers, verbatim-scaled from the class units' streams:
# frag_v6_compare_key (reassembly), fib/ipv6 key shapes with struct in6_addr
# members (16 bytes: two longs here, same size class).
BIG16 = "struct addr { long a, b; };\n"

ROWS = {
    # i01 THE DOOR verbatim: net/ipv6/reassembly.c:88:16 posture — a
    # DESIGNATED aggregate element initialized FROM AN OBJECT (the W11
    # sentence `cannot load a 16-byte value (§4), found 'load'`).
    "i01_designator16": (BIG16 + """
struct key { long id; struct addr saddr; int iif; };
int main(void)
{
	struct addr s = { 7, 35 };
	struct key k = { .id = 1, .saddr = s, .iif = 2 };
	return (int)(k.saddr.a + k.saddr.b - k.id - k.iif);
}
""", 39),
    # i02 the positional (non-designated) twin at a nested slot:
    "i02_positional16": (BIG16 + """
struct key { long id; struct addr saddr; int iif; };
int main(void)
{
	struct addr s = { 7, 35 };
	struct key k = { 1, s, 2 };
	return (int)(k.saddr.a + k.saddr.b - k.id - k.iif);
}
""", 39),
    # i03 aggregate ARRAY of aggregate, whole-element inits:
    "i03_elem_array16": (BIG16 + """
int main(void)
{
	struct addr p = { 20, 22 };
	struct addr q = { 1, 0 };
	struct addr arr[2] = { p, q };
	return (int)(arr[0].a + arr[1].a + arr[0].b);
}
""", 43),  # 20+1+22 (fixture arithmetic bug of MINE, corrected to the
           # gcc oracle pre-GREEN — the W11 r08 precedent)
    # i04 the UNION twin: a designated union member of aggregate type
    # lands at offset 0 of the zeroed extent (union slots OVERLAP).
    "i04_union_member16": (BIG16 + """
union u { struct addr b; long l[2]; };
int main(void)
{
	struct addr s = { 7, 35 };
	union u x = { .b = s };
	return (int)(x.l[0] + x.l[1] - 1);
}
""", 41),
    # i05 EMPTY struct (W-S MC 12716): copying ZERO bytes, identity rides
    # addresses — both sides compile rc0, exit witness equal.
    "i05_empty_struct": ("""
struct empty { };
struct box { struct empty e; int v; };
int main(void)
{
	struct empty z;
	struct box b = { .e = z, .v = 42 };
	return b.v;
}
""", 42),
    # i06 the assign-vs-init EQUIVALENCE pin: same shape through the
    # shipped W-H assignment law (UNMOVED at base — the honest-UNMOVED row
    # proves the new arm did NOT move the assignment family with it).
    "i06_assign_hold": (BIG16 + """
struct key { long id; struct addr saddr; int iif; };
int main(void)
{
	struct addr s = { 7, 35 };
	struct key k;
	k.id = 1; k.iif = 2;
	k.saddr = s;
	return (int)(k.saddr.a + k.saddr.b - k.id - k.iif);
}
""", 39),
    # i07 array-typed init ELEMENT (gcc rc0 WITH -Wint-conversion — the
    # scalar-decay element posture): UNMOVED by this wave — the arm gated
    # on the aggregate (struct/union) family only; exit witness equal.
    "i07_array_element_hold": ("""
struct box { int a[2]; int v; };
int main(void)
{
	int src[2] = { 1, 2 };
	struct box b = { .a = src, .v = 42 };
	return b.v;
}
""", 42),
    # i08 aggregate init from a STRUCT-RETURNING CALL: the shipped struct
    # call-temp (W-M) answers it at the SAME address door — a hidden
    # return is STILL not invented here (my FIRST-DRAFT f01 leg assumed a
    # §5 return wall; base rc0 on the direct call CORRECTED the premise
    # pre-GREEN, own hands run-pair below — the W11 r08 correction
    # precedent).
    "i08_init_from_struct_call": (BIG16 + """
struct addr f(void) { struct addr r; r.a = 7; r.b = 35; return r; }
struct key { long id; struct addr saddr; };
int main(void)
{
	struct key k = { .id = 1, .saddr = f() };
	return (int)(k.saddr.a + k.saddr.b - k.id);
}
""", 41),
    # x01 F-2 m4 KILLER: the for-INIT grammar slot with a VOID TERNARY
    # (values die by grammar §6.8.5.3 — the _stmt_for INIT-arm home).
    "x01_forinit_void_ternary": (CNT + """
int main(void)
{
	int c = 1, i = 0;
	for (c ? bump() : 0; i < 2; i = i + 1)
		;
	return hits + 40;
}
""", 41),
    # x02 the NON-VOID adjudication face: a DISCARDED group whose lifted
    # tail is NON-VOID (the comma) with the cast-to-void LEVEL inside —
    # adjudication must consult VOIDNESS (gate F-2: m2 voidness-blind has
    # NO observable miscompile face, own re-derivation; its battery kill
    # is the DETERMINISTIC guard leg below, NAMED — x02 keeps the family
    # face pinned: value door for the non-void tail, bump runs ONCE).
    "x02_nonvoid_tail_castvoid": (CNT + """
int main(void)
{
	({ (void)bump(), 41; });
	return hits + 41;
}
""", 42),
    # x03 r09 RE-TARGET (F-2): cast-to-void over a VOID TERNARY at the
    # for-STEP grammar level — the COMMIT-1b spine at the level the
    # VOID-OFF plant removes (witness-first: RED on the reverted bytes,
    # step runs THREE times).
    "x03_forstep_castvoid_ternary": (CNT + """
int main(void)
{
	int c = 1, i = 0;
	for (i = 0; i < 3; i = i + 1, (void)(c ? bump() : 0))
		;
	return hits + 40;
}
""", 43),
}

REFUSALS = {
    # f02 cast-to-struct stays the §5 wall (gcc rc1 gnu89 — both-REFUSE
    # twin): the new arm's `_emit_addr` never blesses a cast node.
    "f02_cast_struct_held": (BIG16 + """
int main(void)
{
	struct addr x = (struct addr)1;
	return (int)x.a;
}
""", "cast to 'struct'"),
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
def test_w12_run_pairs(name, tmp_path):
    src, expect = ROWS[name]
    rg, gexe = _build(src, name, "gcc", tmp_path)
    assert rg.returncode == 0, "gcc twin must compile %s: %s" % (name,
                                                                 rg.stderr[:400])
    gr = subprocess.run([gexe], capture_output=True, text=True)
    assert gr.returncode == expect, "%s gcc witness exit %s" % (name,
                                                                gr.returncode)
    rb, bexe = _build(src, name, "blcc", tmp_path)
    assert rb.returncode == 0, "%s: blcc REFUSED (the W12 wall):\n%s" % (
        name, (rb.stdout + rb.stderr)[:400])
    br = subprocess.run([bexe], capture_output=True, text=True)
    assert br.returncode == expect, "%s: blcc witness exit %s != %s" % (
        name, br.returncode, expect)


@pytest.mark.parametrize("name", sorted(REFUSALS))
def test_w12_refusal_faces(name, tmp_path):
    src, frag = REFUSALS[name]
    rg, _ = _build(src, name, "gcc", tmp_path)
    assert rg.returncode != 0, "gcc twin must refuse %s" % name
    rb, _ = _build(src, name, "blcc", tmp_path)
    assert rb.returncode != 0, "%s: blcc must keep the refusal (silent " \
        "accept here is the LOAD-16-FALSE-GREEN disarm)" % name
    err = rb.stdout + rb.stderr
    assert frag in err, "%s: refusal face moved (want %r):\n%s" % (name,
                                                                   frag,
                                                                   err[:400])


def test_w12_one_home_guard():
    # The §4 load sentence keeps its ONE speaker; the copy law stays in
    # its ONE home `_copy_block`; the init arm is the ONLY aggregate branch
    # in `_init_item` (no second copy path, no width table forked).
    # M4 W23d {CLEAN-3} {F-03} RETARGET BY NAME: blcc/codegen.py moved into
    # the blcc/codegen/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23d-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c m4w16 join).
    cg = "".join(open(os.path.join(REPO, "blcc", "codegen", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                        "codegen")))
                if f.endswith(".py"))
    assert cg.count('"cannot load a {}-byte value (§4)".format(sz)') == 1, \
        "the §4 load sentence grew a second home"
    seg = cg[cg.index("def _init_item"):cg.index("def _init_item") + 3000]
    assert seg.count("self._copy_block(") == 1, \
        "_init_item grew a second copy path (ONE home: _copy_block)"
    assert "_emit_addr(item)" in seg, \
        "the aggregate init element lost its address-source law"


def test_w12_f2_witness_guard():
    # F-2 WITNESSES (W11 gate card 12404.2.196): the VOIDNESS adjudication
    # of `_se_run` and the for-INIT grammar arm are the two anchors the
    # gate's m2/m4 mutants flipped — their SHIPPED form is pinned verbatim
    # HERE, so either mutation goes battery-RED on the spot the corpus
    # alone cannot see (the gate measured NO miscompile: "the
    # DISCRIMINATOR'S VOIDNESS ARM + INIT ARM are simply unwitnessed" —
    # this leg + x01/x03 close that hole deterministically).
    # M4 W23d {CLEAN-3} {F-03} RETARGET BY NAME: blcc/codegen.py moved into
    # the blcc/codegen/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23d-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c m4w16 join).
    cg = "".join(open(os.path.join(REPO, "blcc", "codegen", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                        "codegen")))
                if f.endswith(".py"))
    assert cg.count("if discard_value and self._se_void_value(n.value):") \
        == 1, "the voidness adjudication (m2 anchor) moved"
    assert cg.count("self._discarding = True\n            "
                    "self._emit_expr(n.init.expr)") == 1, \
        "the for-INIT grammar arm (m4 anchor) moved"
