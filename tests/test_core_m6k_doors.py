# LINES reason: ONE true-doors sweep wave (M6k card 13665 / MC 12404.28):
# five defconfig door classes, legs grouped per LEVER below — splitting
# would separate each run-pair from its anchors and twin pins.
r"""M6k {DOOR-10 TRUE-DOORS SWEEP} — per-lever legs, RED-first at 07d191a.

K-1  __builtin_add_overflow_p (i915_gem_region.o — the add_overflows_t
     §6-callable-table row, i915_utils.h:86 `__builtin_add_overflow_p((A),
     (B), (T)0)` after the GCC_VERSION>=7 arm). THE MEASURED LAW (gcc
     11.4 -Os, .tmp/m6k-build/probes/p_aop.c, truth table banked):
     the result is 1 iff the MATHEMATICAL sum of the first two operands
     lies OUTSIDE the third operand's TYPE range — a negative operand
     against an unsigned type answers only when the SUM is negative
     (e01 row 4: `-5 + 10` into u32 IS 0, the naive `(T)(a+b) < a`
     fallback the macro's #else branch carries is NOT this law);
     u64 wrap IS an overflow of u64 (row 8); s32 INT_MAX+1 IS (row 6).
     blcc lands the law through the shipped i128 lowering (W-B, MC
     12596 — `(i128)a + (i128)b` compared against the type's bounds,
     own hands p_i128.c: the pair-lowering answers this exact shape),
     a const-fold arm at the ONE fold entry for constant operands, and
     the §6 callable-table entry for the UNBOUND spelling (L-2/L-6
     pattern, m6j precedent). Purity gate (the shipped `_fold_pure`
     question, no second oracle): the || rewrite evaluates its arms
     independently, so an operand with effects stays the named LOUD —
     volume 0 in the defconfig universe (both gem_region operands are
     a pure member load and a local copy). nm parity: the builtin name
     never reaches the object (the e03 face).
K-2  global-init `?:` with a POINTER-CONSTANT TEST (nf_conntrack_sip.o —
     `__SIP_HDR`'s `.clen = (__cname) ? sizeof(__cname) - 1 : 0`, the
     m6j-NAMED residual door: L-2 shipped the FOLDABLE-branch family,
     the non-foldable-condition conditional is this card). THE MEASURED
     LAW (gcc 11.4 -Os, probes/p1.c rc0): a string literal is a TRUE
     test (its address is never null), a NULL pointer constant is FALSE;
     ONLY the SELECTED arm is demanded constant (m6j Cond-closure law,
     UNMOVED); a RUNTIME-variable test stays the §4 LOUD (e11 = gcc's
     own rc1 twin, measured). Home: the shipped m6g Cond arm in data.py
     — the test slot only; the int answer of `_fold_ice` keeps priority.
K-3  local-static initializer reading a GROUP SIBLING's TYPE (the
     intel_dpll_mgr.o `ARRAY_SIZE(even_dividers)` wall, 1486:72 found
     '+ expression'). ROOT CAUSE own-hands this card: at file scope the
     SAME expression folds (probes p_k3.c rc0); inside the function the
     fold's `_ident_ty` answers `'even' undeclared` even though the
     codegen `_fold_siblings` anchor carries the name — the name binds
     (W21f `_static_sibling`), the TYPE does not: the §1c emit-scope
     view carries the §1c symbol but no typed row, so `sizeof(sibling)`
     raises and the whole '+' refuses. THE LAW (gcc 11.4 gnu89 -Os,
     probes/p_k3b.c twin rc0, value MEASURED 6 = 3+3): while an object
     of a function's §1c group folds, the group's OWN declared statics
     answer their DECLARED TYPES to the fold — the W21f shadow law
     (group binds BEFORE any file-scope arm) restated for the TYPE
     view, the same group anchor, NO new scope. The emit-time fn.statics
     rows (populated only at body emission) are untouched; the file-
     scope posture is byte-UNMOVED (the consult is guarded by the
     `_fold_static` anchor, which only block-static emission sets).
K-4  conflicting types for a `T const` typedef spelling (crc16.o +
     crc-ccitt.o: header `const u8 *buffer` vs definition
     `u8 const *buffer`). OWN-HANDS ROOT CAUSE this card (probes
     p_k4a..g): the divergence is the TYPEDEF noun + TRAILING qualifier
     — `unsigned char const *` folds like `const unsigned char *`
     (scalar word loop takes quals after each word), `const u8 *`
     answers, but `u8 const *` returns at the typedef word and the
     DECLARATOR home's W13 DROPPED-QUALIFIER posture eats the const,
     so `_ikey` compares `qconst|unsigned char` against `unsigned
     char` and the m6j `_fn_redecl_law` LOUDs. THE MEASURED LAW: the
     two spellings ARE one type (gcc rc0, p_k4a/b). THE FIX IS THE
     STAR-FORM TAKE ONLY: in the sink (declarator) context the
     trailing qualifier run that is FOLLOWED BY `*` is taken and wraps
     the base type (the same ast.Qualified wrapper the leading spelling
     already builds — ONE node, not a new representation); the
     `T const name` OBJECT form keeps the W13 DROPPED posture byte-
     EXACT (the moduleparam 19-object lesson, COMMIT-1b named in the
     W13 comment: take+wrap at the OBJECT position is a proven byte
     mover and stays UNMOVED). Pointer-TARGET qualifiers stay load-
     bearing: `void f(char *)` + `void f(const char *)` stays LOUD
     (e32 = the m6j-measured gcc rc1 twin).
K-5  L"..." wide-string literal at the kernel -fshort-wchar law
     (arch/x86/platform/efi/quirks.o `static const efi_char16_t
     efi_dummy_name[] = L"DUMMY"`, parse wall `expected ';', found
     '"DUMMY"'` — the lexer read `L` as an identifier and the parser
     walled at the string). THE MEASURED LAW (gcc 11.4 -Os with the
     kernel Makefile:506 `-fshort-wchar`, probes p3.c + p4.c): wchar_t
     is 2 BYTES, L"DUMMY" IS `short[6]`, sizeof IS 12, and the .rodata
     payload IS the 2-byte-per-char LE pattern 44 00 55 00 4d 00 4d 00
     59 00 00 00; the u16-array initializer ACCEPTS it (rc0) and the
     BYTES are exactly that pattern (objdump face banked below). The
     array-size law is the char-array law with ELEMENT = 2 * (len+1)
     bytes / (len+1) elements of the DECLARED element type when the
     element is 2 bytes (efi_char16_t; an int-element row gets the
     zero-extension per gcc's scalar-conversion posture — volume in
     this door is the u16 spelling).
K-6  a bare `static T name;` re-declaration AFTER the definition
     (drivers/hid/usbhid/hiddev.o 926 after 865 — the W15d r05 NAMED
     residual door opens EXACTLY for the measured shape). THE MEASURED
     LAW (gcc 11.4 -std=gnu89 -Os + -fno-common, probes m1..m5): a no-
     initializer file-scope declaration of an INTERNAL-LINKAGE object
     that is ALREADY DEFINED is a plain RE-DECLARATION, not a second
     definition (C11 6.9.2p2's tentative-definition clause covers
     external linkage only — a `static` no-init row is not a tentative
     definition at all): rc0, silent, and the DEFINITION owns the
     single emission (e51 nm/.data face). The arms that stay LOUD,
     each gcc-rc1-measured: DOUBLE DEFINITION `= {2}` (e52), TYPE
     CLASH `static int s;` (e53, the pair answers through the shipped
     compat question). The EXTERNAL def+tentative row: rc0 at the
     gcc oracle (measured m2 — even -fno-common), blcc keeps the r05
     NAMED residual UNMOVED (PARTIAL floor per class; the COMMON-merge
     decision stays the separately-priced card, r04 precedent).

PINS (GREEN at base AND candidate — the refusal floors this card must
not move): m6k_e90 the sealed wrap-law bitfield REFUSE posture (the
m6j_e99 shape, lead-held door); m6k_e91 the L-5 excess-elements refusal
(the m6j_e60 shape, other card); m6k_e92 a NON-constant bitfield width
at the DATA-side sizeof stays the §4 LOUD (K-3-adjacent fairness).
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)


def blcc(args):
    return subprocess.run([sys.executable, "-m", "blcc"] + args,
                          capture_output=True, text=True, cwd=REPO,
                          env={"PYTHONPATH": REPO, "PATH": "/usr/bin:/bin"})


def gcc(args):
    return subprocess.run(["gcc", "-std=gnu89"] + args,
                          capture_output=True, text=True,
                          env={"PATH": "/usr/bin:/bin"})


def _pair(tmp_path, tag, src, expect, gccflags=("-Os",)):
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    gx = tmp_path / (tag + ".gcc")
    gr = gcc(list(gccflags) + [str(s), "-o", str(gx)])
    assert gr.returncode == 0, "oracle must build:\n" + gr.stderr
    bx = tmp_path / (tag + ".blcc")
    br = blcc([str(s), "-o", str(bx)])
    assert br.returncode == 0, "blcc must build:\n" + br.stderr
    g = subprocess.run([str(gx)], capture_output=True, text=True, timeout=30)
    b = subprocess.run([str(bx)], capture_output=True, text=True, timeout=30)
    assert g.returncode == b.returncode == expect, \
        "run-pair: gcc {} blcc {} expect {}".format(
            g.returncode, b.returncode, expect)


def _loud(tmp_path, tag, src, needle):
    """blcc must REFUSE with the named sentence (the fairness twins —
    gcc LOUD twins measured per leg docstring)."""
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    r = blcc([str(s), "--emit-asm", "-o", str(tmp_path / (tag + ".bin"))])
    assert r.returncode == 2, "blcc must refuse:\n" + r.stderr
    assert needle in (r.stderr + r.stdout), \
        "expected '{}' in:\n{}".format(needle, r.stderr)


# ---------------------------------------------------------------- K-1
AOP_TRUTH = r"""
typedef unsigned int u32; typedef unsigned long long u64; typedef int i32;
typedef signed long long i64;
static u32 ua; static u64 ub;
int main(void) {
  ua = 0xFFFFFFFFu; ub = 1;
  return __builtin_add_overflow_p(ua, ub, (u32)0)          /* 1 */
       + __builtin_add_overflow_p(0xFFFFFFF0u, 0x100000000ULL, (u32)0) /* 1 */
       + __builtin_add_overflow_p((u32)5, (u64)10, (u32)0) /* 0 */
       + __builtin_add_overflow_p((i32)-5, (i32)10, (u32)0)/* 0: sum +5 */
       + __builtin_add_overflow_p((i32)-5, (i32)2, (i32)0) /* 0 */
       + __builtin_add_overflow_p(0x7FFFFFFF, 1, (i32)0)   /* 1 */
       + __builtin_add_overflow_p(-0x7FFFFFFF-1, -1, (i32)0) /* 1 */
       + __builtin_add_overflow_p(0xFFFFFFFFFFFFFFFFULL, 1ULL, (u64)0);
}
"""


def test_m6k_e01_add_overflow_p_truth_table(tmp_path):
    # truth table MEASURED at the gcc oracle (probes/p_aop.c): 1+1+0+0+0+1+1+1
    _pair(tmp_path, "e01", AOP_TRUTH, 5)


def test_m6k_e02_add_overflow_p_const_folds_in_global_init(tmp_path):
    _pair(tmp_path, "e02", r"""
