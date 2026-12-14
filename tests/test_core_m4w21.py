# LINES reason: one wave of legs (M4 W21 {BOOT} — the boot hang at card
# 13375 / MC 12404; single named class, one law, its negatives).
r"""M4 W21 — L-LINKADDR: the link-time address law (MC 12404, card 13375).

THE FACE AT BASE (e157935): the blcc-built 5.10 vmlinux hangs at
secondary_startup_64_no_verify+0x34 (`mov %rax,%cr3`) with a poisoned CR3.
ROOT CAUSE (banked .tmp/m4-w21-build/PROGRESS.md ROOTCAUSE row): in
arch/x86/kernel/head64.c __startup_64() the expression

    load_delta = physaddr - (unsigned long)(_text - __START_KERNEL_map);

was emitted by blcc as a RUNTIME evaluation: `lea _text(%rip)` minus
`movabs $0xffffffff80000000`. That is correct only for code executing at
its LINK-TIME virtual address. __head/.head.text executes identity-mapped
(VA == phys), where `lea _text(%rip)` yields the PHYSICAL load address, so
the expression evaluated to 0x81000000 instead of 0x1000000 — load_delta
0xffffffff80000000 instead of 0, phys_base and every early page-table
fixup poisoned, CR3 candidate 0xffffffff825ba000 (the hung RAX, verified
against two independent runtime probes: phys_base memory read and the
monitor register sample).

THE LAW (gcc twin verified at the same .o, movabs $0x1000000): the C value
of `address-of-extern-symbol ± integer-constant-expr` is a LINK-TIME
constant. The compiler MUST materialize it as ONE absolute expression —
`movabsq $sym+(delta), %rax` (R_X86_64_64 against the symbol, full 64-bit
addend), the value the linker resolves — NEVER as a RIP-relative runtime
computation. For code at its link VA the values agree; for identity-mapped
head code they do NOT, and only the link-time reading is C-correct.

BOUNDARIES (priced, legs below): symbol - symbol (the `_end - _text`
family) keeps its runtime shape UNMOVED — the difference is load-invariant
and the wave names only the boot crash; a NON-constant count keeps the
runtime path; the scalar sibling `(unsigned long)sym - K` (Cast-wrapped)
is OUT OF SCOPE here and disclosed in the verdict.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))


def blcc(args):
    env = dict(os.environ, PYTHONDONTWRITEBYTECODE="1")
    return subprocess.run([sys.executable, "-m", "blcc"] + list(args),
                          capture_output=True, text=True, env=env)


def gcc(args):
    return subprocess.run(["gcc", "-std=gnu89", "-Os"] + list(args),
                          capture_output=True, text=True)


def objdump_dr(path):
    return subprocess.run(["objdump", "-dr", str(path)],
                          capture_output=True, text=True).stdout


def relocs(path, sym):
    """All relocation lines naming `sym` as a whole token (readelf, RELA)."""
    out = subprocess.run(["readelf", "-rW", str(path)],
                         capture_output=True, text=True).stdout
    pat = re.compile(r"(?<![A-Za-z0-9_.])" + re.escape(sym) +
                     r"(?![A-Za-z0-9_.])")
    return [ln for ln in out.splitlines() if pat.search(ln) and "0x" not in ln
            and "Offset" not in ln and "Relocation section" not in ln]


def _compile(tmp_path, name, c, engine):
    src = tmp_path / (name + ".c")
    src.write_text(c)
    o = tmp_path / (name + ("g.o" if engine == "gcc" else "b.o"))
    r = (gcc if engine == "gcc" else blcc)(["-c", str(src), "-o", str(o)])
    assert r.returncode == 0, (engine, r.stderr)
    return o


K = "0xffffffff80000000UL"
HEAD64ISH = """
extern char text_sym[];
__attribute__((section(".head.text"))) unsigned long f_loaddelta(unsigned long paddr)
{
	return paddr - (unsigned long)(text_sym - %s);
}
""" % K


# ---- the law ------------------------------------------------------------

def test_linkaddr_no_pc32_on_symbol(tmp_path):
    # RED at base: the head64 shape must NOT reference text_sym PC32.
    o = _compile(tmp_path, "la1", HEAD64ISH, "blcc")
    bad = [ln for ln in relocs(o, "text_sym") if "PC32" in ln]
    assert not bad, "symbol address RIP-relativized (link-time law broken): %s" % bad


def test_linkaddr_abs_reloc_present(tmp_path):
    # GREEN: the absolute R_X86_64_64 reloc against the symbol carries it.
    o = _compile(tmp_path, "la2", HEAD64ISH, "blcc")
    hits = [ln for ln in relocs(o, "text_sym") if "R_X86_64_64" in ln]
    assert len(hits) == 1, hits


def test_linkaddr_movabs_text(tmp_path):
    # the materialization is a single movabs carrying the R_X86_64_64
    # reloc against the symbol (objdump prints the 64-bit immediate as a
    # CONTINUATION line — backscan up to 3 lines for the mnemonic).
    o = _compile(tmp_path, "la3", HEAD64ISH, "blcc")
    lines = objdump_dr(o).splitlines()
    for i, ln in enumerate(lines):
        if "R_X86_64_64" in ln and "text_sym" in ln:
            assert any("movabs" in lines[j] for j in range(max(0, i - 3), i)), \
                lines[max(0, i - 4):i + 2]
            return
    raise AssertionError("no R_X86_64_64 reloc on text_sym at all")


def test_linkaddr_fold_links_value_correct(tmp_path):
    # DRIVER-COMPARISON EXEC: the host-gcc driver computes the C ground
    # truth with its OWN copy of the expression at the exe's link-time
    # symbol address and compares against the engine-folded function
    # (exit 0 = agreement; per-executable, no cross-exe address sharing).
    lib = tmp_path / "la4lib.c"
    lib.write_text(HEAD64ISH)
    drv = tmp_path / "la4main.c"
    drv.write_text(
        "extern char text_sym[];\n"
        "unsigned long f_loaddelta(unsigned long);\n"
        "char text_sym[16];\n"
        "int main(void)\n"
        "{\n"
        "\tunsigned long got = f_loaddelta(0x1000000UL);\n"
        "\tunsigned long want = 0x1000000UL\n"
        "\t\t- (unsigned long)(text_sym - 0xffffffff80000000UL);\n"
        "\treturn got == want ? 0 : 1;\n"
        "}\n")
    for engine in ("gcc", "blcc"):
        o = tmp_path / ("la4-%s.o" % engine)
        r = (gcc if engine == "gcc" else blcc)(["-c", str(lib), "-o", str(o)])
        assert r.returncode == 0, (engine, r.stderr)
        exe = tmp_path / ("la4-%s-run" % engine)
        link = subprocess.run(["gcc", "-Os", "-no-pie", str(drv), str(o),
                               "-o", str(exe)], capture_output=True, text=True)
        assert link.returncode == 0, (engine, link.stderr)
        assert subprocess.run([str(exe)]).returncode == 0, \
            "%s folded value disagrees with the C ground truth" % engine


# ---- boundaries (UNMOVED doors) -----------------------------------------

def test_symsym_difference_stays_runtime(tmp_path):
    # priced: the `_end - _text` family keeps the runtime pair (load-
    # invariant difference; this wave does NOT widen the fold).
    src = tmp_path / "lb1.c"
    src.write_text("extern char a[], b[];\n"
                   "unsigned long d(void){ return (unsigned long)(a - b); }\n")
    o = _compile(tmp_path, "lb1", src.read_text(), "blcc")
    txt = objdump_dr(o)
    assert re.search(r"\bsub\s+%rcx", txt), \
        "sym-sym runtime shape moved (scope creep)"
    assert not relocs(o, "a") or all("PC32" in ln for ln in relocs(o, "a"))


def test_nonconst_count_stays_runtime(tmp_path):
    src = tmp_path / "lb2.c"
    src.write_text("extern char s[];\n"
                   "char *g(unsigned long n){ return s + n; }\n")
    o = _compile(tmp_path, "lb2", src.read_text(), "blcc")
    txt = objdump_dr(o)
    assert "PC32" in txt or "s-0x4" in txt, "non-const count folded (over-fold)"


def test_commutative_const_plus_sym_folds(tmp_path):
    src = tmp_path / "la5.c"
    src.write_text("extern char s[];\n"
                   "__attribute__((section(\".head.text\"))) unsigned long h(void){ return (unsigned long)(0x10UL + s); }\n")
    o = _compile(tmp_path, "la5", src.read_text(), "blcc")
    bad = [ln for ln in relocs(o, "s") if "PC32" in ln]
    assert not bad, bad


def test_scaled_ptr_fold(tmp_path):
    # `big + 3` with a 4096-byte element folds to $big+(3*4096).
    src = tmp_path / "la6.c"
    src.write_text("struct big { char b[4096]; };\n"
                   "extern struct big arr[];\n"
                   "__attribute__((section(\".head.text\"))) unsigned long k(void){ return (unsigned long)(arr + 3); }\n")
    o = _compile(tmp_path, "la6", src.read_text(), "blcc")
    bad = [ln for ln in relocs(o, "arr") if "PC32" in ln]
    assert not bad, bad
    txt = objdump_dr(o).replace(" ", "")
    assert "arr+" in txt, txt[:2000]


def test_static_symbol_stays_runtime(tmp_path):
    # priced boundary: a file-scope `static` keeps its %rip shape — the
    # head64 __head code carries EVERY static through fixup_pointer(),
    # which is self-consistent under identity mapping (the two leas shift
    # together); only the UNWRAPPED global `_text` arithmetic crashed.
    src = tmp_path / "la7.c"
    src.write_text("static char st[64];\n"
                   "unsigned long m(void){ return (unsigned long)(st - 16); }\n")
    o = _compile(tmp_path, "la7", src.read_text(), "blcc")
    assert any("PC32" in ln for ln in relocs(o, ".bss")), \
        "static fold widened past the priced door (scope creep)"


def test_enum_const_side_folds(tmp_path):
    src = tmp_path / "la8.c"
    src.write_text("extern char s[];\n"
                   "enum { E = 4096 };\n"
                   "__attribute__((section(\".head.text\"))) unsigned long e_(void){ return (unsigned long)(s - E); }\n")
    o = _compile(tmp_path, "la8", src.read_text(), "blcc")
    bad = [ln for ln in relocs(o, "s") if "PC32" in ln]
    assert not bad, bad


# ---- regressions this law must not touch --------------------------------

def test_plain_deref_load_unchanged(tmp_path):
    # a global READ still rides the %rip data path (the shipped reference
    # law is UNMOVED by this fold).
    src = tmp_path / "lr1.c"
    src.write_text("extern int gv;\n" "int q(void){ return gv; }\n")
    o = _compile(tmp_path, "lr1", src.read_text(), "blcc")
    assert [ln for ln in relocs(o, "gv") if "PC32" in ln], \
        "global read lost its %rip reference"


def test_huge_unsigned_count_wraps_pair(tmp_path):
    # the head64 magnitude: count = 0xffffffff80000000 (unsigned) — the
    # folded delta wraps mod 2^64 exactly like the C evaluation; driver-
    # comparison EXEC proves blcc's fold == the C ground truth per exe.
    lib = tmp_path / "lr3lib.c"
    lib.write_text("extern char s[];\n"
                   "__attribute__((section(\".head.text\"))) unsigned long w(void)\n"
                   "{ return (unsigned long)(s - " +
                   K + "); }\n")
    drv = tmp_path / "lr3main.c"
    drv.write_text(
        "extern char s[];\n"
        "unsigned long w(void);\n"
        "char s[8];\n"
        "int main(void)\n"
        "{\n"
        "\tunsigned long got = w();\n"
        "\tunsigned long want = (unsigned long)(s - 0xffffffff80000000UL);\n"
        "\treturn got == want ? 0 : 1;\n"
        "}\n")
    for engine in ("gcc", "blcc"):
        o = tmp_path / ("lr3-%s.o" % engine)
        r = (gcc if engine == "gcc" else blcc)(["-c", str(lib), "-o", str(o)])
        assert r.returncode == 0, (engine, r.stderr)
        exe = tmp_path / ("lr3-%s-run" % engine)
        link = subprocess.run(["gcc", "-Os", "-no-pie", str(drv), str(o),
                               "-o", str(exe)], capture_output=True, text=True)
        assert link.returncode == 0, (engine, link.stderr)
        assert subprocess.run([str(exe)]).returncode == 0, \
            "%s wrapped fold disagrees with the C ground truth" % engine
    bad = [ln for ln in relocs(tmp_path / "lr3-blcc.o", "s") if "PC32" in ln]
    assert not bad, bad


def test_ptr_index_unchanged(tmp_path):
    # s[i] with a runtime index still computes (lea + scaled add).
    src = tmp_path / "lr2.c"
    src.write_text("extern char s[];\n" "char p(unsigned long i){ return s[i]; }\n")
    o = _compile(tmp_path, "lr2", src.read_text(), "blcc")
    txt = objdump_dr(o)
    assert "PC32" in txt, "indexed access lost its %rip decay (runtime index)"


# ---- COMMIT-2: the head-gate of the law (COMMIT-2 scope law) ------------

HEAD_ATTR = '__attribute__((section(".head.text"))) '


def test_head_bare_decay_is_absolute(tmp_path):
    # the boot-8 site shape: `*p = (unsigned long)g;` in .head.text folds
    # to the movabs-class absolute (gcc twin: movabs $0 R_X86_64_64
    # level3_kernel_pgt+0x80000067), NOT a RIP-relative runtime value.
    src = tmp_path / "hc1.c"
    src.write_text("extern char g[];\n" + HEAD_ATTR +
                   "char *q(void){ return g; }\n")
    o = _compile(tmp_path, "hc1", src.read_text(), "blcc")
    bad = [ln for ln in relocs(o, "g") if "PC32" in ln]
    assert not bad, bad
    assert any("R_X86_64_64" in ln for ln in relocs(o, "g"))


def test_nonhead_bare_decay_stays_rip(tmp_path):
    # DOOR UNMOVED: outside .head.text the shipped %rip decay law stands
    # (normal code runs at its link VA; the relocated decompressor NEEDS
    # the runtime reading).
    src = tmp_path / "hc2.c"
    src.write_text("extern char g[];\nchar *q(void){ return g; }\n")
    o = _compile(tmp_path, "hc2", src.read_text(), "blcc")
    assert any("PC32" in ln for ln in relocs(o, "g"))


def test_head_addr_of_stays_runtime(tmp_path):
    # COMMIT-3 OPERAND door (the boot-9 #PF): `&g` — store bases and
    # pointer arguments — keeps %rip EVEN in .head.text (gcc twin: its
    # startup_64_setup_env stores to startup_gdt_descr(%rip); that code
    # runs identity-mapped on the DECOMPRESSOR tables where the .data link
    # VA is unmapped). Only VALUE materialization of an address rides the
    # absolute (see test_head_bare_decay_is_absolute).
    src = tmp_path / "hc3.c"
    src.write_text("extern char g[];\n" + HEAD_ATTR +
                   "char *r(void){ return &g; }\n")
    o = _compile(tmp_path, "hc3", src.read_text(), "blcc")
    assert any("PC32" in ln for ln in relocs(o, "g")), \
        "absolute store base in head (boot-9 #PF class)"


def test_decompressor_path_keeps_runtime(tmp_path):
    # the regime witness: a .head.text function in a boot/compressed TU
    # RUNS where it LOADED — the law must NOT fire there (path guard).
    d = tmp_path / "boot" / "compressed"
    d.mkdir(parents=True)
    src = d / "hc4.c"
    src.write_text("extern char g[];\n" + HEAD_ATTR +
                   "char *q(void){ return g; }\n")
    o = tmp_path / "hc4.o"
    r = blcc(["-c", str(src), "-o", str(o)])
    assert r.returncode == 0, r.stderr
    assert any("PC32" in ln for ln in relocs(o, "g")), \
        "head law fired on the decompressor regime"


# ---- COMMIT-4: the MIXED-REGIME PAIR door (boot-10 class) ---------------

MIXED_FP = HEAD_ATTR + """char *fixup_pointer(void *ptr, unsigned long physaddr)
{
	return ptr - (void *)text_sym + (void *)physaddr;
}
"""


def test_mixed_ptr_minus_sym_stays_runtime(tmp_path):
    # RED at 64deb1a (boot-10): `ptr - (void *)sym` with ptr a RUNTIME
    # (non-constant) pointer must keep BOTH legs in ONE regime — the
    # sym leg materializes RUNTIME (%rip: under the identity map it
    # yields the load address, the same regime ptr arrives in). The
    # COMMIT-2 bare-value fold made it a movabs absolute; runtime minus
    # link = +0x80000000 skew on every fixup base — boot-10 #PF fetch
    # pc=CR2=0x100009c after the CR3 load (intlog boot-10.intlog).
    o = _compile(tmp_path, "mp1", "extern char text_sym[];\n" + MIXED_FP,
                 "blcc")
    rel = relocs(o, "text_sym")
    assert any("PC32" in ln for ln in rel), rel
    assert not any("R_X86_64_64" in ln for ln in rel), rel


def test_mixed_sym_plus_runtime_count_stays_runtime(tmp_path):
    # The second mixed parent: `sym + n` with a runtime count in
    # .head.text — same one-regime law; the fold applies to CONSTANT
    # counts only, and a folded side feeding a runtime pair is exactly
    # the mixed regime the boot-10 crash names.
    o = _compile(tmp_path, "mp2", "extern char text_sym[];\n" + HEAD_ATTR +
                 "char *g(unsigned long n){ return text_sym + n; }\n",
                 "blcc")
    rel = relocs(o, "text_sym")
    assert any("PC32" in ln for ln in rel), rel
    assert not any("R_X86_64_64" in ln for ln in rel), rel


def test_foldable_side_inside_runtime_pair_defers(tmp_path):
    # The law RECURS: the foldable side of a pointer difference against
    # a runtime pointer (`p - (s + 4)`) is mixed-regime just like the
    # bare decay — the whole pointer-arithmetic subtree that contains a
    # runtime leg runs runtime (twin measured at own hands: PC32, and
    # the EXEC agrees the value: got==want, .tmp/m4-w21b-build).
    o = _compile(tmp_path, "mp3", "extern char s[];\n" + HEAD_ATTR +
                 "long h(char *p){ return p - (s + 4); }\n", "blcc")
    rel = relocs(o, "s")
    assert any("PC32" in ln for ln in rel), rel
    assert not any("R_X86_64_64" in ln for ln in rel), rel


def test_twin_noninlined_pair_is_pc32(tmp_path):
    # LAW-SOURCE leg (value-parity doctrine): the twin compiler faced
    # with the SAME non-inlined shape blcc emits references the symbol
    # with R_X86_64_PC32 in BOTH mixed parents — regime purity, the law
    # COMMIT-4 adopts. (Face: logs/w21-twin-noninlined.txt.)
    o = _compile(tmp_path, "mt1", "extern char text_sym[];\n" + MIXED_FP +
                 HEAD_ATTR + "char *fp_count(unsigned long n)\n"
                 "{ return text_sym + n; }\n", "gcc")
    rel = relocs(o, "text_sym")
    assert rel and all("PC32" in ln for ln in rel), rel


def test_head_store_value_decay_still_absolute(tmp_path):
    # DOOR UNMOVED: the boot-8 site shape stays ABSOLUTE — a value
    # materialization consumed by a store is not pointer-arithmetic
    # mixing (gcc twin, measured at its own __startup_64: `movabs $0;
    # R_X86_64_64 level3_kernel_pgt+0x80000067`). Guards COMMIT-4
    # against deferring past the priced mixed door.
    src = tmp_path / "hd1.c"
    src.write_text("extern char g[];\n" + HEAD_ATTR +
                   "void s(unsigned long *p){ *p = (unsigned long)g; }\n")
    o = _compile(tmp_path, "hd1", src.read_text(), "blcc")
    assert any("R_X86_64_64" in ln for ln in relocs(o, "g"))


def test_mixed_call_arg_decay_stays_runtime(tmp_path):
    # RED at 9568544 (boot-11, boot-10's successor class): the bare
    # global decay passed AS A POINTER CALL ARG in .head.text —
    # fixup_pointer(startup_gdt, physbase) in startup_64_setup_env —
    # is a caller leg of the same mixed-regime chain: blcc never
    # inlines fixup_pointer, so the ARG must arrive in the same
    # runtime regime its body now computes in (COMMIT-3 already hands
    # the &-decay form runtime). At 64deb1a the link arg and the link
    # body of fixup_pointer CANCELLED into an accidentally-correct GDTR;
    # with COMMIT-4's runtime body the link arg poisons it — boot-11
    # #PF writing the GDT descriptor reload, CR2 = the startup_gdt
    # LINK value + 0x18 (intlog boot-11.intlog, pc=CR2 window of
    # startup_64_setup_env `mov %eax,%ds`).
    o = _compile(tmp_path, "mc1", "extern char g[];\n"
                 "extern void sink(void *p);\n" + HEAD_ATTR +
                 "void a(void){ sink(g); }\n", "blcc")
    rel = relocs(o, "g")
    assert any("PC32" in ln for ln in rel), rel
    assert not any("R_X86_64_64" in ln for ln in rel), rel


def test_head_integer_value_decay_arg_stays_absolute(tmp_path):
    # DOOR UNMOVED: the SAME decay consumed as an INTEGER call arg
    # keeps the absolute (the value-parity law wants link values only
    # where head code READS THE LINK LAYOUT as a value — page-table
    # entries, load_delta terms; a pointer consumed as a raw integer
    # is that class).
    o = _compile(tmp_path, "mc2", "extern char g[];\n"
                 "extern void sink(unsigned long a);\n" + HEAD_ATTR +
                 "void b(void){ sink((unsigned long)g); }\n", "blcc")
    assert any("R_X86_64_64" in ln for ln in relocs(o, "g"))


# ---- W21c FIX-6: the DATA-EMITTER nested-designator door (boot-12 class) --
#
# THE FACE (boot-12, boot-12.log): init_mm.pgd read 0 -> #PF in
# __kernel_physical_mapping_init. MEASURED (probe, wave-3): the real
# mm_struct lays out as TWO slots — an anonymous member GROUP holding every
# named member, plus the trailing cpu_bitmap[] FAM — so every top-level
# designator of init_mm's initializer resolves to the SAME slot through the
# anonymous promotion, and `_merge_place` folded the collision last-wins:
# ALL but the LAST top-level designator were SILENTLY DROPPED (init_mm:
# pgd, the mmlist self-pair, mmap_lock.wait_list and user_ns all emitted
# zero with NO relocation; only the trailing .context survived). The door
# reaches the emitter ONLY when the top level carries an unsizable member
# (the FAM) so the parser's normalizer cannot pre-place the designators —
# which is why every wave-2 minimal probe (no anonymous group) measured
# blcc==gcc. THE LAW (FIX-6, one home `_merge_place`): two placements
# colliding on ONE slot where AT LEAST BOTH carry designator paths are
# placements of DIFFERENT subobjects: equal paths merge recursively at the
# leaf (redesignation last-wins stays), different paths ACCUMULATE as a
# designator-carrying run which the level below re-places (the shipped
# W15b re-placement machinery, zero new mechanism); a full-value write
# against anything keeps the shipped last-wins.


def _reloc_set(path):
    """The .data relocation fingerprint: {(byte-offset, target)} with the
    objdump value token normalized to 'sym+0xN' (bare 'sym' == +0x0)."""
    out = subprocess.run(["objdump", "-r", str(path)],
                         capture_output=True, text=True).stdout
    # The twin names its reloc-carrying data section .data.rel (default
    # flags); blcc's home is .data. The fingerprint is the relocation SET,
    # section naming is NOT this door.
    blocks = re.findall(r"RELOCATION RECORDS FOR \[\.data[^\]]*\]", out)
    assert len(blocks) == 1, "no data reloc block in %s: %s" % (path, blocks)
    body = out.split(blocks[0])[1].split("RELOCATION RECORDS")[0]
    s = set()
    for ln in body.splitlines():
        m = re.match(r"\s*(0{6,})(\w+)\s+R_X86_64_64\s+(\S+)", ln)
        if m:
            tgt = m.group(3)
            if "+" not in tgt:
                tgt += "+0x0"
            s.add((int(m.group(2), 16), tgt))
    return s


def _data_bytes(path):
    """The initializer bytes: blcc keeps .data; the twin may name the
    reloc-carrying section .data.rel — take the first of those with
    non-zero CONTENTS."""
    sec = subprocess.run(["objdump", "-h", str(path)],
                         capture_output=True, text=True).stdout
    lines = sec.splitlines()
    raw = open(path, "rb").read()
    for want in (" .data ", " .data.rel ", " .data.rel.ro "):
        for i, ln in enumerate(lines):
            if ln.startswith("  ") and want in ln and \
                    "CONTENTS" in "".join(lines[i:i + 2]):
                size = int(ln.split()[2], 16)
                off = int(ln.split()[-2], 16)
                if size:
                    return raw[off:off + size]
    raise AssertionError("no CONTENTS data section in %s" % path)


ANON_GROUP_DOOR = """
extern unsigned long ext_arr[];
struct ns { int a; };
extern struct ns ext_ns;
struct lh { struct lh *n, *p; };
struct mid { int x; struct lh wl; };
struct outer {
  struct {
    void *pgd;
    int users;
    struct lh mmlist;
    struct mid ctx;
    struct ns *uns;
  };
  unsigned long cpu_bitmap[];
};
struct outer g = {
  .pgd = ext_arr,
  .users = 7,
  .mmlist = { &g.mmlist, &g.mmlist },
  .ctx = { .x = 1, .wl = { &g.ctx.wl, &g.ctx.wl } },
  .uns = &ext_ns,
  .cpu_bitmap = { [0 ... 0] = 0UL },
};
"""


def test_w21c_anon_group_all_designator_relocs_survive(tmp_path):
    # RED at tip 5d23b70 (witness w21c-red-at-5d23b70.txt): blcc kept ONLY
    # the last designator's reloc (ext_ns@0x38); the twin carries all six.
    o = _compile(tmp_path, "wd1", ANON_GROUP_DOOR, "blcc")
    t = _compile(tmp_path, "wd1", ANON_GROUP_DOOR, "gcc")
    assert _reloc_set(o) == _reloc_set(t), (
        "designator legs dropped vs the twin:\nblcc %s\ntwin %s"
        % (sorted(_reloc_set(o)), sorted(_reloc_set(t))))


def test_w21c_anon_group_scalar_and_selfpair_bytes(tmp_path):
    # The SAME object's BYTES must mirror the twin too: the .users=7 word
    # survives AND the two self-pairs land at the mmlist / ctx.wl offsets
    # (the boot-12 "misplaced 0x88->0x2e8" reading was this drop: the
    # SURVIVING .context pair was mistaken for the DROPPED mmlist pair).
    o = _compile(tmp_path, "wd2", ANON_GROUP_DOOR, "blcc")
    t = _compile(tmp_path, "wd2", ANON_GROUP_DOOR, "gcc")
    ob, tb = _data_bytes(o), _data_bytes(t)
    assert len(ob) == len(tb), (len(ob), len(tb))
    diffs = [i for i in range(len(ob)) if ob[i] != tb[i]]
    assert not diffs, ".data byte-diff at %s" % diffs[:16]


def test_w21c_same_path_redesignation_still_last_wins(tmp_path):
    # NEGATIVE (the guard the law must not cross): the SAME path designated
    # twice stays last-wins — `.users = 7, .users = 9` stores 9 (gcc
    # gnu89 measured; accumulating here would store 7-then-overwritten-9
    # — same byte, but the run MUST NOT change the fold shape).
    src = ANON_GROUP_DOOR.replace(".users = 7,", ".users = 7,\n  .users = 9,")
    o = _compile(tmp_path, "wd3", src, "blcc")
    t = _compile(tmp_path, "wd3", src, "gcc")
    ob, tb = _data_bytes(o), _data_bytes(t)
    assert ob == tb, ".users redesignation byte-diff"


def test_w21c_sized_anon_group_parity_unmoved(tmp_path):
    # NEGATIVE (the GATE): the SAME group WITHOUT the FAM sizes the level,
    # the parser pre-places, the emitter never sees a Desig — bytes stay
    # blcc==gcc at base and at tip (zero creep for accepted objects).
    src = ANON_GROUP_DOOR.replace(
        "  unsigned long cpu_bitmap[];\n};",
        "  unsigned long cpu_bitmap[1];\n};")
    o = _compile(tmp_path, "wd4", src, "blcc")
    t = _compile(tmp_path, "wd4", src, "gcc")
    assert _data_bytes(o) == _data_bytes(t)


# ---- M4 W21c {FIX-7}: the backward-goto double-round constant ----------
# boot-13 class (boot-12 was FIX-6): mm/memblock.c memblock_add_range()
# runs its loop TWICE through `insert = true; goto repeat;` (mm/memblock.c
# :573). W20d's survey lets a function with plain gotos keep the
# constant-local map, claiming a backward edge "re-establishes the SAME
# value" — TRUE only for stores INSIDE the region. `insert` is recorded at
# its `int insert = 0;` decl, the loop body's `if (insert) insert_region(...)`
# folds to if(0) and the CALL IS DROPPED; the runtime `insert = true` then
# re-enters an already-emitted body that can no longer insert. Host twin
# run-pair (mm/memblock.o): gcc cnt=2/2 regions, blcc cnt=1/1 region —
# live boot-13 witness: memblock.memory.cnt stayed the dummy 1,
# pfn_mapped = [0,0x100) only, panic "Cannot find place for new RAMDISK".

BG_DOUBLE = r"""
struct rgn { unsigned long base, size; };
struct ty { unsigned long cnt, max, total; struct rgn *regions; };
static struct rgn memr[16] = {{0x1000UL, 0x9e000UL}};
static struct ty mem = { 1, 16, 0x9e000UL, memr };
static void ins(struct ty *t, int idx, unsigned long base,
		unsigned long size)
{
	int i;
	for (i = (int)t->cnt - 1; i > idx; i--)
		t->regions[i] = t->regions[i - 1];
	t->regions[idx].base = base;
	t->regions[idx].size = size;
	t->cnt++;
	t->total += size;
}
static unsigned long add_range(unsigned long base, unsigned long size)
{
	int insert = 0, idx, nr_new;
	unsigned long end = base + size;
repeat:
	nr_new = 0;
	for (idx = 0; idx < (int)mem.cnt; idx++) {
		unsigned long rend = mem.regions[idx].base +
		                   mem.regions[idx].size;
		if (rend <= base)
			continue;
		nr_new++;
		if (insert)
			ins(&mem, idx++, base, rend - base);
		base = rend < end ? rend : end;
	}
	if (base < end) {
		nr_new++;
		if (insert)
			ins(&mem, idx, base, end - base);
	}
	if (!nr_new)
		return mem.cnt;
	if (!insert) {
		insert = 1;
		goto repeat;
	}
	return mem.cnt;
}
unsigned long entry(unsigned long b, unsigned long s)
{
	return add_range(b, s);
}
"""

BG_MAIN = BG_DOUBLE + """
int main(void)
{
	/* seed: the dummy-consumed first region (memblock special case) */
	add_range(0x100000UL, 0x3ffdf000UL - 0x100000UL);
	return (int)mem.cnt;
}
"""


def test_w21c_backward_goto_insert_call_survives(tmp_path):
    # RED at 78b99db: blcc drops BOTH `if (insert) ins(...)` calls — the
    # constant-local fold ate them through the recorded `insert = 0`.
    o = _compile(tmp_path, "bg1", BG_DOUBLE, "blcc")
    hits = [ln for ln in objdump_dr(o).splitlines()
            if "call" in ln and "ins" in ln]
    assert len(hits) >= 2, \
        "if(insert) arms folded dead through a backward-goto-written name: %s" % hits


def test_w21c_backward_goto_run_pair(tmp_path):
    # RUN-PAIR: the double round must reach cnt=2 on BOTH engines (gcc
    # truth at -O2; blcc at base exits 1 — the second add silently gone).
    src = tmp_path / "bg2.c"
    src.write_text(BG_MAIN)
    g = gcc([str(src), "-static", "-o", str(tmp_path / "bg2g")])
    assert g.returncode == 0, g.stderr
    rg = subprocess.run([str(tmp_path / "bg2g")], capture_output=True)
    b = blcc([str(src), "-o", str(tmp_path / "bg2b")])
    assert b.returncode == 0, b.stderr
    rb = subprocess.run([str(tmp_path / "bg2b")], capture_output=True)
    assert rg.returncode == 2, rg.returncode
    assert rb.returncode == 2, \
        "blcc cnt=%d (gcc 2): backward-goto region write folded stale" % rb.returncode


def test_w21c_no_backward_goto_fold_untouched(tmp_path):
    # NEGATIVE (the law must keep its W20b gains): the SAME body WITHOUT
    # the double round (no label, no goto) keeps the shipped posture —
    # the straight-line recorded constant still folds; cnt lands 1 with
    # the call arm dead on BOTH engines (gcc folds identically).
    src = tmp_path / "bg3.c"
    src.write_text(BG_MAIN.replace("	if (!insert) {\n		insert = 1;\n		goto repeat;\n	}\n",
                                   "	if (!insert) {\n		return mem.cnt;\n	}\n"))
    o = _compile(tmp_path, "bg3", src.as_posix() and src.read_text(), "blcc")
    hits = [ln for ln in objdump_dr(o).splitlines()
            if "call" in ln and "ins" in ln]
    assert not hits, "no-goto shape must keep the fold: %s" % hits


# ---------------------------------------------------------------------------
# M4 W21d {BOOT-4} — the per-CPU door {N-PCPU-MAP} (MC 13375).
#
# FACE: blcc-built vmlinux dies at init_worker_pool+0x5e (write to 0x8):
# kernel/workqueue.c workqueue_init_early computed the pool loop bound as
# `*(unsigned long)&cpu_worker_pools + cpu*752` — a CONTENT LOAD of the
# first word of the per-cpu array (boot-zero ⇒ NULL), where gcc emits the
# address. ROOT: TypeMap._ty(Unary '&') DECAYS the array operand, so
# `&arr` answers W* (not W(*)[2]); the per_cpu() expansion's
# `typeof(*(&(arr)))` cast then resolves to W** (not W(*)[2]), `*SE` types
# W* (not W[2]), and _ex_unary's shipped array-decay guard
# (isinstance(ty, ast.ArrayType): "the dereferenced ADDRESS itself, gcc
# &(*p) == p") misses and emits a content load.
# LAW (C 6.5.3.2p1, gcc twin): the operand of unary `&` NEVER decays —
# `&arr` for `W arr[2]` is W(*)[2]. The deref then types W[2], the decay
# guard fires, the address rides, no load.
# ---------------------------------------------------------------------------
PCPU_LOOP = """
struct cpumask { unsigned long bits[1]; };
struct worker_pool { int cpu; int node; };
#define NR_STD_WORKER_POOLS 2
static __attribute__((section (".data" ""))) __typeof__(struct worker_pool [NR_STD_WORKER_POOLS]) cpu_worker_pools;
struct cpumask __cpu_possible_mask;
int std_nice[NR_STD_WORKER_POOLS];
extern int init_worker_pool(struct worker_pool *);

