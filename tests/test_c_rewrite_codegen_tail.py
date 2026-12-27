r"""M8 T6b (MC 13792 phase 2 / card 13857) — the C codegen-TAIL
differential: the label/jump face (M2-C1 prepass names, the §2.5 flat
scope, the M6h collision bump, goto), the M6o PRECISE fold law
(label-reference view), the W-O constant-switch dispatch (+ the fallback
compare chain on a folded control), runtime control for the ported
condition shapes, the statement-position CALL (GP ladder, the §2.14
push block WITH the pad-parity stack adjustment, staged arg temps into
the frame law), the Return-value door (the tail epilogue), and the
MULTI-PARSE isolation leg (the pd_g_out product fix) — era
`compile_tu(parse_text(src))` in-process vs the C engine (c/build/
test_main `cg` mode, DESIGN §3 CODEGEN-TEXT row, §4.4 blcc_compile_tu).

MECHANISM (the T5d/T6a session face): one script line per TU
(`C <id> <source>`); each face runs the FULL pipeline per source and
the asm text must match BYTE-EXACTLY, then the RC line and the §8
stderr bytes. All rows are function-only (data rides T6c); expression
positions are limited to the ported shapes (literals, local-slot
reads, staged calls) — the general expression emitter rides T7. The
ISO rows run in ONE process: a second parse must not carry the PREVIOUS
TU's file-scope decls (the pd_g_out reset — the T6a latent-bug product
fix; this face IS the multi-parse exerciser).
Full CENSUS + DEFERRED ranges (codegen_core.py line ranges → T6c/T7):
.tmp/T6b-evidence.md.
"""
import os
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)
TEST_MAIN = os.path.join(REPO, "c", "build", "test_main")
from blcc.codegen import compile_tu                          # noqa: E402
from blcc.lexer import DiagError                             # noqa: E402
from blcc.parser import parse_text                           # noqa: E402


