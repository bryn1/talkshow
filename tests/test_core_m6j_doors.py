# LINES reason: ONE mid-tail sweep wave (M6j card 13633 / MC 12404.27):
# seven defconfig door classes >=2 files, legs grouped per LEVER below —
# splitting would separate each run-pair from its anchors and twin pins.
r"""M6j {DOOR-9 MID-TAIL SWEEP} — per-lever legs, RED-first at d749272.

L-1  variadic callee with >6 NAMED params (§6 call ABI). THE MEASURED LAW
     (gcc 11.4, probes .tmp/m6j-build/probes/p_v6a.c, own hands): gcc rc0;
     va_start(ap, LAST-NAMED): the GP save area holds only the SIX register
     spills, gp_offset starts at 48 (the named params consumed every GP
     register), and the overflow area starts at 16+8*(named-6)(%rbp) — the
     incoming stack area right AFTER the named stack params. The W-L
     LOUD-DIV twin (test_core_m4wl1.py::test_wl1_variadic_named_gt6_stays_
     loud) FLIPS to the run-pair its own comment named (rename _SHIPS_
     FLIPPED; W-L/W-M law: rename, never delete).
L-2  __builtin_clz/__builtin_clzll/__builtin_ctz/__builtin_ctzll/
     __builtin_ffs CONST-fold in the ICE engine (types._fold_const, the
     home the DATA door rides): the airtime/minstrel `.shift = _MAX(0,
     16 - __builtin_clz(DURATION))` global-init family (3 defconfig files)
     rides it. Width law MEASURED: clz counts in the 32-bit (clz) / 64-bit
     (clzll) pattern of the operand; gcc answers 0 for a negative constant
     (0xFF..F pattern, p_clzneg); a ZERO pattern does NOT fold (refuse
     through the shipped §4 sentence; gcc rc0 accepts the -O0 spelling —
     NAMED LOUD-DIV, volume 0 in the universe). The WRAP/WIDTH answer-
     surface of the PARSE kernel stays refused (sealed M4WHGB2 door, m6i
     LEVER-1 precedent) — leg m6j_e99 pins it UNMOVED. [SUPERSEDED M6l
     {DOOR-11}, card 13690 / LEAD GRANT 2026-12-21: the wrap law SHIPPED
     in blcc/parse_fold.py; e99 now rides the BY-NAME-retargeted witness
     in ACCEPTANCE form — header in tests/test_core_m4whgb2.py.]
L-3  'alias' attribute on an OBJECT declarator (2 defconfig files; the
     shipped sentence's "object volume in the kernel universe is 0,
     measured" claim is FALSE at the defconfig face — disclosed row). THE
     MEASURED LAW (gcc 11.4, probes p_alias1..7): the extern form
     `extern T n DECL __attribute__((alias("tgt")));` rc0; the alias symbol
     is GLOBAL (D/R — letters from ITS OWN declaration), the target keeps
     its own letter (d/r); the asm is `.globl n` + `.set n,tgt` with NO
     .type/.size row for the alias (measured gcc -S); an undefined target
     is rc1 ("aliased to undefined symbol"); a non-extern object alias is
     rc1 ("defined both normally and as 'alias'"); a later plain extern
     re-declaration merges rc0; a TYPE mismatch is IGNORED rc0 (measured —
     blcc answers the same posture, never a judge gcc does not have). ONE
     mechanism: the SHIPPED function-alias ledger and its `.set` emitter,
     extended to object declarators.
L-4  builtin name bound as a VARIABLE (`unsigned int strlen;` in a
     function, `static unsigned int strlen = 3;` at file scope — 2 defconfig
     files). MEASURED: gcc rc0 BOTH scopes (p_strl1/2). The W3 law stands
     for the NON-FN NON-VAR spellings (typedef/enum stay the named stricter
     LOUD arm, volume 0); a use-site of a shadowed name rides the SHIPPED
     called-object law (twin leg m6j_e32).
L-6  __builtin_strcmp callable (2 defconfig files). MEASURED gcc law
     (p_strcmp/p_strcmp2): with runtime args it is a plain CALL to the
     `strcmp` SYMBOL (nm: U strcmp — the builtin NAME never reaches the
     object); blcc lands the same nm face through the §6 callable table +
     the codegen name rewrite. Value-equal posture for constant operands
     (gcc -Os folds, blcc calls — the spill-form precedent).
L-5  RETRACTED (PARTIAL floor, card 13633): the trace_event_fields
     positional-RESUME-at-descent class (init/main.o, kernel/trace/
     trace_export.o — 2 files). The shape: a designator list that has
     DESCENDED through the anonymous union/struct emits a POSITIONAL
     item which gcc RESUMES at the descent point (the struct's next
     member, is_signed), while blcc judges it at the TOP object — the
     shipped §4 "excess elements in struct initializer" wall answers.
     The law is 3-walker surgery (parse _norm_init + the data door's
     struct walker + the codegen local-init walker) with a silent
     member-MISPLACEMENT class behind a wrong landing — the harvest
     byte-identity law's exact danger. Named residual + re-priced in
     the verdict; the refusal-pin leg m6j_e60 proves the wall still
     speaks UNMOVED (GREEN base AND candidate). [SUPERSEDED M6m {DOOR-12
     LAST WALL}, card 13709 / MC 12404.30 / LEAD GRANT 2026-12-21: the
     positional-RESUME law SHIPPED — parser `parser_core._norm_init` struct
     branch + the data `_place_desigs` mirror, ONE designator law across
     both homes (the m4wae1 two-home agreement), the resume re-spelled as a
     designator and riding the SAME descent + merge (no second walk). The 2
     named files init/main.o + kernel/trace/trace_export.o now BUILD;
     m6j_e60 retargeted BY NAME to ACCEPTANCE form, INTENT preserved (the
     witness still asks: does the L-5 shape hold its posture GREEN — it now
     rides ACCEPTED). Per-struct member placement proven vs gcc twins, ZERO
     misplacements (.tmp/m6m-build/logs/misplace-gate.txt).]
L-7  char rows[][N] = { "str", ... } first-dimension law (2 defconfig
     files, the e1000/e1000e gstrings). ROOT CAUSE: `const char rows[][32]`
     carries Qualified(char) ROW ELEMENTS (blcc's storage convention, the
     M6h law text); the whole-element judges `_whole_elem` (types) and
     `_complete_unsized.whole` (parser mirror) do NOT unwrap the Qualified,
     so the row-per-string list falls into the brace-elided flat-cap arm:
     rows = ceil(stringbytes/32) — measured 1 for a 5x3-byte probe and 4
     for e1000's 5x25 (the census face, byte-for-byte). FIX = ONE law both
     homes: unwrap Qualified at the row-element type test. The flat-cap arm
     for NON-whole items (int a[][2]={1,2,3,4}) stays UNMOVED (fairness).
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


def _pair(tmp_path, tag, src, expect):
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    gx = tmp_path / (tag + ".gcc")
    gr = gcc(["-O0", str(s), "-o", str(gx)])
    assert gr.returncode == 0, "oracle must build:\n" + gr.stderr
    bx = tmp_path / (tag + ".blcc")
    br = blcc([str(s), "-o", str(bx)])
    assert br.returncode == 0, "blcc must build:\n" + br.stderr
    g = subprocess.run([str(gx)], capture_output=True, text=True, timeout=30)
    b = subprocess.run([str(bx)], capture_output=True, text=True, timeout=30)
    assert g.returncode == b.returncode == expect, \
        "run-pair: gcc {} blcc {} expect {}".format(
            g.returncode, b.returncode, expect)


def _asm(tmp_path, tag, src):
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    o = tmp_path / (tag + ".bin")
    r = blcc([str(s), "--emit-asm", "-o", str(o)])
    assert r.returncode == 0, "blcc must emit:\n" + r.stderr
    return (tmp_path / (str(o) + ".s")).read_text()


def _obj(tmp_path, tag, src):
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    o = tmp_path / (tag + ".b.o")
    r = blcc(["-c", str(s), "-o", str(o)])
    assert r.returncode == 0, "blcc must build:\n" + r.stderr
    return str(o)


def _nm(p):
    return subprocess.run(["nm", "-n", p], capture_output=True, text=True,
                          env={"PATH": "/usr/bin:/bin"}).stdout


def _loud(tag):
    return re.compile(r": (sema|parse|codegen|asm|pp): .*" + tag)


# ---------------------------------------------------------------- L-1 ----
V7 = ("typedef __builtin_va_list va_list;\n"
      "long v7(long a, long b, long c, long d, long e, long f, long g, ...) {\n"
      "    va_list ap; long x, y;\n"
      "    __builtin_va_start(ap, g);\n"
      "    x = __builtin_va_arg(ap, long);\n"
      "    y = __builtin_va_arg(ap, long);\n"
      "    __builtin_va_end(ap);\n"
      "    return a + b + c + d + e + f + g + x + y;\n"
      "}\n"
      "int main(void) { return (int)v7(1,2,3,4,5,6,7,40,50); }\n")


def test_m6j_e01_variadic_named7_run_pair(tmp_path):
    # gcc measures 118 (1+..+7+40+50); the shipped wall LOUDs — RED at base.
    _pair(tmp_path, "m6j_e01", V7, 118)


def test_m6j_e02_variadic_named9_two_extras_run_pair(tmp_path):
    src = ("typedef __builtin_va_list va_list;\n"
           "long v9(long a, long b, long c, long d, long e, long f, long g,\n"
           "        long h, long i, ...) {\n"
           "    va_list ap; long x;\n"
           "    __builtin_va_start(ap, i);\n"
           "    x = __builtin_va_arg(ap, long);\n"
           "    __builtin_va_end(ap);\n"
           "    return g + h + i + x;\n"
           "}\n"
           "int main(void) { return (int)v9(1,1,1,1,1,1,2,3,4,100); }\n")
    _pair(tmp_path, "m6j_e02", src, 109)


def test_m6j_e03_va_start_named_gt6_anchors(tmp_path):
    # gp_offset = 48 (every GP named), overflow = 16+8*(7-6) = 24(%rbp).
    asm = _asm(tmp_path, "m6j_e03", V7)
    assert re.search(r"movl \$48, \d+\(%rax\)", asm), asm[:2000]
    assert re.search(r"leaq 24\(%rbp\), %rcx", asm), asm[:2000]


def test_m6j_e04_fixed_gt6_fairness(tmp_path):
    # W-L shipped the fixed-arity >6 stack law: green at base AND candidate.
    src = ("long f(long a, long b, long c, long d, long e, long f2, long g,"
           " long h) { return a+b+c+d+e+f2+g+h; }\n"
           "int main(void) { return (int)f(1,2,3,4,5,6,7,8); }\n")
    _pair(tmp_path, "m6j_e04", src, 36)


# ---------------------------------------------------------------- L-2 ----
CLZ = ("#define _MAX(a, b) (((a)>(b))?(a):(b))\n"
       "static const int shifts[5] = {\n"
       "    _MAX(0, 16 - __builtin_clz(300)),\n"
       "    _MAX(0, 16 - __builtin_clz(1)),\n"
       "    _MAX(0, 16 - __builtin_clz(0x10000)),\n"
       "    _MAX(0, 16 - __builtin_clz(2)),\n"
       "    _MAX(0, 16 - __builtin_clz(0x8000)),\n"
       "};\n"
       "int main(void) { int s = 0, i; for (i = 0; i < 5; i++) s += shifts[i];"
       " return s; }\n")


def test_m6j_e10_clz_shift_family_run_pair(tmp_path):
    # airtime.c GROUP_SHIFT family verbatim law; gcc measures 1.
    _pair(tmp_path, "m6j_e10", CLZ, 1)


def test_m6j_e11_designated_struct_shift_run_pair(tmp_path):
    src = ("#define _MAX(a, b) (((a)>(b))?(a):(b))\n"
           "struct g { int shift; unsigned int dur[2]; };\n"
           "static const struct g gs[2] = {\n"
           "  { .dur = {300, 2}, .shift = _MAX(0, 16 - __builtin_clz(300)) },\n"
           "  { .dur = {2, 300}, .shift = _MAX(0, 16 - __builtin_clz(2)) },\n"
           "};\n"
           "int main(void) { return gs[0].shift + gs[1].shift + gs[0].dur[1]; }\n")
    _pair(tmp_path, "m6j_e11", src, 2)


def test_m6j_e12_clzll_ctz_ffs_const_init(tmp_path):
    src = ("long long a = __builtin_clzll(1ULL << 63);\n"
           "int b = __builtin_ctz(8);\n"
           "int c = __builtin_ctzll(1ULL << 40);\n"
           "int d = __builtin_ffs(12);\n"
           "int main(void) { return (int)(a + b + c + d); }\n")
    _pair(tmp_path, "m6j_e12", src, 46)   # 0 + 3 + 40 + 3 (gcc-measured)


def test_m6j_e12b_ffs_runtime_sequence(tmp_path):
    # non-constant ffs rides the bsf+1 arm; ffs(0) IS 0 (gcc-defined).
    _pair(tmp_path, "m6j_e12b",
          "int main(void) { volatile int x = 12; volatile int z = 0;"
          " return __builtin_ffs(x) + __builtin_ffs(z); }\n", 3)


def test_m6j_e13_clz0_refuses_named(tmp_path):
    # ZERO pattern: blcc refuses (the §4 sentence); gcc 11.4 -O0/-Os accept
    # (p_clz0/p_clzc measured rc0) — NAMED LOUD-DIV, volume 0 in the universe.
    s = tmp_path / "m6j_e13.c"
    s.write_text("static const int a[] = { (__builtin_clz(0) ? 1 : 2), 5 };\n")
    b = blcc(["-c", str(s), "-o", str(tmp_path / "m6j_e13.o")])
    assert b.returncode != 0 and _loud("global initializer").search(b.stderr), \
        b.stderr


def test_m6j_e14_bswap_fairness(tmp_path):
    # the shipped bswap-const init arm rides UNMOVED.
    src = ("unsigned int w = __builtin_bswap32(0x0800);\n"
           "int main(void) { return (int)((w >> 16) & 255); }\n")
    _pair(tmp_path, "m6j_e14", src, 8)


# ---------------------------------------------------------------- L-3 ----
AL1 = ("static const char aes_sbox[4] = {9,8,7,6};\n"
       "extern const char crypto_aes_sbox[4] __attribute__((alias(\"aes_sbox\")));\n"
       "int get(void) { return crypto_aes_sbox[0]; }\n"
       "int main(void) { return get(); }\n")


def test_m6j_e20_alias_object_run_pair(tmp_path):
    _pair(tmp_path, "m6j_e20", AL1, 9)


def test_m6j_e21_alias_object_nm_letters(tmp_path):
    # measured gcc nm face: target local `r`, alias GLOBAL `R` (letters
    # follow EACH symbol's own declaration).
    src = AL1.replace("int main(void) { return get(); }\n", "")
    b = _obj(tmp_path, "m6j_e21", src)
    g = gcc(["-c", str(tmp_path / "m6j_e21.c"),
             "-o", str(tmp_path / "m6j_e21.g.o")])
    assert g.returncode == 0, g.stderr
    nb = _nm(b)
    ng = _nm(str(tmp_path / "m6j_e21.g.o"))
    for txt, tag in ((nb, "blcc"), (ng, "gcc")):
        assert re.search(r"^\S+ r aes_sbox$", txt, re.M), tag + "\n" + txt
        assert re.search(r"^\S+ R crypto_aes_sbox$", txt, re.M), tag + "\n" + txt


def test_m6j_e22_alias_data_section_pair(tmp_path):
    src = ("static char buf[4] = {1,2,3,4};\n"
           "extern char b2[4] __attribute__((alias(\"buf\")));\n"
           "int get(void) { return b2[2]; }\n")
    b = _obj(tmp_path, "m6j_e22", src)
    od = subprocess.run(["objdump", "-t", b], capture_output=True, text=True,
                        env={"PATH": "/usr/bin:/bin"}).stdout
    a = re.search(r"g +O \.data\s+\S+ b2", od)
    t = re.search(r"l +O \.data\s+\S+ buf", od)
    assert a and t, od


def test_m6j_e23_alias_undefined_target_loud(tmp_path):
    # gcc rc1 "aliased to undefined symbol" — blcc LOUD names it too.
    s = tmp_path / "m6j_e23.c"
    s.write_text("extern char x[4] __attribute__((alias(\"nothere\")));\n")
    g = gcc(["-c", str(s), "-o", str(tmp_path / "m6j_e23.g.o")])
    assert g.returncode != 0 and "undefined symbol" in g.stderr, g.stderr
    b = blcc(["-c", str(s), "-o", str(tmp_path / "m6j_e23.o")])
    assert b.returncode != 0 and "nothere" in b.stderr, b.stderr


def test_m6j_e24_alias_typeof_table(tmp_path):
    src = ("struct id { int a; };\n"
           "static const struct id ids[] __attribute__((aligned(8))) "
           "= {{1},{2}};\n"
           "extern typeof(ids) __mod_x_ids_device_table "
           "__attribute__((unused, alias(\"ids\"))) "
           "__attribute__((aligned(1)));\n"
           "const struct id *get(void) { return &__mod_x_ids_device_table[1]; }\n")
    b = _obj(tmp_path, "m6j_e24", src)
    nb = _nm(b)
    assert re.search(r" R .*__mod_x_ids_device_table", nb), nb


def test_m6j_e25_alias_nonextern_loud_twin(tmp_path):
    s = tmp_path / "m6j_e25.c"
    s.write_text("static char buf[4] = {1,2,3,4};\n"
                 "char b3[4] __attribute__((alias(\"buf\")));\n")
    g = gcc(["-c", str(s), "-o", str(tmp_path / "m6j_e25.g.o")])
    assert g.returncode != 0, g.stderr
    b = blcc(["-c", str(s), "-o", str(tmp_path / "m6j_e25.o")])
    assert b.returncode != 0 and _loud("definition and").search(b.stderr), b.stderr


def test_m6j_e35_alias_blockscope_loud(tmp_path):
    # The measured law is FILE SCOPE (p_alias1..7); a block-scope extern
    # alias LOUDs at the named wall (RED at base through the OLD object-
    # alias sentence — bisect row in the verdict; the bisect point is
    # THIS wave, the sentence differs at base).
    s = tmp_path / "m6j_e35.c"
    s.write_text("static char buf[4] = {1,2,3,4};\n"
                 "int f(void) { extern char b2[4] "
                 "__attribute__((alias(\"buf\"))); return b2[0]; }\n")
    b = blcc(["-c", str(s), "-o", str(tmp_path / "m6j_e35.o")])
    assert b.returncode != 0 and _loud("block-scope").search(b.stderr), \
        b.stderr


def test_m6j_e70_assert_dead_at_fold(tmp_path):
    # THE FROZEN-RESEAL LAW (m6j receipt: the ten PCI __compiletime_assert
    # items TWIN-EQUAL GONE). The FIELD_GET/BUILD_BUG_ON spelling
    #     if (!(!(__builtin_constant_p(0U) ? ~(M >> ctzll(M)) & 0U : 0)))
    #         __compiletime_assert_X();
    # FOLDS FALSE at the L-2 const fold (ctzll answers) -> the dead CALL
    # and with it its reference DISAPPEAR. MEASURED twin: gcc -Os references
    # the assert NEITHER in nm -u NOR nm (drivers/pci, receipt). RED at base
    # (no ctzll fold -> the era engine over-retains the call, logs/
    # leg3b-red-battery-add.txt, run in the m6i-base checkout).
    s = tmp_path / "m6j_e70.c"
    s.write_text("int f(unsigned long long devcap) {\n"
                 "  { do { extern void __compiletime_assert_probe(void);\n"
                 "    if (!(!((__builtin_constant_p(0U)\n"
                 "          ? ~((0x10000000ULL) >> __builtin_ctzll(0x10000000ULL))\n"
                 "              & (0U) : 0))))\n"
                 "      __compiletime_assert_probe(); } while (0); }\n"
                 "  return (int)((devcap & 0x10000000ULL)\n"
                 "                 >> __builtin_ctzll(0x10000000ULL)); }\n")
    src = str(s)
    import subprocess
    for eng in (blcc, gcc):
        o = str(tmp_path / ("m6j_e70_%s.o" % eng.__name__))
        r = eng(["-c", src, "-o", o])
        assert r.returncode == 0, (eng.__name__, r.stderr)
        nm = subprocess.run(["nm", "-u", o], capture_output=True,
                            text=True)
        assert "__compiletime_assert_probe" not in nm.stdout, \
            (eng.__name__, nm.stdout)
    # value law: (0x10000000 & mask) >> 28 == 1 (run-pair; ONE TU per link —
    # blcc takes ONE input file, its house link law)
    m = tmp_path / "m6j_e70_main.c"
    m.write_text("int f(unsigned long long);\n"
                 "int main(void) { return f(0x10000000ULL) - 1; }\n")
    assert blcc(["-c", str(m), "-o",
                 str(tmp_path / "m6j_e70_main_b.o")]).returncode == 0
    for eng in (blcc, gcc):
        exe = str(tmp_path / ("m6j_e70_x_%s" % eng.__name__))
        r = eng([src, str(m), "-o", exe]) if eng is gcc else None
        if eng is blcc:
            o2 = str(tmp_path / "m6j_e70_b2.o")
            assert eng(["-c", src, "-o", o2]).returncode == 0
            # house link: one input per blcc call -> assemble+link via gcc of
            # blcc's OWN object (value face rides the blcc object, not gcc's)
            r = subprocess.run(["gcc", "-nostartfiles", "-nostdlib",
                                "/usr/lib/x86_64-linux-gnu/crt1.o",
                                "/usr/lib/x86_64-linux-gnu/crti.o", o2,
                                str(tmp_path / "m6j_e70_main_b.o"),
                                "-o", exe,
                                "/usr/lib/x86_64-linux-gnu/crtn.o",
                                "-lc", "-lgcc"],
                               capture_output=True, text=True)
        assert r is not None and r.returncode == 0, (eng.__name__, r.stderr if r else "n/a")
        q = subprocess.run([exe])
        assert q.returncode == 0, (eng.__name__, q.returncode)


def test_m6j_e26_alias_fn_fairness(tmp_path):
    # the shipped FUNCTION alias ledger rides UNMOVED.
    src = ("int target(void) { return 5; }\n"
           "int other(void) __attribute__((alias(\"target\")));\n"
           "int main(void) { return other(); }\n")
    _pair(tmp_path, "m6j_e26", src, 5)


# ---------------------------------------------------------------- L-4 ----
def test_m6j_e30_builtin_name_local_var(tmp_path):
    _pair(tmp_path, "m6j_e30",
          "int f(const char *s) { unsigned int strlen = 4; (void)s;"
          " return strlen; }\n"
          "int main(void) { return f(\"abc\"); }\n", 4)


def test_m6j_e31_builtin_name_file_var(tmp_path):
    # file-scope spelling, -c face (both engines rc0, nm shows the var).
    # The LINK face of a file-scope builtin-name var hits the SHIPPED §6
    # blob-collision posture (a DIFFERENT door, volume 0: the kernel
    # universe is -c-only) — disclosed, not legislated here.
    src = ("static unsigned int strlen = 3;\n"
           "unsigned int get(void) { return strlen; }\n")
    s = tmp_path / "m6j_e31.c"
    s.write_text(src)
    go = tmp_path / "m6j_e31.g.o"
    g = gcc(["-c", str(s), "-o", str(go)])
    assert g.returncode == 0, g.stderr
    bo = tmp_path / "m6j_e31.b.o"
    b = blcc(["-c", str(s), "-o", str(bo)])
    assert b.returncode == 0, b.stderr
    assert re.search(r"^\S+ [BDbd] strlen$", _nm(str(go)), re.M)
    assert re.search(r"^\S+ [BDbd] strlen$", _nm(str(bo)), re.M)


def test_m6j_e32_shadowed_use_is_called_object(tmp_path):
    # a shadowed builtin name CALLED: the shipped §8 called-object law,
    # both sides LOUD (gcc rc1 twin).
    s = tmp_path / "m6j_e32.c"
    s.write_text("int f(void) { int strlen = 4; return strlen(\"x\"); }\n")
    g = gcc(["-c", str(s), "-o", str(tmp_path / "m6j_e32.g.o")])
    assert g.returncode != 0, g.stderr
    b = blcc(["-c", str(s), "-o", str(tmp_path / "m6j_e32.o")])
    assert b.returncode != 0 and _loud("called object").search(b.stderr), b.stderr


def test_m6j_e33_typedef_of_builtin_stays_loud(tmp_path):
    # W3 named stricter arm UNMOVED (typedef/enum spellings).
    s = tmp_path / "m6j_e33.c"
    s.write_text("typedef int strlen;\n")
    b = blcc(["-c", str(s), "-o", str(tmp_path / "m6j_e33.o")])
    assert b.returncode != 0 and _loud("re-declare").search(b.stderr), b.stderr


def test_m6j_e34_builtin_def_still_accepted(tmp_path):
    # unshadowed builtin DEF arm rides UNMOVED (fairness green BOTH states,
    # -c posture — the shipped LINK-mode §6 blob law is a DIFFERENT door,
    # untouched here): W3 winner law, nm shows T strlen on both engines.
    src = ("unsigned long strlen(const char *s);\n"
           "unsigned long strlen(const char *s)\n"
           "{ unsigned long n = 0; while (s[n]) n++; return n; }\n")
    s = tmp_path / "m6j_e34.c"
    s.write_text(src)
    go = tmp_path / "m6j_e34.g.o"
    g = gcc(["-c", str(s), "-o", str(go)])
    assert g.returncode == 0, g.stderr
    bo = tmp_path / "m6j_e34.b.o"
    b = blcc(["-c", str(s), "-o", str(bo)])
    assert b.returncode == 0, b.stderr
    assert re.search(r"^\S+ T strlen$", _nm(str(go)), re.M)
    assert re.search(r"^\S+ T strlen$", _nm(str(bo)), re.M)


# ---------------------------------------------------------------- L-6 ----
SCMP = ("int f(const char *a, const char *b) { return __builtin_strcmp(a, b); }\n"
        "int main(void) {\n"
        "    static char A[] = \"abc\"; static char B[] = \"abc\";\n"
        "    volatile int k = 2; B[k] = 'd';\n"
        "    return f(A, B) + 2;\n"
        "}\n")


def test_m6j_e40_strcmp_run_pair(tmp_path):
    # gcc: __builtin_strcmp with runtime args CALLS strcmp (measured nm U
    # strcmp, probes/p_strcmp); the callee resolves to the platform strcmp
    # on BOTH engines (blcc's §6 blob leaf, gcc's libc) — value-equal.
    _pair(tmp_path, "m6j_e40", SCMP, 1)   # ('c'-'d') + 2 = 1


def test_m6j_e41_strcmp_nm_face(tmp_path):
    src = ("int f(const char *a, const char *b);\n"
           "int g(const char *a, const char *b) { return __builtin_strcmp(a, b); }\n")
    b = _obj(tmp_path, "m6j_e41", src)
    nb = _nm(b)
    assert " U strcmp" in nb and "__builtin_strcmp" not in nb, nb


def test_m6j_e42_strcmp_arity_loud(tmp_path):
    s = tmp_path / "m6j_e42.c"
    s.write_text("int f(const char *a) { return __builtin_strcmp(a); }\n")
    b = blcc(["-c", str(s), "-o", str(tmp_path / "m6j_e42.o")])
    assert b.returncode != 0, b.stderr


# ---------------------------------------------------------------- L-7 ----
def test_m6j_e50_char_rows_count(tmp_path):
    _pair(tmp_path, "m6j_e50",
          "static const char t[][32] = { \"aa\", \"bb\", \"cc\", \"dd\", "
          "\"ee\" };\n"
          "int main(void) { return (int)(sizeof(t)/sizeof(t[0])); }\n", 5)


def test_m6j_e51_char_rows_bytes(tmp_path):
    src = ("static const char t[][8] = { \"ab\", \"cdef\" };\n"
           "int main(void) { return t[0][0] + t[1][3] + t[1][4] + "
           "(int)sizeof(t)/8; }\n")   # 'a' + 'f' + 0 + 2
    _pair(tmp_path, "m6j_e51", src, 97 + 102 + 0 + 2)


def test_m6j_e52_flat_rows_fairness(tmp_path):
    # brace-elided SCALAR rows ride the flat-cap arm UNMOVED.
    src = ("static int a[][2] = { 1, 2, 3, 4, 5 };\n"
           "int main(void) { return a[0][1] + a[2][0] + (int)sizeof(a)/8; }\n")
    _pair(tmp_path, "m6j_e52", src, 2 + 5 + 3)


def test_m6j_e53_sized_rows_fairness(tmp_path):
    # FIXED-size char rows with whole-element strings UNMOVED (the same
    # judge now unwraps Qualified — this arm must keep byte-parity incl.
    # the W15b exact-fit terminator law): x[2][8] = {\"ab\", \"cdef\"}.
    src = ("static char x[2][8] = {\"ab\", \"cdef\"};\n"
           "int main(void) { return x[0][1] + x[0][2] + x[1][4] + "
           "x[1][5] + (int)sizeof(x[0]); }\n")
    _pair(tmp_path, "m6j_e53", src, ord('b') + 0 + 0 + 0 + 8)


def test_m6j_e54_e1000_shape(tmp_path):
    src = ("static const char e1000_gstrings_test[][32] = {\n"
           "\t\"Register test  (offline)\", \"Eeprom test    (offline)\",\n"
           "\t\"Interrupt test (offline)\", \"Loopback test  (offline)\",\n"
           "\t\"Link test   (on/offline)\"\n"
           "};\n"
           "int main(void) { return (int)(sizeof(e1000_gstrings_test)"
           "/sizeof(e1000_gstrings_test[0])); }\n")
    _pair(tmp_path, "m6j_e54", src, 5)


def test_m6j_e60_trace_fields_resume_retraction_pin(tmp_path):
    # M6m {DOOR-12} RETARGETED (card 13709 / MC 12404.30, LEAD GRANT
    # 2026-12-21): this was the L-5 RETRACTION refusal-pin (the positional-
    # resume-at-descent spelling stayed LOUD behind the §4 sentence). The
    # positional-RESUME law now SHIPS (parser `_norm_init` + data
    # `_place_desigs`, lockstep) — the posture FLIPS to ACCEPTANCE BY NAME,
    # INTENT preserved: the witness still asks the SAME question about the
    # L-5 shape, it now rides the accepted answer. RED-at-base form banked
    # (.tmp/m6m-build/logs/leg-red-at-base.txt); acceptance form here: the
    # shape BUILDS and the bare positional `1` RESUMES into is_signed (read
    # back = 1, gcc==blcc run-pair).
    s = tmp_path / "m6j_e60.c"
    s.write_text(
        "struct fields { const char *type; union { struct { const char"
        " *name; int size; int align; int is_signed; int filter_type; };"
        " }; };\n"
        "static const struct fields f = { .type = \"int\", .name = \"x\","
        " .size = 4, .align = 4, 1, .filter_type = 0 };\n"
        "int main(void) { return f.is_signed; }\n")
    bx = tmp_path / "m6j_e60.bx"
    b = blcc([str(s), "-o", str(bx)])
    assert b.returncode == 0, "law-implemented: must build\n" + b.stderr
    gx = tmp_path / "m6j_e60.gx"
    assert gcc(["-O0", str(s), "-o", str(gx)]).returncode == 0
    import subprocess as _sp
    br = _sp.run([str(bx)], capture_output=True, text=True, timeout=30)
    gr = _sp.run([str(gx)], capture_output=True, text=True, timeout=30)
    assert br.returncode == gr.returncode == 1, \
        "run-pair resume->is_signed: gcc {} blcc {}".format(
            gr.returncode, br.returncode)


# ---------------------------------------------------------------- pins ---
def test_m6j_e99_sealed_door_still_green():
    # M6l {DOOR-11} RETARGETED (card 13690 / MC 12404.29, LEAD GRANT
    # 2026-12-21): the M4WHGB2 sealed-door witness it rides was flipped
    # from REFUSAL form to ACCEPTANCE form BY NAME (the wrap law shipped
    # in blcc/parse_fold.py; law + the 9 i915 files named in
    # tests/test_core_m4whgb2.py's SUPERSEDED-MARKER header). The RIDE
    # ITSELF is UNMOVED — this pin still asks the same question ("does
    # the sealed-door witness hold its posture GREEN?"), it just rides
    # the witness's NEW posture: refusal rc=2 was GREEN at every byte up
    # to e67e843 (banked: .tmp/m6l-build/logs/leg2-clause-probes-base.txt),
    # acceptance rc=0 is GREEN from this card.
    r = subprocess.run([sys.executable, "-m", "pytest", "-q",
                        "tests/test_core_m4whgb2.py::"
                        "test_parse_time_fold_door_is_a_different_door"],
                       cwd=REPO, capture_output=True, text=True, timeout=300,
                       env={"PYTHONPATH": REPO, "PATH": "/usr/bin:/bin"})
    assert r.returncode == 0, r.stdout[-2000:] + r.stderr[-2000:]
