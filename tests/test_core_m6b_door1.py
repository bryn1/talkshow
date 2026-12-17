"""M6b DOOR-1 (card 13521 / MC 12404.16): the typedef-aligned header law —
`aligned(N)` on a typedef of a NON-struct type rides the NAME rail (align
REPLACED, size UNMOVED), exactly the M4 W8 struct-rail law extended to
scalar core types. Oracle-first matrix run against gcc 11.4 -std=gnu89 -Os
(this session, .tmp/m6b-build/probes/): the defconfig wall at
include/asm-generic/compat.h:26:41 (`typedef s64 __attribute__((aligned(4)))
compat_s64;` under CONFIG_COMPAT_FOR_U64_ALIGNMENT=y — 742 first-walls =
29% of the defconfig surface) plus the four remaining universe sites
(arch/x86/include/uapi/asm/siginfo.h:7 tail form,
include/uapi/rdma/ib_user_mad.h:166 spec form,
drivers/scsi/mpt3sas/mpi/mpi2_type.h:43 spaced form — ALL are aligned(4)
LOWERS of 8-byte scalars; corpus volume 0 measured at W2.5/W8).

  MEASURED gcc 11.4 law (this card's probes):
    d01/d02  aligned(4) over `long long`/`unsigned long long`: alignof 4
             (LOWERED from natural 8), sizeof 8 UNCHANGED; a holder
             member sits at offset 4 (struct align 4) — the compat ABI
             packing the oracle itself uses.
    d03..d05 the tail spelling (siginfo.h) and the spaced spec spelling
             pair identically; the underlying type's alignof NEVER moves
             (alignof(long long)==8); __builtin_types_compatible_p
             (compat_s64, long long) == 1 — the rail is NOT type identity.
    d06      the RAISE face (aligned(8) over `unsigned int`): sizeof 4,
             alignof 8, two consecutive members stride 8, holder align 8.
    d07      `td arr[2]` where align(8) > element size 4: gcc rc1
             "alignment of array elements is greater than element size"
             — blcc LOUDs the twin (the engine never lays out what the
             oracle refuses).
    d08      the LOWERED array is legal: cs64 a[2] sizeof 16 align 4;
             {char c; cs64 a[2];} off 4 size 20 align 4.
    d09      lowered union member: sizeof(union)==8, align 4.
    d10      bare NAME `aligned` on a scalar: alignof 16 (max
             fundamental), sizeof UNCHANGED — the W2.5/W8 m11 face.
    d11      `packed` on a scalar typedef: gcc WARNING + IGNORES
             (rc0, layout unchanged) — stored effectless, m15 posture.
    d12      DECL-HEAD position `typedef __attribute__((aligned(4)))
             long long x_t;` (the run parse_base_type skips into the
             SPEC sink) — gcc 11.4 APPLIES it to the name (this card
             measures; it REPLACES the W-J "ignored outright" claim,
             which held for `packed` only, am_10). Tree volume 0.
    d13      the same position over a STRUCT typedef also applies (b3;
             the shipped struct NAME rail already answered it at BASE —
             honest-GREEN-both-ends pin).
    d14      aligned(3): gcc rc1 "not a positive power of 2" — shipped
             judge, twin leg.
    d15      emission: gcc gives a LOWERED-name global `.align 4` — blcc's
             shipped 8-byte global CONVENTION floor stays (disclosed
             non-pair, same class as the banked int->4 gcc-size raise);
             a RAISED(16)-name global carries `.align 16` on BOTH sides
             (TYPE-rail arm, W21e law rides `_align`).
    d16      the door class itself is DEAD in the engine: the W2.5
             LOUD-DIV sentence greps ZERO from blcc/ (consumer sweep,
             W16/W17b formula-keyed law).
"""
import os
import subprocess
import sys

REPO = os.environ.get("BLCC_REPO") or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def blcc(args):
    e = dict(os.environ, PYTHONPATH=REPO, PYTHONDONTWRITEBYTECODE="1")
    return subprocess.run([sys.executable, "-m", "blcc"] + list(args),
                          capture_output=True, text=True, timeout=600,
                          cwd=REPO, env=e)


