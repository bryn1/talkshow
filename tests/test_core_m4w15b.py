r"""M4-CLOSE W15b (card 13128 / MC 12404.2.214) — GLOBAL-DATA FOLD:
the raw-designator placement law + four sibling fold doors, priced by the
W15a classification (.tmp/evidence/m4-w15a-classification.md: 9 units /
5 shapes) against the measured 26-row base column (@16637e6, SET-EQUAL
to the gate14 face, EXTRA=[] MISSING=[] SENTENCE-DIFF=0).

THE SHAPE ROOT (all five W15b first-REDs): the §2.13 LIGHT parser walk
normalizes designated brace runs (`_norm_init`, §1 row 10) only where its
own view can SIZE the members; a level carrying an unsizable one (a
flexible array, a completed-later aggregate) is returned AS WRITTEN and
the raw Desig run reaches the DATA emitter, where the shipped §4 LOUDs.
gcc takes the designated run exactly as C spells it (6.7.9 §19/§20); at
the fold home the layout IS measurable — that is where W15b takes the law:

  F1 blcc/data.py :: _bytes_of struct+array arms — `_place_desigs`, the
      data-side twin of `_norm_init` over the SHIPPED §4 layout slots:
      named slot wins, anonymous members DESCEND (T+7), positional runs
      RESUME after the last designated, later designation wins, ranges
      FILL, ZeroFill pads. Seeds: events/core.c:7243 `{ .nr = 0, }` (the
      WALK PIN site — the fold moves the pin: the WALK-REANCHOR ceremony
      rides the LEDGER), init-mm.c:29, proc/root.c:361, ipv6/route.c:279,
      sch_generic.c:577.
  F2 blcc/data.py array arm — char[] string fill, C 6.7.9 §14: the
      terminator is stored ONLY IF IT FITS (`char op[2] = "rd";`, the
      task_mmu.c mnemonics; gcc measures two bytes, no NUL).
  F3 blcc/data.py :: _const Ident arm + the codegen per-function static
      group anchor — §1c SIBLING decay: a function-scope static init
      naming another static of the SAME function binds the §1c symbol
      name.N (string_helpers units_str -> units_10; the W-AD flat-map
      refusal STANDS: this door only opens with the emitting function's
      scope, and a same-named global keeps the shipped resolution).
  F4 blcc/data.py :: _fold_addr_member + `_fold_null_chain` — the
      NULL-anchored chain `&((T *)0)->f[i]` folds to the byte OFFSET
      (neighbour.c NEIGH_PARMS_DATA_OFFSET; a void* index rides the
      shipped W-K sizeof(void)==1 law); promoted-name descent shared
      through `_member_off_ty` (init-mm `&init_mm.context.lock...`).
  F5 blcc/types.py :: _sized_array_decl — a QUALIFIED typedef array sizes
      from its initializer too; C 6.7.3 §5 adjusts `const T[]` to an
      ARRAY OF QUALIFIED ELEMENTS, so the sized array re-joins every
      shipped consumer (devpts `static const match_table_t tokens`).

THE MEASURED CEILING (init-mm.o stays RED, NAMED): placement REACHES it —
`.cpu_bitmap = CPU_BITS_NONE` lands on the trailing flexible-array slot
and dies at the SHIPPED §5 FAM-INITIALIZER storage wall (§1 row 13,
test_core_m2_fam-pinned), which is NOT a constant-fold terminal: gcc
measures a storage SPILL past sizeof (own hands: .data 0x30, init bytes
past the object end). Opening the §5 subset is a DIFFERENT wave's law —
the W15b contract holds every UNRELATED raise byte-identical, and the
r01 leg PINS that wall standing. FLIPS therefore measure 8-OF-9.

THE GATE IS THE WALL: a parser-normalized init carries NO Desig node, a
char array only newly fits at the exact-fit boundary, a file-scope static
fold never had a sibling scope before, a NULL-rooted chain was NEVER an
address constant, a qualified unsized typedef array walled at the decl —
drift=0 BY CONSTRUCTION, and the fresh 706 harvest re-executes the claim
(frozen leg + accept-guard NAMED/UNCLAIMED, waz2 law).

RED-FIRST CONTRACT (measured @16637e6: 10 FAIL / 8 PASS — the s03
exact-fit digits leg joins the RED set at base, the boot_printf law): the
d01, n01, s01, t01, z01 run-pairs FAIL on the five sealed sentences (the wave's
own walls — the FAM-carrying/unsizable shapes that reach the data
emitter RAW), the s01 byte bar and the pin-site face FAIL, the r01
ceiling face fails on the OLD sentence (placement is the tip shape that
reaches §5 at all) and the one-home guard FAILS (the arms are the tip
shape). d02/d03/d04 (descent, mix-resume, last-wins) are honest-GREEN
at base — those brace forms are parser-SIZEABLE (no unsizable member),
so the shipped walk already normalized them: they witness the tip law
AGREEING with the shipped one where both hold, and they fail-loud if
placement ever DIVARGES from the parser. The replay legs (t02, v01,
v02) and the shipped refusal faces (s02, n02) are GREEN both ends.
At tip ALL 18 legs GREEN.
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

DECL = """
struct pe { int low_ino; const char *name; int (*op)(void); };
"""

ROWS = {
    # ---- F1: raw designated runs reach _bytes_of (RED AT BASE:
    # "struct initializer must be a brace list of member constants").
    "d01_pin_events_fam": ("""
