r"""M4-CLOSE W15d (card 13141 / MC 12404.2.218) — EMITTER+COLLECT:
the FAM COMPOUND-LITERAL normalization door (§1 row 13, literal caller
only) + the INTERNAL tentative-tentative one-object law (C11 6.9.2p2),
priced by the W15a classification (.tmp/evidence/m4-w15a-classification.md:
5 units / 2 shapes — R2 fs/proc/base.o + net/ethtool/ioctl.o +
net/ipv6/ipv6_sockglue.o + net/ipv6/ndisc.o; R7 net/netlink/genetlink.o)
against the measured 14-row base column (@97b3fb9, the W15c CLOSED tip).

THE TWO SHAPES (W15a §3, VERBATIM seed walls):

  R2 — "…: sema: cannot emit expression, found 'construct'" at
      fs/proc/base.c:2388:39, net/ethtool/ioctl.c:879:41,
      net/ipv6/ipv6_sockglue.c:267:50, net/ipv6/ndisc.c:562:25.
      Seed ROOT (W15a measured narrowing + this wave's trace): a
      COMPOUND LITERAL of a struct that carries a FLEXIBLE ARRAY MEMBER.
      The designator normalization home `_norm_init` builds its slot
      view through `_init_slots`, which answers None for a struct with
      an unsizable member (§2.13 posture) — so the literal's raw `Desig`
      nodes survive into `_emit_clit_slot`/`_init_local`, whose slot
      walk (the types.py layout, where the §1 row 13 fam slot EXISTS
      with size 0) hands a raw `Desig` to `_emit_expr`: no `_ex_desig`
      handler → the FALLBACK 'construct'. W15d opens ONE named door:
      the COMPOUND-LITERAL caller (`norm_init` wiring) passes lit=True;
      `_init_slots` then models the trailing flex member exactly as the
      SHIPPED `_struct_layout` law already does (§1 row 13: zero bytes
      at the header end, size 0). EVERY DECL-POSITION caller keeps the
      None posture UNMOVED — r01 pins the shipped 'construct' refusal
      at the local designated decl, R3 pins the data-side §4 global
      sentence (the W15e law), both VERBATIM at both ends.
      A SUPPLIED flex member stays the §5 §1-row-13 LOUD (r02, the
      sentence the shipped codegen/data door already speaks — the
      literal door refuses at the normalization home, never silently).

  R7 — "net/netlink/genetlink.c:819:27: sema: redefinition of global
      'genl_ctrl', found 'genl_ctrl'".
      Seed ROOT (W15a own read + the gcc twin measured here): genetlink
      declares `static struct genl_family genl_ctrl;` TWICE — two
      TENTATIVE declarations of ONE internal-linkage object, which C11
      6.9.2p2 allows (gcc-11.4 rc0, measured t01 twin). blcc/codegen.py
      `_collect` carries the W-AC §2.8 one-object rule already; W15d
      adds the INTERNAL tentative-tentative arm: the FIRST row stands,
      the single emission walk emits ONE object (the W-AC i5 .bss bytes
      UNMOVED). The boundaries stay the W-AC NAMED residuals: two
      EXTERNAL tentatives (rd04, the COMMON-merge decision that card
      priced separately — r04) and a tentative AFTER a definition (r05)
      keep the LOUD; a static-after-extern linkage clash (r06) is
      pair-LOUD with gcc (measured both sides).

GATE IS THE WALL: both arms answer ONLY where a wall answered before (a
FAM literal raised 'construct'; a repeated internal tentative raised
redefinition) — every previously-emitted object folds byte-identically,
and the fresh roll + harvest re-execute the claim (flipguard held-face
sentence-identical + accept-guard NAMED/UNCLAIMED, waz2 law).

RED-FIRST CONTRACT (measured @97b3fb9 at own hands — logs/
battery-base-redfirst.txt): f01-f05 + t01 FAIL on the VERBATIM seed
sentences; r02 FAILS on the sentence face (base answers 'construct',
the tip answers the §5 row-13 sentence); the one-home guard FAILS (the
tip forms do not exist yet). t02/r01/r03/r04/r05/r06/p01 are the
honest-GREEN both-end witnesses — the held refusals and the shipped
laws this wave must NOT move. At tip ALL legs GREEN.

M4 W15e {RETARGET} (MC 12404.2.219): n01/n02 were the finding rows
pinning the two non-flip roots LOUD. The W15e wave priced and OPENED
both roots — the typeof-CAST brace list at the compound-literal door
and the const-qualified return at the Call arm (its split-line gloss
CORRECTED by measurement: newline innocent) — so the two legs now run
the rc0 SPINE as run-pairs, SUPERSEDED-IN-PLACE with the RED-first
witness at the W15e tip (exactly {n01, n02} failed before the
retarget). Every OTHER leg of this battery is UNMOVED; the W15d doors
(FAM literals, internal tentatives) and the p01 pin-site refusal stay
as shipped.
"""
import os
import re
import subprocess
import sys