def gcc(args):
    return subprocess.run(["gcc", "-std=gnu89", "-Os"] + list(args),
                          capture_output=True, text=True, timeout=120)


def twin(tmp_path, tag, src):
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    gr = gcc(["-c", str(s), "-o", str(tmp_path / (tag + ".g.o"))])
    assert gr.returncode == 0, "oracle must accept ({}):\n{}".format(tag, gr.stderr)
    br = blcc(["-c", str(s), "-o", str(tmp_path / (tag + ".b.o"))])
    assert br.returncode == 0, "blcc must accept ({}):\n{}".format(tag, br.stderr[:400])


def loud_pair(tmp_path, tag, src, frag, gcc_must="reject"):
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    gr = gcc(["-c", str(s), "-o", str(tmp_path / (tag + ".g.o"))])
    if gcc_must == "reject":
        assert gr.returncode != 0, "oracle must reject ({}):\n{}".format(tag, gr.stderr)
    else:
        assert gr.returncode == 0, "oracle must accept ({}):\n{}".format(tag, gr.stderr)
    br = blcc(["-c", str(s), "-o", str(tmp_path / (tag + ".b.o"))])
    assert br.returncode == 2 and frag in br.stderr, \
        "blcc must LOUD naming '{}' ({}):\n{}".format(frag, tag, br.stderr[:400])


# --------------------------------------------------------------------------
# d01/d02: THE door itself — the compat.h:26/27 shape, verbatim law.

COMPAT = """
typedef long long compat_s64 __attribute__((aligned(4)));
typedef unsigned long long compat_u64 __attribute__((aligned(4)));
"""


def test_m6b_d01_compat_shape_twin(tmp_path):
    # the exact compat_s64 law (probes b/k): sizeof 8 UNCHANGED, the
    # NAME's align LOWERED 8->4, the underlying type's alignof stays.
    twin(tmp_path, "m6b_d01", COMPAT +
         "int v1[sizeof(compat_s64) == 8 ? 1 : -1];\n"
         "int v2[__alignof__(compat_s64) == 4 ? 1 : -1];\n"
         "int v3[sizeof(long long) == 8 && __alignof__(long long) == 8 ? 1 : -1];\n")


def test_m6b_d02_holder_layout_twin(tmp_path):
    # placement follows the rail: {char; compat_s64; compat_u64} packs at
    # 4 (measured: offsets 4/12, size 20, struct align 4) — the compat
    # ABI layout the defconfig kernel actually builds with.
    twin(tmp_path, "m6b_d02", COMPAT +
         "struct H { char c; compat_s64 x; compat_u64 y; };\n"
         "int v1[__builtin_offsetof(struct H, x) == 4"
         " && __builtin_offsetof(struct H, y) == 12"
         " && sizeof(struct H) == 20 && __alignof__(struct H) == 4 ? 1 : -1];\n")


def test_m6b_d03_siginfo_tail_form_twin(tmp_path):
    # arch/x86/include/uapi/asm/siginfo.h:7 — the declarator-TAIL spelling
    # (tsink): the same law, the other position.
    twin(tmp_path, "m6b_d03",
         "typedef long long __kernel_si_clock_t __attribute__((aligned(4)));\n"
         "struct S { char c; __kernel_si_clock_t t; };\n"
         "int v1[__alignof__(__kernel_si_clock_t) == 4"
         " && sizeof(__kernel_si_clock_t) == 8"
         " && __builtin_offsetof(struct S, t) == 4"
         " && sizeof(struct S) == 12 ? 1 : -1];\n")


def test_m6b_d04_spaced_forms_twin(tmp_path):
    # ib_user_mad.h:166 (`typedef unsigned long __attribute__((aligned(4)))
    # packed_ulong;`) + mpi2_type.h:43 (`__attribute__ ((aligned(4)))`,
    # spaced) + the natural-aligned no-op (aligned(4) on `unsigned int`).
    twin(tmp_path, "m6b_d04",
         "typedef unsigned long __attribute__((aligned(4))) packed_ulong;\n"
         "typedef unsigned long long U64 __attribute__ ((aligned(4)));\n"
         "typedef unsigned int u4 __attribute__((aligned(4)));\n"
         "int v1[__alignof__(packed_ulong) == 4 && sizeof(packed_ulong) == 8 ? 1 : -1];\n"
         "int v2[__alignof__(U64) == 4 && sizeof(U64) == 8 ? 1 : -1];\n"
         "int v3[__alignof__(u4) == 4 && sizeof(u4) == 4 ? 1 : -1];\n")


