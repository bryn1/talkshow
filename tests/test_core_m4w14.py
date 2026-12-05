r"""M4-CLOSE W14b (card 13109 / MC 12404.2.207) — THE BARE-SIZEOF ARM
(parse_sizeof): the C11 6.5.3.4 unary-expression operand of an UN-parenthesized
`sizeof`. ONE engine home: blcc/expr_parser.py :: parse_sizeof BARE arm (the
W14a classification, .tmp/evidence/m4-w14a-classification.md, priced 5 units /
3 shapes against the measured 31-row tip column):

  W14-A `parse: expected an expression, found '*'` (3 units): fs/char_dev.o
      (`memset(cdev, 0, sizeof *cdev)`), drivers/tty/pty.o
      (`kmalloc(sizeof **ports, GFP_KERNEL)`), drivers/virtio/virtio_pci_common.o
      (`snprintf(..., sizeof *vp_dev->msix_names, ...)`). Bare `sizeof` met a
      prefix '*' and the bare arm's parse_primary (NO prefix ladder) raised.
  W14-B `parse: expected ')', found '.'` (1): fs/statfs.o
      (`if (sizeof buf.f_blocks == 4)`) — the arm consumed the Ident ONLY and
      left `.f_blocks` for the enclosing closing paren (lexer expect_punct via
      parse_if). ROOT identical, raise face different.
  W14-C `parse: expected ')', found '->'` (1): kernel/fork.o
      (`memcpy(..., sizeof sig->rlim)`) — same root; the raise site is
      _parse_call_args.

THE LAW: sizeof takes a TYPE-in-parens, a parenthesized operand, or a UNARY-
EXPRESSION (C11 6.5.3.4). The arm's operand parser becomes parse_unary — the
SAME prefix block parse_unary already runs (`* & + - ~ ! ++/-- sizeof alignof
cast`) feeding the existing postfix chain (`. -> ( [ ++ --`), producing the
SAME ast.Sizeof(file, line, col, None, expr) node the already-rc0 paren arm
builds (the operand/codegen side SHIPS COMPLETE — witnessed by the t01/t02
paren-twin rows, honest-GREEN at BASE). Laws PRESERVED (each a leg below):
  PAREN ARM UNTOUCHED (W-G: `sizeof (a, b)` = sizeof of the parenthesized
      PRIMARY, v03 pin); TYPE ARM UNTOUCHED (`sizeof long` rides _starts_type).
  PRECEDENCE: anything past the bare UNARY-EXPRESSION is still NOT the sizeof
      operand — `sizeof x + 1` == `(sizeof x)+1` (v01), `sizeof *p == 0` ==
      `(sizeof *p) == 0` (v02); binary/comma still terminate it.
  ALIGNOF BARE ARM UNTOUCHED (EXPR-primary posture stays that arm's own law;
      one home per change, n03 + one-home guard below).
  THE GATE IS THE WALL (W12/W13 third precedent — the 19-object class): every
      form this arm NEWLY ACCEPTS is a parse WALL today (a `*`-head or a
      `.`/`->`/`[`-tail after bare sizeof could not sit in any ACCEPTED
      object), so drift=0 BY CONSTRUCTION — the fresh 706 harvest re-executes
      the claim (frozen_666 leg, face 662->666 at W15b, + accept-guard NAMED/UNCLAIMED, waz2 law).

RED-FIRST CONTRACT: at base c79ea04 the a01..a04, b01, c01, v02 run-pairs and
the compile-time-parity leg FAIL ("expected an expression, found '*'" /
"expected ')', found '.'" / "expected ')', found '->'"), n03 FAILS ON THE
SENTENCE (the rc already refuses, with the OLD parse wall, not the §4
non-pointer sentence) and the one-home guard FAILS (the new arm is the tip
shape); the t01/t02 paren twins, v01/v03 shipped-law pins, n01/n02 refusals,
the sizeof-ident replay pin and the p01 alignof-div pin are honest-GREEN at
base. At tip ALL legs GREEN (18).

LAYOUT-PARITY BAR (sizeof is COMPILE-TIME): test_w14_compile_time_sizeof_
parity asserts blcc-vs-gcc sizeof AGREEMENT compile-time-assert style
(negative-array-size: a DISAGREEING blcc size reddens the blcc compile while
the gcc oracle sits rc0) on the flipped units' constructs, BY NAME.
"""
import os
import subprocess
import sys

