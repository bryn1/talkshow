"""M4-CLOSE W8 (card 12976 / MC 12404.2.189): the CIRCULAR-LAYOUT sizing
law (smp.h:40 class). Oracle-first matrix m01-m15 run against gcc 11.4
(this session, .tmp/m4-w8-build/oracle/oracle-run.txt):

  NAME rail (typedef-tail / spec-position layout attrs over a struct):
    gcc attaches them to the NEW NAME only (W2.5b's NAMED deviation,
    CLOSED here): __alignof__(NAME) = max(natural, N); sizeof(NAME) ==
    sizeof(struct) UNCHANGED (m12: sizeof(Q_t)==4 under aligned(16));
    the TAG keeps its natural layout (m01: post_alignof 8; m02/m09:
    holder via NAME offsets 32/64, via TAG offsets 8/40); NAME globals
    carry .align 32 (m14 measured).
    `packed` on the NAME is IGNORED by gcc (m15: warning + no layout) —
    the NAME rail carries `aligned` effects only.
    The argument is evaluated against the tag's NATURAL layout — one
    pass, no fixed point: `__aligned__(sizeof(struct self))` is the
    smp.h:40 shape gcc compiles rc0 (m01). Mutual NAME refs (m04) are
    rc0 for the same reason. Non-power-of-two args are gcc rc1
    "not a positive power of 2" (m07) — blcc LOUDS the twin.
  TAG rail (struct-definition tail, the registry): UNCHANGED by this
    wave — the size DOES round up (m13: sizeof 16 under aligned(16)),
    the self-`sizeof` stays the W-K LOUD (m03/m08: gcc rc1 incomplete,
    blcc §2.13 cycle guard).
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
    assert br.returncode == 0, "blcc must accept ({}):\n{}".format(tag, br.stderr)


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


CSD = """
typedef void (*smp_call_func_t)(void *);
struct llist_node { struct llist_node *next; };
struct __call_single_node { struct llist_node llist;
    union { unsigned int u_flags; unsigned int a_flags; };
    unsigned short src, dst; };
struct __call_single_data {
    union { struct __call_single_node node;
            struct { struct llist_node llist; unsigned int flags;
                     unsigned short src, dst; }; };
    smp_call_func_t func; void *info; };
typedef struct __call_single_data call_single_data_t
    __attribute__((__aligned__(sizeof(struct __call_single_data))));
