"""M4-CLOSE W16 (card 13176 / MC 12404.2.221) — COMPUTED-GOTO (OWNER
RULING "A") + §5-FAM INIT + THE ARP row-1g DECISION.

    OWNER RULING VERBATIM (m4-w16-owner-brief.md): "A" — blcc IMPLEMENTS
    the computed-goto subset; no gcc TU-delegation; purity stands.

THE LAWS (all GATE-IS-THE-WALL: every arm answers ONLY where a wall
answered at base; drift=0 BY CONSTRUCTION AT OBJECT BYTES, re-executed
by the fresh 903-roll + harvest):

  GOTO (row 4c CLOSED): `&&label` was already the shipped §2.6 address
  half (LabelAddr, void*, minted M2-C1 names). This wave closes the two
  remaining doors: (1) a LabelAddr IS an address constant in a static
  initializer — the BPF jumptable family `static const void *tbl[] =
  { [OP] = &&L, … }` folds at data._const through the owning function's
  minted label map (codegen `_static_labels`, the §1c-group anchor the
  W15b sibling law already ships); (2) `goto *expr` — the indirect jump
  — parses to ast.ComputedGoto and emits `jmp *%rax` after the ONE
  shipped expression emitter lands the value (the shipped `call *%reg`
  posture). Emission law: addresses into .text recorded as lawful R_
  X86_64_64 relocs in .rodata (leg g06 proves the posture vs the gcc
  twin with nm/objdump receipts). The VALUE-PARITY GATE (the ruling's
  condition, compile-only CANNOT pass): run-pairs on the minimal
  kernel/bpf/core.c shape — opcode-table dispatch interpreter + switch
  mirror — equal exits AND equal stdout, legs BY NAME.

  FAM (row 13 INIT half): a SUPPLIED trailing flexible array member of
  a file/§1c object SIZES AND FILLS from its brace list at the ONE
  placement home (data._bytes_of struct arm, the W15b law home — its
  battery legs STAY green: the unsupplied-slot posture and the lit door
  are UNTOUCHED homes). sizeof(struct) is UNMOVED (header only, the
  shipped row-13 law); the run EXTENDS the emitted object past the
  struct extent exactly like gcc's enlarged symbol (leg f02 proves the
  object bytes vs the gcc twin). LOCAL and COMPOUND-LITERAL supplies
  keep the shipped refusals — and gcc REFUSES both too (measured: "non-
  static initialization of a flexible array member"), twin-LOUD.

  ARP (row 1g CLOSED — DECIDE-or-IMPLEMENT, measured): the star-form
  `int (*f(unsigned))(struct …)` declarator (ax25.h:401 — the ONLY
  903-universe site, net/ipv4/arp.o) was a subset POSTURE LOUD over a
  type the walk ALREADY builds (the inner-fn-ptr form ships rc0). The
  §5 wave that OWNS the decision (W15e's named target) IMPLEMENTS: the
  arm is gone, arp.o measures rc0 at the probe face; the gcc-ERROR twin
  arms (function returning a function / an array) UNMOVED (a02/a03).

RED-first at the base 9d4b630 (engine byte-identical to 46a1b3c): the
GOTO/FAM/arp run- and obj-pairs and the one-home guards FAIL (the walls
VERBATIM: "a computed 'goto' (goto *ptr) is not in the subset", "a
flexible array member initializer is not in the subset", "'function
pointer' as a RETURN type (row 1g)"); the held refusals (f03/f04/f05/
a02/a03/g08/g09) and pin01 are the honest-GREEN both-end witnesses. At
tip ALL legs GREEN.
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

# THE RUNTIME WRITER (the §6 builtin NOT used so the gcc twin compiles
# the SAME bytes): a syscall write wrapper for the output-parity legs.
_WR = """
static long sys_write(int fd, const void *buf, long n)
{
    long ret;
    asm volatile ("syscall" : "=a"(ret)
                  : "a"(1L), "D"(fd), "S"(buf), "d"(n)
                  : "rcx", "r11", "memory");
    return ret;
}
static void put(const char *s)
{
    int n = 0;
    while (s[n]) n++;
    sys_write(1, s, n);
}
"""

ROWS = {
    # ---- GOTO: the minimal ___bpf_prog_run shape — opcode-table
    # dispatch interpreter (function-static const void* const table of
    # &&label, designator-initialized WITH HOLES) + computed goto. RED
    # at base: the VERBATIM "a computed 'goto' (goto *ptr) is not in
    # the subset (§5 — DEFER, 0 sites in the 692), found '*'".
    "g01_bpf_shape_dispatch_run_pair": ("""
