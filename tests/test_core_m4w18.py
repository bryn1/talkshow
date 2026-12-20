r"""M4-CLOSE W18 WALLS-FALL (card 13206 / MC 12404.2.225, base b79ad42) —
THE LAST COMPILE-ERA WAVE: the three standing 903-universe walls FALL.

D1 §5 STRUCT-BY-VALUE (kernel/signal.c:1519:5 — THE WALK PIN): the union
exclusion at the TWO shipped by-value homes (blcc/expr_codegen.py call arm,
blcc/codegen.py param arm) retires for the MEASURED closed set: INTEGER-class
(no float/double member — the shipped `_struct_has_fp` walk covers union
members) unions ride the SHIPPED word-copy law verbatim: ≤8 ONE GP, 9..16 the
INTEGER PAIR (low half first), >16 the W-X MEMORY law (stack words, no GP,
no ladder flip), the align>8 KEEP-LOUD riding through. fp-union, fp-struct
and every non-named spelling keep the §5/§2.14 sentences VERBATIM (h-legs).
MEASUREMENT (census banked .tmp/m4-w18-build/census-w18.json +
union-sizes-gcc.json + census-quick-unions.json): the 903-universe by-value
union shapes span 4/8B (sigval_t, l1_cache, sctp_cmsg_t — INTEGER one-word),
16B (inet_addr, entry_union — pair) and 32B (devlink_param_value, apic_ir —
MEMORY): ALL THREE shipped size classes are LIVE in the universe; every
cluster carries gcc-twin run-pair receipts (v01..v05: equal exit AND stdout,
printed struct CONTENT, the W12/W13/W16 value-parity doctrine).

D2 arch/x86/lib/delay.c:59:2 — the asm section grammar could not terminate an
operand section with the closing ')': `asm(t : outs : )` (delay_loop, the
VERBATIM kernel posture) fell into the constraint parser and answered the
COMPUTED-template LOUD at ')'. ONE home (asmstmt.parse_asm_statement): the
OUTS/INS/CLOBBERS sections also END on ')' (an empty final section). gcc-11.4
receipts (measured own hands, -Os -std=gnu89): `asm("nop" : : );`
`asm("nop" : );` `asm("nop" : : : );` `asm("nop" : "+a"(x) : );`
`asm("nop" : "+a"(x) : : );` ALL rc0. The FOURTH-COLON empty-labels refusal
is UNMOVED (gcc rc1, MC 12506 era face — h06).

D3 net/ethtool/common.c:199:1 — the static assert `ARRAY_SIZE(link_mode_names)
== __ETHTOOL_LINK_MODE_MASK_NBITS` asks sizeof over an UNSIZED array of
DESIGNATED QUALIFIED string rows; the W15e fold mirror refused every
designator-row posture. THE LAW (supersedes the hold WITH this reason row):
at the FOLD home, an unsized array whose element is a sizeof-1 (char) ROW and
whose initializer is a brace list of TOP-LEVEL INDEX DESIGNATORS completes to
max-index+1 (C 6.7.9 §22) — equality-proved at ONE home because the SAME
completion feeds the shipped §1-row-10 designated-run expansion and the
shipped §14 exact-fit row emitter (the new arm runs on the RAW initializer,
BEFORE the normalizer, and is PURELY ADDITIVE). The a08 hold (NON-designated
QUALIFIED rows) is UNMOVED — the arm requires a designator (h04); the
designated STRUCT-ROW fold keeps its shipped rc0 posture, the sizeof-1
element gate never reaches it (h05); MIXED positional/designated rows stay
fold-LOUD (h07).

RED-FIRST at base b79ad42 (banked logs/battery-base-redfirst.txt): the door
legs (v01..v05, a01..a02, t01..t03, oh1, pin01) FAIL at base — the walls ARE
the base face; the hold legs are GREEN at base AND tip. At tip ALL legs
GREEN.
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

# THE RUNTIME WRITER (the m4-w16 law: a syscall write wrapper, NO §6
# builtin, so the gcc twin compiles the SAME bytes and stdout-parity is
# honest for both sides).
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
static void putn(long v)
{
    char b[24];
    int i = 0, j;
    unsigned long u;
    if (v < 0) { put("-"); u = (unsigned long)(-v); }
    else u = (unsigned long)v;
    do { b[i++] = (char)('0' + (int)(u % 10)); u /= 10; } while (u);
    for (j = i - 1; j >= 0; j--) sys_write(1, &b[j], 1);
    put("\\n");
}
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


def _run(exe):
    r = subprocess.run([exe], capture_output=True, timeout=60)
    return r.returncode, r.stdout


def _data_hex(obj):
    """Concatenated hex of every data/rodata section of an object (the
    objdump -s bar; grouping-agnostic: tokens between address and ascii
    column, joined)."""
    txt = subprocess.run(["objdump", "-s", obj], capture_output=True,
                         text=True).stdout
    blob = []
    keep = False
    for ln in txt.splitlines():
        m = re.match(r"^Contents of section (\S+):", ln)
        if m:
            keep = m.group(1).startswith((".data", ".rodata"))
            continue
        m2 = re.match(r"^ ([0-9a-f]+)((?: [0-9a-f]{2,8})+)", ln)
        if keep and m2:
            # groups are SINGLE-space separated; the ascii column sits
            # behind a multi-space gap — the regex cannot jump it.
            blob.append(m2.group(2).replace(" ", ""))
    return "".join(blob)


ROWS = {
    # v01 — THE PIN SITE, minimal reduction of kernel/signal.c
    # kill_pid_usb_asyncio (<=40 lines, banked with its gcc rc0 receipt at
    # .tmp/evidence/m4-w18-pairs/): the 8-byte INTEGER union by value,
    # member reads on BOTH spellings, PRINTED contents (value-parity is
    # CONTENT-parity, not only exit codes).
    "v01_sigval_pinsite_pair": (_WR + """
