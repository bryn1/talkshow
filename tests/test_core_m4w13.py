r"""M4-CLOSE W13 (card 13088 / MC 12404.2.202) — THE ANON-TYPE FAMILY OPENS
(parse_type): the sealed `expected a type` wall of the zstd/lz4/sort family.

THE SEALED SIMS ROW (m4-m4c-sims.md:66, QUOTED VERBATIM, AM87):
"| W13 | expected-a-type zstd/lz4 anon-type family (`parse_type`) | 7
(zstd×5, lz4, sort) | +7 sealed (all corpus) | stream-posture guard
(zero-silent) |"

THE CLASS, re-priced BY MEASUREMENT at own hands (the sealed face sentences
of all 7 units + the peel of the 7 corpus streams — BRIEF-VS-EVIDENCE NAMED
in the verdict: the brief's "anonymous struct/union member" gloss is NOT
what the sealed walls hold; the anonymous-member EMBED posture (layout AND
member access) SHIPS CORRECT already — witnessed by the s01..s06 VALUE-PARITY
rows below, GREEN at BASE (honest-green, the W12 i05/i06 precedent) — and
the parse_type family that actually walled the units is THREE specifier/
cast-grammar shapes, all measured rc 0 in the gcc twin:

  (1) REGISTER BEFORE A PARAMETER — `BIT_highbit32(register U32 val)`
      (lib/zstd/bitstream.h:148, the zstd×4 first-RED) and
      `LZ4_NbCommonBytes(register size_t val)` (lib/lz4/lz4defs.h:184,
      lz4). The hint DROPS for parameters (declarant law, §1); a SECOND
      register is the measured gcc ERROR rc1 "duplicate 'register'".
  (2) A STORAGE-CLASS WORD AFTER THE INLINE/ATTR RUN — the gnu89 spec
      words COMMUTE (measured `inline static` rc0, `__attribute__((
      __const__)) __inline__ __attribute__((always_inline)) static` rc0 =
      the lib/sort.c:33 first-RED verbatim-scaled). A SECOND storage word
      stays LOUD: same word rc1 "duplicate 'static'/'extern'", other
      word rc1 "multiple storage classes in declaration specifiers".
  (3) QUALIFIERS TRAILING THE TYPE WORD / THE STAR — `(BYTE const *)
      stack->end` (lib/zstd/zstd_common.c:54 first-RED, the ZSTD_PTR_ALIGN
      expansion) and `(const BYTE *const)src` (lib/zstd/decompress.c:1059,
      the SECOND wall the first peel exposed). The scalar word loop always
      answered `int const`; the typedef/tag paths walled at the word.

RED-FIRST CONTRACT: at base a8ab0df the r01/r02, i01/i02, q01/q02/q03
run-pairs FAIL ("expected a type, found 'register'/'static'" / "expected
')', found 'const'") and the r03/i03/i04 refusal legs FAIL ON THE SENTENCE
(the rc1 refusal itself already holds, with the OLD wall text) — the s01..
s06 anon-layout rows, r04, n01, p01, p02, g01, g02 are honest-GREEN at base.
At tip ALL legs GREEN.

NAMED-DIV PINS (volume 0 in the 706 by grep this card; pre-existing or
measured-divergent, UNMOVED by this wave — asserting the MEASURED face of
BOTH sides, never a fake green):
  p01 `static extern` blcc rc0 / gcc rc1 (the pre-loop first-word laxness;
      tightening it would MOVE a currently-accepted shape — GATE IS THE
      WALL: untouched, named here and in the verdict).
  p02 `const register` param / `int register` blcc RED (the register arm
      rides the PARAMETER HEAD only; corpus volume 0 — LOUD-DIV, named).
"""
import os
import subprocess
import sys

import pytest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)

REC_GCC = ["gcc", "-std=gnu89", "-Os", "-mno-sse", "-mno-sse2",
           "-mno-80387", "-fno-stack-protector", "-fno-pic"]

TYPES = "typedef unsigned char BYTE;\ntypedef unsigned int U32;\n"