long probe(void)
{
	int i, cpu;
	struct worker_pool *pool;

	for (((cpu)) = 0; ((cpu)) < 1; ((cpu))++, (void)((const struct cpumask *)&__cpu_possible_mask)) {
		i = 0;
		for (((pool)) = &(*({ (void)(cpu); ({ do { const void *__vpp_verify = (typeof((&(cpu_worker_pools)) + 0))((void *)0); (void)__vpp_verify; } while (0); (typeof(*(&(cpu_worker_pools))) *)(&(cpu_worker_pools)); }); }))[0]; (pool) < &(*({ (void)(cpu); ({ do { const void *__vpp_verify = (typeof((&(cpu_worker_pools)) + 0))((void *)0); (void)__vpp_verify; } while (0); (typeof(*(&(cpu_worker_pools))) *)(&(cpu_worker_pools)); }); }))[NR_STD_WORKER_POOLS]; (pool)++) {
			if (init_worker_pool(pool))
				return 1;
			pool->cpu = cpu;
			pool->node = std_nice[i++];
		}
	}
	return (long)pool;
}
"""


def _fn_asm(o, name):
    txt = objdump_dr(o)
    lines = txt.splitlines()
    try:
        start = next(i for i, ln in enumerate(lines) if "<%s>:" % name in ln)
    except StopIteration:
        return []
    out = []
    for ln in lines[start + 1:]:
        if ln and not ln.startswith((" ", "\t")):
            break
        out.append(ln)
    return out


def test_w21d_percpu_stmtexpr_deref_no_content_load(tmp_path):
    # RED at base: `leaq cpu_worker_pools(%rip); movq (%rax),%rax` — the
    # per-cpu array's FIRST WORD loaded as the loop base (twin gcc loads
    # NOTHING there; &(*SE)[k] decays to the address).
    asm = _fn_asm(_compile(tmp_path, "pc1", PCPU_LOOP, "blcc"), "probe")
    hits = []
    for i, ln in enumerate(asm):
        if "lea" in ln and "(%rip)" in ln:
            sect = any((".data" in asm[j] or ".bss" in asm[j])
                       for j in range(i + 1, min(i + 3, len(asm))))
            if sect and any("(%rax),%rax" in asm[j]
                            for j in range(i + 1, min(i + 4, len(asm)))):
                hits.append(asm[i].strip())
    assert not hits, \
        "per-cpu address materialized through a content load (boot-14 NULL pool): %s" % hits


def test_w21d_percpu_stmtexpr_run_pair(tmp_path):
    # RUN-PAIR: the loop must exit on `pool == &cpu_worker_pools[2]` on
    # BOTH engines (gcc truth; blcc at base lands on garbage-through-NULL).
    src = tmp_path / "pc2.c"
    src.write_text(PCPU_LOOP + """
