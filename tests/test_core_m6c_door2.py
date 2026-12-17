"""M6c DOOR-2 (card 13532 / MC 12404.20): the asm constraint-'i' string law —
a STRING LITERAL under 'i' is a CONSTANT ADDRESS to the anonymous .rodata pool
object, and rides the shipped S5/L4 symbol arm EXACTLY: plain `%N` prints
`$.LCn` (+off composes), `%c/%s/%P` print the bare `.LCn`. This closes the
defconfig DOOR-2 first-wall class measured 587 files (m6a census 386, m6b
re-census 587 after DOOR-1 fell): ~535 of the 587 die at a BUG()/WARN() site
whose __BUG_ENTRY asm carries `"i" (__FILE__-string)` (exemplar arch/x86/
entry/vdso/vma.c:49 `BUG_ON(...)` — the exact base wall, VERBATIM-pinned in
leg e01; the WARN_ON_ONCE(thread_info.h:163), WARN_ON(skbuff.h:966),
BUG_ON(scatterlist.h:95) header families are the same mechanism).
The residual 52 (jump_label.h:25/:41 `arch_static_branch` asm-goto, a
non-constant PARAM under 'i' in the non-inlinable copy) is the W-N closure
REFUSAL — a genuinely different mechanism (the inline wave's lever), NOT
closable here; its pair-LOUD posture is pinned (e12) as the new named residual.

  MEASURED gcc 11.4 law (this card's probes, .tmp/m6c-build/probes/, kernel
  REC -Os -fno-pic -m64; the default-PIE face of the same imm prints the
  SAME `$.LC0` — measured bstr5-pie, no posture branch):
    bstr     __BUG_ENTRY verbatim rc0: the string lands in the pool
             (.rodata.str1.1 gcc-side, the shipped `.rodata` pool law
             blcc-side — the banked data-placement family) and `%c0`
             prints `.LC0`; `.long .LC0 - 2b` assembles (R_X86_64_PC32
             .LC0+4 into .rela__bug_table — cross-section reloc, gas).
    bstr2    plain `%0` under "i"(string) prints `$.LC0` (the EXISTING
             tuple arm's text — no new printer); `&"tail"[2]` composes to
             `$.LC1+2` (the shipped Index arm over the new base); the
             modifier trio `%c0/%s0/%P0` prints `.LC0`/EMPTY/`.LC0` (the
             `%s` arm rides the MEASURED empty-on-imm law — probe bmod,
             volume 0); a fresh .LC per distinct string (interning stays
             _str_label's ONE home).
    bstr3/6  integer-only constraints 'n'/'I' REJECT a string AND a symbol
             (rc1 'impossible constraint'); blcc walled strings (S5/L4)
             but answered `$sym` SILENTLY at base under the PURE integer-
             only classes — the zero-volume-silent doctrine closes it (the
             volume is 0: 0 corpus streams carry a non-numeric operand
             under a pure 'n'/'I'/'N', grep census at this card; 0 test
             sites). ALTERNATIVE constraints ('Ir'…) keep their shipped
             posture UNMOVED (the W20b D2 law; the `ri`-style first-letter
             text preference is the W-O indexed-text equivalence family,
             values pair).
    bjentry  a PARAM under 'i' in an emitted (non-inlined) copy is LOUD on
             BOTH sides (gcc rc1 'impossible constraint') — the residual
             class pairs loud; blcc's S5/L4 sentence stands as the law.
    bstr5    `asm __inline volatile` (the kernel's spelling) is accepted
             by gcc and parses at base — the door is the OPERAND, not the
             spelling.

House law inherited: engine calls run with cwd=REPO (witness-validity,
cb1845c); the oracle pair runs at REC (-fno-pic -m64, the W-O kernel REC —
blcc is static non-PIE by the §6 link law).
"""
import os
import re
import subprocess
import sys