ROWS = {
    # ---- THE ANON-MEMBER EMBED POSTURE (the brief's ENGINE bar): anonymous
    # struct/union members embed into the containing type — layout AND
    # member access. GREEN AT BASE (the posture ships; these rows are the
    # WITNESSES the layout bar of the flipped units demands, vs gcc BY
    # VALUE). s01..s06 = run-pairs: gcc -Os oracle exit == blcc exit.
    "s01_sizeof_anon_struct": ("""
struct S { struct { int a; }; int b; };
int main(void) { return (int)sizeof(struct S); }
""", 8),                                    # a@0 b@4: anon embeds, 8 bytes
    "s02_offsetof_anon": ("""
struct S { struct { int a; }; int b; };
int main(void) { return (int)__builtin_offsetof(struct S, b); }
""", 4),
    "s03_anon_union_access": ("""
struct S { struct { int a; }; union { long y; int c; }; int d; };
int main(void) {
  struct S s; s.a = 3; s.y = 2000; s.d = 4;
  return s.a + (int)(s.y / 100) + s.d + (int)sizeof(struct S);
}
""", 51),                                   # 3+20+4+24 (align pad anon union)
    "s04_anon_union_view": ("""
struct T { int x; union { int y; char z[4]; }; int w; };
int main(void) {
  struct T t; t.x = 1; t.z[0] = 2; t.w = 3;
  return t.x + t.y + t.w + (int)__builtin_offsetof(struct T, w)
         + (int)sizeof(struct T);
}
""", 26),                                   # 1+2+3+8+12 — union view embeds
    "s05_anon_nested_two": ("""
struct N { struct { struct { int deep; }; }; int tail; };
int main(void) { struct N n; n.deep = 40; n.tail = 1; return n.deep + n.tail; }
""", 41),                                   # access THROUGH two anon levels
    "s06_designator_through_anon": ("""
struct S { struct { int a; }; int b; };
int main(void) { struct S s = { .a = 5, .b = 2 }; return s.a + s.b; }
""", 7),                                    # designator rides the embedded name
    # ---- (1) THE REGISTER-PARAMETER WALL (zstd×4 + lz4 sealed first-REDs,
    # scaled VERBATIM from bitstream.h:148 / lz4defs.h:184). RED AT BASE:
    # "expected a type, found 'register'".
    "r01_register_param": (TYPES + """
static U32 BIT_highbit32(register U32 val) { return val + 1; }
int main(void) { return (int)BIT_highbit32(40); }
""", 41),
    "r02_register_param_const": (TYPES + """
static int peek(register const int x) { return x * 2; }
int main(void) { return peek(20); }
""", 40),
    # ---- (2) THE INLINE-RUN-THEN-STORAGE-CASE WALL (lib/sort.c:33 sealed
    # first-RED). RED AT BASE: "expected a type, found 'static'".
    "i01_inline_static_order": ("""
inline static int f(void) { return 3; }
int main(void) { return f(); }
""", 3),
    "i02_corpus_sort_shape": ("""
__attribute__((__const__)) __inline__ __attribute__((__always_inline__))
static int is_aligned2(int x) { return x + 1; }
int main(void) { return is_aligned2(3); }
""", 4),                                    # sort.c:33 post-preproc shape verbatim
    # ---- (3) THE TRAILING-QUALIFIER WALL (zstd_common:54 + decompress:1059
    # sealed walls). RED AT BASE: "expected ')', found 'const'".
    "q01_cast_type_const": (TYPES + """
int diff(const void *p, const void *q)
{
  return (int)((const BYTE *)p - (BYTE const *)q);
}
int main(void) { BYTE buf[8]; return diff(buf + 6, buf + 2) + 1; }
""", 5),                                    # (BYTE const *) — zstd_common:54
    "q02_cast_const_star_const": (TYPES + """
int head(const void *src)
{
  const BYTE *const istart = (const BYTE *const)src;
  return (int)istart[0];
}
int main(void) { BYTE b[2] = { 40, 1 }; return head(b); }
""", 40),                                   # (const BYTE *const) :1059 wall
    "q03_sizeof_trailing_qual": (TYPES + """
int main(void) { return (int)sizeof(BYTE const) + sizeof(int const) * 2; }
""", 9),                                    # 1 + 4*2 — gcc oracle, W11 r08 law
}