static int acc;
static void run(int ops4, int x)
{
    static const void * const tbl[5] = {
        [0] = &&OP_NUL, [1] = &&OP_ADD, [2] = &&OP_SUB, [3] = &&OP_MUL,
        [4] = &&OP_NUL,
    };
    int i;
    acc = x;
    for (i = 0; i < 4; i++) {
        int op = (ops4 >> (i * 8)) & 0xff;
        goto *tbl[op];
    OP_ADD:
        acc += 3;
        goto next;
    OP_SUB:
        acc -= 2;
        goto next;
    OP_MUL:
        acc *= 2;
        goto next;
    OP_NUL:
        acc += 0;
    next:
        ;
    }
}
int main(void)
{
    run(0x00030101, 5);              /* ADD,ADD,MUL,NUL => 22 */
    if (acc != 22) return 1;
    run(0x02020000, 10);             /* NUL,NUL,SUB,SUB => 6  */
    if (acc != 6) return 2;
    return 0;
}
""", 0),
    # ---- GOTO + SWITCH MIRROR + OUTPUT (the brief's value-parity
    # battery): equal exits AND equal stdout.
    "g02_output_parity_mirror": (_WR + """
static long acc;
static void run_goto(int op, long v)
{
    static const void * const jt[4] = {
        [0] = &&NOP_, [1] = &&ADD_, [2] = &&XOR_, [3] = &&SHL_,
    };
    goto *jt[op & 3];
  ADD_: acc += v;  return;
  XOR_: acc ^= v;  return;
  SHL_: acc <<= v; return;
  NOP_: return;
}
static void run_switch(int op, long v)
{
    switch (op & 3) {
    case 1:  acc += v;  return;
    case 2:  acc ^= v;  return;
    case 3:  acc <<= v; return;
    default: return;
    }
}
int main(void)
{
    acc = 10; run_goto(1, 5);
    acc = 15; run_goto(2, 0xf);
    acc = 1;  run_goto(3, 4);        /* 1<<4 = 16 */
    put("goto ");
    acc = 10; run_switch(1, 5);
    acc = 15; run_switch(2, 0xf);
    acc = 1;  run_switch(3, 4);
    put("switch\\n");
    return 3;
}
""", 3),
    # ---- GOTO with a RUNTIME-chosen target (no table): &&label lands
    # in a local void*, goto *step bounces A/B/Z (the dispatch value is
    # computed each round, not a constant).
    "g03_runtime_target_goto_star": ("""
static int hup;
static int walk(int seed)
{
    int n = seed;
    void *step;
  A:
    n = n + 1;
    step = (hup < 2) ? &&B : &&Z;
    goto *step;
  B:
    hup++;
    goto A;
  Z:
    return n;
}
int main(void)
{
    /* A n=2 hup0 ->B h1 A n=3 hup1 ->B h2 A n=4 hup2 ->Z : 4 */
    if (walk(1) != 4) return 1;
    return 0;
}
""", 0),
    # ---- GOTO: MULTIPLE designators share ONE label (the BPF_INSN_
    # 2_LBL shape); dispatch per op. RED at base (the goto-* wall).
    "g04_shared_labels_holes": ("""