def test_m6b_d05_compatibility_unchanged_twin(tmp_path):
    # the rail is NOT type identity (measured):
    # __builtin_types_compatible_p(compat_s64, long long) == 1.
    twin(tmp_path, "m6b_d05", COMPAT +
         "int v1[__builtin_types_compatible_p(compat_s64, long long) == 1 ? 1 : -1];\n"
         "int v2[__builtin_types_compatible_p(compat_u64, long long) == 0 ? 1 : -1];\n")


def test_m6b_d06_raise_shape_twin(tmp_path):
    # the RAISE face of the same rail (volume 0 on this surface, the
    # honest law must hold both ways): sizeof 4, alignof 8, consecutive
    # members stride 8, holder align 8 (probes alprobe2/D).
    twin(tmp_path, "m6b_d06",
         "typedef unsigned int td __attribute__((aligned(8)));\n"
         "struct D { char c; td x; td y; };\n"
         "int v1[sizeof(td) == 4 && __alignof__(td) == 8 ? 1 : -1];\n"
         "int v2[__alignof__(unsigned int) == 4 ? 1 : -1];\n"
         "int v3[__builtin_offsetof(struct D, x) == 8"
         " && __builtin_offsetof(struct D, y) == 16"
         " && sizeof(struct D) == 24 && __alignof__(struct D) == 8 ? 1 : -1];\n")


def test_m6b_d07_array_gt_size_loud(tmp_path):
    # gcc rc1 "alignment of array elements is greater than element size"
    # — the engine never lays out what the oracle refuses.
    loud_pair(tmp_path, "m6b_d07",
              "typedef unsigned int td __attribute__((aligned(8)));\n"
              "td arr[2];\n",
              "alignment of array elements is greater than element size")


def test_m6b_d08_lowered_array_twin(tmp_path):
    # the compat shape as a MEMBER ARRAY is legal (align 4 < size 8):
    # sizeof 16, struct {char; cs64 a[2];} off 4 size 20 align 4 (probe o).
    twin(tmp_path, "m6b_d08", COMPAT +
         "struct A { char c; compat_s64 a[2]; };\n"
         "compat_s64 arr[2];\n"
         "int v1[sizeof(arr) == 16 && __alignof__(arr) == 4 ? 1 : -1];\n"
         "int v2[__builtin_offsetof(struct A, a) == 4 && sizeof(struct A) == 20"
         " && __alignof__(struct A) == 4 ? 1 : -1];\n")


def test_m6b_d09_lowered_union_twin(tmp_path):
    twin(tmp_path, "m6b_d09", COMPAT +
         "union U { char c; compat_s64 y; };\n"
         "int v1[sizeof(union U) == 8 && __alignof__(union U) == 4 ? 1 : -1];\n")


def test_m6b_d10_bare_aligned_twin(tmp_path):
    # bare NAME `aligned` on a scalar = max-fundamental 16 (W2.5 m11 law,
    # struct face; the scalar face measured this card), sizeof UNCHANGED.
    twin(tmp_path, "m6b_d10",
         "typedef int b_t __attribute__((aligned));\n"
         "int v1[__alignof__(b_t) == 16 && sizeof(b_t) == 4 ? 1 : -1];\n")


def test_m6b_d11_packed_typedef_ignored_twin(tmp_path):
    # `packed` on a scalar typedef: gcc WARNING + IGNORES (rc0, layout
    # unchanged, probe c) — the m15 NAME-rail posture: stored effectless.
    twin(tmp_path, "m6b_d11",
         "typedef unsigned int p_t __attribute__((packed));\n"
         "struct P { char c; p_t x; };\n"
         "int v1[__alignof__(p_t) == 4 && sizeof(p_t) == 4"
         " && __builtin_offsetof(struct P, x) == 4 && sizeof(struct P) == 8 ? 1 : -1];\n")