int init_worker_pool(struct worker_pool *p)
{
	(void)p;
	return 0;
}

int main(void)
{
	return probe() != (long)&cpu_worker_pools[2];
}
""")
    g = gcc([str(src), "-static", "-o", str(tmp_path / "pc2g")])
    assert g.returncode == 0, g.stderr
    rg = subprocess.run([str(tmp_path / "pc2g")], capture_output=True)
    b = blcc([str(src), "-o", str(tmp_path / "pc2b")])
    assert b.returncode == 0, b.stderr
    rb = subprocess.run([str(tmp_path / "pc2b")], capture_output=True)
    assert rg.returncode == 0, rg.returncode
    assert rb.returncode == 0, \
        "blcc loop bound != &arr[2]: per-cpu address materialized through a load (gcc 0)" % rb.returncode


def test_w21d_ptr_to_array_scale_pair(tmp_path):
    # THE TYPE LAW leg (RUN-PAIR): `&arr + 1` advances by the WHOLE ARRAY
    # (W(*)[2]), not the element — C 6.5.3.2p1, gcc measured. blcc at base
    # decays the &-operand and scales by the element.
    src = tmp_path / "pc3.c"
    src.write_text("""
struct W { char x[376]; };
static struct W arr[2];
int main(void)
{
	if ((char *)(&arr + 1) - (char *)(&arr) != 2 * (long)sizeof(arr[0]))
		return 1;
	return 0;
}
""")
    g = gcc([str(src), "-static", "-o", str(tmp_path / "pc3g")])
    assert g.returncode == 0, g.stderr
    rg = subprocess.run([str(tmp_path / "pc3g")], capture_output=True)
    b = blcc([str(src), "-o", str(tmp_path / "pc3b")])
    assert b.returncode == 0, b.stderr
    rb = subprocess.run([str(tmp_path / "pc3b")], capture_output=True)
    assert rg.returncode == 0
    assert rb.returncode == 0, "blcc &arr+1 scales element-wise (decayed &-operand)"


def test_w21d_percpu_addr_still_lea(tmp_path):
    # PRESENCE/NEGATIVE pin: the fix removes the LOAD and keeps the
    # ADDRESS materialization of the same expression (`leaq
    # cpu_worker_pools(%rip)` rides the loop init and bound).
    o = _compile(tmp_path, "pc4", PCPU_LOOP, "blcc")
    asm = _fn_asm(o, "probe")
    leas = [i for i, ln in enumerate(asm)
            if "lea" in ln and any(".data" in asm[j] or ".bss" in asm[j]
                                   for j in range(i + 1, min(i + 3, len(asm))))]
    assert leas, "loop base/bound address vanished (over-fix)"


# ---- M4 W21e: the TYPE alignment law (N-FXSAVE-ALIGN) ------------------------
# boot-15 died `fxsave` #GP at fpu__init_system_mxcsr+0x12: struct
# fxregs_state carries tag-tail __attribute__((aligned(16))) (measured
# 5.10.274 arch/x86/include/asm/fpu/types.h:67 — the wave-4 receipt said
# 64; 64 is xregs_state, :293), but the emitted `.align` read ONLY decl
# attrs + the name rail, so `static struct fxregs_state fxregs` reserved
# 8-aligned (vmlinux 0xffffffff82606f78, %16=8) and FXSAVE to misaligned
# memory = #GP ("Attempted to kill the idle task").
# LAW (C11 6.2.8p5, gcc twin measured): the object's reserved alignment
# INCLUDES the _Alignof of its TYPE — tag-tail aligned attr, member
# raises, array-of, typedef-carried. blcc's 8-byte convention floor and
# every shipped rail stay UNMOVED (gcc's own size/ISA raises — int->4,
# size-16 struct->16, longdouble members->32 on kernel flags — are
# pre-existing, disclosed divergences, NOT this door).

def _align_fixture(tmp_path, name, body):
    """One object per TU: the section addralign of the object's own
    section IS the emission law (blcc links; gcc -c relocatable — the
    addralign is per-section, and the fixture keeps each target alone)."""
    src = tmp_path / (name + ".c")
    src.write_text(body)
    outs = {}
    for eng, run in (("gcc", gcc), ("blcc", blcc)):
        exe = tmp_path / (name + "." + eng)
        r = run([str(src), "-o", str(exe)])
        assert r.returncode == 0, (eng, r.stderr)
        secs = subprocess.run(["readelf", "-SW", str(exe)],
                              capture_output=True, text=True).stdout
        al = {}
        for ln in secs.splitlines():
            parts = ln.split()
            if len(parts) >= 4 and parts[0] == "[" or \
               (ln.strip().startswith("[") and ln.strip().endswith("]")):
                pass
            if ln.strip().startswith("[") and "]" in ln:
                after = ln.split("]", 1)[1].split()
                if after and after[0] in (".bss", ".data", ".rodata"):
                    try:
                        al[after[0]] = int(after[-1])
                    except ValueError:
                        pass
        rc = subprocess.run([str(exe)], capture_output=True)
        assert rc.returncode == 0
        outs[eng] = al
    return outs


def _bss_al(outs, eng):
    return outs[eng].get(".bss", 0)


# (object type, source body) — each target ALONE in its TU.
# RED legs: tag-tail(64) family + the fxregs mirror; blcc at base: Al=8.
def test_w21e_tag_tail_align_64(tmp_path):
    # tag-definition-tail aligned(64), file-scope object.
    o = _align_fixture(tmp_path, "al_tag", """