typedef union sigval { int sival_int; void *sival_ptr; } sigval_t;
struct pid { int nr; };
struct cred { int uid; };
static void *saved_ptr;
static int saved_int;
int kill_pid_usb_asyncio(int sig, int err, sigval_t addr,
                         struct pid *pid, const struct cred *cred)
{
    int ret = -22;
    if (sig <= 0)
        return ret;
    saved_ptr = addr.sival_ptr;
    saved_int = addr.sival_int;
    if (pid->nr == 0)
        return -22;
    return addr.sival_int + err + sig + pid->nr + saved_int;
}
int main(void)
{
    sigval_t a;
    struct pid p;
    p.nr = 7;
    a.sival_ptr = (void *)0;
    a.sival_int = 35;
    putn(a.sival_int);
    putn(kill_pid_usb_asyncio(2, 3, a, &p, 0));
    return 0;
}
""", "35\n82\n"),
    # v02 — 8-byte union by value IN THE LADDER: the scalar AFTER the union
    # must land in the NEXT GP (the one-word rung, bp2 anchor law).
    "v02_union8_ladder_pair": (_WR + """
union w18_u8 { long v; void *p; };
static int ladder(int a, union w18_u8 u, int b)
{
    return a + b + (int)u.v;
}
int main(void)
{
    union w18_u8 u;
    u.v = 100;
    putn(ladder(1, u, 2));
    putn(ladder(3, u, 4));
    return 0;
}
""", "103\n107\n"),
    # v03 — 16-byte union by value: the INTEGER PAIR (low word first,
    # adjacent — the bp2 anchor law), member reads across BOTH words.
    "v03_union16_pair_pair": (_WR + """
union w18_addr {
    unsigned int all;
    struct { unsigned int a, b; } two;
    char bytes[16];
};
static int take16(int tag, union w18_addr x, char c)
{
    return x.two.b + tag + (int)c;
}
int main(void)
{
    union w18_addr x;
    x.all = 0;
    x.two.a = 1;
    x.two.b = 40;
    putn(take16(1, x, 'c'));
    return 0;
}
""", "140\n"),
    # v04 — >16 union: THE MEMORY LAW twin (the devlink_param_value class,
    # 32 bytes): NO GP consumed, the ladder NEVER flips (l02/l03), tail
    # bytes byte-exact THROUGH the stack (l16); contents PRINTED.
    "v04_union32_memory_pair": (_WR + """
union w18_v32 {
    unsigned long long w[4];
    char b[32];
};
static int take32(int tag, union w18_v32 val, int after)
{
    return (int)val.b[3] + (int)val.w[3] + tag + after;
}
int main(void)
{
    union w18_v32 v;
    int i;
    for (i = 0; i < 32; i++)
        v.b[i] = (char)i;
    putn(v.b[3]);
    putn(v.b[31]);
    return take32(1, v, 40) - (3 + 8 + 1 + 40);
}
""", "3\n31\n"),
    # v05 — PAIR-class union BEHIND six scalars: the no-split law stacks
    # BOTH words and EVERY later arg (W-L §5) — the callee read-back of
    # the stacked words must see identical bytes.
    "v05_union16_no_split_pair": (_WR + """