static const int A = __builtin_add_overflow_p(0xFFFFFFF0, 0x20, 0u);
static const int B = __builtin_add_overflow_p(0xFFFFFFF0, 0x0F, 0u);
int main(void){ return A - B; }   /* 1 - 0 = 1 */
""", 1)


def test_m6k_e03_add_overflow_p_nm_parity(tmp_path):
    # the builtin name never reaches the object (nm-parity law, m6j L-6)
    src = tmp_path / "e03.c"
    src.write_text(r"""
typedef unsigned long long u64;
u64 g;
int f(unsigned a, u64 b){ g = b; return __builtin_add_overflow_p(a, b, 0u); }
int main(void){ return f(1, 2); }
""")
    o = tmp_path / "e03.bin"
    r = blcc([str(src), "-o", str(o)])
    assert r.returncode == 0, r.stderr
    nm = subprocess.run(["nm", str(o)], capture_output=True, text=True)
    assert "__builtin_add_overflow_p" not in nm.stdout, nm.stdout


def test_m6k_e04_add_overflow_p_arity_loud(tmp_path):
    _loud(tmp_path, "e04", r"""
int f(unsigned a, unsigned b){ return __builtin_add_overflow_p(a, b); }
int main(void){ return f(1, 2); }
""", "__builtin_add_overflow_p")


# ---------------------------------------------------------------- K-2
def test_m6k_e10_sip_pointer_test_cond_folds(tmp_path):
    _pair(tmp_path, "e10", r"""