static long v_;
static long one(int op, long x)
{
    static const void * const t[4] = {
        [0] = &&NUL_, [1] = &&INC_, [2] = &&INC_, [3] = &&DBL_,
    };
    goto *t[op];
  INC_: v_ += 1 + x; return v_;
  DBL_: v_ *= 2;     return v_;
  NUL_:              return v_;
}
int main(void)
{
    v_ = 1;
    one(1, 1);                       /* v_ = 3  */
    one(2, 0);                       /* v_ = 4  */
    one(3, 0);                       /* v_ = 8  */
    one(0, 0);                       /* v_ = 8  */
    return (int)v_ - 8;
}
""", 0),
    # ---- GOTO + the CONT macro shape: `goto select_insn` OUT of a
    # statement-expression back to the root dispatch label (§2.4d
    # jump-OUT law riding the computed dispatch).
    "g05_loop_back_dispatch": ("""
#define CONT  ({ acc++; goto select_insn; })
static int acc;
static int prog(int ops)
{
    static const void * const jt[2] = { [0] = &&HALT, [1] = &&STEP };
    acc = 0;
    select_insn:
    goto *jt[ops & 1];
    STEP:
    ops >>= 1;
    CONT;
    HALT:
    return acc;
}
int main(void)
{
    if (prog(0x0f) != 4) return 1;
    if (prog(0x08) != 0) return 2;
    return 0;
}
""", 0),
    # ---- GOTO body rides the CALL law (the inliner refuse): the
    # dispatch fn called through the seam, value parity vs the gcc twin.
    "g10_inline_guard_parity": ("""
static int steps;
static int dispatch(int op)
{
    static const void * const t[2] = { [0] = &&DONE_, [1] = &&RUN_ };
    goto *t[op & 1];
  RUN_:  steps += op;
         op >>= 1;
         goto *t[op & 1];
  DONE_: return steps;
}
int main(void)
{
    steps = 0;
    if (dispatch(0x07) != 11) return 1;   /* 7 +3 +1 = 11 */
    steps = 0;
    if (dispatch(0x00) != 0) return 2;
    return 0;
}
""", 0),
    # ---- ARP row 1g CLOSED: the star-form fnptr-return declarator
    # (ax25.h:401 shape) now BUILDS and RUNS. RED at base: the VERBATIM
    # "'function pointer' as a RETURN type (row 1g) is not in the
    # subset (§5 LOUD twin), found 'function pointer'".
    "a01_row1g_star_form_run_pair": ("""
static int w16_add(int a, int b) { return a + b; }
static int w16_sub(int a, int b) { return a - b; }
static int (*w16_ax25_protocol_function(unsigned int n))(int, int)
{
    return n ? w16_sub : w16_add;
}
int main(void)
{
    int (*f)(int, int);
    f = w16_ax25_protocol_function(1);
    if (f(7, 3) != 4) return 1;
    f = w16_ax25_protocol_function(0);
    if (f(7, 3) != 10) return 2;
    return 0;
}
""", 0),
    # ---- FAM: the init-mm.c shape — trailing FAM of a GLOBAL supplied
    # with a brace list carrying a RANGE designator (CPU_BITS_NONE
    # posture) and a re-designated element. RED at base: the VERBATIM
    # "a flexible array member initializer is not in the subset (§5 —
    # §1 row 13), found 'initializer'".
    "f01_fam_brace_supply_run_pair": ("""
struct w16_cpu {
    int n;
    void *p;
    unsigned long bits[];
};
struct w16_cpu w16_obj = {
    .n = 7,
    .p = 0,
    .bits = { [0 ... 3] = 0UL, [2] = 0xdeadbeefUL },
};
int main(void)
{
    if (w16_obj.bits[0] != 0UL) return 1;
    if (w16_obj.bits[2] != 0xdeadbeefUL) return 2;
    if (w16_obj.bits[3] != 0UL) return 3;
    return w16_obj.n - 7;
}
""", 0),
    # ---- FAM law UNMOVED: sizeof(struct with FAM) is the HEADER only
    # (the shipped row-13 law; the run extends the OBJECT, not sizeof).
    # Honest-GREEN both ends.
    "f06_sizeof_struct_unmoved": ("""