union w18_p16 { long w[2]; char b[16]; };
static int many(int a, int b, int c, int d, int e, int f,
                union w18_p16 u, int g)
{
    return a + b + c + d + e + f + g + (int)u.w[1] + (int)u.b[0];
}
int main(void)
{
    union w18_p16 u;
    u.w[0] = 0;
    u.w[1] = 7;
    u.b[0] = 1;
    putn(many(1, 2, 3, 4, 5, 6, u, 8));
    return 0;
}
""", "37\n"),
    # a01 — THE delay.o door (VERBATIM wall sentence at base): the
    # delay_loop asm with the EMPTY INPUTS section closed by ')'. loops=0
    # takes the `jz 3f` path; the post-dec word is -1 on both sides.
    "a01_delay_empty_inputs_pair": (_WR + """
static unsigned long w18_out;
static void w18_delay_loop(unsigned long loops)
{
    unsigned long d0 = loops;
    asm volatile(
        "   test %0,%0    \\n"
        "   jz 3f         \\n"
        "   jmp 1f        \\n"
        "   .align 16     \\n"
        "1: jmp 2f        \\n"
        "   .align 16     \\n"
        "2: dec %0        \\n"
        "   jnz 2b        \\n"
        "3: dec %0        \\n"
        : "+a" (d0)
        :
    );
    w18_out = d0;
}
int main(void)
{
    w18_delay_loop(0);
    putn((long)w18_out);
    return 0;
}
""", "-1\n"),
    # a02 — the empty-section family, gcc-receipted shapes: all the
    # `)`-terminated postures (the clobbers-empty one too).
    "a02_empty_sections_pair": (_WR + """
static int w18_x;
int main(void)
{
    w18_x = 1;
    asm volatile("nop" : : );
    asm volatile("nop" : );
    asm volatile("nop" : : : );
    asm volatile("nop" : "+r"(w18_x) : );
    asm volatile("nop" : : "r"(w18_x) : "memory" );
    putn(w18_x);
    return 0;
}
""", "1\n"),
    # t01 — THE ethtool door: unsized array of DESIGNATED QUALIFIED string
    # rows + the ARRAY_SIZE static assert (the VERBATIM :199 posture, enum
    # designators). Runs and PRINTS row contents + row count.
    "t01_ethtool_desig_rows_pair": (_WR + """
#define W18_GLEN 32
enum { W_A_BIT, W_B_BIT, W_C_BIT, W_NBITS };
const char w18_names[][W18_GLEN] = {
    [W_A_BIT] = "10baseT/Half",
    [W_B_BIT] = "10baseT/Full",
    [W_C_BIT] = "100baseT/Half",
};
_Static_assert(sizeof(w18_names) / sizeof(w18_names[0]) == W_NBITS,
               "names");
const char *w18_get(int i) { return w18_names[i]; }
int main(void)
{
    put(w18_get(0));
    put(" ");
    put(w18_get(2));
    put(" ");
    putn((long)(sizeof(w18_names) / sizeof(w18_names[0])));
    return 0;
}
""", "10baseT/Half 100baseT/Half 3\n"),
    # t02 — SPARSE designated rows: completion = max+1 (C 6.7.9 §22), the
    # gap ZERO-filled; object bytes vs the gcc twin (.rodata byte bar —
    # the const crowd lands in .rodata, measured section law).
    "t02_sparse_desig_bytes": (_WR + """
const char w18_sparse[][8] = { [3] = "x" };
int main(void)
{
    put(w18_sparse[3]);
    putn((long)(sizeof(w18_sparse) / sizeof(w18_sparse[0])));
    return 0;
}
""", "x4\n"),
    # t03 — designated rows WITH a gap that must RUN at parity: row 0 set,
    # row 2 set, row 1 zero — printed contents (C 6.7.9 §22 max+1 == 3
    # rows, row 1 all-NUL).
    "t03_gap_desig_pair": (_WR + """