import pytest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)

REC_GCC = ["gcc", "-std=gnu89", "-Os", "-mno-sse", "-mno-sse2",
           "-mno-80387", "-fno-stack-protector", "-fno-pic"]

ROWS = {
    # ---- R2: the FAM compound literal at the three corpus postures.
    # RED at base: "cannot emit expression, found 'construct'" (the
    # dispatch FALLBACK the seed units raise VERBATIM).
    "f01_fam_lit_assign_through_ptr": ("""
struct w15d_nd { int a; char opt[]; };
struct w15d_nd w15d_g;
int main(void) {
	struct w15d_nd *msg = &w15d_g;
	*msg = (struct w15d_nd){ .a = 7 };
	return msg->a - 7;
}
""", 0),
    "f02_fam_lit_address_of_arg": ("""
struct w15d_gf { int iface; unsigned char flex[]; };
int w15d_ms(struct w15d_gf *p) { return p->iface; }
int main(void) { return w15d_ms(&(struct w15d_gf){ .iface = 3 }) - 3; }
""", 0),
    "f03_fam_lit_nested_designated": ("""
struct w15d_hdr { unsigned char type; unsigned char code; };
struct w15d_msg { struct w15d_hdr icmph; unsigned char opt[]; };
struct w15d_msg w15d_buf;
int main(void) {
	struct w15d_msg *msg = &w15d_buf;
	*msg = (struct w15d_msg){ .icmph = { .type = 136, .code = 0 } };
	return msg->icmph.type - 136;
}
""", 0),
    # partial designated literal: the UNSUPPLIED fixed members are zero
    # (the shipped zero-first law), the flex tail spans nothing.
    "f04_fam_lit_partial_zeroes_rest": ("""
struct w15d_p { int a; int b; char f[]; };
struct w15d_p w15d_pg;
int main(void) {
	struct w15d_p *p = &w15d_pg;
	*p = (struct w15d_p){ .b = 5 };
	return p->a + p->b - 5;
}
""", 0),
    # the §1 row 11 unwrap at the decl position: the literal normalizes
    # at ITS OWN caller, the decl keeps the shipped splice law.
    "f05_fam_lit_local_decl_init": ("""
struct w15d_q { int a; char f[]; };
int main(void) {
	struct w15d_q s = (struct w15d_q){ .a = 9 };
	return s.a - 9;
}
""", 0),
    # ---- R7: two INTERNAL tentative declarations are ONE object
    # (C11 6.9.2p2; the genetlink `genl_ctrl` shape). RED at base:
    # "redefinition of global 'w15d_ctrl'" VERBATIM. Zero-init stands.
    "t01_tentative_tentative_static": ("""
struct w15d_fam { int id; };
static struct w15d_fam w15d_ctrl;
static struct w15d_fam w15d_ctrl;
int main(void) { return w15d_ctrl.id; }
""", 0),
    # ---- M4 W15e {RETARGET} (MC 12404.2.219): the two finding rows of
    # this wave's COMMIT-2 flip to rc0 run-pairs — SUPERSEDED-IN-PLACE by
    # the W15e doors, WITNESSED RED-FIRST at the W15e tip BEFORE this
    # retarget (logs/w15d-at-tip-redfirst.txt: exactly {n01, n02} fail).
    # n01: the typeof-CAST brace list opens at the LITERAL door
    # (tests/test_core_m4w15e.py j01 owns the law now); the DECL posture
    # and the FAM literal posture of THIS wave are UNMOVED (j04, r01).
    "n01_base_c_typof_cast_brace_lands": ("""
struct w15d_gr { void *root; };
int main(void) {
	struct w15d_genradix {
		struct w15d_gr tree;
		char type[0] __attribute__((aligned(1)));
	} fa;
	fa = (typeof(fa)) { .tree = { .root = (void *)0 }, };
	return fa.tree.root != 0;
}
""", 0),
    # n02: the deeper genetlink wall — the W15e MEASURED root is the
    # const-qualified return node at the Call arm (the newline split is
    # INNOCENT: same-line const FAILS, split-line non-const rc0, both
    # measured at W15e hands); the E1 materialization lands the arrow.
    "n02_genetlink_const_ret_lands": ("""
struct w15d_dinfo { int op; };
struct w15d_dinfo w15d_real = { 7 };
struct w15d_cb { void *data; };
static inline const struct w15d_dinfo *
w15d_dumpit_info(struct w15d_cb *cb)
{
	return cb->data;
}
int main(void) { struct w15d_cb cb; cb.data = &w15d_real;
	return w15d_dumpit_info(&cb)->op - 7; }
""", 0),
    # honest-GREEN both ends: the SHIPPED W-AC tentative+definition arm
    # (rd01 family) over the same internal linkage — this wave must not
    # move it; the leg goes RED the day the door replaces that arm.
    "t02_tentative_then_definition": ("""
struct w15d_f2 { int id; };
static struct w15d_f2 w15d_c2;
static struct w15d_f2 w15d_c2 = { 4 };
int main(void) { return w15d_c2.id - 4; }
""", 0),
}