struct w16_s { int n; char f[]; };
struct w16_s w16_g = { .n = 1, .f = { 'a', 'b', 'c' } };
int main(void)
{
    if (sizeof(struct w16_s) != 4) return 1;
    if ((int)w16_g.f[0] != 'a') return 2;
    if ((int)w16_g.f[2] != 'c') return 3;
    return 0;
}
""", 0),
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


def _run(exe):
    r = subprocess.run([exe], capture_output=True, timeout=60)
    return r.returncode, r.stdout


@pytest.mark.parametrize("name", sorted(ROWS))
def test_w16_run_pairs(name, tmp_path):
    src, expect = ROWS[name]
    rg, gexe = _build(src, name, "gcc", tmp_path)
    assert rg.returncode == 0, "gcc twin must compile %s: %s" % (name,
                                                                 rg.stderr[:400])
    gexit, gout = _run(gexe)
    assert gexit == expect, "%s gcc witness exit %s" % (name, gexit)
    rb, bexe = _build(src, name, "blcc", tmp_path)
    assert rb.returncode == 0, "%s: blcc REFUSED (the W16 wall):\n%s" % (
        name, (rb.stdout + rb.stderr)[:400])
    bexit, bout = _run(bexe)
    assert (bexit, bout) == (gexit, gout), "%s: VALUE PARITY — blcc " \
        "(%s,%r) != gcc (%s,%r) (the W12/W13 gcc-twin value-parity law; " \
        "the OWNER RULING 'A' conditions computed-goto on it)" % (
            name, bexit, bout[:80], gexit, gout[:80])


# --------------------------------------------------------------------------
# REFUSALS the wave must NOT open — ALL honest-GREEN both ends
# (measured at base AND tip: the §4 LabelAddr refusals g08/g09 stand
# unchanged at both; gcc refuses every twin-LOUD shape too).
REFUSALS = {
    # &&label in a FILE-SCOPE initializer: no owning function, no
    # _fold_labels anchor — the shipped §4 LOUD stands (gcc refuses the
    # same shape: "label 'x' referenced outside of any function").
    "g08_file_scope_label_addr_loud": ("""
static const void *w16_bad[1] = { &&W16_L };
int w16_fn(void) { W16_L: return 1; }
int main(void) { return w16_fn() - 1; }
""", "initializer must be an integer/char constant "
     "or address-of-global (§4), found '&&label'", True),
    # a table naming a label the function NEVER defines: the minted map
    # has no entry — the §4 LOUD stands, the name never silently minted
    # (M2-C4 law; gcc: "used but not defined").
    "g09_undefined_label_loud": ("""
int w16_fn(void)
{
    static const void *t[1] = { &&W16_MISSING };
    (void)t;
    return 0;
}
int main(void) { return w16_fn(); }
""", "found '&&label'", True),
    # LOCAL (auto) supplied FAM keeps the shipped refusal — and GCC
    # REFUSES TOO ("non-static initialization of a flexible array
    # member", measured own hands): twin-LOUD.
    "f03_local_fam_supply_loud": ("""
struct w16_s { int n; char f[]; };
int main(void) { struct w16_s t = { 1, {2,3} }; return t.f[0] - 2; }
""", "array size must be a compile-time constant expression", True),
    # COMPOUND-LITERAL supplied FAM keeps the W15d lit-door refusal
    # VERBATIM — and gcc REFUSES TOO (measured twin).
    "f04_lit_fam_supply_loud": ("""