struct entry { unsigned long nr; unsigned long ip[]; };
struct entry ce = { .nr = 0, };
int main(void) { return ce.nr; }
""", 0),                                        # the WALK-PIN site shape
    "d02_anon_descent": ("""
struct mmx { struct { long rb; long pgd; }; union { struct { int pad;
             unsigned long bm[4]; }; unsigned long cpu_bm[4]; }; int after; };
struct mmx m = { .rb = 3, .pad = 1, .after = 2, };
int main(void) { return (int)m.rb + m.pad + m.after - 6; }
""", 0),                                        # anon members DESCEND
    "d03_mix_resume": (DECL + """
struct pe p = { 5, .name = "proc", 0 };
int main(void) { return p.low_ino - 5; }
""", 0),                                        # positional RESUMES after
    "d04_lastwins_merge": (DECL + """
struct pe q = { .low_ino = 1, .op = 0, .low_ino = 9, };
int main(void) { return q.low_ino - 9; }
""", 0),                                        # redesignation last-wins
    # ---- F2: exact-fit string fill (RED AT BASE: "string initializer
    # longer than char[2]" — the task_mmu.c mnemonics shape).
    "s01_exact_fit_nul": ("""
struct tab { char op[2]; int v; };
struct tab mn[] = { { "rd", 1 }, { "wr", 2 } };
int main(void) { return mn[0].op[0] == 'r' && mn[0].v == 1 ? 0 : 1; }
""", 0),
    # s03: THE FOURTH GAIN'S LAW (arch_x86_boot_printf.c.i:1570 by name):
    # `static const char digits[16] = "0123456789ABCDEF";` — the harvest
    # stream face walled at base with THIS wave's sentence; exact-fit
    # acceptance, gcc-identical (STOP-AND-NAME closed, LEDGER row).
    "s03_digits16_exact_fit": ("""
static const char digits[16] = "0123456789ABCDEF";
int idx(int n) { return digits[n]; }
int main(void) { return idx(15) == 'F' && idx(0) == '0' ? 0 : 1; }
""", 0),
    # ---- F3: static sibling decay (RED AT BASE: "static initializer
    # must be an integer/char constant or address-of-global, found
    # 'units_10'" — the string_helpers shape).
    "t01_sibling_decay": ("""
int f(void)
{
  static const char units_10[] = "B kB";
  static const char units_2[] = "KiB";
  static const char *const strs[] = { units_10, units_2 };
  return strs[0][2] == 'k' && strs[1][0] == 'K' ? 0 : 1;
}
int main(void) { return f(); }
""", 0),
    # ---- F4: NULL-anchored chain fold (RED AT BASE: "global initializer
    # must be ... found '& expression'" — the neighbour seed shape).
    "n01_null_base_offset": ("""
struct parms { int head; int *data[4]; };
struct parms *d1 = &((struct parms *)0)->data[2];
int main(void) { return (int)(long)d1 - 24; }
""", 0),
    # ---- F5: qualified typedef array sizes from init AND decays at the
    # call (RED AT BASE: "array size must be a compile-time constant
    # expression" — the devpts match_table_t shape).
    "z01_qualified_typedef_arr": ("""
struct tok { int t; const char *p; };
typedef struct tok table_t[];
static const table_t tokens = { { 1, "a" }, { 2, "b" }, { 0, 0 } };
static int lookup(const char *p, table_t tabs) { return tabs[1].t; }
int main(void) { return lookup("x", tokens) - 2; }
""", 0),
    # ---- replay / held-law rows (GREEN both ends — they pin that the
    # shipped walks are byte-identical through the wave).
    "t02_file_scope_name": ("""
static const char sib[] = "G!";
int f(void)
{
  static const char *const p = sib;   /* file-scope name: the shipped
                                         global resolution, both ends */
  return p[0] == 'G' ? 0 : 1;
}
int main(void) { return f(); }
""", 0),
    "v01_positional_array": ("""
