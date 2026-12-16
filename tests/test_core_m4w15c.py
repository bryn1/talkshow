r"""M4-CLOSE W15c (card 13137 / MC 12404.2.217) — LAYOUT-SCAN:
the DEFINED-EMPTY-aggregate size law at the §2.13 fold mirror + the
trailing multi-dimensional flexible-array declarator door, priced by the
W15a classification (.tmp/evidence/m4-w15a-classification.md: 4 units /
2 shapes) against the measured 18-row base column (@b5933f2, the W15b
CLOSED tip).

THE TWO SHAPES (W15a §3, VERBATIM seed walls):

  W15-B block/bio.o + fs/block_dev.o —
      "parse: __builtin_offsetof: incomplete member layout (§2.13): REAL
       BLOCKER member '(anonymous)' of 'bio' unsizable: '<anon@…/
       include/linux/blk_types.h:240#324>' layout needs info the fold
       cannot compute, found '('"
      Seed ROOT (W15a own read): blk_types.h:238-243 is an EMPTY
      anonymous UNION in the accept config — every member compiled out.
      THE FOLD MIRROR LAGS THE SHIPPED CODEGEN LAW: TypeMap keys the
      DEFINED/INCOMPLETE law on `is None` and sizes a defined-empty
      aggregate 0 (M4 W-S, MC 12716, the spinlock typedef class —
      gcc -Os MEASURED sizeof(struct/union {}) = 0, align 1); the
      parse-side _csize_impl union arm still answered None for ANY
      zero-member aggregate ("if not mss: return None" conflated the
      DEFINED-EMPTY aggregate with the padding-only one). W15c takes the
      shipped law at the ONE fold home: defined-empty (no members AT
      ALL) sizes 0; a padding-only aggregate (members exist, every one
      width-0) keeps the current None posture UNTOUCHED (no measured
      law for it, corpus volume 0 — r01 pins it unchanged).

  W15-C drivers/net/virtio_net.o + net/socket.o —
      "include/uapi/linux/virtio_net.h:254:11: sema: 'array' members of
       a struct must have a fixed size (§5), found '['"
      Source: `__u8 macs[][ETH_ALEN];` — the packed TRAILING 2-D flex
      (gcc gnu89 accepts: the unsized dimension is the OUTERMOST one;
      the element `macs[i]` is a complete char[6]). The shipped
      fam_only door admitted ONLY a single unsized bracket; the door
      W15c opens is named and position-lawed: exactly ONE unsized
      dimension AND it is the OUTERMOST declarator dimension (the last
      one the inside-out fold wraps). `[6][]` (inner incomplete
      element — gcc ERROR) and `[][]` (two unsized) keep the §5 wall
      byte-ident; the §1 row-13 PLACEMENT law (not-at-end / in-a-union /
      alone) rides the new fam flag UNMOVED because it keys `.fam`.

GATE IS THE WALL: both arms open ONLY on shapes that walled before (a
defined-empty aggregate answered None everywhere; a multi-dim member with
an unsized outer dim raised §5) — every previously-computable size and
every previously-accepted/ refused declarator folds byte-identically, and
the fresh roll + harvest re-execute the claim (flipguard held-14/14
sentence-identical + accept-guard NAMED/UNCLAIMED, waz2 law).

PIN-GUARD: the CURRENT walk pin is the kernel/signal.c:1519:5
"struct passed by value" refusal (W15-E DEFER-NAMED, rides W20). This
wave touches NO codegen param law; leg p01 PINS the pin site's raise
face VERBATIM (found 'addr' BY NAME) RED at BOTH ends — if this wave
ever moved it, the face (and the walk leg) goes loud, never silent.

RED-FIRST CONTRACT (measured @b5933f2 — the run-pair legs FAIL on the
base sentences: b01/b02 on the §2.13 unsizable wall, c01/c03 on the §5
member-array wall; the one-home guard g01 FAILS (the arms are the tip
shape); b03/b04 are the honest-GREEN codegen-law witnesses (TypeMap
already sizes defined-empty 0 — the legs pin fold/codegen AGREEMENT and
fail loud if the two ever diverge); c02, r01-r04 pin held refusals and
the open scalar-FAM door — GREEN both ends). At tip ALL legs GREEN.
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
    # ---- W15-B: offsetof chains PAST a defined-empty anonymous union.
    # RED at base: "incomplete member layout (§2.13): REAL BLOCKER
    # member '(anonymous)' … layout needs info the fold cannot compute".
    "b01_offsetof_past_anon_empty": ("""
struct w15c_outer {
	int a;
	union {
	};
	int b;
};
int main(void) { return (int)__builtin_offsetof(struct w15c_outer, b) - 4; }
""", 0),
    "b02_chain_through_empty_union": ("""