enum { G0, G1, G2 };
const char w18_gap[][8] = { [G0] = "ab", [G2] = "cd" };
int main(void)
{
    put("[");
    put(w18_gap[0]);
    put("][");
    put(w18_gap[1]);
    put("][");
    putn((long)w18_gap[1][0]);
    put("]");
    return 0;
}
""", "[ab][][0\n]"),
}

# Pure (exit,stdout) run-pairs:
RUN_PAIRS = set(ROWS)


@pytest.mark.parametrize("name", sorted(RUN_PAIRS))
def test_w18_run_pairs(name, tmp_path):
    src, expect = ROWS[name]
    rg, gexe = _build(src, name, "gcc", tmp_path)
    assert rg.returncode == 0, "gcc twin must compile %s: %s" % (name,
                                                                 rg.stderr[:400])
    gexit, gout = _run(gexe)
    assert gout.decode() == expect, "gcc witness stdout %r" % gout
    rb, bexe = _build(src, name, "blcc", tmp_path)
    assert rb.returncode == 0, "%s: blcc REFUSED (the W18 wall):\n%s" % (
        name, (rb.stdout + rb.stderr)[:500])
    bexit, bout = _run(bexe)
    assert (bexit, bout) == (gexit, gout), "%s: VALUE PARITY — blcc " \
        "(%s,%r) != gcc (%s,%r) (the W12/W13/W16 gcc-twin value-parity law; " \
        "the by-value copy is CONTENT-parity)" % (
            name, bexit, bout[:80], gexit, gout[:80])


def test_w18_t02_sparse_object_bytes(tmp_path):
    src, _ = ROWS["t02_sparse_desig_bytes"]
    rg, go = _build(src, "t02", "gcc", tmp_path, obj=True)
    assert rg.returncode == 0, rg.stderr[:400]
    rb, bo = _build(src, "t02", "blcc", tmp_path, obj=True)
    assert rb.returncode == 0, "blcc must complete max+1 (C 6.7.9 §22) " \
        "for sparse designated rows:\n" + (rb.stdout + rb.stderr)[:600]
    # The [3]="x" row: byte 24 of the table is 'x' (78), bytes 0..23 are
    # the ZeroFill gap, 25..31 the NUL pad of the 8-byte row. The bar:
    # the 64-hex-digit window STARTING AT the 24 zero bytes before 'x'
    # must be byte-identical between the twins (the §22 max+1 completion
    # + §1 row-10 ZeroFill expansion, at OBJECT bytes).
    def tbl(hexstr):
        i = hexstr.find("78")
        if i < 48:
            return None
        return hexstr[i - 48:i + 16]
    gt, bt = tbl(_data_hex(go)), tbl(_data_hex(bo))
    assert gt is not None and bt is not None, \
        "sparse table bytes not found — bar vacuous (gcc %r blcc %r)" % (
            gt, bt)
    assert gt.startswith("0" * 48) and gt[48:50] == "78" and \
        gt.endswith("0" * 14), "gcc window shape wrong — bar vacuous: %r" \
        % gt
    assert bt == gt, "sparse designated table BYTES differ (max+1 " \
        "completion + ZeroFill gap must mirror gcc): gcc %r blcc %r" % (
            gt, bt)


# ---------------------------------------------------------------------------
# HELD WALLS — honest-GREEN at base AND tip: shapes OUTSIDE the closed set
# keep their sentences VERBATIM (the brief's "sentence-pinned battery legs").
# ---------------------------------------------------------------------------
REFUSALS = {
    # h01 — fp UNION by value (SSE class): OUTSIDE the measured closed set
    # (kernel -mno-sse volume ZERO; the shipped `_struct_has_fp` walk
    # covers union MEMBERS) — the §5 sentence VERBATIM. gcc ACCEPTS the
    # shape (rc0 LOUD-DIV, named): blcc stays LOUD BY LAW.
    "h01_fp_union_byval_loud": ("""
union w18_fp { int i; double d; };
int take_fp(union w18_fp u) { return u.i; }
int main(void) { union w18_fp u; u.i = 1; return take_fp(u) - 1; }
""", "'struct' passed by value is 'struct assignment' (§5) — pass a "
      "pointer", False),
    # h03 — a union in a VARIADIC extra argument keeps the shipped §2.14
    # refusal VERBATIM at BOTH ends (the 8-byte-slot model): the closed
    # set is PROTOTYPED named parameters, never the variadic rail.
    "h03_union_variadic_loud": ("""