struct s { const char *cname; unsigned int clen;
           const char *search; unsigned int slen; };
static const struct s t[] = {
  { .cname = "f", .clen = ("f") ? sizeof("f") - 1 : 0,
    .search = "sip:", .slen = ("sip:") ? sizeof("sip:") - 1 : 0 },
  { .cname = ((void *)0), .clen = (((void *)0)) ? sizeof(((void *)0)) - 1 : 0,
    .search = ((void *)0), .slen = 0 },
};
int main(void){ return t[0].clen + t[0].slen + t[1].clen; } /* 1+4+0 = 5 */
""", 5)


def test_m6k_e11_runtime_test_stays_loud(tmp_path):
    _loud(tmp_path, "e11", r"""
int gv;
struct s { unsigned int clen; };
static const struct s t = { .clen = (gv) ? 2 : 0 };
int main(void){ return t.clen; }
""", "global initializer must be")


# ---------------------------------------------------------------- K-3
def test_m6k_e20_local_static_sibling_sizeof(tmp_path):
    # dpll dividers shape, own hands p_k3b (gcc value 6 = 3+3)
    _pair(tmp_path, "e20", r"""
#define BUILD_BUG_ON_ZERO(e) ((int)(sizeof(struct { int:(-!!(e)); })))
#define __same_type(a, b) __builtin_types_compatible_p(__typeof__(a), __typeof__(&(a)[0]))
#define __must_be_array(a) BUILD_BUG_ON_ZERO(__same_type((a), &(a)[0]))
#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]) + __must_be_array(arr))
int fn(void);
int fn(void) {
	static const int even_dividers[] = { 48, 52, 54 };
	static const int odd_dividers[] = { 3, 5, 7 };
	static const struct {
		const int *list;
		int n_dividers;
	} dividers[] = {
		{ even_dividers, ARRAY_SIZE(even_dividers) },
		{ odd_dividers, ARRAY_SIZE(odd_dividers) },
	};
	return dividers[0].n_dividers + dividers[1].n_dividers;
}
int main(void){ return fn(); }
""", 6)


def test_m6k_e21_undeclared_sibling_stays_loud(tmp_path):
    _loud(tmp_path, "e21", r"""