import pytest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)

REC_GCC = ["gcc", "-std=gnu89", "-Os", "-mno-sse", "-mno-sse2",
           "-mno-80387", "-fno-stack-protector", "-fno-pic"]

DECLS = """
struct dev { int a; int b; };                    /* char_dev.c:653 `*cdev` seed */
struct port { long x; };                          /* pty.c:382 `**ports` seed */
struct msix { char name[16]; };                   /* virtio_pci_common.c:143 seed */
struct vp_dev { struct msix *msix_names; };
struct statfs_buf { long f_blocks; };             /* statfs.c:134 seed */
struct rlim { unsigned long cur, max; };          /* fork.c:1608 seed */
struct sig { struct rlim rlim[3]; };
"""

ROWS = {
    # ---- W14-A: bare sizeof + '*' ladder (RED AT BASE: "expected an
    # expression, found '*'" — char_dev/pty/virtio sealed first-REDs).
    "a01_sizeof_bare_deref": (DECLS + """
int fill(struct dev *cdev) { long n = sizeof *cdev; return (int)n; }
int main(void) { return fill(0); }
""", 8),                                     # sizeof(struct dev) == 8, gcc oracle
    "a02_sizeof_bare_double_deref": (DECLS + """
int open_port(struct port **ports) { long n = sizeof **ports; return (int)n; }
int main(void) { return open_port(0); }
""", 8),                                     # sizeof(struct port) == 8
    "a03_sizeof_bare_deref_member": (DECLS + """
int name_len(struct vp_dev *vp_dev)
{
  long n = sizeof *vp_dev->msix_names;
  return (int)n;
}
int main(void) { return name_len(0); }
""", 16),                                    # sizeof(struct msix) == 16
    # Corpus-VERBATIM shape (char_dev.c:653): memset(cdev, 0, sizeof *cdev).
    "a04_memset_verbatim_shape": (DECLS + """
void *memset(void *s, int c, unsigned long n);
int fill(struct dev *cdev)
{
  memset(cdev, 0, sizeof *cdev);
  return (int)(sizeof *cdev);
}
int main(void) { struct dev d; d.a = 12; return fill(&d); }
""", 8),                                     # the size rides the memset call too
    # ---- W14-B: bare sizeof + member tail (RED AT BASE: "expected ')',
    # found '.'" — statfs.c:134 `if (sizeof buf.f_blocks == 4)`). The `== 4`
    # rides the PRECEDENCE law: (sizeof buf.f_blocks) == 4.
    "b01_sizeof_bare_member": (DECLS + """
int check(struct statfs_buf buf)
{
  if (sizeof buf.f_blocks == 4)
    return 1;
  return (int)sizeof buf.f_blocks;
}
int main(void) { struct statfs_buf b; b.f_blocks = 0; return check(b); }
""", 8),                                     # long: 8 != 4 -> the 8 arm
    # ---- W14-C: bare sizeof + arrow tail (RED AT BASE: "expected ')',
    # found '->'" — fork.c:1608 `memcpy(..., sizeof sig->rlim)`).
    "c01_sizeof_bare_arrow_member": (DECLS + """
int copy_lim(struct sig *sig) { return (int)sizeof sig->rlim; }
int main(void) { return copy_lim(0); }
""", 48),                                    # 3 * (2 * 8) == 48, gcc oracle
    # ---- PRECEDENCE LAW (the arm's own never-silently-mis-sized law, narrowed
    # from "primary only" to "unary-expression": binary/comma still terminate).
    "v01_precedence_ident_plus": ("""
int f(void) { int x; return (int)sizeof x + 1 + (int)(sizeof x == 4); }
int main(void) { return f(); }
""", 6),                                     # SHIPPED face: (4)+1+(1) — base-GREEN
    "v02_precedence_deref_compare": (DECLS + """
int eq(struct dev *p)
{
  return (int)(sizeof *p == 0) + (int)(sizeof *p == sizeof (struct dev));
}
int main(void) { return eq(0); }
""", 1),                                     # RED at base (the '*' wall); 0+1 at tip
    # ---- PAREN ARM UNTOUCHED: the rc0 twins of every seed shape (the W14a
    # witness that operand/codegen SHIPS; honest-GREEN at BASE) + the W-G comma
    # law pin.
    "t01_paren_twin_derefs": (DECLS + """
long twins(struct port **ports, struct vp_dev *vd)
{
  return sizeof (*ports) + sizeof (**ports) + sizeof (vd->msix_names)
         + sizeof (*vd->msix_names) + sizeof (vd->msix_names[0]);
}
int main(void) { return (int)(twins(0, 0) / 8); }
""", 7),                                     # 8+8+8+16+16=56 /8 — base-GREEN rc0 twin
    "t02_paren_twin_members": (DECLS + """
long twins2(struct statfs_buf buf, struct sig *sig)
{
  return sizeof (buf.f_blocks) + sizeof (sig->rlim);
}
int main(void) { struct statfs_buf b; return (int)twins2(b, 0); }
""", 56),                                    # 8 + 48 — base-GREEN (B/C paren twins)
    "v03_sizeof_comma_paren": ("""
int a, b;
int f(void) { return (int)sizeof (a, b); }
int main(void) { return f(); }
""", 4),                                     # W-G law (MC 12633) UNMOVED — base-GREEN
}