int w18_take(int a, ...);
union w18_u { long v; };
int main(void)
{
    union w18_u u;
    u.v = 1;
    return w18_take(0, u);
}
""", "struct/union variadic extra argument", False),
    # h04 — THE a08 HOLD, UNMOVED: a NON-designated QUALIFIED string row
    # table keeps the fold-LOUD (the accepted-layout posture the W15e wave
    # priced; the D3 arm fires ONLY WITH a top-level index designator).
    # h04 MOVED TO test_w18_h04_qualified_rows_fold_SHIPS_FLIPPED BELOW
    # — M6j SUPERSEDED-IN-PLACE (MC 12404.27 / card 13633): the a08
    # HOLD rode the SAME un-unwrapped Qualified row element; the M6j
    # fix is exactly this fold landing.

    # h05 — DESIGNATED STRUCT-ROW fold UNMOVED: this shape ALREADY folds
    # rc0 at BASE through the shipped post-norm len() mirror (MEASURED,
    # not assumed — the cpuhp_hp_states family); the D3 arm is gated to
    # sizeof-1 ROW elements and never reaches a struct inner. The leg
    # witnesses the non-regression at both ends.
    "h05_desig_struct_row_fold_unmoved": ("""
struct w18_step { int a; int b; };
enum { S0, S1 };
static struct w18_step w18_steps[] = {
    [S0] = { 1, 2 },
    [S1] = { 3, 4 },
};
_Static_assert(sizeof(w18_steps) / sizeof(w18_steps[0]) == 2, "s");
int main(void) { return w18_steps[0].a - 1; }
""", 0, None),
    # h06 — the FOURTH-COLON empty-labels refusal, UNMOVED (gcc rc1, the
    # MC 12506 era face; the D2 door opens the ')' terminators ONLY).
    "h06_fourth_colon_labels_loud": ("""
int main(void)
{
    asm goto("nop" : : : : );
    return 0;
}
""", "empty 'asm' labels section", True),
    # h07 — MIXED designated/positional rows stay LOUD: the completion arm
    # requires ALL items top-level designators (the §1 row-10 mix law is
    # the shipped normalizer's; the fold mirror never mirrors it).
    "h07_mixed_rows_fold_loud": ("""
const char w18_mix[][8] = { "ab", [2] = "cd" };
_Static_assert(sizeof(w18_mix) / sizeof(w18_mix[0]) == 3, "m");
int main(void) { return 0; }
""", "expression in static assertion is not constant", False),
    # h08 — the shipped STRUCT by-value law rides UNMOVED (a W-X witness):
    # the ≤16 int-only struct pair, compile+run parity. GREEN both ends.
    "h08_struct_byval_unmoved": ("""
struct w18_s { int a; int b; };
static int take(int t, struct w18_s s) { return s.a + s.b + t; }
int main(void) { struct w18_s s; s.a = 4; s.b = 5; return take(1, s) - 10; }
""", 0, None),
}


def test_w18_h04_qualified_rows_fold_SHIPS_FLIPPED(tmp_path):
    # FLIPPED at M6j (MC 12404.27 / card 13633), rename per the flip
    # law: the removed REFUSALS row's shape now ACCEPTS on both engines
    # and RUNS to the same exit — the qualified-row fold lands (the
    # e1000 gstrings family is the defconfig carrier).
    src = """
