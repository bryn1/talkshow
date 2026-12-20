"""M6h DOOR-7 COMBO-TAIL (card 13626 / MC 12404.25): THREE named defconfig
doors killed by ONE combo wave — W15e precedent (seven units, one face set):

  LEVER-1 (DOOR-1, 41 files, exemplar drivers/ata/ahci.o):
    `parse: expected an identifier, found '['` — scsi_host.h:289
    `int (*bios_param)(struct scsi_device *, struct block_device *,
                       sector_t, int []);` — the ABSTRACT ARRAY PARAMETER
    (unnamed declarator with an array suffix; `int [N]` too). Every ata/
    scsi/usb-storage TU includes scsi_host.h: ONE wall, 41 files. gcc
    accepts (array parameter decays to T* — the SAME decay the NAMED
    shape already rides; the shipped `_declarator_walk` postfix arm only
    refused a NAMELESS declarator at param ctx when `[` followed).

  LEVER-2 (DOOR-2, 31 files, exemplar drivers/usb/core/buffer.o):
    `sema: '__attribute__((packed))' is a layout-class attribute and is
    not in the subset (§1 row 9), found 'packed'` — ch11.h:299
    `enum hub_led_mode { ... } __attribute__ ((packed));` — the ENUM
    TAG-TAIL position was never threaded a sink (structs and unions have
    had the acting layout rail since M42/M45; enums LOUDed). THE FIX
    measures the gcc 11.4 packed-enum law at own hands (probe p_enum):
      a=1 b=2 c=4 d=2 e=4 f=8 g=1 h=2 i(unpacked)=4 j=1; struct S=12 T=2
    — the SMALLEST int type whose range covers every enumerator
    (unsigned first; signed when any value is negative), carried as the
    parser-normalized BuiltinType the §1 row 2 family already knows.

  LEVER-3 (DOOR-3, 22 files, exemplar lib/mpi/ec.o):
    `sema: '__attribute__((mode))' changes type width ... found 'mode'`
    — mpi-internal.h:217-221 (QI/SI/DI typedefs; longlong.h carries the
    TI shape inside the mips block):
      typedef unsigned int UQItype __attribute__ ((mode(QI)));  -> 1
      typedef int          SItype  __attribute__ ((mode(SI)));  -> 4
      typedef unsigned int USItype __attribute__ ((mode(SI)));  -> 4
      typedef int          DItype  __attribute__ ((mode(DI)));  -> 8
      typedef unsigned int UDItype __attribute__ ((mode(DI)));  -> 8
    — the sign rides the BASE type, the WIDTH rides the mode. The fix
    captures `mode` on the declarator sink (the shipped §1 row 9 rail)
    and the TYPEDEF owner RETYPES the synonym to the parser-normalized
    int of that (sign, width) — a new mechanism beside the type table
    is never needed; EVERY other consumer (sizes/promotion/layout/§6)
    reads the same table. Positions the typedef owner cannot reach keep
    the VERBATIM LOUD (volume 0 outside typedefs, measured tree census:
    mpi + the arch/*/libgcc.h typedef families only).

  ATTRIBUTION (m6g e13 corrected, measured): the 2 font residuals
  (font_8x8/font_8x16 `.data = fontdata_8x8.data`) were attributed to
  the packed-layout door. MEASURED TWINS this card: an UNPACKED struct
  with a FLEXIBLE ARRAY member folds to the SAME §4 LOUD (p_font_fam_
  nopack rc2) while an unpacked SIZED member compiles rc0 (p_font_np) —
  the true home is `_member_off_ty`: the FAM slot's ("fam",) 5th element
  rode the BITFIELD guard ("bitfield: not addressable"). A flexible
  array member IS addressable bytes (gcc: `.quad fontdata_8x8+16`,
  measured p_font rc0) — ONE arm, the shipped decay caller already
  gates on ARRAY-typed rvalues, and the fonts (packed, FAM) fold with
  it. The bitfield-addressing LOUD is UNMOVED (leg e09, W15b posture).

WITNESS retarget (by name, intent kept, disclosed in the verdict):
  * tests/test_core_m6g_door6.py::test_m6g_e13_packed_fam_attributed —
    the ATTRIBUTION pin LOUDs on the font shape; that LOUD is exactly
    what this wave closes. Retargeted to the FOLDED posture (same name,
    same source, gcc rc0 kept; blcc now twin-accepts and RUNS).
  * tests/test_core_m4w25b.py::test_mode_attr_loud — pinned the typedef
    `mode(__word__)` LOUD-DIV twin (volume then: host-tier only). The
    defconfig re-census opened the kernel-tier volume (22 files). The
    pin RETARGETS to the VAR position (mode at an object declarator):
    still blcc LOUD, still gcc rc0 — the same LOUD-DIV intent at the
    position the typedef owner cannot reach.
"""
import os
import re
import subprocess
import sys