struct w16_s { int n; char f[]; };
struct w16_s *w16_p(void) { return &((struct w16_s){ .n = 1, .f = {7} }); }
int main(void) { return w16_p()->f[0] - 7; }
""", "a flexible array member initializer is not in the subset "
     "(§5 — §1 row 13), found '{'", True),
    # SCALAR supply to a FAM stays LOUD while gcc ACCEPTS it — the
    # NAMED LOUD-DIV row (the W15e p04 precedent): the door is the
    # BRACE-list shape only (kernel volume is all braces); volume of
    # the scalar form in the 903 universe: ZERO.
    "f05_scalar_fam_supply_loud_div": ("""
struct w16_s { int n; unsigned long f[]; };
struct w16_s w16_g = { .n = 1, .f = 5 };
int main(void) { return w16_g.n - 1; }
""", "a flexible array member initializer is not in the subset "
     "(§5 — §1 row 13), found 'initializer'", False),
    # 'function' returning a 'function' — the gcc-ERROR twin arm the
    # closed row 1g sat BESIDE is UNMOVED.
    "a02_fn_returning_fn_loud": ("""
int w16_badfn(void)(void);
int main(void) { return 0; }
""", "'function' returning a 'function' is a gcc ERROR (§4)", True),
    # 'function' returning an 'array' — same family, UNMOVED.
    "a03_fn_returning_array_loud": ("""
int w16_badfn(void)[5];
int main(void) { return 0; }
""", "'function' returning an 'array' is a gcc ERROR (§4)", True),
    # pin01: THE WALK PIN FACE (kernel/signal.c:1519:5): the by-value
    # sigval refusal VERBATIM, found 'addr' — RED at BOTH ends (PIN-
    # GUARD teeth: this is a §5 wave and the pin IS a §5 struct-by-
    # value site; emitter+FAM changes are the class that could move
    # it. The W15e p01 law re-pinned).
}


@pytest.mark.parametrize("name", sorted(REFUSALS))
def test_w16_refusal_faces(name, tmp_path):
    src, frag, gcc_refuses = REFUSALS[name]
    rb, _ = _build(src, name, "blcc", tmp_path, obj=True)
    err = rb.stdout + rb.stderr
    assert rb.returncode != 0, "%s: blcc must keep the refusal (a silent " \
        "accept here disarms the GATE-IS-THE-WALL bar)" % name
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


# ---------------------------------------------------------------------------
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


def test_w16_fam_object_bytes_vs_gcc_twin(tmp_path):
    # THE §5-FAM INIT parity row: the enlarged object — struct extent
    # plus the supplied FAM run — byte-identical to the gcc twin (the
    # init-mm.c CPU_BITS_NONE shape; a NON-ZERO re-designated element
    # proves real bytes, not a zero run).
    src = ROWS["f01_fam_brace_supply_run_pair"][0]
    rg, go = _build(src, "w16f02", "gcc", tmp_path, obj=True)
    assert rg.returncode == 0, rg.stderr[:400]
    rb, bo = _build(src, "w16f02", "blcc", tmp_path, obj=True)
    assert rb.returncode == 0, (rb.stdout + rb.stderr)[:400]
    gh = _objdump_hex(go, ".data") + _objdump_hex(go, ".bss")
    bh = _objdump_hex(bo, ".data") + _objdump_hex(bo, ".bss")
    assert gh and gh == bh, "FAM object bytes diverged: gcc=%s… blcc=%s…" % (
        gh[:80], bh[:80])
    # the enlarged run is REAL data, not a zero slide: the
    # re-designated bits[2] rides little-endian 0xdeadbeef inside the
    # dump on both sides, and the symbol exists on both sides.
    assert "efbeadde" in gh, "gcc witness bytes moved: %s" % gh
    for o in (go, bo):
        n = subprocess.run(["nm", o], capture_output=True, text=True).stdout
        assert "w16_obj" in n, "w16_obj missing from nm of %s: %s" % (o, n)


def test_w16_fam_zero_fill_layout_unchanged(tmp_path):
    # GATE-IS-THE-WALL at the fam home: the UNSUPPLIED-slot posture
    # (the f01-f05 corpus law, W15b/W15d) is byte-identical to the gcc
    # twin — the door changed NOTHING for objects that never mention
    # the flex member.
    src = """