struct fx64 { char pad[496]; } __attribute__((aligned(64)));
struct fx64 g;
volatile long acc;
int main(void) { acc = (long)&g; return 0; }
""")
    assert o["gcc"][".bss"] == 64, o["gcc"]          # measured twin face
    assert _bss_al(o, "blcc") == 64, \
        "tag-tail aligned(64) reserved %s (fxsave class: type align never reaches .align)" % _bss_al(o, "blcc")


def test_w21e_typedef_carried_align(tmp_path):
    # typedef of a tag-tail(64) struct — the SAME type, same law.
    o = _align_fixture(tmp_path, "al_td", """
struct fx64 { char pad[496]; } __attribute__((aligned(64)));
typedef struct fx64 fx64_t;
fx64_t g;
volatile long acc;
int main(void) { acc = (long)&g; return 0; }
""")
    assert o["gcc"][".bss"] == 64, o["gcc"]
    assert _bss_al(o, "blcc") == 64, _bss_al(o, "blcc")


def test_w21e_nested_member_raises(tmp_path):
    # a struct WRAPPING an aligned(64) member raises through _align.
    o = _align_fixture(tmp_path, "al_nest", """
struct inner64 { long a; } __attribute__((aligned(64)));
struct outer { struct inner64 i; char c; };
struct outer g;
volatile long acc;
int main(void) { acc = (long)&g; return 0; }
""")
    assert o["gcc"][".bss"] == 64, o["gcc"]
    assert _bss_al(o, "blcc") == 64, _bss_al(o, "blcc")


def test_w21e_array_of_aligned(tmp_path):
    # array of an aligned(64) type: _Alignof(array) == _Alignof(elem).
    o = _align_fixture(tmp_path, "al_arr", """