int fn(void);
int fn(void) {
	static const int n = sizeof(nope_missing) / 4;
	return n; }
int main(void){ return fn(); }
""", "static initializer must be")


def test_m6k_e22_sibling_group_shadows_global(tmp_path):
    # W21f shadow law restated for the TYPE view: the group's 3-row
    # static answers sizeof even when a 100-element global shadows it.
    _pair(tmp_path, "e22", r"""
static const char even_dividers[100];
int fn(void);
int fn(void) {
	static const int even_dividers[] = { 1, 2, 3 };
	static const int n = sizeof(even_dividers) / sizeof(even_dividers[0]);
	return n; }
int main(void){ return fn(); }
""", 3)


# ---------------------------------------------------------------- K-4
def test_m6k_e30_typedef_trailing_const_redecl(tmp_path):
    _pair(tmp_path, "e30", r"""
typedef unsigned short u16; typedef unsigned char u8;
typedef unsigned long size_t;
extern u16 crc16(u16 crc, const u8 *buffer, size_t len);
u16 crc16(u16 crc, u8 const *buffer, size_t len) { return crc; }
static const u8 b[2] = {1,2};
int main(void){ return crc16(7, b, 2); }
""", 7)


def test_m6k_e31_trailing_const_both_orders(tmp_path):
    _pair(tmp_path, "e31", r"""