int tab[] = { 1, 2, 3 };
int main(void) { return tab[1] - 2; }
""", 0),
    "v02_positional_struct": (DECL + """
struct pe p0 = { 5, "n", 0 };
int main(void) { return p0.low_ino - 5; }
""", 0),
}

REFUSALS = {
    # s02: a string LONGER than the array keeps the shipped §4 sentence.
    # The NAMED LOUD-DIV, measured own hands: gcc gnu89 WARNS "initializer-
    # string for array of 'char' is too long" and ACCEPTS with truncation
    # (rc0); blcc's LOUD is the shipped §4 subset posture (the base column
    # carries this very sentence) — W15b moves ONLY the exact-fit
    # boundary, the too-long wall stands byte-ident at both ends.
    "s02_longer_than_array": ("""
struct t2 { char op[1]; };
struct t2 a = { "rd" };
int main(void) { return 0; }
""", "string initializer longer than char[1]", False),
    # n02: a RUNTIME index on the NULL chain stays §4 LOUD (gcc's own
    # "initializer element is not constant" RED twin).
    "n02_null_nonconst_idx": ("""
struct p2 { int x; int *d[4]; };
int k;
struct p2 *b = &((struct p2 *)0)->d[k];
int main(void) { return (int)(long)b; }
""", "global initializer must be", True),
    # r01 MOVED TO test_w15_r01_fam_init_retarget BELOW — M4 W16
    # SUPERSEDED-IN-PLACE (MC 12404.2.221): the §5 FAM-INIT ceiling this
    # leg pinned CLOSED at W16's placement door. RED-first @W16 tip
    # witnessed BY NAME (logs/retarget-redfirst-tip.txt) before the
    # retarget; the W15b-era prose above stands intact as history.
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
def test_w15_run_pairs(name, tmp_path):
    src, expect = ROWS[name]
    rg, gexe = _build(src, name, "gcc", tmp_path)
    assert rg.returncode == 0, "gcc twin must compile %s: %s" % (name,
                                                                 rg.stderr[:400])
    gr = subprocess.run([gexe], capture_output=True, text=True)
    assert gr.returncode == expect, "%s gcc witness exit %s" % (name,
                                                                gr.returncode)
    rb, bexe = _build(src, name, "blcc", tmp_path)
    assert rb.returncode == 0, "%s: blcc REFUSED (the W15b fold wall):\n%s" % (
        name, (rb.stdout + rb.stderr)[:400])
    br = subprocess.run([bexe], capture_output=True, text=True)
    assert br.returncode == expect, "%s: blcc witness exit %s != %s" % (
        name, br.returncode, expect)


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
                break                      # the ascii column ends the row
        if hexs:
            out.append("".join(hexs))
    return "".join(out)


def test_w15_s01_exact_fit_bytes(tmp_path):
    # F2 BYTE BAR (not just exit codes): the exact-fit array carries the
    # string bytes with NO terminator — blcc's storage equals gcc's.
    src = ROWS["s01_exact_fit_nul"][0]
    rg, go = _build(src, "s01", "gcc", tmp_path, obj=True)
    assert rg.returncode == 0
    rb, bo = _build(src, "s01", "blcc", tmp_path, obj=True)
    assert rb.returncode == 0, "s01 blcc compile refused"
    seen = False
    for s in (".data", ".rodata"):
        g, b = _objdump_hex(go, s), _objdump_hex(bo, s)
        if g:
            seen = True
            assert g == b, "s01 %s bytes diverge: gcc %s vs blcc %s" % (s,
                                                                        g, b)
    assert seen, "s01 no data sections to compare (parse moved?)"


@pytest.mark.parametrize("name", sorted(REFUSALS))
def test_w15_refusal_faces(name, tmp_path):
    src, frag, gcc_refuses = REFUSALS[name]
    rb, _ = _build(src, name, "blcc", tmp_path, obj=True)
    err = rb.stdout + rb.stderr
    assert rb.returncode != 0, "%s: blcc must keep the refusal (a silent " \
        "accept here is the GLOBAL-DATA-FOLD false-green disarm)" % name
    assert frag in err, "%s: refusal face moved (want %r):\n%s" % (name,
                                                                   frag,
                                                                   err[:400])
    rg, _ = _build(src, name, "gcc", tmp_path, obj=True)
    if gcc_refuses:
        assert rg.returncode != 0, "gcc twin must refuse %s" % name
    else:
        assert rg.returncode == 0, \
            "r01: the gcc side of the NAMED LOUD-DIV moved (measured " \
            "ACCEPT with a storage spill): %s" % rg.stderr[:300]


def test_w15_r01_fam_init_retarget(tmp_path):
    # [SUPERSEDED-IN-PLACE, M4 W16 / MC 12404.2.221] The r01 ceiling
    # RETARGET: the SAME source (designated range run on a REAL flexible
    # array member) now compiles rc0 — the W16 door at data._bytes_of
    # sizes and fills it — and the emitted bytes are the gcc twin's,
    # spill included. RED-first @W16 tip witnessed BY NAME before this
    # retarget (logs/retarget-redfirst-tip.txt); the W15b-era ceiling
    # prose in the module docstring stands as history.
    src_txt = """