REFUSALS = {
    # r01: THE GATE-IS-THE-WALL WITNESS — the DECL-position designated
    # init of a FAM struct keeps the shipped raw-`Desig` refusal
    # VERBATIM (found 'construct'). The door opens for the literal
    # CALLER only; if this ever goes rc0 the flag leaked into the decl
    # path. gcc side of this NAMED LOUD-DIV is rc0.
    "r01_fam_designated_decl_stays": ("""
struct w15d_r1 { int a; char f[]; };
int main(void) { struct w15d_r1 s = { .a = 1 }; return s.a - 1; }
""", "cannot emit expression", False),
    # r02: a SUPPLIED flexible member in a LITERAL is the §5 §1 row 13
    # LOUD — the sentence the shipped codegen/data door already speaks.
    # RED-FIRST at base (base answers the raw 'construct' FALLBACK
    # instead); pair-LOUD: gcc refuses too (measured at own hands).
    "r02_supplied_fam_in_literal": ("""
struct w15d_r2 { int a; char f[]; };
struct w15d_r2 w15d_t2;
int main(void) {
	struct w15d_r2 *p = &w15d_t2;
	*p = (struct w15d_r2){ .a = 1, .f = { 1 } };
	return 0;
}
""", "a flexible array member initializer is not in the subset", True),
    # r04: rd04 NAMED residual boundary — two EXTERNAL tentatives stay
    # the LOUD (the COMMON-merge law is W-AC's separately priced
    # decision); gcc rc0. This wave's door is the INTERNAL half only.
    "r04_two_external_tentatives": ("""
int w15d_h;
int w15d_h;
int main(void) { return 0; }
""", "redefinition of global 'w15d_h'", False),
    # r05 [SUPERSEDED M6k, card 13665]: this STATIC def+bare-re-decl
    # shape was the NAMED LOUD-DIV (blcc LOUD, the fixture's own comment
    # says "measured rc0 at gcc here"). M6k K-6 MEASURED the gcc law
    # again (probes m1.c: rc0 SILENT, -fno-common included; C11
    # 6.9.2p2's tentative-definition clause covers EXTERNAL linkage
    # only, so a `static` no-init row after the definition is a plain
    # RE-DECLARATION) and OPENED it. The run-pair face rides the new
    # card's legs (test_core_m6k_doors.py e50/e51: pair rc0, single
    # emission); the r04 EXTERNAL row and the r06 linkage-clash twin
    # stand UNMOVED (both still refuse here).
    # r06: linkage clash is PAIR-LOUD (measured: gcc 11.4 refuses
    # "static declaration … follows non-static"; blcc refuses redef).
    "r06_extern_then_static_pair_loud": ("""
int w15d_b6;
static int w15d_b6;
int main(void) { return w15d_b6; }
""", "redefinition of global 'w15d_b6'", True),
    # p01: THE PIN-SITE FACE (kernel/signal.c:1519:5, W15-E DEFER-NAMED
    # riding W20): the by-value sigval param refusal VERBATIM, found
    # 'addr' BY NAME — RED at BOTH ends of this wave (PIN-GUARD teeth).
    # The gcc side of this LOUD-DIV is rc0 (measured, W15c pair set).
}