REFUSALS = {
    # Malformed operands STAY RED, both sides (measured gcc twins rc1): the
    # opened door does NOT generalize to junk.
    "n01_sizeof_dot": (DECLS + "int f(void) { return (int)sizeof .x; }\n",
                       "expected an expression"),   # parse_primary law UNMOVED
    "n02_trailing_garbage": ("""
int f(void) { int x; int y = sizeof x y; return y; }
""", "expected"),                            # the bare unary-expression ENDS at x
    # The deref the arm now parses is still JUDGED: `sizeof * 5` — the '*'
    # rides into the shipped §4 non-pointer sema law. At base the rc already
    # refuses with the OLD parse wall ("expected an expression, found '*'");
    # the RED-FIRST face is the SENTENCE (the r03/i03 W13 family shape).
    "n03_deref_nonpointer_sema": ("""
int g(void) { int q = sizeof * 5; return q; }
""", "non-pointer"),
}

CTA_SRC = DECLS + """
struct dev *gp;
struct port **gpp;
struct vp_dev *gv;
struct statfs_buf gb;
struct sig *gs;
/* negative-array-size = compile-time ASSERT style: a disagreeing blcc size
   reddens the blcc compile; the gcc rc0 oracle pins the SAME numbers. */
char k1[(sizeof *gp == sizeof (struct dev)) ? 1 : -1];      /* char_dev */
char k2[(sizeof **gpp == sizeof (struct port)) ? 1 : -1];   /* pty */
char k3[(sizeof *gv->msix_names == sizeof (struct msix)) ? 1 : -1]; /* virtio */
char k4[(sizeof gb.f_blocks == sizeof (long)) ? 1 : -1];    /* statfs */
char k5[(sizeof gs->rlim == 3 * sizeof (struct rlim)) ? 1 : -1]; /* fork */
char k6[(sizeof *gp + sizeof gb.f_blocks == 16) ? 1 : -1];  /* binary tail */
"""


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
def test_w14_run_pairs(name, tmp_path):
    src, expect = ROWS[name]
    rg, gexe = _build(src, name, "gcc", tmp_path)
    assert rg.returncode == 0, "gcc twin must compile %s: %s" % (name,
                                                                 rg.stderr[:400])
    gr = subprocess.run([gexe], capture_output=True, text=True)
    assert gr.returncode == expect, "%s gcc witness exit %s" % (name,
                                                                gr.returncode)
    rb, bexe = _build(src, name, "blcc", tmp_path)
    assert rb.returncode == 0, "%s: blcc REFUSED (the W14 bare-sizeof wall):\n%s" % (
        name, (rb.stdout + rb.stderr)[:400])
    br = subprocess.run([bexe], capture_output=True, text=True)
    assert br.returncode == expect, "%s: blcc witness exit %s != %s" % (
        name, br.returncode, expect)


@pytest.mark.parametrize("name", sorted(REFUSALS))
def test_w14_refusal_faces(name, tmp_path):
    src, frag = REFUSALS[name]
    rg, _ = _build(src, name, "gcc", tmp_path, obj=True)
    assert rg.returncode != 0, "gcc twin must refuse %s" % name
    rb, _ = _build(src, name, "blcc", tmp_path, obj=True)
    err = rb.stdout + rb.stderr
    assert rb.returncode != 0, "%s: blcc must keep the refusal (a silent " \
        "accept here is the BARE-SIZEOF FALSE-GREEN disarm)" % name
    assert frag in err, "%s: refusal face moved (want %r):\n%s" % (name,
                                                                   frag,
                                                                   err[:400])