struct f1 { int n; unsigned long bm[]; };
struct f1 v = { .bm = { [0 ... 2] = 0 } };
int main(void) { return v.n; }
"""
    rg, go = _build(src_txt, "r01rt", "gcc", tmp_path)
    assert rg.returncode == 0, rg.stderr[:300]
    rb, bo = _build(src_txt, "r01rt", "blcc", tmp_path)
    assert rb.returncode == 0, \
        "r01-retarget: the CLOSED §5-FAM door must answer rc0:\n" + \
        (rb.stdout + rb.stderr)[:400]
    gexit = subprocess.run([go], capture_output=True, timeout=60).returncode
    bexit = subprocess.run([bo], capture_output=True, timeout=60).returncode
    assert (bexit, ) == (gexit, ), "r01-retarget run parity: %s vs %s" % (
        bexit, gexit)
    rg2, go2 = _build(src_txt, "r01rto", "gcc", tmp_path, obj=True)
    rb2, bo2 = _build(src_txt, "r01rto", "blcc", tmp_path, obj=True)
    assert rg2.returncode == 0 and rb2.returncode == 0
    seen = False
    for s in (".data", ".bss"):
        g, b = _objdump_hex(go2, s), _objdump_hex(bo2, s)
        if g or b:
            seen = True
            assert g == b, "r01-retarget %s bytes diverge: %s vs %s" % (s,
                                                                        g, b)
    _ = seen    # all-zero run: both may sit NOBITS; the rc0+exit
    #            parity asserts above carry the truth


def test_w15_walk_pin_face(tmp_path):
    # THE PIN-SITE LAW, BY NAME (kernel/events/core.c:7243 shape): the
    # brace `{ .nr = N, }` over the FAM-tailed entry form compiles rc0
    # and stores nr at offset 0 (the .data byte bar — N nonzero so the
    # object lands in .data at both ends, the zero case is a .bss NOBITS
    # section with no contents to compare). At base this leg FAILS on
    # the sealed sentence — the WALK PIN MOVES at tip and the
    # WALK-REANCHOR ceremony rides the LEDGER (W10 precedent).
    src = ROWS["d01_pin_events_fam"][0].replace("{ .nr = 0, }",
                                                "{ .nr = 7, }")
    rg, go = _build(src, "pin", "gcc", tmp_path, obj=True)
    assert rg.returncode == 0
    rb, bo = _build(src, "pin", "blcc", tmp_path, obj=True)
    assert rb.returncode == 0, "the pin-site brace moved (base face: " \
        "global initializer ... found 'construct'):\n%s" % \
        (rb.stdout + rb.stderr)[:300]
    g, b = _objdump_hex(go, ".data"), _objdump_hex(bo, ".data")
    assert g and g == b, "pin-site .data bytes diverge gcc %s blcc %s" % (g,
                                                                          b)


def test_w15_one_home_guard():
    # ONE home per law: the placement walk is entered ONLY through the
    # aggregate-arm gate (exactly the struct + array arms); the NULL-chain
    # fold is entered ONLY from the shipped _fold_addr_member door; the
    # sibling door sits in _const exactly once; the codegen anchor is set
    # and cleared around the ONE static-emit loop.
    p = open(os.path.join(REPO, "blcc", "data.py")).read()
    assert p.count("self._gate_desigs(ty, init, at)") == 2, \
        "the placement gate is not the TWO aggregate arms (found %d)" % \
        p.count("self._gate_desigs(ty, init, at)")
    assert p.count("return self._fold_null_chain(n, _b)") == 1, \
        "the NULL-chain arm is not entered from the one shipped door"
    assert p.count('"_fold_siblings"') == 1, \
        "the sibling door must sit in _const only"
    # M4 W23d {CLEAN-3} {F-03} RETARGET BY NAME: blcc/codegen.py moved into
    # the blcc/codegen/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23d-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c m4w16 join).
    c = "".join(open(os.path.join(REPO, "blcc", "codegen", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                        "codegen")))
                if f.endswith(".py"))
    assert c.count("self._fold_siblings = ") == 2, \
        "the emit anchor must be ONE set + ONE clear"