struct fx64 { char pad[496]; } __attribute__((aligned(64)));
struct fx64 g[3];
volatile long acc;
int main(void) { acc = (long)&g; return 0; }
""")
    assert o["gcc"][".bss"] == 64, o["gcc"]
    assert _bss_al(o, "blcc") == 64, _bss_al(o, "blcc")


def test_w21e_fxregs_shape_link_16(tmp_path):
    # THE BOOT FAULT leg: the fxregs_state mirror (5.10.274 types.h:34-67
    # — 32-bit arrays + tag-tail aligned(16), size 0x200) must RESERVE
    # >= 16-aligned and LAND 16-aligned in the linked image right behind
    # an odd-sized seam (FXSAVE's destination needs %16==0; boot-15's was
    # %16==8).
    o = _align_fixture(tmp_path, "al_fx", """
struct fxr16 { unsigned int st[32]; unsigned int xmm[64];
               unsigned int padding[12]; } __attribute__((aligned(16)));
char seam[9];
struct fxr16 fxregs;
volatile long acc;
int main(void) { acc = (long)&seam + (long)&fxregs; return 0; }
""")
    exe = tmp_path / "al_fx.blcc"
    nm = subprocess.run(["nm", str(exe)], capture_output=True, text=True).stdout
    addrs = {ln.split()[2]: int(ln.split()[0], 16)
             for ln in nm.splitlines() if len(ln.split()) == 3}
    assert _bss_al(o, "gcc") >= 16, o["gcc"]         # twin reserves >= 16
    assert _bss_al(o, "blcc") >= 16, _bss_al(o, "blcc")
    assert addrs["fxregs"] % 16 == 0, \
        "fxregs @0x%x not 16-aligned (FXSAVE #GP, boot-15 class)" % addrs["fxregs"]


def test_w21e_floor_unmoved(tmp_path):
    # BOUNDARY PIN (disclosed divergence kept ON PURPOSE): a NATURAL
    # struct {long,char} stays reserved at blcc's 8-byte convention even
    # though gcc -Os raises it to 16 (measured) — the corpus is sealed on
    # the floor; chasing gcc's size-raise is NOT this door.
    o = _align_fixture(tmp_path, "al_floor", """