"""


def test_w8_smp_h_shape_pair(tmp_path):
    # the smp.h:40 wall (7 block/blk-* units): the self-aligned typedef
    # must SIZE (tag natural 32/8; NAME 32/32) where gcc answers rc0.
    twin(tmp_path, "w8_csd", CSD +
         "int p1[sizeof(struct __call_single_data) == 32 ? 1 : -1];\n"
         "int p2[__alignof__(struct __call_single_data) == 8 ? 1 : -1];\n"
         "int p3[sizeof(call_single_data_t) == 32 ? 1 : -1];\n"
         "int p4[__alignof__(call_single_data_t) == 32 ? 1 : -1];\n")


def test_w8_holder_name_vs_tag(tmp_path):
    # m02/m09: the raise rides the NAME spelling; the TAG spelling stays
    # natural — the two spellings of the SAME C type lay out DIFFERENTLY
    # (measured, both engines must agree).
    twin(tmp_path, "w8_hold", CSD +
         "struct holder { char c; call_single_data_t v; };\n"
         "struct holder2 { char c; struct __call_single_data v; };\n"
         "int q1[__builtin_offsetof(struct holder, v) == 32 ? 1 : -1];\n"
         "int q2[sizeof(struct holder) == 64 ? 1 : -1];\n"
         "int q3[__builtin_offsetof(struct holder2, v) == 8 ? 1 : -1];\n"
         "int q4[sizeof(struct holder2) == 40 ? 1 : -1];\n")


def test_w8_name_size_unchanged(tmp_path):
    # m12: NAME aligned(16) over a size-4 tag: alignof 16, sizeof 4.
    twin(tmp_path, "w8_q16",
         "struct Q { int a; };\n"
         "typedef struct Q Q_t __attribute__((aligned(16)));\n"
         "int v1[sizeof(Q_t) == 4 ? 1 : -1];\n"
         "int v2[__alignof__(Q_t) == 16 ? 1 : -1];\n"
         "int v3[sizeof(struct Q) == 4 ? 1 : -1];\n"
         "int v4[__alignof__(struct Q) == 4 ? 1 : -1];\n")


def test_w8_name_bare_aligned(tmp_path):
    # m11/m06: bare NAME `aligned` = 16; sizeof UNCHANGED (1).
    twin(tmp_path, "w8_bare",
         "struct S { char a; };\n"
         "typedef struct S S_t __attribute__((aligned));\n"
         "int v1[__alignof__(S_t) == 16 ? 1 : -1];\n"
         "int v2[sizeof(S_t) == 1 ? 1 : -1];\n")


def test_w8_mutual_typedef_names_pair(tmp_path):
    # m04: mutual NAME refs are rc0 in gcc (arguments hit the natural
    # tag layouts, no fixed point). Base LOUDed them via the W-K guard.
    twin(tmp_path, "w8_mut",
         "struct A { char x; }; struct B { long y; };\n"
         "typedef struct A A_t __attribute__((aligned(sizeof(struct B))));\n"
         "typedef struct B B_t __attribute__((aligned(sizeof(struct A))));\n"
         "int v1[sizeof(A_t) == 1 ? 1 : -1];\n"
         "int v2[__alignof__(A_t) == 8 ? 1 : -1];\n"
         "int v3[sizeof(B_t) == 8 ? 1 : -1];\n"
         # m16 REPLACE law (measured): the NAME attr replaces the view's
         # align — aligned(1) LOWERS alignof(B_t) to 1 even over the
         # natural 8; sizeof(B_t) stays 8 (the size never moves).
         "int v4[__alignof__(B_t) == 1 ? 1 : -1];\n"
         "int v5[sizeof(struct B) == 8 && __alignof__(struct B) == 8 ? 1 : -1];\n")


def test_w8_def_tail_self_cycle_stays_loud(tmp_path):
    # m03/m08: the attribute on the TAG DEFINITION tail whose argument
    # sizes the same incomplete tag is a REAL cycle — gcc rc1 (incomplete
    # sizeof), blcc the W-K §2.13 guard. The law must NOT un-LOUD it.
    loud_pair(tmp_path, "w8_realcycle",
              "struct X { char a; int b; }\n"
              "  __attribute__((aligned(sizeof(struct X))));\n"
              "struct X g;\n",
              "circular layout dependency")


def test_w8_typedef_tail_nonpow2_loud(tmp_path):
    # m07: typedef-tail aligned(3) — gcc rc1 "not a positive power of 2".
    loud_pair(tmp_path, "w8_pow2",
              "struct S3 { char a[3]; };\n"
              "typedef struct S3 S3_t __attribute__((aligned(sizeof(struct S3))));\n"
              "S3_t g;\n",
              "power of 2")


def test_w8_def_tail_roundup_stays(tmp_path):
    # m13: the TAG-tail rail is UNTOUCHED by this wave — the size rounds
    # up, the NAME spelling follows the tag.
    twin(tmp_path, "w8_m13",
         "struct X { char a; int b; } __attribute__((aligned(16)));\n"
         "typedef struct X X_t;\n"
         "int s1[sizeof(struct X) == 16 ? 1 : -1];\n"
         "int a1[__alignof__(struct X) == 16 ? 1 : -1];\n"
         "int s2[sizeof(X_t) == 16 ? 1 : -1];\n"
         "struct H { char c; X_t v; };\n"
         "int h2[__builtin_offsetof(struct H, v) == 16 ? 1 : -1];\n")


def test_w8_name_global_align_emitted(tmp_path):
    # m14: a NAME-raised global carries .align 32 in gcc's asm — the
    # same face must ship from blcc's asm (the §6 .s side fact).
    s = tmp_path / "w8_asm.c"
    s.write_text(CSD + "call_single_data_t g;\nint main(void){ return (int)(sizeof(g.func) == 8); }\n")
    o = tmp_path / "w8_asm.o"
    br = blcc([str(s), "--emit-asm", "-o", str(o)])
    assert br.returncode == 0, br.stderr[:400]
    with open(str(o) + ".s") as fh:
        txt = fh.read()
    assert ".align 32" in txt, "NAME global must align 32:\n" + txt[:600]


def test_w8_replace_law_pair(tmp_path):
    # m16 (measured this session, the REPLACE face of the NAME rail):
    # def aligned(16) struct + NAME aligned(2) -> __alignof__(X2)==2
    # (the name attr REPLACES the view's align — it may even LOWER a
    # def raise) while sizeof(X2)==16 keeps the def roundup; placement
    # follows the name: {char;X2} off 2 size 18, {char;C2} off 2 size 4.
    twin(tmp_path, "w8_repl",
         "struct X { char a; int b; } __attribute__((aligned(16)));\n"
         "typedef struct X X2 __attribute__((aligned(2)));\n"
         "struct C { char a; };\n"
         "typedef struct C C2 __attribute__((aligned(2)));\n"
         "struct H1 { char c; X2 v; }; struct H2 { char c; C2 v; };\n"
         "int v1[__alignof__(X2) == 2 ? 1 : -1];\n"
         "int v2[sizeof(X2) == 16 ? 1 : -1];\n"
         "int v3[__builtin_offsetof(struct H1, v) == 2"
         " && sizeof(struct H1) == 18 ? 1 : -1];\n"
         "int v4[__builtin_offsetof(struct H2, v) == 2"
         " && sizeof(struct H2) == 4 ? 1 : -1];\n"
         "int v5[__alignof__(struct X) == 16 ? 1 : -1];\n")