def _build():
    # MAKE TRAP (kb-stored): c/Makefile has NO header-dep tracking —
    # a clean rebuild is the law.
    r = subprocess.run(["make", "-C", os.path.join(REPO, "c"), "clean"],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, "c/ clean FAILED:\n" + r.stdout + r.stderr
    r = subprocess.run(["make", "-C", os.path.join(REPO, "c"), "test_main"],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, "c/ build FAILED:\n" + r.stdout + r.stderr


def _run_c(script):
    inp = "\n".join(script) + "\n"
    r = subprocess.run([TEST_MAIN, "cg"], input=inp.encode(),
                       capture_output=True, timeout=120)
    return (r.stdout.decode("utf-8", "replace"),
            r.stderr.decode("utf-8", "replace"))


# The driven corpus. Function-only TUs; general expressions ride T7;
# data emission absent (T6c); asm-goto/computed-goto ride T7.
CASES = [
    # ---- the label/jump face (M2-C1 names, flat scope, goto) --------
    ("lbl-basic", "int f0(void){ goto e; e: return 0; }"),
    ("lbl-fwd", "void f1(void){ goto out; a1: goto a1; out: ; }"),
    ("lbl-nested-flat", "void f2(void){ { in: goto in; } goto in; }"),
    ("lbl-two-fns", "void g1(void){ q: goto q; } void g2(void){ q: goto "
                    "q; }"),
    # M6h collision law: `a_b`+`c` and `a`+`b_c` mint the SAME string —
    # the second minter bumps k PAST the collision (labelcoll probe)
    ("lbl-collide", "void a_b(void){ c: goto c; } void a(void){ b_c: "
                    "goto b_c; }"),
    # label-number law under the DEAD-STATIC compile order (T6a law on
    # real label bytes): a source-CALLED static compiles in DECLARATION
    # order (era _inl_discard door), labels ride compile order
    ("lbl-called-static", "static void s9(void){ lab: goto lab; } void "
                          "g3(void){ s9(); }"),
    ("lbl-called-chain", "static void cb(void); static void ca(void){ cb"
                         "(); } static void cb(void){ lp: goto lp; } int"
                         " g4(void){ ca(); return 0; }"),
    # never-referenced static: NEVER compiled, mints NO label numbers
    ("lbl-dead-drop", "static void dz(void){ zz: goto zz; } void g5(void)"
                      "{ goto y; y: ; }"),
    # ---- the M6o PRECISE fold (label-reference view) -----------------
    # a dead `goto out` dies with its arm, nothing dangles (W20b D3a)
    ("fold-drop-goto", "void k1(void){ if (0) { goto out; } out: ; }"),
    # an unreferenced label defined only in the DROPPED arm: the arm
    # dies, the fold proceeds (fn_refs count 0 = "every user dies")
    ("fold-drop-label", "void k2(void){ if (0) { ox: ; } }"),
    # the label lives OUTSIDE the drop (fn_refs 1 > inside 0): the fold
    # REFUSES and the shipped runtime test rides (portable const cond)
    ("rt-fold-refuse", "void r4(void){ if (0) { q1: ; } goto q1; }"),
    # ---- runtime control for the ported condition shapes -------------
    ("rt-if", "int r1(void){ int x; if (x) return 1; return 0; }"),
    ("rt-else", "int r2(void){ int x; if (x) return 1; else return 2; }"),
    ("rt-while", "void r5(void){ int c; while (c) { break; } }"),
    ("rt-while1", "void r6(void){ while (1) { break; } }"),
    ("rt-dowhile", "void r7(void){ int c; do { break; } while (c); }"),
    ("rt-for-cond", "void r8(void){ int c; for (; c; ) break; }"),
    ("rt-if-nest", "int r9(void){ int x, y; if (x) { if (y) return 1; } "
                   "return 0; }"),
    # ---- the statement-position CALL (GP ladder, push block) ---------
    ("call-void", "void x0(void); void c0(void){ x0(); }"),
    ("call-args6", "void x1(int,int,int,int,int,int); void c1(void){ x1("
                   "1,2,3,4,5,6); }"),
    # the §2.14 push block with the W-X PAD-PARITY stack adjustment:
    # 1 stacked word -> pad 8 (rsp 16-aligned AT the call), 3 -> pad 16
    ("call-stack7", "void x2(int,int,int,int,int,int,int); void c2(void)"
                    "{ x2(1,2,3,4,5,6,7); }"),
    ("call-stack9", "void x3(int,int,int,int,int,int,int,int,int); void "
                    "c3(void){ x3(1,2,3,4,5,6,7,8,9); }"),
    ("call-locals", "void x4(int,long); void c4(void){ int a; long b; x4"
                    "(a,b); }"),
    # the §2.2 per-arg conversion law: char widen, u32 intern, _Bool 0/1
    ("call-widen", "void x5(char,unsigned); void c5(void){ x5(300,"
                   "4294967298); }"),
    ("call-bool", "void x6(_Bool); void c6(void){ x6(7); }"),
    # nested call as an argument: the staged-temps / slot_base law
    ("call-nest", "int y0(void); void x7(int,int); void c7(void){ x7(y0()"
                  ",3); }"),
    ("call-ret-use", "int y1(void); int c8(void){ return y1(); }"),
    ("call-voidfn-value", "void y3(void); int d0(void){ y3(); return 0; }"),
    ("call-loop", "void y4(void); void e1(void){ for(;;){ y4(); break; } "
                  "}"),
    ("call-sig-scope", "int y9(int); int e2(void){ int y9(int); return "
                       "y9(0); }"),
    # the Return-value door (the tail epilogue): imm, local, convert
    ("ret-imm", "int v0(void){ return 7; }"),
    ("ret-neg", "long v1(void){ return -5; }"),
    ("ret-local", "int v2(void){ int x; return x; }"),
    ("ret-widen", "short v3(void){ long x; return x; }"),
    ("ret-sret8", "struct W1 { long a; }; struct W1 v4(void){ struct W1 "
                   "w; return w; }"),
    ("ret-sret16", "struct W2 { long a; long b; }; struct W2 v5(void){ "
                   "struct W2 w; return w; }"),
    # ---- the W-O constant-switch dispatch -----------------------------
    ("sw-match", "int s1(void){ switch(2){ case 1: return 1; case 2: "
                 "return 2; default: return 3; } return 0; }"),
    ("sw-nomatch", "int s2(void){ switch(9){ case 1: return 1; default: "
                   "return 2; } return 0; }"),
    ("sw-cascade", "int s3(void){ switch(1){ case 1: case 2: return 2; "
                   "default: return 3; } return 0; }"),
    ("sw-fallthrough", "void s4(void){ switch(1){ case 1: ; case 2: ; } "
                       "}"),
    ("sw-range", "int s5(void){ switch(3){ case 1 ... 4: return 1; "
                 "default: return 2; } return 0; }"),
    # marker under an If body: the named _SwitchFallback -> the shipped
    # compare chain (folded control still rides _imm, no expression face)
    ("sw-fallback-chain", "int s6(void){ switch(2){ case 2: if(1){ case "
                          "1: ; } return 5; } return 0; }"),
    ("sw-default-first", "int s7(void){ switch(1){ default: return 0; "
                         "case 1: return 1; } return 2; }"),
    # continue inside a switch inside a for: the outer_step law (the
    # switch's loop entry carries the OUTER step label)
    ("sw-in-loop", "void s8(void){ for(;;){ switch(1){ case 1: continue;"
                   " } break; } }"),
    ("sw-range-chain", "int s9b(void){ switch(1){ case 1 ... 4: if(1){ c"
                       "ase 7: ; } return 1; } return 0; }"),
    # ---- sections around the new faces ---------------------------------
    ("sec-call", 'void y5(void); __attribute__((section(".sx"))) void sx'
                 'f(void){ y5(); } void y5(void){ }'),
    ("sec-label", '__attribute__((section(".sy"))) void qy(void){ goto '
                  'z; z: ; }'),
    # a section-attributed static CALLED from a survivor: pre-compiled
    # (declaration order), revived by text proof, flag upgrade rides
    ("sec-revive", '__attribute__((section(".rz"))) static void rv(void)'
                   '{ lp: goto lp; } void rw(void){ rv(); }'),
    # a section-attributed static NOBODY references: never compiled —
    # its section is never mentioned, no flag upgrade
    ("sec-dead-nocompile", '__attribute__((section(".dz"))) static void '
                           'dr(void){ lp: goto lp; } void dw(void){ }'),
    # ---- MULTI-PARSE isolation (the pd_g_out product fix) ------------
    # Row ISO-A declares file-scope output; row ISO-B parses NEXT in the
    # SAME process: its AST (and asm) must carry NOTHING from ISO-A.
    ("iso-a", "int ia0(void){ return 1; } int ia1(void){ return 2; } int"
              " ia2(void){ return 3; } int ia3(void){ return 4; } int ia"
              "4(void){ return 5; } int ia5(void){ return 6; } int ia6(v"
              "oid){ return 7; } int ia7(void){ return 8; } int ia8(void"
              "){ return 9; } int ia9(void){ return 10; } int ia10(void)"
              "{ return 11; } int ia11(void){ return 12; } int ia12(void"
              "){ return 13; } int ia13(void){ return 14; } int ia14(voi"
              "d){ return 15; } int ia15(void){ return 16; }"),
    ("iso-b", "int ib(void){ return 42; }"),
    # ISO-C re-parses the ISO-A text: byte-identical to ISO-A proves
    # the reset restores the era per-parse posture (fresh output vector)
    ("iso-c", "int ia0(void){ return 1; } int ia1(void){ return 2; } int"
              " ia2(void){ return 3; } int ia3(void){ return 4; } int ia"
              "4(void){ return 5; } int ia5(void){ return 6; } int ia6(v"
              "oid){ return 7; } int ia7(void){ return 8; } int ia8(void"
              "){ return 9; } int ia9(void){ return 10; } int ia10(void)"
              "{ return 11; } int ia11(void){ return 12; } int ia12(void"
              "){ return 13; } int ia13(void){ return 14; } int ia14(voi"
              "d){ return 15; } int ia15(void){ return 16; }"),
    # ---- the §8 LOUD legs on this slice --------------------------------
    ("loud-lbl-dup", "void d1(void){ dd: ; dd: ; }"),
    ("loud-lbl-undef", "void d2(void){ goto nowhere; }"),
    # the §1-row-14 FP walls: the prologue parameter gate, then the
    # §2.14v4 CALL-argument wall (era _fp_guard, found = era _what)
    ("loud-call-fp", "void x9(int); void f9(double d){ x9(d); }"),
    ("loud-call-fp2", "void x8(int); void f8(void){ double d; x8(d); }"),
    ("loud-ret-fp", "int fq(void){ double d; return d; }"),
]


def _script():
    return ["C %s %s" % (cid, src) for cid, src in CASES]


def _era_face():
    out, err = [], []
    for cid, src in CASES:
        out.append("C %s\n" % cid)
        try:
            out.append(compile_tu(parse_text(src)))
            out.append("RC 0\n")
        except DiagError as e:
            out.append("RC 2\n")
            err.append("!! DiagError: %s\n" % e)
    return "".join(out), "".join(err)


def test_cg_differential_vs_python_oracle():
    """The byte-diff gate: C asm text == era asm text, byte for byte, on
    every driven tail case; §8 stderr bytes too. The ISO rows run in one
    process: ISO-B must not carry ISO-A's decls and ISO-C must byte-
    match ISO-A (the multi-parse isolation leg)."""
    _build()
    script = _script()
    c_out, c_err = _run_c(script)
    e_out, e_err = _era_face()
    assert c_out == e_out, (
        "asm bytes DIVERGE\n--- C stdout ---\n%s\n--- era ---\n%s"
        % (c_out, e_out))
    assert c_err == e_err, (
        "§8 bytes DIVERGE\n--- C stderr ---\n%s\n--- era ---\n%s"
        % (c_err, e_err))
    # the corpus must have DRIVEN (a vacuous green is RED): the four
    # LOUD legs are pinned below (lbl-dup, lbl-undef, call-fp, ret-fp)
    assert "RC 0\n" in c_out and c_out.count("RC 2\n") == 5
    # the isolation leg EXPLICITLY: ISO-B's block carries no ia* symbol
    blocks = dict()
    cur = None
    for line in c_out.splitlines(True):
        if line.startswith("C "):
            cur = line[2:].strip()
            blocks[cur] = ""
        elif cur:
            blocks[cur] += line
    assert "ia0" not in blocks["iso-b"], "ISO-B carried ISO-A decls"
    assert blocks["iso-c"] == blocks["iso-a"], "re-parse not byte-identical"


def test_c_files_hygiene_400_cap():
    hygien = ["c/include/blcc/codegen.h", "c/include/blcc/codegen_int.h",
              "c/src/codegen.c", "c/src/codegen_ty.c",
              "c/src/codegen_scan.c", "c/src/codegen_prologue.c",
              "c/src/codegen_tu.c", "c/src/codegen_stmt.c",
              "c/src/codegen_tail.c", "c/src/codegen_call.c",
              "c/src/codegen_case.c", "c/src/codegen_value.c",
              "c/src/codegen_fold.c", "c/src/codegen_w20c.c",
              "c/src/test_codegen.c"]
    for rel in hygien:
        path = os.path.join(REPO, rel)
        assert os.path.isfile(path), rel + " missing"
        lines = open(path, encoding="utf-8").read().splitlines()
        if len(lines) <= 400:
            continue
        head = "\n".join(lines[:5])
        assert "reason" in head, (
            "%s is %d lines with no header reason line (hygiene law)"
            % (rel, len(lines)))


def test_inprocess_harness_green():
    # c/build/test_main's exit code IS its verdict (T1 harness law);
    # the default face must stay green with the T6b wiring in.
    _build()
    r = subprocess.run([TEST_MAIN], capture_output=True, timeout=120)
    out = r.stdout.decode("utf-8", "replace")
    assert r.returncode == 0, "C harness FAILED:\n" + out
    assert "TEST_MAIN-OK\n" in out, "harness OK marker missing:\n" + out