struct w16_z { int n; void *p; unsigned long f[]; };
struct w16_z w16_gz = { .n = 3, .p = 0 };
int main(void) { return w16_gz.n - 3; }
"""
    rg, go = _build(src, "w16f07", "gcc", tmp_path, obj=True)
    assert rg.returncode == 0, rg.stderr[:400]
    rb, bo = _build(src, "w16f07", "blcc", tmp_path, obj=True)
    assert rb.returncode == 0, (rb.stdout + rb.stderr)[:400]
    for sec in (".data", ".bss"):
        assert _objdump_hex(go, sec) == _objdump_hex(bo, sec), \
            "unsupplied-FAM layout moved at %s (gate-is-the-wall)" % sec


def test_w16_goto_reloc_posture_vs_gcc_twin(tmp_path):
    # THE ROCDATA/RELOC POSTURE ROW: the jumptable records addresses
    # into .text LAWFULLY — every designated slot carries the SAME
    # R_X86_64_64 relocation against .text the gcc twin records, the
    # UNDESIGNATED (hole) slots stay zero words INSIDE the full table
    # extent (the shipped _fill_plan ZeroFill law — the table never
    # silently garbage), and NEITHER object leaks the label names to
    # nm (gcc: labels local; blcc: the M2-C1 .L names stay local; even
    # the static symbol spells `jt.0` on both sides). MEASURED NAMED
    # placement law, UNMOVED by this wave: gcc places the const
    # fn-static in .rodata (`r` symbol), blcc's §1c fn-static law
    # places it in .data (`d`) — the witness is base itself: `static
    # const long ct[2]` in a function lands .data at the BASE engine
    # too (blcc placement law, not the &&label door; a probe-only
    # finding row for the wave that chases ROdata const-ness).
    src = """