def _build(src, tag, kind, tmp_path, obj=False):
    c = os.path.join(str(tmp_path), tag + ".c")
    with open(c, "w") as fh:
        fh.write(src)
    if kind == "gcc":
        exe = os.path.join(str(tmp_path), tag + ("gcc.o" if obj else ".gcc"))
        cmd = REC_GCC + (["-c", c, "-o", exe] if obj else
                         ["-no-pie", c, "-o", exe])
        env = None
    else:
        exe = os.path.join(str(tmp_path), tag + ("blcc.o" if obj else ".blcc"))
        cmd = ([sys.executable, "-m", "blcc", "-c", c, "-o", exe] if obj
               else [sys.executable, "-m", "blcc", c, "-o", exe])
        env = {"PYTHONPATH": REPO, "PATH": "/usr/bin:/bin", "LC_ALL": "C"}
    r = subprocess.run(cmd, capture_output=True, text=True, cwd=REPO,
                       env=env, timeout=600)
    return r, exe


@pytest.mark.parametrize("name", sorted(ROWS))
def test_w15d_run_pairs(name, tmp_path):
    src, expect = ROWS[name]
    rg, gexe = _build(src, name, "gcc", tmp_path)
    assert rg.returncode == 0, "gcc twin must compile %s: %s" % (name,
                                                                 rg.stderr[:400])
    gr = subprocess.run([gexe], capture_output=True, text=True)
    assert gr.returncode == expect, "%s gcc witness exit %s" % (name,
                                                                gr.returncode)
    rb, bexe = _build(src, name, "blcc", tmp_path)
    assert rb.returncode == 0, "%s: blcc REFUSED (the W15d wall):\n%s" % (
        name, (rb.stdout + rb.stderr)[:400])
    br = subprocess.run([bexe], capture_output=True, text=True)
    assert br.returncode == expect, "%s: blcc witness exit %s != %s (the " \
        "W12/W13 gcc-twin VALUE-parity law)" % (name, br.returncode, expect)


@pytest.mark.parametrize("name", sorted(REFUSALS))
def test_w15d_refusal_faces(name, tmp_path):
    src, frag, gcc_refuses = REFUSALS[name]
    rb, _ = _build(src, name, "blcc", tmp_path, obj=True)
    err = rb.stdout + rb.stderr
    assert rb.returncode != 0, "%s: blcc must keep the refusal (a silent " \
        "accept here is the EMITTER+COLLECT false-green disarm)" % name
    assert frag in err, "%s: refusal face moved (want %r):\n%s" % (name,
                                                                   frag,
                                                                   err[:400])
    rg, _ = _build(src, name, "gcc", tmp_path, obj=True)
    if gcc_refuses:
        assert rg.returncode != 0, "gcc twin must refuse %s: %s" % (name,
                                                                    rg.stderr[:300])
    else:
        assert rg.returncode == 0, "%s: the gcc side of the NAMED LOUD-DIV " \
            "moved (measured rc0 at own hands): %s" % (name, rg.stderr[:300])


def _objdump_hex(o, section):
    d = subprocess.run(["objdump", "-s", "-j", section, o],
                       capture_output=True, text=True).stdout
    out = []
    for l in d.splitlines():
        parts = l.split()
        if len(parts) < 3 or not re.fullmatch(r"[0-9a-f]+", parts[0]):
            continue
        hexs = []
        for t in parts[1:]:
            if re.fullmatch(r"[0-9a-f]{4}", t) or \
                    re.fullmatch(r"[0-9a-f]{8}", t):
                hexs.append(t)
            else:
                break
        if hexs:
            out.append("".join(hexs))
    return "".join(out)


def test_w15d_global_fam_init_data_unchanged(tmp_path):
    # FAIRNESS / GATE-IS-THE-WALL bar: the DECL-position designated init
    # of a flex-carrying struct (the events/core R3c posture) is the
    # SHIPPED fold (W15b {GLOBAL-DATA-FOLD}) — rc0 with the SAME .data
    # bytes at both ends of this wave. The literal door must not touch
    # the data path: if these bytes move, the flag leaked.
    src = """
struct w15d_evt { unsigned int nr; unsigned long entries[]; };
struct w15d_evt w15d_empty = { .nr = 3, };
int main(void) { return (int)w15d_empty.nr - 3; }
"""
    rg, go = _build(src, "gd3", "gcc", tmp_path, obj=True)
    assert rg.returncode == 0, "gcc twin refused: %s" % rg.stderr[:300]
    rb, bo = _build(src, "gd3", "blcc", tmp_path, obj=True)
    assert rb.returncode == 0, "global designated FAM init refused:\n%s" % (
        rb.stdout + rb.stderr)[:300]
    g, b = _objdump_hex(go, ".data"), _objdump_hex(bo, ".data")
    assert g, "no .data to compare (gcc parse moved?)"
    assert g == b, "the data path MOVED: gcc %s vs blcc %s" % (g, b)


