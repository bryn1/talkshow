"""M6g DOOR-6 (card 13605 / MC 12404.24): the §4 GLOBAL-INITIALIZER
constant-expression CLOSURE — the fold arms the shipped closure engine
already promises, completed at their ONE homes in blcc/data.py.

THE WALL (defconfig re-census DOOR-6/TOP row, 46 files, exemplar
arch/x86/kernel/cpu/mce/core.o): blcc walled every member with the
census sentence VERBATIM —

  sema: global initializer must be an integer/char constant or
  address-of-global (§4), found '<sym>'

— over FOUR distinct missing completions of the shipped constant
initializer closure (m6f re-census doors.json; the spread MEASURED
46/46 by the rerun-block attribution):

  (36x) found 'conditional expression' — the DEFINE_DEBUGFS_ATTRIBUTE
        family: `.write = (__is_signed) ? debugfs_attr_write_signed :
        debugfs_attr_write` with a CONSTANT test. `_const` had no
        ast.Cond arm; gcc folds the selected arm (measured p1_cond:
        run=49, `.quad wr_plain` / `.quad wr_signed`).
  (6x)  found 'cast expression' (kbuild) / '- expression' (probe) —
        the ACPICA ACPI_RS_OFFSET/AML_OFFSET family (rsaddr/rsio/rsirq/
        rsmemory/rsserial/tbfadt): the DIFFERENCE of two sides that
        each already fold to INTEGER constants (NULL-anchored chain
        offsets via _fold_null_chain, or __compiler_offsetof folded at
        the parser §2.13). The W-AK aj-Binary arm closed lab+- only;
        int-int under + - was the gap. gcc folds (p2_offdiff run=34).
  (1x)  drivers/gpu/drm/i915/i915_pmu.c — found '& expression':
        `&((struct i915_str_attribute[]){…})[0].attr.attr` — a constant
        chain ROOTED AT a file-scope compound literal (§1 row 11: an
        unnamed STATIC object). `_fold_addr_member` walked chains only
        to Ident roots. gcc: `.quad __compound_literal.0` (p3, run=42).
  (1x)  drivers/tty/sysrq.c — found '& expression': sysrq.c:223
        `#define sysrq_showlocks_op (*(const struct sysrq_key_op *)NULL)`
        → `&*(T*)0`: the address-of-dereference IDENTITY — `&*p` IS p
        (gcc folds it at every posture; p4 run=0: a==0, b==0).
  (2x)  lib/fonts/font_8x8.o + font_8x16.o — found 'construct':
        `.data = fontdata_8x8.data` decays through a __packed struct's
        layout — ATTRIBUTED residual at m6g: the §4 sentence stood
        UNMOVED there (leg e13 pinned it VERBATIM, gcc rc0 measured,
        probes/p6_font). SUPERSEDED at M6h (MC 12404.25): the combo
        wave measured the TRUE home — the `_member_off_ty` FAM slot
        (an UNPACKED-FAM twin LOUDed the same sentence, an UNPACKED-
        SIZED twin compiled) — closed it, and leg e13 RETARGETED by
        name to the FOLDED posture (disclosed, m6h verdict).

THE FIX (one fold, four arms, NO parallel mechanism — every arm rides
the engine the neighboring shapes already answer with):
  * Cond arm: test through `_fold_ice` (the shipped ICE question, the
    ONE constant-expression home), ONLY the SELECTED arm folds through
    `_const` (evaluation law: the dead arm never speaks — a dead arm
    is never demanded constant); a NON-constant test keeps §4 LOUD
    (gcc's own p5 rc1 twin); the gnu `a ?: b` spelling answers TEST.
  * int-int fold INSIDE the shipped aj-Binary arm (after the same-
    symbol difference law; the address arms keep priority — a tuple
    never reaches it); the result rides the shipped Cast-wrap law.
  * `_fold_addr_member` CompoundLit ROOT: the label comes from the
    shipped `_anon_static` door (row-11 dedup law byte-ident), the
    offsets walk the shipped `_member_off_ty`/element-size law — the
    SAME walk, one more root (the W-AD/W21f root-arm posture).
  * `&*` identity arm in the Unary-& block: fold the inner operand
    through `_const` itself; an honest None (runtime base) keeps §4
    LOUD — never a silent 0 (m6e arithmetic-bug lesson).

Zero collateral BY CONSTRUCTION (the W-AK law): streams that already
fold never reach an arm — every arm fires only where every shipped
fold above answered None and the base answered the §4 LOUD.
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


def loud_pair(tmp_path, tag, src, gcc_must="reject"):
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    gr = gcc(["-c", str(s), "-o", str(tmp_path / (tag + ".g.o"))])
    if gcc_must == "reject":
        assert gr.returncode != 0, \
            "oracle must reject ({}):\n{}".format(tag, gr.stderr)
    else:
        assert gr.returncode == 0, \
            "oracle must accept ({}):\n{}".format(tag, gr.stderr)
    br = blcc(["-c", str(s), "-o", str(tmp_path / (tag + ".b.o"))])
    assert br.returncode == 2 and CENSUS_SENTENCE in br.stderr, \
        "blcc must LOUD with the census sentence ({}):\n{}".format(
            tag, br.stderr[:400])
    return br.stderr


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
    d = os.path.join(REPO, ".tmp", "itest_m6g")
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
    EACH OTHER and equal the measured `want` (m6d/m6e/m6f house idiom)."""
    asm = blcc_asm_text(src_text, tag)
    b_out, b_rc = blcc_run(asm, tag)
    g_out, g_rc = gcc_run(src_text, tag, opt=opt)
    assert b_out == g_out, "stdout diverge:\nblcc={!r}\ngcc={!r}".format(
        b_out, g_out)
    assert b_rc == g_rc == want, "exit blcc={} gcc={} want={}".format(
        b_rc, g_rc, want)