int w16_dispatch(int op)
{
    static const void * const jt[4] = { [0] = &&W16_A, [3] = &&W16_B };
    goto *jt[op & 3];
  W16_A: return 1;
  W16_B: return 2;
}
int main(void)
{
    if (w16_dispatch(0) != 1) return 1;
    if (w16_dispatch(3) != 2) return 2;
    return 0;
}
"""
    rg, go = _build(src, "w16g06", "gcc", tmp_path, obj=True)
    assert rg.returncode == 0, rg.stderr[:400]
    rb, bo = _build(src, "w16g06", "blcc", tmp_path, obj=True)
    assert rb.returncode == 0, (rb.stdout + rb.stderr)[:400]

    def posture(o, sec):
        d = subprocess.run(["objdump", "-dr", "-j", sec, o],
                           capture_output=True, text=True).stdout
        rel = [l for l in d.splitlines() if "R_X86_64_64" in l]
        h = subprocess.run(["objdump", "-h", "-j", sec, o],
                           capture_output=True, text=True).stdout
        sz = [l.split()[2] for l in h.splitlines()
              if len(l.split()) > 2 and l.split()[1] == sec]
        return rel, (sz[0] if sz else "ABSENT")
    rg_l, rg_sz = posture(go, ".rodata")     # gcc: const fn-static .rodata
    rb_l, rb_sz = posture(bo, ".data")       # blcc: §1c fn-static .data
    assert len(rg_l) == 2 and len(rb_l) == 2, \
        "the two designated slots must each carry ONE R_X86_64_64 " \
        "label reloc: gcc=%d blcc=%d" % (len(rg_l), len(rb_l))
    assert all(".text" in l for l in rg_l + rb_l), \
        "table relocs reference .text on both sides: %s | %s" % (rg_l, rb_l)
    # the table extent is the FULL 4 slots (2 relocs + 2 zero-word
    # holes) on BOTH sides:
    assert rg_sz == rb_sz == "00000020", \
        "table extent gcc=%s blcc=%s (want 0x20: holes included)" % (
            rg_sz, rb_sz)

    # nm posture: NO symbol leaks the label names on either side.
    for o in (go, bo):
        n = subprocess.run(["nm", o], capture_output=True, text=True).stdout
        assert "W16_A" not in n and "W16_B" not in n, \
            "label leaked to nm in %s: %s" % (o, n)
    run_g = _run(_build(src, "w16g06x", "gcc", tmp_path)[1])
    run_b = _run(_build(src, "w16g06x", "blcc", tmp_path)[1])
    assert run_g == run_b == (0, b""), "dispatch parity: %s vs %s" \
        % (run_g, run_b)


def test_w16_one_home_guards():
    # ONE home per law (RED at base — the tip forms do not exist yet).
    # M4 W23d {CLEAN-3} {F-03} RETARGET BY NAME: blcc/codegen.py moved into
    # the blcc/codegen/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23d-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c m4w16 join).
    c = "".join(open(os.path.join(REPO, "blcc", "codegen", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                        "codegen")))
                if f.endswith(".py"))
    assert c.count("jmp *%rax") == 1, "the indirect jump is ONE emission home"
    assert c.count("elif isinstance(n, ast.ComputedGoto)") == 1, \
        "the ComputedGoto statement arm is ONE home"
    d = open(os.path.join(REPO, "blcc", "data.py")).read()
    assert d.count("getattr(self, \"_fold_labels\", None)") == 1, \
        "the &&label static bind reads the anchor at exactly ONE home"
    assert d.count("if isinstance(n, ast.LabelAddr):") == 1, \
        "the LabelAddr address-constant arm is ONE home"
    # M4 W23e {CLEAN-4} {F-04} RETARGET BY NAME: blcc/parser.py moved into
    # the blcc/parser/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23e-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c/w23d joins).
    p = "".join(open(os.path.join(REPO, "blcc", "parser", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                       "parser")))
                if f.endswith(".py"))
    # the row-1g refusal sentence is GONE from the engine (grep-zero
    # banked at the commit); the §4 twin arms stand:
    assert "row 1g) is not in the subset" not in p, \
        "the CLOSED row-1g refusal must be grep-zero"
    assert p.count("returning a 'function' is a ") == 1 and \
        p.count("returning an 'array' is a ") == 1, \
        "the §4 fn-return twin arms UNMOVED"
    # M4 W23c {CLEAN-2} {F-02} RETARGET BY NAME: blcc/inliner.py moved into
    # the blcc/inliner/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23c-verdict.md); the joined package is the
    # SAME scan domain — the refuse sentence's count of 1 is UNMOVED in
    # scope and value (precedent e2045aa).
    i = "".join(open(os.path.join(REPO, "blcc", "inliner", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                        "inliner")))
                if f.endswith(".py"))
    assert i.count("computed goto in the body stays the CALL law") == 1, \
        "the inline refuse is ONE home"


def test_w16_p01_pin_shape_lands_rc0(tmp_path):
    # M4 W18 RETARGET (MC 12404.2.225): this REFUSALS-table row
    # `pin01_pin_shape_sigval_param_addr` moved OUT to a dedicated leg — the union-by-value refusal at
    # the two by-value homes retired for the MEASURED INTEGER-class
    # closed set (run-pair receipts .tmp/evidence/m4-w18-pairs/; the
    # RED-first witness: the OLD leg FAILED at tip bytes,
    # .tmp/evidence/m4-w18/logs/L12-*). The shape stays VERBATIM.
    src = ("union w16_sigval { int sival_int; void *sival_ptr; };\n"
           "int w16_kill_pid_usb_asyncio(int sig, int errno, "
           "union w16_sigval addr)\n{\n\treturn sig + addr.sival_int;"
           "\n}\nint main(void) { return 0; }\n")
    rb, _ = _build(src, "p01_lands", "blcc", tmp_path, obj=True)
    assert rb.returncode == 0, rb.stdout + rb.stderr