struct nat { long a; char b; };
struct nat g;
volatile long acc;
int main(void) { acc = (long)&g; return 0; }
""")
    assert o["gcc"][".bss"] == 16, o["gcc"]          # disclosed: gcc raises
    assert _bss_al(o, "blcc") == 8, _bss_al(o, "blcc")  # blcc floor KEPT


def test_w21e_lowered_view_not_sinked(tmp_path):
    # W8 m14 law unmoved: a lowered name view (aligned(1) typedef) may
    # not SINK the emitted alignment below the floor.
    o = _align_fixture(tmp_path, "al_low", """
typedef struct { long a[2]; } lb_t __attribute__((aligned(1)));
lb_t g;
volatile long acc;
int main(void) { acc = (long)&g; return 0; }
""")
    assert _bss_al(o, "blcc") == 8, _bss_al(o, "blcc")


# ---- M4 W21f: the SHADOWED-STATIC-LOCAL INIT BINDING door (N-SHADOWED) -----
# boot-16 (w21e bytes, march r10) died PAST the fxsave door: param_sysfs_
# builtin double-registered '/module/8250/parameters/share_irqs' -> BUG() ->
# 'Attempted to kill init' 0xb. ROOT (VERIFIED on the stream + objdump):
# drivers/tty/serial/8250/8250_core.c carries the MODULE_PARAM_PREFIX hack —
# a `static void __used s8250_options(void)` whose function-scope statics
# __param_str_share_irqs/__param_share_irqs/... SHADOW the file-scope
# same-named objects; blcc hoisted them (labels+bytes distinct, .rodata
# carries exactly the 3 file-scope __param_str — the .N string objects died
# UNREFERENCED under the W20c dead-static law) but the __param initializer's
# name fold bound the FILE-scope string: both __param sets emit the SAME
# name pointer (.rela__param: entries .3/.5/.7 re-point .rodata+0x198/1a8/
# 1b8) -> same /module/8250/parameters/* path twice -> BUG(). gcc twin emits
# 6 entries over 6 DISTINCT strings (__param_str_* .0/.1/.2 in symtab).
# NOT string pooling (the two literals DIFFER and array-init bytes are not
# pooled — the census above says the local string vanished ENTIRELY, the
# merge shape never appears). NOT body binding either (correction vs the
# wave-5 receipt: shadow-local body read/write are GREEN at base — pp4/pp6/
# pp9 measured; the §1c + W-U `_static_visible` law already owns the BODY).
# THE DOOR is the DATA-side fold: in a static initializer, the W15b sibling
# door is gated `gd is None` and the `&`/chain roots consult globals first —
# a shadowing sibling never wins. LAW (C 6.2.7p3/6.2.1p6 inner-before-
# outer, the DATA twin of W-U's `_static_visible`): while an object of a
# function's §1c group folds, a name the group declares binds the group's
# §1c symbol BEFORE any file-scope arm — ONE predicate, every data-side
# name arm (bare decay, `&Ident`, chain root).

def _run_twin(tmp_path, name, c):
    """blcc-links + runs; gcc -Os -std=gnu89 twin runs the SAME fixture;
    returns (blcc_rc, gcc_rc). main's value IS the verdict (exit code)."""
    src = tmp_path / (name + ".c")
    src.write_text(c)
    rcs = {}
    for eng, run in (("blcc", blcc), ("gcc", gcc)):
        exe = tmp_path / (name + "." + eng)
        r = run([str(src), "-o", str(exe)])
        assert r.returncode == 0, (eng, r.stderr)
        rcs[eng] = subprocess.run([str(exe)], capture_output=True).returncode
    return rcs["blcc"], rcs["gcc"]