const char w18_q[][32] = { "ab", "cd" };
_Static_assert(sizeof(w18_q) / sizeof(w18_q[0]) == 2, "q");
int main(void) { return 0; }
"""
    rg, gexe = _build(src.strip(), "test_w18_h04_qualified_rows_fold_fl", "gcc", tmp_path)
    assert rg.returncode == 0, "gcc rc0 (old LOUD-DIV):\n" + rg.stderr[:400]
    gwit = _run(gexe)
    rb, bexe = _build(src.strip(), "test_w18_h04_qualified_rows_fold_fl", "blcc", tmp_path)
    assert rb.returncode == 0, "M6j law ships:\n" + (rb.stdout + rb.stderr)[:500]
    assert _run(bexe) == gwit





@pytest.mark.parametrize("name", sorted(REFUSALS))
def test_w18_held_walls(name, tmp_path):
    src, sentence, gcc_loud = REFUSALS[name]
    if gcc_loud is None and sentence == 0:     # green-witness class
        rg, gexe = _build(src, name, "gcc", tmp_path)
        assert rg.returncode == 0, rg.stderr[:300]
        gwit = _run(gexe)
        rb, bexe = _build(src, name, "blcc", tmp_path)
        assert rb.returncode == 0, "%s: UNMOVED accept posture:\n%s" % (
            name, (rb.stdout + rb.stderr)[:500])
        assert _run(bexe) == gwit, "%s: posture MOVED" % name
        return
    rg, _ = _build(src, name, "gcc", tmp_path)
    rb, _ = _build(src, name, "blcc", tmp_path, obj=True)
    assert rb.returncode != 0, "%s: blcc ACCEPTED a shape OUTSIDE the " \
        "closed set — the wall must STAND VERBATIM (gcc rc=%d)" % (
            name, rg.returncode)
    err = rb.stdout + rb.stderr
    assert sentence in err, "%s: refusal sentence drifted:\n%s" % (
        name, err[:600])


def test_w18_oh1_one_home_guards():
    # ONE-home law: the union exclusion is retired at EXACTLY the two
    # by-value homes; the §5 by-value refusal keeps EXACTLY two emission
    # homes; the D2 ')' terminators live ONLY in asmstmt's guards; the D3
    # designator-completion arm lives at the ONE fold home.
    # M4 W23f {CLEAN-5} {F-05} RETARGET BY NAME: blcc/expr_codegen.py moved
    # into the blcc/expr_codegen/ package byte-verbatim (harvest 706
    # MOVED=EMPTY, verdict .tmp/evidence/m4-w23f-verdict.md); the joined
    # package is the SAME scan domain — every count below is UNMOVED in
    # scope and value (precedent e2045aa + w23c/w23d/w23e joins).
    ec = "".join(open(os.path.join(REPO, "blcc", "expr_codegen", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                    "expr_codegen")))
                if f.endswith(".py"))
    # M4 W23d {CLEAN-3} {F-03} RETARGET BY NAME: blcc/codegen.py moved into
    # the blcc/codegen/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23d-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c m4w16 join).
    cg = "".join(open(os.path.join(REPO, "blcc", "codegen", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                        "codegen")))
                if f.endswith(".py"))
    # M4 W23h {CLEAN-7} {F-07} RETARGET BY NAME: blcc/asmstmt.py moved into
    # the blcc/asmstmt/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23h-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c/w23d/w23e/w23f joins).
    asm = "".join(open(os.path.join(REPO, "blcc", "asmstmt", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                    "asmstmt")))
                if f.endswith(".py"))
    # M4 W23e {CLEAN-4} {F-04} RETARGET BY NAME: blcc/parser.py moved into
    # the blcc/parser/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23e-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c/w23d joins).
    pr = "".join(open(os.path.join(REPO, "blcc", "parser", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                       "parser")))
                if f.endswith(".py"))
    assert "aty.is_union or" not in ec, "union exclusion still at the " \
        "CALL home — the W18 door is the union exclusion ITSELF"
    assert "pty.is_union or" not in cg, "union exclusion still at the " \
        "PARAM home"
    assert ec.count("'struct' passed by value is 'struct ") == 1
    assert cg.count("'struct' passed by value is 'struct ") == 1
    assert asm.count('at_punct(")")') >= 3, "the ')' terminators are the " \
        "asmstmt guards (the ONE home)"
    assert asm.count('"empty \'asm\' labels section') == 1, "the fourth-" \
        "colon refusal UNMOVED"
    assert pr.count("M4 W18 D3 DESIGNATED-ROW") == 1, "the D3 completion " \
        "arm lives at the ONE fold home"
    assert ec.count("W18 D1") == 1 and cg.count("W18 D1") == 1, "the D1 " \
        "law rows ride the two homes ONLY"


def test_w18_pin01_pinsite_compiles(tmp_path):
    # THE PIN CEREMONY (WALK-ALLCLEAR): the kernel/signal.c:1519:5 pin
    # shape (`union sigval addr` param, found 'addr' at base VERBATIM) is
    # RED at base and COMPILES+RUNS at tip. The W15e..W17b pin01 legs
    # pinned the REFUSAL; THIS wave retargets the site to acceptance
    # (COMMIT-2 retargets of the era pin01 legs, RED-first witnessed BY
    # NAME — the consumer sweep names every one).
    src = """
union w18_sigval { int sival_int; void *sival_ptr; };
int w18_kill_pid_usb_asyncio(int sig, int errno, union w18_sigval addr)
{
	return sig + addr.sival_int;
}
int main(void)
{
    union w18_sigval a;
    a.sival_int = 1;
    return w18_kill_pid_usb_asyncio(1, 0, a) - 2;
}
"""
    rb, bexe = _build(src, "pin01", "blcc", tmp_path)
    assert rb.returncode == 0, "THE PIN SITE must COMPILE at tip (the " \
        "WALK-ALLCLEAR ceremony):\n" + (rb.stdout + rb.stderr)[:600]
    assert _run(bexe)[0] == 0