def test_w15d_single_emission_of_the_tentative(tmp_path):
    # THE COLLECT leg: two internal tentatives are ONE object — the
    # symbol is defined EXACTLY ONCE and rides .bss zero-init (the W-AC
    # i5 emission bytes UNMOVED; a second .bss row is the
    # double-definition corruption the door must never print).
    src = ROWS["t01_tentative_tentative_static"][0]
    rb, bo = _build(src, "t01e", "blcc", tmp_path, obj=True)
    assert rb.returncode == 0, "t01 emission leg refused:\n%s" % (
        rb.stdout + rb.stderr)[:300]
    out = subprocess.run(["objdump", "-t", bo], capture_output=True,
                         text=True).stdout
    rows = [l for l in out.splitlines()
            if re.search(r"\bw15d_ctrl\b", l)]
    assert len(rows) == 1, "w15d_ctrl not defined EXACTLY once:\n%s" % out
    assert ".bss" in rows[0], "the tentative left .bss (moved section):\n%s" \
        % rows[0]


def test_w15d_one_home_guard():
    # ONE home per law: the fam slot enters the parser's slot view
    # EXACTLY once and ONLY through the flagged call; the §5 supplied-
    # flex refusal at the normalization home lives ONCE; the tentative
    # arm is the ONE new _collect door. RED at base (the tip forms do
    # not exist yet) — the guard is the shape, not a grep habit.
    # M4 W23e {CLEAN-4} {F-04} RETARGET BY NAME: blcc/parser.py moved into
    # the blcc/parser/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23e-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c/w23d joins).
    p = "".join(open(os.path.join(REPO, "blcc", "parser", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                       "parser")))
                if f.endswith(".py"))
    assert p.count("self._init_slots(ty, lit)") == 2, \
        "the slot view must answer through the flagged callers only"
    assert p.count("self._init_slots(ty)") == 0, \
        "an unflagged slot-view call would leak the literal door into " \
        "the decl posture"
    assert p.count("self._fam_slot(") == 2, \
        "the §1 row 13 member test must be ONE predicate, shared by the " \
        "slot view and the refusal"
    assert p.count('"a flexible array member initializer is "') == 1, \
        "the supplied-flex refusal must enter the normalization home " \
        "exactly once"
    # M4 W23d {CLEAN-3} {F-03} RETARGET BY NAME: blcc/codegen.py moved into
    # the blcc/codegen/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23d-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c m4w16 join).
    c = "".join(open(os.path.join(REPO, "blcc", "codegen", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                        "codegen")))
                if f.endswith(".py"))
    assert c.count("prev.is_static and d.is_static") == 1, \
        "the internal tentative arm is not the ONE shipped _collect door"


def test_w15d_p01_pin_shape_lands_rc0(tmp_path):
    # M4 W18 RETARGET (MC 12404.2.225): this REFUSALS-table row
    # `p01_pin_shape_sigval_param_addr` moved OUT to a dedicated leg — the union-by-value refusal at
    # the two by-value homes retired for the MEASURED INTEGER-class
    # closed set (run-pair receipts .tmp/evidence/m4-w18-pairs/; the
    # RED-first witness: the OLD leg FAILED at tip bytes,
    # .tmp/evidence/m4-w18/logs/L12-*). The shape stays VERBATIM.
    src = ("union w15d_sigval { int sival_int; void *sival_ptr; };\n"
           "int w15d_kill_pid_usb_asyncio(int sig, int errno, "
           "union w15d_sigval addr)\n{\n\treturn sig + addr.sival_int;"
           "\n}\nint main(void) { return 0; }\n")
    rb, _ = _build(src, "p01_lands", "blcc", tmp_path, obj=True)
    assert rb.returncode == 0, rb.stdout + rb.stderr