# ---- e01 THE door, MINIMAL (probe p1_cond): constant-test Cond of
# function addresses, BOTH postures, emission text vs gcc VERBATIM.
# RED at base with the census sentence (door6-red-at-base.txt).
E01 = """
enum { false, true };
struct fops { void *owner; int (*open)(void); int (*write)(void); };
int wr_plain(void) { return 4; }
int wr_signed(void) { return 9; }
const struct fops F = { 0, 0, false ? wr_signed : wr_plain };
const struct fops T = { 0, 0, true ? wr_signed : wr_plain };
"""


def test_m6g_e01_cond_pair(tmp_path):
    twin(tmp_path, "m6g_e01", E01 + "\nint main(void){return 0;}\n")


# e02 THE door at the RUNTIME seam: the SELECTED arm is what the stored
# pointer calls — pair-exit 49 (4*10+9, MEASURED gcc -Os, probes/p1_cond).
def test_m6g_e02_cond_run_pair():
    pair_exit(E01 + """
int main(void)
{
	return F.write() * 10 + T.write();
}
""", "m6g_e02", 49)


# e03 THE MEMBER arm: the selected side is a member address — the fold
# rides the shipped _fold_addr_member law; the text carries symbol+off
# exactly as gcc prints it (MEASURED twin at this card).
E03 = """
struct ghs { long a; long b; };
struct ghs gs = { 1, 2 };
struct holder { long *p; };
enum { false, true };
const struct holder H = { false ? &gs.a : &gs.b };
"""


def test_m6g_e03_member_arm_text():
    asm = blcc_asm_text(E03 + "\nint main(void){return 0;}\n", "m6g_e03")
    m = re.search(r"^H:\n(?:\s*\.\w+ \d+\n)*\s*\.quad\s+(\S+)", asm,
                  re.M)
    assert m and m.group(1) == "gs+8", \
        "selected member arm must emit .quad gs+8 (gcc text), got {!r}".\
        format(m and m.group(1))