def test_w14_compile_time_sizeof_parity(tmp_path):
    # LAYOUT-PARITY BAR (the DoD line: sizeof values == gcc ON THE PAIR
    # CONSTRUCTS AND ON EVERY FLIPPED UNIT'S CONSTRUCTS, compile-time-assert
    # style). gcc rc0 FIRST (the oracle pins the numbers); blcc rc0 second —
    # a disagreeing blcc size makes a NEGATIVE ARRAY SIZE and reddens blcc
    # alone. RED at base on the parse walls themselves.
    rg, _ = _build(CTA_SRC, "cta", "gcc", tmp_path, obj=True)
    assert rg.returncode == 0, "gcc oracle must accept the CTA sizes:\n%s" % \
        rg.stderr[:600]
    rb, _ = _build(CTA_SRC, "cta", "blcc", tmp_path, obj=True)
    assert rb.returncode == 0, "blcc SIZE DISAGREES with the gcc oracle (or " \
        "the bare arm is missing):\n%s" % (rb.stdout + rb.stderr)[:600]


def test_w14_gate_is_the_wall_bare_ident_replay(tmp_path):
    # ANTI-SMUGGLE FACE PIN (the classification's zero-drift-by-construction
    # claim at the unit level): a bare `sizeof ident` — a form ALREADY
    # ACCEPTED at base — must REPLAY byte-exact: the Sizeof(primary) node is
    # unchanged (parse_unary on a bare Ident without a postfix tail IS
    # parse_primary), object rc0 and the SAME folded constant. If a future
    # change makes the bare ident ride something else, the constant (or the
    # compile) moves and this leg reddens BY NAME.
    src = "int x;\nchar g[(sizeof x == 4) ? 1 : -1];\nint f(void) { return (int)sizeof x; }\n"
    rg, _ = _build(src, "replay_g", "gcc", tmp_path, obj=True)
    assert rg.returncode == 0
    rb, o = _build(src, "replay_b", "blcc", tmp_path, obj=True)
    assert rb.returncode == 0, "bare `sizeof ident` must keep shipping:\n%s" % \
        (rb.stdout + rb.stderr)[:400]
    dis = subprocess.run(["objdump", "-dr", o], capture_output=True,
                         text=True).stdout
    assert "$0x4" in dis, "the sizeof-ident folded constant moved (base face " \
        "is $0x4 in f's return)"


def test_w14_named_div_alignof_bare_star_pin(tmp_path):
    # NAMED-LOUD-DIV (p02 family, W13): `__alignof__ *p` — gcc rc0 (the GNU
    # alignof operand is ALSO a unary-expression), blcc RED (the alignof BARE
    # arm keeps its primary posture; W14b prices the SIZEOF arm only — one
    # door per wave). Face asserted as MEASURED, both sides: any future
    # widening of the alignof arm lands here LOUD, by name.
    src = "struct S_ { int a; };\nint k(struct S_ *p) { return (int)__alignof__ *p; }\n"
    rg, _ = _build(src, "p01", "gcc", tmp_path, obj=True)
    rb, _ = _build(src, "p01", "blcc", tmp_path, obj=True)
    assert rg.returncode == 0 and rb.returncode != 0, \
        "the p01 alignof-bare-star divergence face moved (gcc %d blcc %d)" % (
            rg.returncode, rb.returncode)


def test_w14_one_home_guard():
    # ONE home per W14b law: the bare-sizeof arm is the ONLY parse_unary
    # operand door on a Sizeof node, the alignof bare arm keeps its own
    # primary posture (UNTOUCHED), and the paren/type arms are untouched.
    p = open(os.path.join(REPO, "blcc", "expr_parser.py")).read()
    assert p.count("ast.Sizeof(t.file, t.line, t.col, None, self.parse_unary())") == 1, \
        "the bare-sizeof unary-expression arm is not the ONE home (found %d)" % \
        p.count("ast.Sizeof(t.file, t.line, t.col, None, self.parse_unary())")
    assert p.count("ast.Alignof(t.file, t.line, t.col, None, self.parse_primary())") == 1, \
        "the alignof bare arm moved — W14b prices the SIZEOF arm only"
    assert p.count("return ast.Sizeof(t.file, t.line, t.col, None, self.parse_primary())") == 0, \
        "the primary-only bare arm is back (the sealed W14 wall shape)"