struct w15c_mid { int a; union { }; int flags; };
struct w15c_dio { struct w15c_mid bio; union { }; unsigned size; };
int main(void) {
	return (int)__builtin_offsetof(struct w15c_dio, size) - 8
	     + (int)sizeof(struct w15c_mid) - 8;
}
""", 0),
    # honest-GREEN both ends: the CODEGEN side of the law (TypeMap, M4
    # W-S) already answers 0 for defined-empty — sizeof of an
    # empty-member-carrying struct is measurable TODAY. The leg pins
    # fold/codegen agreement; it goes RED the day the two diverge.
    "b03_sizeof_empty_union_member": ("""
struct w15c_s3 { int a; union { }; int b; };
int main(void) { return (int)sizeof(struct w15c_s3) - 8; }
""", 0),
    # ---- W15-C: the trailing 2-D flex (virtio_net.h:254 shape).
    # RED at base: "'array' members of a struct must have a fixed size
    # (§5)" — the seed wall VERBATIM at the seed header.
    "c01_member_2d_flex_offset": ("""
struct w15c_mac { unsigned int entries; unsigned char macs[][6]; };
int main(void) {
	return (int)__builtin_offsetof(struct w15c_mac, macs) - 4
	     + (int)sizeof(struct w15c_mac) - 4;
}
""", 0),
    # codegen side of the new shape: indexing the fam-of-arrays scales
    # by the ELEMENT (char[4] = 4), the §1 row-13 fold mirror of it.
    # RED at base (the §5 declarator wall on the decl).
    "c03_2d_flex_index_scales": ("""
struct w15c_pkt { unsigned int n; unsigned char data[][4]; };
unsigned char w15c_blob[32];
int f(void)
{
	struct w15c_pkt *p = (struct w15c_pkt *)w15c_blob;
	p->n = 2;
	p->data[1][2] = 7;
	return (int)p->data[1][2] - 7 + (int)p->n - 2;
}
int main(void) { return f(); }
""", 0),
    # honest-GREEN: the shipped scalar-FAM door (C_twin of the pair set)
    # stays open through the widened rule — single unsized bracket.
    "c02_scalar_fam_door_open": ("""
struct w15c_f { int n; char v[]; };
int main(void) { return (int)__builtin_offsetof(struct w15c_f, v) - 4; }
""", 0),
}

REFUSALS = {
    # r01: PADDING-ONLY union member keeps the CURRENT fold posture
    # (mss empty, members NOT empty — the None arm this wave does NOT
    # touch; no measured law, volume 0). Same §2.13 face both ends.
    "r01_padding_only_union": ("""
union w15c_pad { int :0; };
struct w15c_p1 { int a; union w15c_pad u; int b; };
int main(void) { return (int)__builtin_offsetof(struct w15c_p1, b); }
""", "'w15c_pad' layout needs info the fold cannot compute", None),
    # r02: `char x[4][]` — the UNSIZED DIMENSION IS THE ELEMENT: gcc
    # ERROR "array type has incomplete element type"; the §5 wall holds
    # VERBATIM both ends (the position law of the door).
    "r02_mid_dim_unsized": ("""
struct w15c_m { char x[4][]; int n; };
int main(void) { return 0; }
""", "'array' members of a struct must have a fixed size (§5)", True),
    # r03: the §1 row-13 PLACEMENT law rides the new fam flag UNMOVED:
    # a 2-D flex that is NOT the last member stays LOUD ("flexible
    # array member 'x' is not at the end"), gcc-refuses too.
    "r03_2d_flex_not_last": ("""
struct w15c_n { char x[][4]; int after; };
int main(void) { return 0; }
""", "flexible array member 'x' is not at the end", True),
    # r04: unrelated §2.13 refusal byte-ident: an INCOMPLETE (undefined)
    # member keeps the REAL-BLOCKER sentence — the DEFINED-EMPTY arm
    # must not launder incompleteness into a size.
    "r04_incomplete_stays_loud": ("""