# e04 int-posture ORDER pin: an int-valued Cond is answered by the
# SHIPPED _fold_ice BEFORE the new arm (m6f e14 int-first lesson) —
# bytes 5 and 9, gcc twin.
def test_m6g_e04_int_first(tmp_path):
    twin(tmp_path, "m6g_e04", """
int main(void){return 0;}
const char p = (1) ? 5 : 9;
const char q = (0) ? 5 : 9;
""")
    asm = blcc_asm_text("""
const char p = (1) ? 5 : 9;
const char q = (0) ? 5 : 9;
int main(void){return 0;}
""", "m6g_e04")
    assert re.search(r"p:\n\s*\.byte 5", asm), asm[asm.find("p:"):][:80]
    assert re.search(r"q:\n\s*\.byte 9", asm), asm[asm.find("q:"):][:80]


# e05 teeth: a NON-constant Cond test keeps the census sentence VERBATIM
# (gcc rc1 "initializer element is not constant" MEASURED, probes/p5).
def test_m6g_e05_runtime_test_loud(tmp_path):
    loud_pair(tmp_path, "m6g_e05", """
int wr_signed(void); int wr_plain(void);
extern int rt;
struct fops2 { int (*write)(void); };
const struct fops2 X = { rt ? wr_signed : wr_plain };
""")


# e06 THE offset-difference door (ACPICA rsaddr family, probe p2): the
# difference of two sides that each fold to INTEGER constants.
# pair-exit 34 (MEASURED gcc -Os: A=16 B=0 C=16 S=2).
E06 = """
struct hdr { char type; char length; char padding[14]; };
struct full { struct hdr header; union {
    struct { unsigned long g, mn, mx, tr, len; } address32; } u; };
const unsigned char A = (unsigned char)(
    (unsigned long)(&((struct full *)0)->u.address32.g) -
    (unsigned long)(&((struct full *)0)->header));
const unsigned char B = (unsigned char)(
    (unsigned long)((unsigned char *)0 + 0) -
    (unsigned long)((unsigned char *)0 + 0));
const unsigned long C =
    (unsigned long)&((struct full *)0)->u.address32.mx -
    (unsigned long)&((struct full *)0)->u.address32.g;
const char S[] = { (char)(3 - 1), 0 };
"""


def test_m6g_e06_offset_diff_run_pair():
    pair_exit(E06 + """
int main(void) { return (int)(A + B + C + S[0]) % 251; }
""", "m6g_e06", 34)


# e07 THE ACPICA table SHAPE VERBATIM (rsaddr.c:79): the u8 cast of the
# (acpi_size) difference of two AML-offset sides, in a brace-list item —
# twin ACCEPTS, the .byte carries the folded offset (16).
def test_m6g_e07_acpica_shape(tmp_path):
    src = """
struct rs_hdr { char type; char length; char padding[14]; };
struct rs_full { struct rs_hdr header; union {
    struct { unsigned long g; } address32; } u; };
struct rs_info_item { unsigned char move, off_src, off_dst, count; };
#define ACPI_RS_OFFSET(f) ((unsigned long)&((struct rs_full *)0)->f)
#define AML_OFFSET(f)     ((unsigned long)&((struct rs_full *)0)->f)
const struct rs_info_item IT = { 3,
    (unsigned char)((unsigned long)(AML_OFFSET(u.address32.g)
                                    - ACPI_RS_OFFSET(header))),
    0, 5 };
"""
    twin(tmp_path, "m6g_e07", src + "\nint main(void){return 0;}\n")
    asm = blcc_asm_text(src + "\nint main(void){return 0;}\n", "m6g_e07")
    seg = asm[asm.find("IT:"):]
    assert re.match(r"IT:\n\s*\.byte 3,16,0,5", seg), seg[:80]