def test_w21f_param_mirror(tmp_path):
    # THE BOOT-16 DOOR (stream 8250_core.c:1292 mirror): the function-
    # scope static __param p2 must bind its SHADOWING sibling string, not
    # the file-scope one. p2.name[4] answers '_' local vs '.' global.
    rc_b, rc_g = _run_twin(tmp_path, "w21f_pp5", """
struct kp { const char *name; const void *arg; };
int share_irqs;
static const char sname[] = "8250.share_irqs";
static const struct kp p1 = { sname, &share_irqs };
static int __attribute__((used)) s8250_options(void)
{
	static const char sname[] = "8250_core.share_irqs";
	static const struct kp p2 = { sname, 0 };
	return p2.name[4];
}
int main(void)
{
	int a = s8250_options();
	int b = p1.name[4];
	if (a == '_' && b == '.') return 0;
	return 1;
}
""")
    assert rc_g == 0, "gcc twin moved (fixture invalid)"
    assert rc_b == 0, \
        "shadowed static-local init bound the FILE-scope string " \
        "(8250 param double-register BUG, boot-16 class)"
    # POOLING RECEIPT: two DISTINCT objects, both strings survive at the
    # final bytes (a merge would leave one, the base bug left the LOCAL
    # one gone entirely).
    data = (tmp_path / "w21f_pp5.blcc").read_bytes()
    assert b"8250.share_irqs" in data and b"8250_core.share_irqs" in data


def test_w21f_shadow_local_body_write(tmp_path):
    # CORRECTION PIN (wave-5 receipt said body binds file-scope — it does
    # NOT at dfa2ec0): body read+write of a shadowing static local binds
    # the LOCAL; the global stays untouched. GREEN at base, sealed here.
    rc_b, rc_g = _run_twin(tmp_path, "w21f_body", """
int v = 1;
int __attribute__((used)) f(void) { static int v = 2; v += 3; return v; }
int main(void) { int r = f(); if (r == 5 && v == 1) return 0; return 1; }
""")
    assert rc_g == 0 and rc_b == 0, (rc_g, rc_b)


def test_w21f_hoist_unshadowed(tmp_path):
    # BOUNDARY PIN: a NON-shadowing static local still hoists — init runs
    # once, value survives across calls (§1c law unmoved).
    rc_b, rc_g = _run_twin(tmp_path, "w21f_hoist", """
int __attribute__((used)) c(void) { static int n; return ++n; }
int main(void) { int a = c(); int b = c(); if (a == 1 && b == 2) return 0;
                 return 1; }
""")
    assert rc_g == 0 and rc_b == 0, (rc_g, rc_b)


def test_w21f_sibling_group_per_function(tmp_path):
    # GROUP SCOPE (W-AD law unmoved): the shadow binds ONLY inside the
    # declaring function; another function's static init naming the same
    # file-scope object keeps the file symbol (no group leak — the per-
    # TU compile law is whole: extern-in-other-TU is the same name-
    # resolution question answered per TU, this is its receipt).
    rc_b, rc_g = _run_twin(tmp_path, "w21f_group", """
static int arr[] = {7};
static int *const fp = arr;
static int __attribute__((used)) f1(void)
{
	static int arr[] = {3};
	static int *const sp = arr;
	return *sp;
}
static int __attribute__((used)) f2(void)
{
	static int *const tp = arr;
	return *tp;
}
int main(void) { int a = f1(); int b = f2(); int d = *fp;
                 if (a == 3 && b == 7 && d == 7) return 0; return 1; }
""")
    assert rc_g == 0, "gcc twin moved (fixture invalid)"
    assert rc_b == 0, "sibling decay bound file scope (a) or group leaked " \
        "into f2 (b)"


def test_w21f_amp_sibling_init(tmp_path):
    # THE `&Ident` TWIN of the door: &shadowed-sibling in a static init
    # binds the sibling (§1c symbol), not the same-named global.
    rc_b, rc_g = _run_twin(tmp_path, "w21f_amp", """
int gv = 4;
static int __attribute__((used)) f3(void)
{
	static int gv = 6;
	static int *const p3 = &gv;
	return *p3;
}
int main(void) { if (f3() == 6 && gv == 4) return 0; return 1; }
""")
    assert rc_g == 0, "gcc twin moved (fixture invalid)"
    assert rc_b == 0, "&shadowed sibling bound the global"