struct w15c_mid_und;
struct w15c_o4 { struct w15c_mid_und m; int k; };
int main(void) { return (int)__builtin_offsetof(struct w15c_o4, k); }
""", "is an incomplete type (no definition here)", True),
    # p01: THE PIN-SITE FACE (kernel/signal.c:1519:5, W15-E DEFER-NAMED
    # riding W20): the by-value union param refusal VERBATIM, found
    # 'addr' BY NAME — RED at BOTH ends of this wave. The gcc side of
    # this LOUD-DIV is rc0 (System V two-GP, measured by the pair set).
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
def test_w15c_run_pairs(name, tmp_path):
    src, expect = ROWS[name]
    rg, gexe = _build(src, name, "gcc", tmp_path)
    assert rg.returncode == 0, "gcc twin must compile %s: %s" % (name,
                                                                 rg.stderr[:400])
    gr = subprocess.run([gexe], capture_output=True, text=True)
    assert gr.returncode == expect, "%s gcc witness exit %s" % (name,
                                                                gr.returncode)
    rb, bexe = _build(src, name, "blcc", tmp_path)
    assert rb.returncode == 0, "%s: blcc REFUSED (the W15c wall):\n%s" % (
        name, (rb.stdout + rb.stderr)[:400])
    br = subprocess.run([bexe], capture_output=True, text=True)
    assert br.returncode == expect, "%s: blcc witness exit %s != %s" % (
        name, br.returncode, expect)


@pytest.mark.parametrize("name", sorted(REFUSALS))
def test_w15c_refusal_faces(name, tmp_path):
    src, frag, gcc_refuses = REFUSALS[name]
    rb, _ = _build(src, name, "blcc", tmp_path, obj=True)
    err = rb.stdout + rb.stderr
    assert rb.returncode != 0, "%s: blcc must keep the refusal (a silent " \
        "accept here is the LAYOUT-SCAN false-green disarm)" % name
    assert frag in err, "%s: refusal face moved (want %r):\n%s" % (name,
                                                                   frag,
                                                                   err[:400])
    if gcc_refuses is None:          # r01: the blcc-internal posture row,
        return                       # gcc law not claimed here
    rg, _ = _build(src, name, "gcc", tmp_path, obj=True)
    if gcc_refuses:
        assert rg.returncode != 0, "gcc twin must refuse %s" % name
    else:
        assert rg.returncode == 0, "p01: the gcc side of the NAMED LOUD-DIV " \
            "moved (measured rc0, two-GP by-value): %s" % rg.stderr[:300]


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


def test_w15c_b04_data_bytes_through_empty_anon(tmp_path):
    # BYTE BAR: a DESIGNATED global init over the empty anonymous member
    # (the W15b placement law's own home: named slot wins, the empty
    # member descends, `b` keeps its OFFSET) stores the SAME .data bytes
    # as gcc (the W-S measured law, codegen side: the empty member
    # occupies zero bytes). The POSITIONAL scalar-over-anon-member form
    # is deliberately NOT this leg's shape: the shipped data side never
    # positional-promotes through ANY anon member (measured VERBATIM §4
    # face at both ends, non-empty members included) — a different
    # wave's law, named here so nobody "fixes" it silently via W15c.
    src = """
struct w15c_s4 { int a; union { }; int b; };
struct w15c_s4 w15c_g = { .a = 11, .b = 22 };
int main(void) { return w15c_g.a - 11 + w15c_g.b - 22; }
"""
    rg, go = _build(src, "b04", "gcc", tmp_path, obj=True)
    assert rg.returncode == 0, "gcc twin refused b04: %s" % rg.stderr[:300]
    rb, bo = _build(src, "b04", "blcc", tmp_path, obj=True)
    assert rb.returncode == 0, "b04 blcc compile refused (base posture):\n%s" \
        % (rb.stdout + rb.stderr)[:300]
    seen = False
    for s in (".data",):
        g, b = _objdump_hex(go, s), _objdump_hex(bo, s)
        if g:
            seen = True
            assert g == b, "b04 %s bytes diverge: gcc %s vs blcc %s" % (s,
                                                                        g, b)
    assert seen, "b04 no .data to compare (parse moved?)"


def test_w15c_one_home_guard():
    # ONE home per law: the fam door sits in parse_declarator EXACTLY
    # ONCE in its TIP form (unsized==1 AND outermost); the §5 sentence
    # has exactly one raise site; the fold-side defined-empty zero arm
    # enters the union sizing exactly once. RED at base (the tip forms
    # do not exist yet) — the guard is the shape, not a grep habit.
    # M4 W23e {CLEAN-4} {F-04} RETARGET BY NAME: blcc/parser.py moved into
    # the blcc/parser/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23e-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c/w23d joins).
    p = "".join(open(os.path.join(REPO, "blcc", "parser", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                       "parser")))
                if f.endswith(".py"))
    assert p.count('and len(unsized) == 1') \
        == 1, "the fam door is not the ONE shipped declarator arm"
    assert p.count("'array' members of a struct must ") \
        == 1, "the §5 member-array sentence has a second raise home"
    assert p.count("if not mss:") == 1, \
        "the union-sizing empty arm is not the ONE shipped fold home"
    assert p.count("if not members:") == 1, \
        "the defined-empty zero law must enter the fold exactly once"


def test_w15c_p01_pin_shape_lands_rc0(tmp_path):
    # M4 W18 RETARGET (MC 12404.2.225): this REFUSALS-table row
    # `p01_pin_shape_union_param_addr` moved OUT to a dedicated leg — the union-by-value refusal at
    # the two by-value homes retired for the MEASURED INTEGER-class
    # closed set (run-pair receipts .tmp/evidence/m4-w18-pairs/; the
    # RED-first witness: the OLD leg FAILED at tip bytes,
    # .tmp/evidence/m4-w18/logs/L12-*). The shape stays VERBATIM.
    src = ("union w15c_sigval { int sival_int; void *sival_ptr; };\n"
           "int w15c_kill_pid_usb_asyncio(int sig, int errno, "
           "union w15c_sigval addr)\n{\n\treturn sig + addr.sival_int;"
           "\n}\nint main(void) { return 0; }\n")
    rb, _ = _build(src, "p01_lands", "blcc", tmp_path, obj=True)
    assert rb.returncode == 0, rb.stdout + rb.stderr