REPO = os.environ.get("BLCC_REPO") or os.path.dirname(
    os.path.dirname(os.path.abspath(__file__)))

CENSUS_SENTENCE = (
    "global initializer must be an integer/char constant "
    "or address-of-global (\u00a74), found ")


def blcc(args):
    e = dict(os.environ, PYTHONPATH=REPO, PYTHONDONTWRITEBYTECODE="1")
    return subprocess.run([sys.executable, "-m", "blcc"] + list(args),
                          capture_output=True, text=True, timeout=600,
                          cwd=REPO, env=e)


def gcc(args, opt="-Os"):
    return subprocess.run(["gcc", "-std=gnu89", opt, "-fno-pic", "-m64"]
                          + list(args),
                          capture_output=True, text=True, timeout=120)


def twin(tmp_path, tag, src):
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    gr = gcc(["-c", str(s), "-o", str(tmp_path / (tag + ".g.o"))])
    assert gr.returncode == 0, \
        "oracle must accept ({}):\n{}".format(tag, gr.stderr)
    br = blcc(["-c", str(s), "-o", str(tmp_path / (tag + ".b.o"))])
    assert br.returncode == 0, \
        "blcc must accept ({}):\n{}".format(tag, br.stderr[:400])


# ---- freestanding run-pair (the m1 "exit IS the answer" idiom) ----------

RUNTIME_S = """    .text
    .globl _start
_start:
    call main
    movl %eax, %edi
    jmp _sys_exit
    .globl _sys_write
_sys_write:
    movl $1, %eax
    syscall
    ret
    .globl _sys_exit
_sys_exit:
    movl $60, %eax
    syscall
    hlt
"""


def _fresh(tag):
    d = os.path.join(REPO, ".tmp", "itest_m6h")
    os.makedirs(d, exist_ok=True)
    return os.path.join(d, "{}.{}.out".format(tag, len(os.listdir(d))))


def _write(path, text):
    with open(path, "w") as fh:
        fh.write(text)
    return path


def blcc_asm_text(src_text, tag):
    src = _write(_fresh(tag) + ".c", src_text)
    out = _fresh(tag)
    e = dict(os.environ, PYTHONPATH=REPO, PYTHONDONTWRITEBYTECODE="1")
    r = subprocess.run([sys.executable, "-m", "blcc", src, "-o", out,
                        "--emit-asm"], cwd=REPO, capture_output=True,
                       text=True, timeout=600, env=e)
    assert r.returncode in (0, 3), \
        "blcc rc={}:\n{}".format(r.returncode, r.stderr[:600])
    return r.stdout


def _as_file(text, tag, ext=".S"):
    p = _fresh(tag) + ext
    _write(p, text)
    o = _fresh(tag) + ".o"
    r = subprocess.run(["as", "--64", p, "-o", o], capture_output=True,
                       text=True, timeout=60)
    assert r.returncode == 0, "as failed:\n" + r.stderr
    return o


def blcc_run(asm_text, tag):
    objs = [_as_file(asm_text, tag)]
    out = _fresh(tag)
    r = subprocess.run(["ld", "-static", "-e", "_start", "-o", out] + objs,
                       cwd=REPO, capture_output=True, text=True, timeout=60)
    assert r.returncode == 0, "ld failed (blcc side):\n" + r.stderr
    p = subprocess.run([out], capture_output=True, text=True, timeout=60)
    return p.stdout, p.returncode