def test_w21f_chain_root_sibling_init(tmp_path):
    # THE CHAIN-ROOT TWIN: `&arr[1]` in a shadowing sibling's init walks
    # the OFFSET on the sibling's type, labels the sibling's §1c symbol.
    rc_b, rc_g = _run_twin(tmp_path, "w21f_chain", """
static int arr[] = {7, 9};
static int *const fp = &arr[1];
static int __attribute__((used)) f1(void)
{
	static int arr[] = {3, 5};
	static int *const sp = &arr[1];
	return *sp;
}
int main(void) { if (f1() == 5 && *fp == 9) return 0; return 1; }
""")
    assert rc_g == 0, "gcc twin moved (fixture invalid)"
    assert rc_b == 0, "chain root bound the file-scope array (boot-16 " \
        "door's &-root twin)"


# ---------------------------------------------------------------------
# M4-W21g {BOOT-7} {N-INIT-EXECVE-EFAULT}: the kernel read path died at
# prepare_binprm's kernel_read: shmem_file_read_iter -> copy_page_to_iter
# -> copy_to_iter returned 0 (silent). Root cause measured (boot-dbg3 +
# probe/red3/red8c): blcc's __builtin_object_size fold answers 8 — the
# sizeof OF THE POINTER TYPE — for a spine that ends on a pointer lvalue
# (check_copy_size's `const void *addr` param). gcc answers (size_t)-1.
# sz=8 makes `sz >= 0 && sz < bytes` TRUE for every real read, so
# check_copy_size returns false (copy_overflow's WARN is jump-label
# silent under blcc: lib/iov_iter.o carries NO .jump_table) and every
# kernel_read of an init candidate returns -EFAULT. objtree receipts:
# .tmp-m4accept/m4w21g-dbg2 dbg-prints; host RED: probe/red3/red8c.c
# (gcc exit 1 ACCEPT vs blcc exit 10 — sz low5 = 8).
# ---------------------------------------------------------------------


def test_w21g_objsize_pointer_param(tmp_path):
    # THE DOOR (fs/exec.c prepare_binprm kernel_read stream, mirror):
    # check_copy_size's shape — object-size of a POINTER param must be
    # gcc's unidentified -1, never the pointer's own 8 bytes.
    rc_b, rc_g = _run_twin(tmp_path, "w21g_ccs", """
typedef unsigned long ul;
int g_sink;
static __inline__ int check_size(const void *addr, ul bytes)
{
	int sz = __builtin_object_size(addr, 0);
	if (sz >= 0 && (ul)sz < bytes) {
		g_sink = sz + 1;
		return 0;
	}
	return 1;
}
ul g_vp, g_off;
int main(void)
{
	char *kaddr = (char *)(ul)g_vp;
	ul off = g_off;
	if (!kaddr) kaddr = (char *)4096;
	if (check_size(kaddr + off, 158) != 1) return 1;
	if (g_sink) return 2;
	return 0;
}
""")
    assert rc_g == 0, "gcc twin moved (fixture invalid)"
    assert rc_b == 0, \
        "__builtin_object_size answered the POINTER's 8 for a runtime " \
        "void* spine (kernel check_copy_size -> silent -EFAULT, boot-17 " \
        "init wall class, MC 13375)"


def test_w21g_objsize_shapes_hold(tmp_path):
    # REGRESSION GUARD: the fix must NOT widen — every derivable shape
    # keeps its exact gcc answer (mirrors the frozen M2 intrinsics legs).
    rc_b, rc_g = _run_twin(tmp_path, "w21g_shapes", """
typedef unsigned long ul;
char gbuf[10];
struct { char v[16]; } gs;
char big[4096];
int main(void)
{
	char b[32];
	void *volatile vp = gbuf;
	if (__builtin_object_size(gbuf, 0) != 10) return 1;
	if (__builtin_object_size(gbuf + 3, 0) != 7) return 2;
	if (__builtin_object_size(&gs.v[0], 0) != 16) return 3;
	if (__builtin_object_size(b, 0) != 32) return 4;
	if (__builtin_object_size(big, 1) != 4096) return 5;
	if (__builtin_object_size(vp, 0) != (ul)-1) return 6;
	return 0;
}
""")
    assert rc_g == 0, "gcc twin moved (fixture invalid)"
    assert rc_b == 0, "object-size shapes drifted (overbroad fix)"


# ---- M4-W21h {N-INIT-EXECVE-ENOMEM}: the folded narrow-cast width law ----
# THE FACE AT BASE (ecfe4d4): boot-18/-12. The blcc kernel dies at
# "Failed to execute /init (error -12)": do_mmap's
#   if (mm->map_count > sysctl_max_map_count) return -ENOMEM;
# fires at RUNTIME with map_count=1 vs a sysctl that booted as -6
# (dbg9 boot tag `DM-MAPCNT 1 -6`, .tmp/m4-w21h-build/logs/boot-dbg9.log).
# ROOT: sysctl_max_map_count = DEFAULT_MAX_MAP_COUNT = USHRT_MAX - 5,
# USHRT_MAX = ((unsigned short)~0U). The fold kernel's ast.Cast row
# (blcc/types.py _fold_const) wraps ONLY across the i128 boundary — a
# plain narrow cast answers the operand UNWRAPPED (0xFFFFFFFF), so the
# fold computes (unsigned)0xFFFFFFFF - 5 = 0xfffffffa = -6 and stores it
# into the int global. gcc: (unsigned short)~0U promotes to int 65535;
# 65535 - 5 = 65530. THE LAW: a folded cast answers with the TARGET
# type's value (the wrap _wrapw already owns), narrow casts included —
# the fold answers what the emitter's _convert would have produced.
USHRT_SRC = """
#define USHRT_MAX ((unsigned short)~0U)
#define MAPCOUNT_ELF_CORE_MARGIN (5)
#define DEFAULT_MAX_MAP_COUNT (USHRT_MAX - MAPCOUNT_ELF_CORE_MARGIN)
int sysctl_max_map_count = DEFAULT_MAX_MAP_COUNT;
int cast_direct = (unsigned short)~0U;
unsigned short probe16 = USHRT_MAX;
int s_ext = (short)~0U;
"""


def _sym_val(obj, name, size, signed=False):
    """A global's VALUE BY NAME: readelf gives the section-relative offset,
    objcopy dumps .data raw — layout is engine-specific so the twin law
    compares VALUES BY NAME, never raw section bytes (W21h leg redesign;
    the blcc object carries symbol size 0, so sizes are pinned here)."""
    out = subprocess.run(["readelf", "-sW", str(obj)],
                         capture_output=True, text=True).stdout
    for ln in out.splitlines():
        f = ln.split()
        if len(f) >= 8 and f[-1] == name and f[4] == "GLOBAL":
            val = int(f[1], 16)
            break
    else:
        raise AssertionError(f"symbol {name} absent from {obj}")
    raw = obj.with_name(obj.stem + f".{name}.data.bin")
    r = subprocess.run(["objcopy", "-O", "binary", "-j", ".data",
                        str(obj), str(raw)], capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    b = raw.read_bytes()[val:val + size]
    return int.from_bytes(b, "little", signed=signed)



def _check(tmp_path, nm, want, size, signed=False):
    b = _compile(tmp_path, "ncv", USHRT_SRC, "blcc")
    g = _compile(tmp_path, "ncv", USHRT_SRC, "gcc")
    got = _sym_val(b, nm, size, signed)
    twin = _sym_val(g, nm, size, signed)
    assert got == twin, "%s: blcc %d != gcc twin %d" % (nm, got, twin)
    assert got == want, "%s folded to %d, gcc-measured %d" % (nm, got, want)


def test_narrowcast_sysctl(tmp_path):
    _check(tmp_path, "sysctl_max_map_count", 65530, 4)


def test_narrowcast_cast_direct(tmp_path):
    _check(tmp_path, "cast_direct", 65535, 4)


def test_narrowcast_probe16(tmp_path):
    _check(tmp_path, "probe16", 65535, 2)


def test_narrowcast_s_ext(tmp_path):
    _check(tmp_path, "s_ext", -1, 4, signed=True)