def test_m6b_d12_decl_head_scalar_rail_twin(tmp_path):
    # DECL-HEAD position APPLIES to a scalar typedef name in gcc 11.4
    # (probes b2: lowers to 4 AND raises to 8) — REPLACES the W-J
    # "ignored outright" claim, which held for `packed` (am_10) only.
    twin(tmp_path, "m6b_d12",
         "typedef __attribute__((aligned(4))) long long x_t;\n"
         "typedef __attribute__((aligned(8))) int y_t;\n"
         "int v1[__alignof__(x_t) == 4 && sizeof(x_t) == 8 ? 1 : -1];\n"
         "int v2[__alignof__(y_t) == 8 && sizeof(y_t) == 4 ? 1 : -1];\n")


def test_m6b_d13_decl_head_struct_rail_twin(tmp_path):
    # b3 measured: the same position applies over a struct typedef too —
    # the rail
    # rides the NAME (alignof 16), the tag view stays natural (4).
    twin(tmp_path, "m6b_d13",
         "struct S { int a; };\n"
         "typedef __attribute__((aligned(16))) struct S S_t;\n"
         "int v1[__alignof__(S_t) == 16 ? 1 : -1];\n"
         "int v2[__alignof__(struct S) == 4 && sizeof(S_t) == 4 ? 1 : -1];\n")


def test_m6b_d14_pow2_loud(tmp_path):
    # aligned(3): gcc rc1 — the shipped §1 row 9 judge answers the
    # scalar rail exactly as it answers the struct rail (m07).
    loud_pair(tmp_path, "m6b_d14",
              "typedef int x_t __attribute__((aligned(3)));\n"
              "x_t g;\n",
              "power of 2")


def test_m6b_d15_name_global_align_emitted(tmp_path):
    # EMISSION law: the RAISED-name global carries `.align 16` (gcc
    # measured: g3 .align 16; the TYPE-rail arm rides the `_align` rail).
    # The LOWERED-name global keeps blcc's shipped `.align 8` global
    # convention floor — NAMED non-pair vs the gcc `.align 4` face (same
    # banked class as the W21e note "gcc's own size/ISA raises stay
    # undisclosed divergences"; a MORE-aligned placement is link-legal,
    # the floor law is corpus-frozen since M4 W2.5).
    s = tmp_path / "m6b_d15.c"
    s.write_text(COMPAT +
                 "typedef unsigned int r16 __attribute__((aligned(16)));\n"
                 "compat_s64 g1; r16 g3;\n"
                 "int main(void){ return (int)(sizeof(g1) == 8); }\n")
    o = tmp_path / "m6b_d15.o"
    br = blcc([str(s), "--emit-asm", "-o", str(o)])
    assert br.returncode == 0, br.stderr[:400]
    with open(str(o) + ".s") as fh:
        txt = fh.read()
    assert ".align 16" in txt, "raised-name global must align 16:\n" + txt[:600]
    assert ".align 8" in txt, "lowered-name global keeps the 8 floor:\n" + txt[:600]


def test_m6b_d16_door_class_sentence_gone():
    # CONSUMER SWEEP (W16/W17b formula-keyed law): the W2.5 LOUD-DIV
    # sentence that WAS the door greps ZERO from blcc/ sources — the wall
    # class is DEAD, no silent-strip copy was added beside it either
    # (the layout-class skip still refuses sink-less positions).
    hits = []
    root = os.path.join(REPO, "blcc")
    for dirpath, _dirs, files in os.walk(root):
        if "__pycache__" in dirpath:
            continue
        for f in files:
            if not f.endswith(".py"):
                continue
            p = os.path.join(dirpath, f)
            with open(p, encoding="utf-8") as fh:
                if "is LOUD-DIV (gcc raises the NAME" in fh.read():
                    hits.append(p)
    assert not hits, "door class sentence must be grep-zero in blcc/: " + str(hits)