REPO = os.environ.get("BLCC_REPO") or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def blcc(args):
    e = dict(os.environ, PYTHONPATH=REPO, PYTHONDONTWRITEBYTECODE="1")
    return subprocess.run([sys.executable, "-m", "blcc"] + list(args),
                          capture_output=True, text=True, timeout=600,
                          cwd=REPO, env=e)


def gcc(args):
    return subprocess.run(["gcc", "-std=gnu89", "-Os", "-fno-pic", "-m64"]
                          + list(args),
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


# -- freestanding run-pair (test_asm_m1 §"exit IS the answer" idiom, local copy)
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
    d = os.path.join(REPO, ".tmp", "itest_m6c")
    os.makedirs(d, exist_ok=True)
    return os.path.join(d, "{}.{}.out".format(tag, len(os.listdir(d))))


def _write(path, text):
    with open(path, "w") as fh:
        fh.write(text)
    return path


def blcc_asm_text(src_text, tag, compile_only=False):
    # m1 law: --emit-asm prints the asm on STDOUT (-o takes the binary).
    # compile_only=True (-c) skips the §6 runtime and the `main` rule for
    # TEXT-pin sources without a main; the run-pair legs use the default
    # (the emitted text then carries the house runtime, as m1 links it).
    src = _write(_fresh(tag) + ".c", src_text)
    out = _fresh(tag)
    args = [sys.executable, "-m", "blcc"]
    if compile_only:
        args.append("-c")
    e = dict(os.environ, PYTHONPATH=REPO, PYTHONDONTWRITEBYTECODE="1")
    r = subprocess.run(args + [src, "-o", out, "--emit-asm"], cwd=REPO,
                       capture_output=True, text=True, timeout=600, env=e)
    assert r.returncode in (0, 3), \
        "blcc rc={}:\n{}".format(r.returncode, r.stderr[:600])
    return r.stdout


def _as(asm_text, tag):
    p = _fresh(tag) + ".S"
    _write(p, asm_text)
    o = _fresh(tag) + ".o"
    r = subprocess.run(["as", "--64", p, "-o", o], capture_output=True,
                       text=True, timeout=60)
    assert r.returncode == 0, "as failed:\n" + r.stderr
    return o


def _as_file(text, tag, ext=".S"):
    p = _fresh(tag) + ext
    _write(p, text)
    o = _fresh(tag) + ".o"
    r = subprocess.run(["as", "--64", p, "-o", o], capture_output=True,
                       text=True, timeout=60)
    assert r.returncode == 0, "as failed:\n" + r.stderr
    return o


def blcc_run(asm_text, tag, extra_objs=()):
    objs = [_as(asm_text, tag)] + list(extra_objs)
    out = _fresh(tag)
    r = subprocess.run(["ld", "-static", "-e", "_start", "-o", out] + objs,
                       cwd=REPO, capture_output=True, text=True, timeout=60)
    assert r.returncode == 0, "ld failed (blcc side):\n" + r.stderr
    p = subprocess.run([out], capture_output=True, text=True, timeout=60)
    return p.stdout, p.returncode


def gcc_run(src_text, tag, extra_srcs=()):
    src = _write(_fresh(tag) + ".c", src_text)
    rt = _as_file(RUNTIME_S, tag + "_rt")
    objs = [rt] + [_as_file(t, tag + "_t%d" % i)
                   for i, t in enumerate(extra_srcs)]
    out = _fresh(tag)
    r = subprocess.run(["gcc", "-O0", "-w", "-static", "-nostdlib",
                        "-ffreestanding", "-e", "_start",
                        "-o", out, src] + objs,
                       cwd=REPO, capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, "gcc link failed:\n" + r.stderr
    p = subprocess.run([out], capture_output=True, text=True, timeout=60)
    return p.stdout, p.returncode


def pair_exit(src_text, tag, want):
    """run-pair with exit-code law: both engines run, stdout byte-equal,
    exit codes equal EACH OTHER and equal the measured `want`."""
    asm = blcc_asm_text(src_text, tag)
    b_out, b_rc = blcc_run(asm, tag)   # blcc's own §6 runtime is emitted
    g_out, g_rc = gcc_run(src_text, tag)
    assert b_out == g_out, "stdout diverge:\nblcc={!r}\ngcc={!r}".format(b_out, g_out)
    assert b_rc == g_rc == want, "exit blcc={} gcc={} want={}".format(b_rc, g_rc, want)


# ---------------------------------------------------------------------------
# e01: THE door — the __BUG_ENTRY asm VERBATIM as the .i quotes it at
# arch/x86/entry/vdso/vma.c:49 (BUG_ON), base wall "constraint 'i' operand is
# not a compile-time constant ... found 'i'" at 49:512. Both asms of the BUG
# macro (bug_entry + the .discard.unreachable marker, whose `"i"(334)` already
# folded at base) ride together.

BUGT = """
struct bug_entry {
	int	entry_addr;
	unsigned int	file_offset;
	unsigned int	line;
	unsigned short	flags;
};
extern int cond;
"""


def test_m6c_e01_bug_entry_verbatim_twin(tmp_path):
    twin(tmp_path, "m6c_e01", BUGT + """
void f(void)
{
	if (cond)
		do { asm __inline volatile("1:\\t" ".byte 0x0f, 0x0b" "\\n"
			".pushsection __bug_table,\\"aw\\"\\n"
			"2:\\t" ".long " "1b" " - 2b" "\\t# bug_entry::bug_addr\\n"
			"\\t" ".long " "%c0" " - 2b" "\\t# bug_entry::file\\n"
			"\\t.word %c1" "\\t# bug_entry::line\\n"
			"\\t.word %c2" "\\t# bug_entry::flags\\n"
			"\\t.org 2b+%c3\\n"
			".popsection"
			: : "i" ("arch/x86/entry/vdso/vma.c"), "i" (49), "i" (0),
			    "i" (sizeof(struct bug_entry))); } while (0);
	if (cond)
		do { ({ asm volatile("%c0:\\n\\t"
			".pushsection .discard.unreachable\\n\\t"
			".long %c0b - .\\n\\t"
			".popsection\\n\\t" : : "i" (334)); }); } while (0);
}
""")


def test_m6c_e02_warn_flags_face_twin(tmp_path):
    # the WARN face: flags (1<<0)|((1<<1)|((9)<<8)) — the thread_info.h:163
    # WARN_ON_ONCE family (79 first-walls, the census's largest single site).
    twin(tmp_path, "m6c_e02", BUGT + """
void f(void)
{
	if (cond)
		do { asm __inline volatile("1:\\t" ".byte 0x0f, 0x0b" "\\n"
			".pushsection __bug_table,\\"aw\\"\\n"
			"2:\\t" ".long " "1b" " - 2b" "\\n"
			"\\t" ".long " "%c0" " - 2b" "\\n"
			"\\t.word %c1\\n\\t.word %c2\\n\\t.org 2b+%c3\\n"
			".popsection"
			: : "i" ("include/linux/thread_info.h"), "i" (163),
			    "i" ((1 << 0)|((1 << 1) | ((9) << 8))),
			    "i" (sizeof(struct bug_entry))); } while (0);
}
""")


# -- e03: plain-`%N` emission text pair (measured bstr2): BOTH engines print
# `$` + the pool label for "i"(string).
STR_PLAIN = """
extern int cond;
void f(void)
{
	if (cond)
		asm volatile("movq %0, %%rax" : : "i" ("file.c") : "rax");
}
"""


def test_m6c_e03_plain_imm_prints_dollar_label(tmp_path):
    twin(tmp_path, "m6c_e03", STR_PLAIN)
    s = tmp_path / "m6c_e03.c"
    gr = gcc(["-S", str(s), "-o", str(tmp_path / "m6c_e03.g.s")])
    assert gr.returncode == 0
    gtxt = tmp_path / "m6c_e03.g.s"
    gsrc = gtxt.read_text() if gtxt.exists() else ""
    bsrc = blcc_asm_text(STR_PLAIN, "m6c_e03t", compile_only=True)
    assert re.search(r"movq\s+\$\.LC\d+, %rax", gsrc), \
        "gcc text face moved (measured `movq $.LC0, %rax`):\n" + gsrc
    assert re.search(r"movq\s+\$\.LC\d+, %rax", bsrc), \
        "blcc must print the SAME `$label` form (L4 tuple arm, no new printer):\n" + bsrc


def test_m6c_e04_value_pair_plus_forms(tmp_path):
    # the VALUE law: `movq %1, %0` under "i"("abcdef" + 2) lands on the pool
    # byte 'c' (99) — '+' composes over the new base (measured `$.LCn+2`).
    pair_exit("""
int main(void)
{
    const char *p;
    asm volatile("movq %1, %0" : "=r"(p) : "i" ("abcdef" + 2));
    return p[0];
}
""", "m6c_e04", 99)


def test_m6c_e05_value_pair_index_form(tmp_path):
    # `&"tail"[2]` — the shipped Index arm over the new base (measured
    # `$.LC1+2`); "tail"[2] == 'i' (105).
    pair_exit("""
int main(void)
{
    const char *q;
    asm volatile("movq %1, %0" : "=r"(q) : "i" (&"tail"[2]));
    return q[0];
}
""", "m6c_e05", 105)


def test_m6c_e06_const_modifier_trio(tmp_path):
    # MEASURED trio (probe bmod): on "i"(string) gcc prints `%c0` ->
    # `.LC0`, `%s0` -> EMPTY (an immediate is not a symbol), `%P0` ->
    # `.LC0`. blcc pairs all three (the %s arm now rides the same law;
    # volume 0, measured). The template is `.long <form> - .` so the
    # output is assemblable on both sides.
    src = """
extern int cond;
void f(void)
{
	if (cond)
		asm volatile(".long %c0 - . ; .long %s0 - . ; .long %P0 - ."
		             : : "i" ("plain") : );
}
"""
    twin(tmp_path, "m6c_e06", src)
    s = tmp_path / "m6c_e06.c"
    gr = gcc(["-S", str(s), "-o", str(tmp_path / "m6c_e06.g.s")])
    assert gr.returncode == 0
    gsrc = (tmp_path / "m6c_e06.g.s").read_text()
    gl = [ln for ln in gsrc.splitlines() if re.search(r"\.long .* - \.", ln)]
    assert gl and re.search(r"\.long \.LC\d+ - \. ; \.long\s+- \. ; "
                            r"\.long \.LC\d+ - \.", gl[0]), \
        "gcc trio face moved (measured `.LC / <empty> / .LC`):\n" + "\n".join(gl)
    bsrc = blcc_asm_text(src, "m6c_e06t", compile_only=True)
    bl = [ln for ln in bsrc.splitlines() if re.search(r"\.long .* - \.", ln)]
    assert bl and re.search(r"\.long \.LC\d+ - \. ; \.long\s+- \. ; "
                            r"\.long \.LC\d+ - \.", bl[0]), \
        "blcc must print the identical trio (`.LC / <empty> / .LC`):\n" + "\n".join(bl)


def test_m6c_e07_pool_interning_one_home(tmp_path):
    # distinct strings get distinct labels; the SAME literal interns (the
    # shipped _str_label pool law — ONE home, asm operands ride it).
    src = """
extern int cond;
void f(void)
{
	if (cond)
		asm volatile("movq %0, %%rax" : : "i" ("one") : "rax");
	if (cond)
		asm volatile("movq %0, %%rax" : : "i" ("one") : "rax");
	if (cond)
		asm volatile("movq %0, %%rax" : : "i" ("two") : "rax");
}
"""
    twin(tmp_path, "m6c_e07", src)
    bsrc = blcc_asm_text(src, "m6c_e07t", compile_only=True)
    labs = re.findall(r"\$\.LC(\d+)", bsrc)
    assert len(labs) == 3 and labs[0] == labs[1] != labs[2], \
        "interning law broken (want a,a,b): {!r}\n{}".format(labs, bsrc)
    pool = re.findall(r"^\.LC(\d+):", bsrc, re.M)
    assert sorted(set(labs)) == sorted(pool, key=int)[:len(set(labs))] or \
        set(labs) <= set(pool), \
        "referenced labels must exist in the pool:\n" + bsrc


def test_m6c_e08_escaped_and_empty_strings(tmp_path):
    # escapes ride the pool bytes ("esc\\nline"[4] == 'l' == 108) and the
    # empty string is a legal one-byte pool entry (both engines exit with
    # p[0]+1 == 1 on a NUL-only pool object).
    pair_exit("""
int main(void)
{
    const char *p;
    asm volatile("movq %1, %0" : "=r"(p) : "i" ("esc\\nline"));
    return p[4];
}
""", "m6c_e08", 108)
    pair_exit("""
int main(void)
{
    const char *p;
    asm volatile("movq %1, %0" : "=r"(p) : "i" (""));
    return p[0] + 1;
}
""", "m6c_e08b", 1)


# -- e09..e12: postures the law must NOT move (or moves pair-LOUD).
def test_m6c_e09_string_under_n_stays_pair_loud(tmp_path):
    # 'n' is integer-only: gcc rc1 'impossible constraint' (bstr3); blcc's
    # S5/L4 sentence stands (base posture UNMOVED — pure-class gate keeps
    # strings out of the silent tuple pass-through).
    loud_pair(tmp_path, "m6c_e09", """
void f(void) { asm volatile("movq %0, %%rax" : : "n" ("str") : "rax"); }
""", "constraint 'n' operand is not a compile-time constant")


def test_m6c_e10_symbol_under_pure_n_pair_loud(tmp_path):
    # THE zero-volume-silent closure (measured bstr4/bstr6): a SYMBOL (or any
    # non-int tuple) under a PURE integer-only class was SILENT `$sym` at
    # base while gcc LOUDs 'impossible constraint'. Volume 0 (corpus+tests
    # grep census, this card) — closes now, pair LOUD. (RED at base: blcc
    # answered rc0 there.)
    loud_pair(tmp_path, "m6c_e10", """
extern long g;
void f(void) { asm volatile("movq %0, %%rax" : : "n" (&g) : "rax"); }
""", "constraint 'n' operand is not a compile-time constant")


def test_m6c_e11_alt_posture_unmoved(tmp_path):
    # W20b D2 UNMOVED: an ALTERNATIVE constraint keeps its shipped posture
    # (the fold answers none for a runtime param; the alt/slot arm takes the
    # reg) — the value pairs at run.
    pair_exit("""
long gp;
int main(void)
{
    long *p = &gp;
    long v = 7;
    asm volatile("movq %1, %0" : "=r"(v) : "ri"(p));
    return v == (long)&gp ? 3 : 4;
}
""", "m6c_e11", 3)


def test_m6c_e12_param_under_i_is_the_named_residual(tmp_path):
    # jump_label.h:25/:41 family (52 first-walls, the DOOR-2 RESIDUAL): the
    # non-constant PARAM under 'i' in an emitted copy — gcc LOUDs 'impossible
    # constraint' (bjentry probe), blcc LOUDs the S5/L4 sentence. The inline
    # lever is ANOTHER door (the W-P universe guard excludes asm-goto
    # bodies); this leg pins the pair-LOUD law so the residual can never be
    # silently folded away.
    loud_pair(tmp_path, "m6c_e12", """
struct static_key { char enabled; };
extern int cond;
static inline int arch_static_branch(struct static_key *key, int branch)
{
	__asm__ __volatile__("1:\\n"
		".pushsection __jump_table,  \\"aw\\" \\n\\t"
		" .align 8 \\n\\t"
		" .long 1b - . \\n\\t"
		" .quad" " %c0 - .\\n\\t"
		".popsection \\n\\t"
		: :  "i" (key) : );
	return 0;
}
int use(struct static_key *k) { return cond ? arch_static_branch(k, 0) : 1; }
""", "constraint 'i' operand is not a compile-time constant")