REFUSALS = {
    # Malformed spellings STAY RED, both sides (measured gcc twins rc1);
    # the pinned blcc sentence is the NEW one — at base the rc already
    # refuses but the sentence is the old wall (RED-FIRST on the face).
    "r03_register_dup": (TYPES + "int f(register register int x);\n",
                         "duplicate 'register'"),
    "r04_static_param": (TYPES + "int f(static int x);\n",
                         "expected a type"),   # UNMOVED wall: gcc rc1
                                               # "storage class specified
                                               # for parameter" (measured);
                                               # the old sentence stays
    "i03_static_dup": ("static static int x;\n", "duplicate 'static'"),
    "i04_multiple_storage": ("extern static int x;\n",
                             "multiple storage classes"),
    # The DoD negative leg: a MALFORMED ANON MEMBER DECL (anon member of
    # INCOMPLETE bare `union;`) stays RED both sides — the opened door does
    # NOT generalize to junk.
    "n01_malformed_anon_member": ("struct S { union; }; int m;\n",
                                  "expected an identifier"),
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
def test_w13_run_pairs(name, tmp_path):
    src, expect = ROWS[name]
    rg, gexe = _build(src, name, "gcc", tmp_path)
    assert rg.returncode == 0, "gcc twin must compile %s: %s" % (name,
                                                                 rg.stderr[:400])
    gr = subprocess.run([gexe], capture_output=True, text=True)
    assert gr.returncode == expect, "%s gcc witness exit %s" % (name,
                                                                gr.returncode)
    rb, bexe = _build(src, name, "blcc", tmp_path)
    assert rb.returncode == 0, "%s: blcc REFUSED (the W13 wall):\n%s" % (
        name, (rb.stdout + rb.stderr)[:400])
    br = subprocess.run([bexe], capture_output=True, text=True)
    assert br.returncode == expect, "%s: blcc witness exit %s != %s" % (
        name, br.returncode, expect)


@pytest.mark.parametrize("name", sorted(REFUSALS))
def test_w13_refusal_faces(name, tmp_path):
    src, frag = REFUSALS[name]
    rg, _ = _build(src, name, "gcc", tmp_path)
    assert rg.returncode != 0, "gcc twin must refuse %s" % name
    rb, _ = _build(src, name, "blcc", tmp_path)
    err = rb.stdout + rb.stderr
    assert rb.returncode != 0, "%s: blcc must keep the refusal (silent " \
        "accept here is the ANON-TYPE-FALSE-GREEN disarm)" % name
    assert frag in err, "%s: refusal face moved (want %r):\n%s" % (name,
                                                                   frag,
                                                                   err[:400])


def test_w13_named_div_static_extern_pin():
    # p01 NAMED-DIV (volume 0 in the 706, grep NAMED at own hands):
    # `static extern` — gcc rc1 "multiple storage classes"; blcc rc0 (the
    # PRE-LOOP first words never had the conflict judge — pre-existing
    # laxness, NOT this wave's making; tightening it would MOVE a
    # currently-accepted shape = GATE IS THE WALL). Face asserted as
    # MEASURED, so any future change to either side lands here LOUD.
    # (x UNREFERENCED: the link stage of a referenced extern is a
    # DIFFERENT face — the parse-level laxness is what is pinned.)
    src = "static extern int x;\nint main(void){return 0;}\n"
    rg, _ = _build(src, "p01", "gcc", "/tmp")
    rb, _ = _build(src, "p01", "blcc", "/tmp")
    assert rg.returncode != 0 and rb.returncode == 0, \
        "the p01 static-extern divergence face moved (gcc %d blcc %d)" % (
            rg.returncode, rb.returncode)


def test_w13_named_div_const_register_pin():
    # p02 NAMED-LOUD-DIV (volume 0): `const register` at a parameter —
    # gcc rc0, blcc RED (the register arm rides the PARAMETER HEAD only;
    # entering the qualifier-HEAD spelling would fork the arm beside
    # parse_base_type — one door, named divergence).
    src = "int f(const register int x) { return x; }\nint main(void){return 0;}\n"
    rg, _ = _build(src, "p02", "gcc", "/tmp")
    rb, _ = _build(src, "p02", "blcc", "/tmp")
    assert rg.returncode == 0 and rb.returncode != 0, \
        "the p02 const-register divergence face moved (gcc %d blcc %d)" % (
            rg.returncode, rb.returncode)


def test_w13_gate_is_the_wall_type_context_only():
    # THE COMMIT-1b FACE PIN (GATE IS THE WALL, W12 load-16 shape): a
    # trailing qualifier at DECL scope — moduleparam.h's expansion
    # `static struct kernel_param const __param_##name` (scaled here) —
    # was ALREADY ACCEPTED at base with the qualifier DROPPED by the
    # shipped declarator machinery: object lands in DATA ('d'). The
    # first-try W13 bytes WRAPPED it (const-mark) and the fresh harvest
    # measured 19 accepted objects MOVED (d->r) => COMMIT-1b gated the
    # trailing take+wrap to the no-sink TYPE context ONLY. This leg pins
    # the MEASURED replay: both sides rc0, blcc symbol stays 'd' (a
    # future smuggle of the wrap into DECL context reddens HERE, by
    # name). gcc keeps its const semantics ('r'/rodata) — pre-existing
    # blcc drop-laxness UNMOVED by this wave, an honest-GREEN pin at
    # base AND tip (p01/p02 family; RED-FIRST contract unaffected).
    src = "struct S { int a; };\nstatic struct S const s = { 7 };\n" \
          "int get(void) { return s.a; }\nconst void *ps(void) { return &s; }\n" \
          "int main(void) { return get() + (ps() != 0); }\n"
    for tag, kind in (("g", "gcc"), ("b", "blcc")):
        c = os.path.join("/tmp", "w13gate_" + tag + ".c")
        open(c, "w").write(src)
        o = os.path.join("/tmp", "w13gate_" + tag + ".o")
        cmd = (["gcc", "-std=gnu89", "-Os", "-c", c, "-o", o] if kind == "gcc"
               else [sys.executable, "-m", "blcc", "-c", c, "-o", o])
        env = {"PYTHONPATH": REPO, "PATH": "/usr/bin:/bin", "LC_ALL": "C"}
        r = subprocess.run(cmd, capture_output=True, text=True, cwd=REPO,
                           env=env, timeout=600)
        assert r.returncode == 0, "%s must ACCEPT the decl form:\n%s" % (
            kind, r.stdout + r.stderr)
        nm = subprocess.run(["nm", "--defined-only", o], capture_output=True,
                            text=True).stdout
        sym = [ln for ln in nm.splitlines() if ln.split()[-1] == "s"]
        assert sym, "symbol s missing in %s object" % kind
        if kind == "blcc":
            assert sym[0].split()[1] == "d", \
                "the DECL trailing-qual wrap smuggled back: symbol s is " \
                "'%s', the base-replay face is 'd' (GATE IS THE WALL)" % (
                    sym[0].split()[1])


def test_w13_one_home_guard():
    # ONE home per W13 law: each new sentence has EXACTLY ONE speaker in
    # parser.py, the register arm is the ONLY `_at("register")` door in the
    # param loop, and the trailing-qualifier law rides `_take_qualifiers`
    # (no second qualifier-consumer forked).
    # M4 W23e {CLEAN-4} {F-04} RETARGET BY NAME: blcc/parser.py moved into
    # the blcc/parser/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23e-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c/w23d joins).
    p = "".join(open(os.path.join(REPO, "blcc", "parser", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                       "parser")))
                if f.endswith(".py"))
    assert p.count("duplicate 'static' declaration ") == 1, \
        "the duplicate-static sentence grew a second home"
    assert p.count("multiple storage classes in ") == 1, \
        "the multiple-storage sentence grew a second home"
    assert p.count("duplicate 'register' ") == 1, \
        "the duplicate-register sentence grew a second home"
    assert p.count("duplicate 'extern' declaration ") == 1, \
        "the duplicate-extern sentence grew a second home"
    assert p.count('self._at("register")') == 2, \
        "the register param arm is not the ONE home (head + dup re-check)"
    assert p.count("qtail: List = []") == 1, \
        "the star-tail qualifier law forked a second copy"