# e08 THE compound-literal ROOT (probe p3, i915_pmu shape): a constant
# chain rooted at a file-scope compound literal is an address constant
# INTO the unnamed STATIC (§1 row 11) — pair-exit 42 (MEASURED).
def test_m6g_e08_clit_root_run_pair():
    pair_exit("""
struct inner { int v; };
struct outer { struct inner i; char *priv; };
struct holder { struct inner *p; long magic; };
const struct holder H = {
    &((struct outer[]){ { { 42 }, "cfg:0-20" } })[0].i, 7 };
int main(void)
{
    return H.p ? (int)(*H.p).v : 3;
}
""", "m6g_e08", 42)


# e09 ORDER pin: the DIRECT `&compound-literal` door (shipped §1 row 11)
# keeps its byte posture — the anon label is the SAME home (dedup by
# POSITION); GREEN at base, stands UNMOVED.
def test_m6g_e09_direct_clit_unmoved(tmp_path):
    twin(tmp_path, "m6g_e09", """
int main(void){return 0;}
int *p = (int[]){7, 8};
""")


# e10 THE &* IDENTITY (probe p4, sysrq.c:223 shape): `&*(T*)0` IS the
# null pointer and `&*(&obj)` IS &obj — pair-exit 0 (MEASURED: both
# identity laws hold against the stored word).
def test_m6g_e10_deref_identity_run_pair():
    pair_exit("""
struct key_op { char *msg; };
static const struct key_op real_op = { "real" };
const struct key_op *table[2] = {
    &*(const struct key_op *)0,
    &*(const struct key_op *)&real_op
};
int main(void)
{
    long a = (long)table[0];
    long b = (long)table[1] - (long)&real_op;
    return (a == 0 ? 0 : 3) + (b == 0 ? 0 : 5);
}
""", "m6g_e10", 0)


# e11 teeth: `&*` of a RUNTIME base folds None — the census sentence
# stands (gcc rc1 twin, never a silent 0).
def test_m6g_e11_runtime_deref_loud(tmp_path):
    loud_pair(tmp_path, "m6g_e11", """
struct k3 { long x; };
extern struct k3 *rp;
const struct k3 *tp = &*rp;
""")


# e12 THE debugfs CARRIER VERBATIM (include/linux/debugfs.h:48-59,
# DEFINE_DEBUGFS_ATTRIBUTE_XSIGNED, distilled): the two-level macro
# chain, BOTH __is_signed postures, in one TU — text pins the selected
# arm per posture; RED at base with the census sentence x2.
E12 = """
struct file; struct inode; struct file_operations;
struct simple_attr; struct dentry;
typedef long ssize_t;
enum { false, true };
struct file_operations {
    void *owner; int (*open)(struct inode *, struct file *);
    int (*release)(struct inode *, struct file *);
    ssize_t (*read)(struct file *, char __attribute__((unused)) *,
                    unsigned long, long *);
    ssize_t (*write)(struct file *, const char *, unsigned long, long *);
    long (*llseek)(struct file *, long, int);
};
int simple_attr_open_(void);
ssize_t debugfs_attr_read(void);
ssize_t debugfs_attr_write(void);
ssize_t debugfs_attr_write_signed(void);
long no_llseek(void);

#define DEFINE_DEBUGFS_ATTRIBUTE_XSIGNED(__fops, __get, __set, __fmt, __is_signed)	\\
static const struct file_operations __fops = {				\\
	.owner	 = ((void *)0),						\\
	.open	 = simple_attr_open_,					\\
	.release = simple_attr_open_,					\\
	.read	 = debugfs_attr_read,					\\
	.write	 = (__is_signed) ? debugfs_attr_write_signed : debugfs_attr_write,	\\
	.llseek  = no_llseek,						\\
}
#define DEFINE_DEBUGFS_ATTRIBUTE(__fops, __get, __set, __fmt)		\\
	DEFINE_DEBUGFS_ATTRIBUTE_XSIGNED(__fops, __get, __set, __fmt, false)
#define DEFINE_DEBUGFS_ATTRIBUTE_SIGNED(__fops, __get, __set, __fmt)	\\
	DEFINE_DEBUGFS_ATTRIBUTE_XSIGNED(__fops, __get, __set, __fmt, true)

DEFINE_DEBUGFS_ATTRIBUTE(fake_panic_fops, 0, 0, "%llu\\n");
DEFINE_DEBUGFS_ATTRIBUTE_SIGNED(signed_fops, 0, 0, "%lld\\n");

const struct file_operations *refs[] = { &fake_panic_fops,
                                         &signed_fops };
"""