def gcc_run(src_text, tag, opt="-Os"):
    src = _write(_fresh(tag) + ".c", src_text)
    rt = _as_file(RUNTIME_S, tag + "_rt")
    out = _fresh(tag)
    r = subprocess.run(["gcc", opt, "-w", "-static", "-nostdlib",
                        "-ffreestanding", "-e", "_start",
                        "-o", out, str(src), rt],
                       cwd=REPO, capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, "gcc link failed:\n" + r.stderr
    p = subprocess.run([out], capture_output=True, text=True, timeout=60)
    return p.stdout, p.returncode


def pair_exit(src_text, tag, want, opt="-Os"):
    """run-pair with exit-code law: both engines run, exit codes equal
    EACH OTHER and equal the measured `want` (m6d/m6e/m6f/m6g house)."""
    asm = blcc_asm_text(src_text, tag)
    b_out, b_rc = blcc_run(asm, tag)
    g_out, g_rc = gcc_run(src_text, tag, opt=opt)
    assert b_out == g_out, "stdout diverge:\nblcc={!r}\ngcc={!r}".format(
        b_out, g_out)
    assert b_rc == g_rc == want, "exit blcc={} gcc={} want={}".format(
        b_rc, g_rc, want)


# ============================== LEVER-1 ==================================

# e01 THE door, MINIMAL (scsi_host.h:289 carrier shape): abstract array
# parameters (`int []`, `int [4]`) inside a struct-member fn-ptr plus a
# file-scope prototype. RED at base: `parse: expected an identifier,
# found '['` (logs/doorcombo-red-at-base.txt).
E01 = """
struct dev_opts {
	int (*bios_param)(struct dev_opts *, int, int, int []);
	int (*legacy)(int [4], int [], void *);
};
static int bp(struct dev_opts *d, int a, int b, int p[]) { return a + b + p[1]; }
static int lg(int q[2], int r[], void *v) { return q[0] + q[1] + r[0] + r[1] + (v != 0); }
const struct dev_opts t = { bp, lg };
int main(void) {
	int p[2] = {1, 40}; int q[2] = {2, 3}; int r[2] = {4, 5};
	return t.bios_param(&t, 1, 1, p) + t.legacy(q, r, 0);
}
"""


def test_m6h_e01_abstract_array_param_pair(tmp_path):
    twin(tmp_path, "m6h_e01", E01)
    asm = blcc_asm_text(E01, "m6h_e01")
    # the slot table rides the shipped lab-label law UNMOVED
    assert re.search(r"t:\n\s*\.quad\s+bp\n\s*\.quad\s+lg", asm), asm[:400]


def test_m6h_e02_abstract_array_param_run_pair():
    pair_exit(E01, "m6h_e02", 56)     # 1+1+40 + 2+3+4+5+0, MEASURED


def test_m6h_e03_param_arm_dont_widen_member(tmp_path):
    # UNMOVED pins: the param arm must NOT open member/cast positions.
    s = tmp_path / "m6h_e03.c"
    s.write_text("struct s { int []; };\nint m;\n")
    gr = gcc(["-c", str(s), "-o", str(tmp_path / "m6h_e03.g.o")])
    assert gr.returncode != 0, "oracle must reject (gcc: named or " \
        "unnamed bit-field expected):\n" + gr.stderr
    br = blcc(["-c", str(s), "-o", str(tmp_path / "m6h_e03.b.o")])
    assert br.returncode == 2 and "expected an identifier" in br.stderr, \
        "member ctx keeps the expect_id wall:\n" + br.stderr[:400]


# ============================== LEVER-2 ==================================

# e04 THE packed-enum SIZES, measured at own hands (probes/p_enum.exe):
# a=1 b=2 c=4 d=2 e=4 f=8 g=1 h=2 i(unpacked)=4 j=1; struct S=12 T=2.
E04 = """
enum a { A0 = 0, A9 = 9 } __attribute__((packed));
enum b { B0 = 0, B300 = 300 } __attribute__((packed));
enum c { C0 = 0, C70000 = 70000 } __attribute__((packed));
enum d { Dm = -5, Dp = 300 } __attribute__((packed));
enum e { E0 = 0, Ebig = 0xFFFFFFFF } __attribute__((packed));
enum f { F0 = 0, Fbig = 0x1FFFFFFFF } __attribute__((packed));
enum g { Gm1 = -128, Gm2 = 127 } __attribute__((packed));
enum h { Hm1 = -129, Hp = 127 } __attribute__((packed));
enum i { I0, I1, I2 };
enum j { Jn = -3, Jz = -1 } __attribute__((packed));
int main(void) {
    return sizeof(enum a) + sizeof(enum b) + sizeof(enum c) +
           sizeof(enum d) + sizeof(enum e) + sizeof(enum f) +
           sizeof(enum g) + sizeof(enum h) + sizeof(enum i) +
           sizeof(enum j);
}
"""


def test_m6h_e04_packed_enum_sizes_run_pair():
    pair_exit(E04, "m6h_e04", 1 + 2 + 4 + 2 + 4 + 8 + 1 + 2 + 4 + 1)


# e05 LAYOUT read-back: packed enum as STRUCT MEMBER (S=12, T=2 measured)
# and the byte-level storage of a signed packed enum (enum d short:
# LE bytes fb ff after the char — read back through char *).
E05 = """
enum a { A0 = 0, A9 = 9 } __attribute__((packed));
enum d { Dm = -5, Dp = 300 } __attribute__((packed));
struct T { char c; enum a x; };
struct U { char c; enum d y; };
int main(void) {
    struct T t; struct U u;
    t.c = 1; t.x = A9;
    u.c = 2; u.y = Dm;
    char *p = (char *)&u;
    return sizeof(t) + sizeof(u) + p[2] + (int)p[3];
}
"""


def test_m6h_e05_packed_enum_layout_run_pair():
    # sizeof(t)=2 (c@0 x@1), sizeof(u)=4 (c@0 y@2 LE), p[2]=0xFB=-5,
    # p[3]=0xFF=-1 → 2+4-5-1=0 → +1 folded below; MEASURED gcc: 0.
    pair_exit(E05, "m6h_e05", 2 + 4 + (-5) + (-1))


# e06 enum-tail `aligned` is PAIR-CLEAN IGNORED both sides (measured gcc
# rc0, sizeof UNCHANGED 4; blcc captures on the enum sink and the layout
# law never raises an enum) — the drop is honest, never silent.
def test_m6h_e06_enum_tail_aligned_pair_clean(tmp_path):
    src = """
enum q { Q0, Q1 } __attribute__((aligned(16)));
int main(void) { return sizeof(enum q); }
"""
    twin(tmp_path, "m6h_e06", src)
    pair_exit(src, "m6h_e06", 4)


# e07 THE font CARRIER (lib/fonts/font_8x8.c:12+2582, VERBATIM shape):
# FAM decay through the __packed struct folds `.data` to font8+16
# (measured gcc p_font.s `.quad fontdata_8x8+16`); the global init is
# CONSTANT and the run reads the glyph bytes back THROUGH the slot.
E07 = """
struct fd { unsigned int extra[4]; const unsigned char data[]; }
    __attribute__((packed));
static const struct fd font8 = { { 0, 0, 2048, 0 },
                                 { 65, 66, 67 } };
struct font_desc { const unsigned char *data; int pref; };
const struct font_desc fv = { .data = font8.data, .pref = 7 };
int main(void) { return fv.data[0] + fv.data[2] + fv.pref; }
"""


def test_m6h_e07_font_carrier_run_pair():
    pair_exit(E07, "m6h_e07", 65 + 67 + 7)      # 139, MEASURED


# e08 UNPACKED-SIZED control (the attribution twin): a NAMED sized array
# member decays through the SAME fold today (already green at base — the
# control that proves e09's LOUD is FAM-shaped, not decay-shaped).
def test_m6h_e08_sized_member_control(tmp_path):
    twin(tmp_path, "m6h_e08", """
struct fd { unsigned int extra[4]; const unsigned char data[3]; };
static const struct fd font8 = { { 0, 0, 2048, 0 }, { 65, 66, 67 } };
struct font_desc { const unsigned char *data; int pref; };
const struct font_desc fv = { .data = font8.data, .pref = 7 };
int main(void) { return fv.data[0] + fv.data[2] + fv.pref; }
""")


# e09 UNMOVED pin (W15b posture): addressing a BITFIELD keeps the §4
# census sentence VERBATIM — the FAM arm rides the slot's ("fam",)
# marker and NEVER touches a bitfield descriptor.
def test_m6h_e09_bitfield_addr_loud(tmp_path):
    src = """
struct B { int a; int f: 3; int b; };
struct B g;
const int slots[] = { (int)&g.f };
int main(void) { return slots[0] != 0; }
"""
    s = tmp_path / "m6h_e09.c"
    s.write_text(src)
    gr = gcc(["-c", str(s), "-o", str(tmp_path / "m6h_e09.g.o")])
    assert gr.returncode != 0, "oracle must reject (address of " \
        "bit-field is a gcc error):\n" + gr.stderr
    br = blcc(["-c", str(s), "-o", str(tmp_path / "m6h_e09.b.o")])
    assert br.returncode == 2 and CENSUS_SENTENCE in br.stderr, \
        "bitfield addressing keeps the census sentence:\n" + br.stderr[:400]


# ============================== LEVER-3 ==================================

# e10 THE mpi-internal.h typedef set VERBATIM (lines 217-221): sizes
# 1/4/4/8/8 — sum 25, MEASURED (probes/p_mpi below is the same law).
E10 = """
typedef unsigned int UQItype __attribute__ ((mode(QI)));
typedef int SItype __attribute__ ((mode(SI)));
typedef unsigned int USItype __attribute__ ((mode(SI)));
typedef int DItype __attribute__ ((mode(DI)));
typedef unsigned int UDItype __attribute__ ((mode(DI)));
int main(void) {
    return sizeof(UQItype) + sizeof(SItype) + sizeof(USItype) +
           sizeof(DItype) + sizeof(UDItype);
}
"""


def test_m6h_e10_mode_typedef_sizes_run_pair():
    pair_exit(E10, "m6h_e10", 1 + 4 + 4 + 8 + 8)


# e11 THE WIDENING ACTS (the door's whole point): UQItype is UNSIGNED
# CHAR, not int — the wrap is 300 mod 256 = 44 (gcc-measured); SItype
# is int (sizeof 4, arithmetic unchanged); DItype on int is long (a 63
# bit shift survives — an int could not). Sign rides the base.
E11 = """
typedef unsigned int UQItype __attribute__ ((mode(QI)));
typedef int SItype __attribute__ ((mode(SI)));
typedef int DItype __attribute__ ((mode(DI)));
int main(void) {
    UQItype x = 200;
    x += 100;                     /* 300 mod 256 = 44 */
    if (x != 44) return 99;
    SItype s = sizeof(SItype);    /* 4 */
    DItype d = 1;
    d <<= 63;                     /* signed long: 1<<63 ok */
    d >>= 63;                     /* -> -1 */
    if (d != -1) return 98;
    return (int)x - 3;            /* 41 */
}
"""


def test_m6h_e11_mode_widening_run_pair():
    pair_exit(E11, "m6h_e11", 41)


# e12 mode(TI) on unsigned int → unsigned __int128 (longlong.h's
# generic umul_ppmm shape; blcc already carries the i128 family —
# the shipped plain shifts ride, the 128-bit COMPOUND assign stays a
# §5 wall, UNMOVED, so no `>>=` here).
def test_m6h_e12_mode_ti_run_pair():
    pair_exit("""
typedef unsigned int UTItype __attribute__ ((mode(TI)));
int main(void) {
    UTItype a = (UTItype)1 << 70;
    UTItype b = a >> 70;
    return (int)b;
}
""", "m6h_e12", 1)


# e13 LOUD-DIV pin at the position the typedef owner CANNOT reach: mode
# on an OBJECT declarator. Volume 0 in the kernel tier (measured tree
# census); gcc accepts (it widens), blcc keeps the VERBATIM §1 row 9
# wall — the retargeted intent of the m4w25b witness (same sentence,
# honest LOUD, never a silent strip).
def test_m6h_e13_mode_var_stays_loud(tmp_path):
    src = "int v __attribute__ ((mode(HI)));\nint m;\n"
    s = tmp_path / "m6h_e13.c"
    s.write_text(src)
    gr = gcc(["-c", str(s), "-o", str(tmp_path / "m6h_e13.g.o")])
    assert gr.returncode == 0, "oracle widens (rc0):\n" + gr.stderr
    br = blcc(["-c", str(s), "-o", str(tmp_path / "m6h_e13.b.o")])
    assert br.returncode == 2 and "changes type width" in br.stderr, \
        "object-position mode keeps the VERBATIM LOUD:\n" + br.stderr[:400]


# e14 ATTRIBUTION pin (the corrected home): the UNPACKED-FAM twin LOUDs
# the census sentence at BASE (p_font_fam_nopack, rc2, measured) and
# FOLDS at candidate — the home is `_member_off_ty`'s FAM arm, NOT the
# packed layout. This leg pins the candidate posture: BOTH postures
# (packed and unpacked FAM) fold, so the m6g "fonts → packed door"
# attribution is corrected to "fonts → FAM decay arm" by measurement.
def test_m6h_e14_fam_home_attribution(tmp_path):
    unpacked = """
struct fd { unsigned int extra[4]; const unsigned char data[]; };
static const struct fd font8 = { { 0, 0, 2048, 0 }, { 65, 66, 67 } };
struct font_desc { const unsigned char *data; int pref; };
const struct font_desc fv = { .data = font8.data, .pref = 7 };
int main(void) { return fv.data[0] + fv.data[2] + fv.pref; }
"""
    twin(tmp_path, "m6h_e14", unpacked)   # rc0 BOTH engines at candidate
    pair_exit(unpacked, "m6h_e14", 139)


# e15 the file-scope QUALIFIED-ELEMENT unsized char array (sysfs.c:419
# `static const char on_string[] = "on"` — the wall LEVER-2's usb/core
# door exposed): the init SIZES it, "qualifier or not" (C 6.7.3p5 +
# 6.7.9p32, gcc rc0 measured); completion widened IN LOCKSTEP at the
# two law homes (`_complete_unsized` mirror + `_sized_array_decl`).
# At base this LOUDed the extern-incomplete §4 wall (RED banked).
def test_m6h_e15_qualified_elem_char_array_pair():
    pair_exit("""
static const char on_string[] = "on";
static const char auto_string[] = "auto";
int main(void) {
    return (int)((sizeof on_string - 1) + 2 * (sizeof auto_string - 1));
}
""", "m6h_e15", 2 + 2 * 4)


# e15b the NEVER-completed extern-incomplete array keeps the VERBATIM
# sizeof wall UNMOVED (the W-V posture, the twin of e15's completion).
def test_m6h_e15b_extern_incomplete_stays_loud(tmp_path):
    src = "extern char inc[];\nint f(int l){return l == sizeof inc;}\n"
    s = tmp_path / "m6h_e15b.c"
    s.write_text(src)
    br = blcc(["-c", str(s), "-o", str(tmp_path / "m6h_e15b.b.o")])
    assert br.returncode == 2 and "extern incomplete array" in br.stderr, \
        "the never-completed extern keeps the shipped wall:\n" \
        + br.stderr[:400]


# e16 the C-label CONCATENATION collision (`sata_pmp_eh_recover_pmp`:
# `fail` vs `sata_pmp_eh_recover`:`pmp_fail` minted the SAME .L string —
# the GAS "already defined" wall libata-pmp.o met behind LEVER-1's
# door): the TU used-set bumps k PAST the collision, determinism kept
# (M2-C1), every non-colliding name mints VERBATIM the old string.
def test_m6h_e16_label_concat_collision_run_pair():
    pair_exit("""
int recover_pmp(int x) { if (x) goto fail; return 0; fail: return 1; }
int recover(int x) { if (x) goto pmp_fail; return 2; pmp_fail: return 3; }
int main(void) { return recover_pmp(1) * 10 + recover(1); }
""", "m6h_e16", 13)