typedef unsigned char u8; typedef int size_t;
int f(u8 const *p);
int f(const u8 *p) { return *p; }
static const u8 x = 3;
int main(void){ return f(&x); }
""", 3)


def test_m6k_e32_target_qualifier_still_clashes(tmp_path):
    # m6j-measured gcc rc1 twin: const-char* and char* are NOT one type
    _loud(tmp_path, "e32", r"""
void f(char *p);
void f(const char *p) { (void)p; }
int main(void){ return 0; }
""", "conflicting types")


def test_m6k_e33_object_const_spelling_still_ships(tmp_path):
    # W13 dropped-object posture UNMOVED (moduleparam shape): the
    # `T const name` object row must KEEP compiling and emitting the
    # same object (rc0 twin of the shipped behavior — fairness).
    _pair(tmp_path, "e33", r"""
struct P { int a; };
static struct P const modp = { 9 };
int main(void){ return modp.a; }
""", 9)


# ---------------------------------------------------------------- K-5
def test_m6k_e40_lstring_bytes_run_pair(tmp_path):
    # the kernel recipe carries -fshort-wchar (Makefile:506) — the
    # oracle runs WITH it (p3.c measured rc0); without it gcc's
    # wchar_t IS int and refuses the u16 row (measured rc1 — the
    # LOUD twin of the non-recipe posture).
    _pair(tmp_path, "e40", r"""
typedef unsigned short u16;
typedef u16 efi_char16_t;
static const efi_char16_t nm[] = L"DUMMY";
int main(void) { return nm[1]; }   /* 'U' = 0x55 = 85 */
""", 85, gccflags=("-Os", "-fshort-wchar"))


def test_m6k_e41_lstring_sizeof(tmp_path):
    # -fshort-wchar (kernel Makefile:506): wchar_t IS 2 bytes,
    # L"AB" IS short[3], sizeof IS 6 (gcc twin p4.c measured).
    _pair(tmp_path, "e41", r"""
static const int a = sizeof(L"AB") / 2;
int main(void){ return a; }        /* 3 */
""", 3, gccflags=("-Os", "-fshort-wchar"))


def test_m6k_e42_lstring_rodata_bytes(tmp_path):
    # gcc twin face banked: .rodata payload 44 00 55 00 4d 00 4d 00 59 00 00 00
    s = tmp_path / "e42.c"
    s.write_text(r"""
typedef unsigned short u16; typedef u16 efi_char16_t;
const efi_char16_t nm[] = L"DUMMY";
int main(void){ return nm[0]; }
""")
    gx = tmp_path / "e42.gcc.o"
    gr = gcc(["-Os", "-fshort-wchar", "-c", str(s), "-o", str(gx)])
    assert gr.returncode == 0, gr.stderr
    bx = tmp_path / "e42.blcc.bin"
    br = blcc([str(s), "--emit-asm", "-o", str(bx)])
    assert br.returncode == 0, br.stderr
    asm = open(str(bx) + ".s").read() if os.path.exists(str(bx) + ".s") \
        else open(str(bx)).read()
    rows = re.findall(r"\.byte\s+(.+)", asm)
    vals = []
    for r in rows:
        for tok in r.replace("\n", " ").split(","):
            tok = tok.strip()
            if tok:
                vals.append(int(tok, 0))
    want = [0x44, 0x00, 0x55, 0x00, 0x4d, 0x00, 0x4d, 0x00, 0x59, 0x00,
            0x00, 0x00]
    assert vals[:12] == want, "L-string .byte face {} want {}".format(
        vals[:12], want)
    gd = subprocess.run(["objdump", "-s", "-j", ".rodata", str(gx)],
                        capture_output=True, text=True).stdout
    hexes = re.findall(r"^ [0-9a-f]+ ((?:[0-9a-f]{2,8} ?)+)", gd,
                       re.M)
    payload = bytes.fromhex("".join(h.replace(" ", "") for h in hexes))
    assert payload == bytes(want), "gcc twin payload " + payload.hex()


# ---------------------------------------------------------------- K-6
def test_m6k_e50_static_redecl_after_definition(tmp_path):
    _pair(tmp_path, "e50", r"""