def test_m6g_e12_debugfs_carrier():
    asm = blcc_asm_text(E12 + "\nint main(void){return 0;}\n", "m6g_e12")
    fp = asm[asm.find("fake_panic_fops:"):].split("signed_fops:")[0]
    sp = asm[asm.find("signed_fops:"):].split("refs:")[0]
    # write slot = 4th .quad of the object (the owner slot answers the
    # shipped all-zero .byte law, not a .quad):
    w_fp = re.findall(r"\.quad\s+(\S+)", fp)
    w_sp = re.findall(r"\.quad\s+(\S+)", sp)
    assert w_fp and w_fp[3] == "debugfs_attr_write", w_fp
    assert w_sp and w_sp[3] == "debugfs_attr_write_signed", w_sp


# e13 ATTRIBUTION pin: the font_8x8/16 shape — a FAM-decay rvalue
# through a __packed layout. M6g pinned this VERBATIM LOUD as the
# ATTRIBUTED residual ("the packed door, NOT this one"). M6h
# (MC 12404.25) CLOSED that door and MEASURED the true home: the
# `_member_off_ty` FAM slot (an UNPACKED-FAM twin LOUDed the same
# sentence; an UNPACKED-SIZED twin compiled — probes p_font_*).
# RETARGETED by name, intent KEPT (the attribution is still pinned,
# now to the FOLDED posture; the door that owned it shipped in the
# m6h combo wave): the gcc rc0 fact is UNCHANGED; blcc now folds —
# disclosed in the m6h verdict (witness-retarget row).
def test_m6g_e13_packed_fam_attributed(tmp_path):
    s = tmp_path / "m6g_e13.c"
    src = """
struct fdata { unsigned int extra[4]; const unsigned char data[]; } __attribute__((packed));
static struct fdata fdata = { {0,0,0,0}, { 1,2,3 } };
struct fdesc { int idx; const void *data; };
const struct fdesc fd = { 0, fdata.data };
int main(void) { return (int)*((char *)fd.data); }
"""
    s.write_text(src)
    gr = gcc(["-c", str(s), "-o", str(tmp_path / "m6g_e13.g.o")])
    assert gr.returncode == 0, \
        "oracle must accept (packed door is NOT this door):\n" + gr.stderr
    br = blcc(["-c", str(s), "-o", str(tmp_path / "m6g_e13.b.o")])
    assert br.returncode == 0, \
        "the FAM-decay arm (m6h combo) folds the attributed shape:\n" \
        + br.stderr[:400]
    assert CENSUS_SENTENCE not in br.stderr


# e14 int-first ORDER pin (the m6f e14 lesson): the int-int difference
# rides the shipped CAST-WRAP law — `(unsigned char)(3 - 4)` IS 255,
# never the raw -1 (gcc twin measured).
def test_m6g_e14_wrap_pin(tmp_path):
    src = """
const unsigned char w = (unsigned char)(3 - 4);
int main(void){return 0;}
"""
    twin(tmp_path, "m6g_e14", src)
    asm = blcc_asm_text(src, "m6g_e14")
    seg = asm[asm.find("w:"):]
    assert re.match(r"w:\n\s*\.byte 255", seg), seg[:80]