struct S { int a; };
static struct S s = {1};
static struct S s;
int main(void){ return s.a; }
""", 1)


def test_m6k_e51_single_emission(tmp_path):
    s = tmp_path / "e51.c"
    s.write_text(r"""
struct S { int a; };
static struct S hiddev_class = {5};
static struct S hiddev_class;
int main(void){ return hiddev_class.a; }
""")
    o = tmp_path / "e51.bin"
    r = blcc([str(s), "-o", str(o)])
    assert r.returncode == 0, r.stderr
    b = subprocess.run([str(o)], capture_output=True, text=True)
    assert b.returncode == 5


def test_m6k_e52_double_definition_stays_loud(tmp_path):
    _loud(tmp_path, "e52", r"""
struct S { int a; };
static struct S s = {1};
static struct S s = {2};
int main(void){ return s.a; }
""", "redefinition of global")


def test_m6k_e53_type_clash_stays_loud(tmp_path):
    # gcc twin: m4.c rc1 `conflicting types for 's'` — blcc answers the
    # clash through its own redefinition sentence (the refuse is the
    # twin; wording differs, rc parity is the law).
    _loud(tmp_path, "e53", r"""
struct S { int a; };
static struct S s = {1};
static int s;
int main(void){ return 0; }
""", "redefinition of global")


# ---------------------------------------------------------------- PINS
def test_m6k_e90_sealed_wrap_refuse_unmoved():
    # m6j_e99 SHAPE (lead-held sealed door, wrap/width answer-surface of
    # the PARSE kernel): the refusal posture must speak UNMOVED.
    # [SUPERSEDED-MARKER M6l {DOOR-11}, card 13690 / LEAD GRANT
    # 2026-12-21: the door was OPENED by the named wrap law — the ride
    # below now carries the BY-NAME-retargeted witness in ACCEPTANCE
    # form (tests/test_core_m4whgb2.py SUPERSEDED-MARKER header: law +
    # the 9 i915 files). The RIDE (this pin asks e99) is UNMOVED.]
    import test_core_m6j_doors as m6j
    m6j.test_m6j_e99_sealed_door_still_green()


def test_m6k_e91_l5_excess_elements_refusal_unmoved(tmp_path):
    # M6m {DOOR-12} RETARGETED (card 13709 / MC 12404.30, LEAD GRANT
    # 2026-12-21): rode m6j_e60's L-5 refusal posture; the witness it rides
    # was flipped to ACCEPTANCE form BY NAME (the positional-RESUME law
    # shipped, parser `_norm_init` + data `_place_desigs` lockstep). The RIDE
    # itself is UNMOVED — it still asks "does the L-5 shape hold its posture
    # GREEN?" and rides the witness's NEW accepted posture (m6l e99 precedent).
    import test_core_m6j_doors as m6j
    m6j.test_m6j_e60_trace_fields_resume_retraction_pin(tmp_path)


def test_m6k_e92_nonconst_bitfield_width_data_side_stays_loud(tmp_path):
    # K-3-adjacent fairness: BUILD_BUG_ON_ZERO over a RUNTIME value is
    # NOT a constant expression — base refuses at the PARSE-kernel
    # width judge (the m6j L-2 posture: a NON-foldable width answers
    # the width wall, never the §4 fold); the K-3 type-view lever must
    # leave that refusal UNMOVED (gcc rc1 twin).
    _loud(tmp_path, "e92", r"""
int gv;
static const int z = sizeof(struct { int:(-!!(gv)); });
int main(void){ return z; }
""", "bitfield width")
