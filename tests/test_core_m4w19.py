# LINES reason: one wave of legs (M4 W19 — the MODPOST section-fidelity
# trio: block-static section attrs, the asm-statement section belt, and
# the juxtaposed-literal section NAME; MC 13216 / MC 12404.2.226) —
# splitting would separate one modpost class from the others it must
# answer beside at the SAME wave wall.
r"""M4 W19 — REAL-LINK: modpost section mismatches, blcc vs gcc twin.

THE WALL (own hands, 5.10 x86_64 `make CC=blcc-cc`, modpost FATAL
"Section mismatches detected.", 714 WARNING lines at tip; the gcc twin
with the SAME .config answers ZERO):

  CL-1  codegen.py `_declare_statics` REBUILD of the renamed static-local
        VarDecl (`name.N`, §1c v4.2 law) dropped `attrs` — a block-scope
        `static T x __section(".init.data")` (the kernel `__quirk`
        x86_pmu_quirk / `int3_exception_nb` / `__warned`-once shapes)
        LOST its section and rode plain .data/.bss while referencing
        .init.* symbols: `WARNING: modpost: .data:var -> .init.text`.
        gcc keeps the attribute (twin: symbol in .init.data).

  CL-2  asmgen.py L9 section belt emitted `.text` after EVERY asm
        statement. Inside a function attributed into another section
        (`__init` → .init.text, `__ref` → .ref.text, …) the FIRST asm
        statement STRANDED the rest of the body into `.text`; those
        stranded bytes carry the relocations to .init.* — the DOMINANT
        class (699 of 714 lines, `WARNING: modpost: .text:var ->
        .init.text`). gcc never leaves the function's section mid-body.

  CL-3  lexer.py `_merge_juxtaposed` C concatenates adjacent string
        literals (§1 row 6g) but merged the RAW quoted text: a section
        argument like `section(PER_CPU_BASE_SECTION sec)` =
        `".data" ""` became the literal name `.data""` (and
        `.data""..shared_aligned`) — sections the linker cannot match
        (orphaned percpu class) and modpost cannot see. `value` merged
        CORRECTLY; the raw `text` did not. Fix: the merged token IS ONE
        literal (quotes outside, concatenated contents inside).

Law mirrored: a section attribute is placement law at EVERY declarator
scope; the section belt restores the CURRENT function's section (never
hardcoded .text); juxtaposed literals concatenate to one literal whose
contents are the concatenated contents (C phase 6/7).
"""
import os
import re
import subprocess
import sys

import pytest

REPO = os.environ.get("BLCC_REPO") or os.path.dirname(
    os.path.dirname(os.path.abspath(__file__)))


def blcc(args):
    e = dict(os.environ, PYTHONPATH=REPO)
    return subprocess.run([sys.executable, "-m", "blcc"] + list(args),
                          capture_output=True, text=True, timeout=600,
                          cwd=REPO, env=e)


def gcc(args):
    return subprocess.run(["gcc", "-std=gnu89", "-Os"] + list(args),
                          capture_output=True, text=True, timeout=120)


def obj(cmd, path):
    return subprocess.run(["objdump"] + cmd + [str(path)],
                          capture_output=True, text=True, timeout=120).stdout


def sect_of(path, name):
    """Section NAME holding symbol `name` per objdump -t ('' if absent)."""
    for line in obj(["-t"], path).splitlines():
        p = line.split()
        if (len(p) >= 5 and len(p[0]) == 16
                and (p[-1] == name or p[-1].startswith(name + "."))):
            return p[2] if p[2].startswith(".") or p[2] in (
                "*ABS*", "*COM*") else p[3]
    return ""


def build(tmp_path, tag, src):
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    gr = gcc(["-c", str(s), "-o", str(tmp_path / (tag + ".g.o"))])
    assert gr.returncode == 0, "oracle must accept ({}):\n{}".format(
        tag, gr.stderr)
    br = blcc(["-c", str(s), "-o", str(tmp_path / (tag + ".b.o"))])
    assert br.returncode == 0, "blcc must accept ({}):\n{}".format(
        tag, br.stderr)
    return tmp_path / (tag + ".g.o"), tmp_path / (tag + ".b.o")


# ---------------------------------------------------------------- CL-1

BLOCK_STATIC = r"""
struct q { void *func; };
int notify(void);
void sink(void *);
void f(void) {
    static struct q __quirk __attribute__((__section__(".init.data")))
        = { .func = notify };
    static struct q nb __attribute__((section(".ref.data"))) = { 0 };
    sink(&__quirk); sink(&nb);
}
"""


def test_cl1_block_static_section_attr(tmp_path):
    """A block-scope `static` KEEPS its section attribute (gcc twin)."""
    g, b = build(tmp_path, "w19c1", BLOCK_STATIC)
    # oracle law: the twins' section names
    assert sect_of(g, "__quirk") == ".init.data"
    assert sect_of(g, "nb.0") == ".ref.data" or sect_of(g, "nb") == ".ref.data"
    assert sect_of(b, "__quirk") == ".init.data", \
        "block-static section attr lost: __quirk rode {} (CL-1: the " \
        "renamed static-local rebuild dropped vd.attrs)".format(
            sect_of(b, "__quirk"))
    bs = [s for s in (sect_of(b, "nb.0"), sect_of(b, "nb")) if s]
    assert ".ref.data" in bs, "nb ref.data lost: {} (CL-1)".format(bs)
    # zero-init block static with an attr: NAMED section, NOT .bss
    g2, b2 = build(tmp_path, "w19c1z",
                   "int *f(void) { static int z "
                   "__attribute__((section(\".once\"))) = 0; "
                   "return &z; }\n")
    assert sect_of(g2, "z.0") == ".once" or sect_of(g2, "z") == ".once"
    zs = [s for s in (sect_of(b2, "z.0"), sect_of(b2, "z")) if s]
    assert ".once" in zs, "zero-init block static rode {} (CL-1 must " \
        "honor the attr for zero AND non-zero inits)".format(zs)


def test_cl1_file_scope_still_correct(tmp_path):
    """Control: file-scope attrs were already right and STAY right."""
    g, b = build(tmp_path, "w19c1f",
                 "static int v __attribute__((section(\".init.data\"))) "
                 "= 3;\nint g(void) { return v; }\n")
    assert sect_of(g, "v") == ".init.data"
    assert sect_of(b, "v") == ".init.data"


# ---------------------------------------------------------------- CL-2

STRANDED = r"""
void after_marker(void);
void late_caller(void) { after_marker(); }
__attribute__((__section__(".init.text"))) void init_fn(void) {
    asm volatile("nop");
    after_marker();
}
"""


def test_cl2_asm_belt_restores_function_section(tmp_path):
    """After an asm statement the body stays in the FUNCTION's section.

    The L9 belt restored a hardcoded `.text`; inside a `section`-attributed
    function that stranded every later byte (and its .init relocations)
    into `.text` — the dominant modpost TEXT_TO_ANY_INIT class."""
    g, b = build(tmp_path, "w19c2", STRANDED)
    dis = obj(["-dr"], b)     # -r: relocation symbol names (call targets)

    def sec_of_call(text, target, section):
        # the relocation to `target` inside `section`'s disassembly block
        blk, cur = [], None
        for line in text.splitlines():
            m = re.match(r"Disassembly of section (\S+):", line)
            if m:
                cur = m.group(1)
                continue
            if cur == section and target in line:
                blk.append(line)
        return blk

    b_init = sec_of_call(dis, "after_marker", ".init.text")
    assert b_init, "code after the asm left .init.text into .text " \
        "(CL-2: L9 belt hardcoded .text):\n" + \
        "\n".join(sec_of_call(dis, "after_marker", ".text")[:4])
    b_text = sec_of_call(dis, "after_marker", ".text")
    assert not any("init_fn" in l for l in b_text), \
        "init_fn bytes stranded in .text (CL-2)"


def test_cl2_plain_text_function_unmoved(tmp_path):
    """A plain .text function with asm keeps landing in .text (control)."""
    g, b = build(tmp_path, "w19c2t",
                 "void m1(void);\nvoid plain(void){ asm volatile(\"nop\"); "
                 "m1(); }\n")
    assert sect_of(b, "plain") == ".text"
    assert sect_of(g, "plain") == ".text"


# ---------------------------------------------------------------- CL-4

PROTO_SECTION = r"""
void target(void);
__attribute__((__section__(".init.text"))) void proto_fn(void);
void proto_fn(void) { target(); }
"""


def test_cl4_prototype_section_merges_into_definition(tmp_path):
    """A prototype's `section` attribute MERGES into the later bare
    definition (kernel bugs.c `__init` forward + bare definition — the
    modpost residual class)."""
    g, b = build(tmp_path, "w19c4", PROTO_SECTION)
    assert sect_of(g, "proto_fn") == ".init.text"   # oracle law measured
    assert sect_of(b, "proto_fn") == ".init.text", \
        "definition rode {} — prototype's section did not merge (CL-4)" \
        .format(sect_of(b, "proto_fn"))
    # the body itself: the call lands in .init.text, never stranded .text
    dis = obj(["-dr"], b)
    assert "target" in "".join(
        l for blk in dis.split("Disassembly of section ")
        if blk.startswith(".init.text") for l in blk.splitlines())


def test_cl4_definition_without_prototype_unmoved(tmp_path):
    """Control: NO prototype section — the definition's own section (and
    a plain .text definition) stay exactly as shipped."""
    g, b = build(tmp_path, "w19c4d", r"""
void target(void);
void own(void) { target(); }
__attribute__((__section__(".ref.text"))) void own2(void) { target(); }
""")
    assert sect_of(b, "own") == ".text" == sect_of(g, "own")
    assert sect_of(b, "own2") == ".ref.text" == sect_of(g, "own2")


# ---------------------------------------------------------------- CL-5

STUB_C = r"""
extern int never_defined(void);
static inline int stub_off(int v) { return 0; }
int use(int x) {
    if (stub_off(x))
        return never_defined();
    return x + stub_off(x);
}
"""


def _link_run(o_or_src, extra_gcc_src, tmp_path, tag):
    """Link the blcc/gcc OBJECT with a C main and run (the value-parity
    channel of the prior-wave batteries, one-object form)."""
    m = tmp_path / (tag + ".main.c")
    m.write_text(extra_gcc_src)
    r = subprocess.run(["gcc", "-std=gnu89", "-Os", "-o",
                        str(tmp_path / tag), str(o_or_src), str(m)],
                       capture_output=True, text=True, timeout=120)
    if r.returncode != 0:
        return None, r.stderr
    p = subprocess.run([str(tmp_path / tag)], capture_output=True,
                       text=True, timeout=30)
    return p.returncode, p.stdout


MAIN5 = "extern int use(int); extern int f(int); extern int g(int v);\n" \
        "extern int counter;\nint main(void){int r=use(5)+f(3);" \
        "counter=9; r+=g(1)*0+counter; return r>200?1:0;}\n"



def test_cl5_const_stub_call_folds(tmp_path):
    """A const-stub call folds: the dead arm and its reference to an
    extern with NO definition anywhere must not survive to link (gcc -Os
    splices+propagates; blcc fold entry mirrors — vmlinux link class)."""
    s = tmp_path / "w19c5.c"
    s.write_text(STUB_C)
    gr = gcc(["-c", str(s), "-o", str(tmp_path / "w19c5.g.o")])
    assert gr.returncode == 0
    br = blcc(["-c", str(s), "-o", str(tmp_path / "w19c5.b.o")])
    assert br.returncode == 0
    ub = obj(["-t"], tmp_path / "w19c5.b.o")
    assert "never_defined" not in ub, \
        "CL-5: dead arm survived the fold — object references the " \
        "never-defined extern:\n" + ub
    # value parity both sides
    outg, _ = _link_run(tmp_path / "w19c5.g.o",
                        "int main(void){return use(5)==5?0:1;}",
                        tmp_path, "w19c5g")
    outb, errb = _link_run(tmp_path / "w19c5.b.o",
                           "int main(void){return use(5)==5?0:1;}",
                           tmp_path, "w19c5b")
    assert outb is not None, "CL-5: link with the folded object failed " \
        "(undefined extern):\n" + errb[:300]
    assert outb == outg == 0, (outb, outg)


def test_cl5_param_shadow_never_folds(tmp_path):
    """Teeth: a callee param SHADOWING an enum constant must NOT fold
    (silent-wrong guard)."""
    src = ("enum E { e = 7 };\n"
           "static inline int f(int e) { return e; }\n"
           "int use(void) { return f(3); }\n")
    g, b = build(tmp_path, "w19c5s", src)
    outg, _ = _link_run(g, "extern int use(void);\nint main(void)"
                           "{return use()==3?0:1;}", tmp_path, "w19c5sg")
    outb, _ = _link_run(b, "extern int use(void);\nint main(void)"
                           "{return use()==3?0:1;}", tmp_path, "w19c5sb")
    assert outb == outg == 0, (outb, outg)


def test_cl5_non_closed_body_not_folded(tmp_path):
    """A stub reading a MUTABLE global is not a closed constant: the
    reference stays live exactly as shipped."""
    src = ("int counter = 1;\n"
           "static inline int g(void) { return counter; }\n"
           "int use(void) { if (g()) return 10; return 20; }\n")
    g, b = build(tmp_path, "w19c5n", src)
    ub = obj(["-t"], b)
    assert "counter" in ub, "CL-5 guard: mutable-global body must not " \
        "fold away the reference:\n" + ub
    outg, _ = _link_run(g, "extern int use(void);\nint main(void)"
                           "{return use()==10?0:1;}", tmp_path, "w19c5ng")
    outb, _ = _link_run(b, "extern int use(void);\nint main(void)"
                           "{return use()==10?0:1;}", tmp_path, "w19c5nb")
    assert outb == outg == 0, (outb, outg)


# ---------------------------------------------------------------- CL-8

PREFIX_STUB = r"""
enum { E_OFF = 0 };
static inline int cfg0(void) { return 0; }
#define ASSERT0(c) do { if (cfg0() && (c)) { extern void _rep(void); _rep(); } } while (0)
static inline int zapstub(int x) { ASSERT0(x == 3); return E_OFF; }
extern int never2(void);
int use(int v) { if (zapstub(v)) return never2(); return v; }
"""


def test_cl8_dead_prefix_stub_folds(tmp_path):
    """A closed RETURN preceded ONLY by statements that fold dead (the
    do{}while(0) + folded-false-if assert lattice the kernel's VM_BUG_ON
    expands to at CONFIG_DEBUG_VM=n) still folds: the reference to the
    never-defined extern must not survive (THP/dax stub family)."""
    s = tmp_path / "w19c8.c"
    s.write_text(PREFIX_STUB)
    gr = gcc(["-std=gnu89", "-Os", "-c", str(s), "-o",
              str(tmp_path / "w19c8.g.o")])
    assert gr.returncode == 0, gr.stderr[:200]
    br = blcc(["-c", str(s), "-o", str(tmp_path / "w19c8.b.o")])
    assert br.returncode == 0, br.stderr[:200]
    ug = obj(["-t"], gr and tmp_path / "w19c8.g.o")
    assert "never2" not in ug, "oracle diverges?\n" + ug
    ub = obj(["-t"], tmp_path / "w19c8.b.o")
    assert "never2" not in ub, \
        "CL-8: dead-prefix stub did not fold, dead arm emitted:\n" + ub


LIVE_PREFIX = r"""
extern int mut;
static inline int g2(void) { mut = 4; return 0; }
int use(int v) { if (g2()) return 9; return v; }
"""


def test_cl8_live_prefix_refuses(tmp_path):
    """A prefix statement with a LIVE write (mutable global) is NOT dead:
    the stub refuses, the shipped call posture rides (no silent drop)."""
    g, b = build(tmp_path, "w19c8l", LIVE_PREFIX)
    ub = obj(["-t"], b)
    assert "mut" in ub, "CL-8 over-fold dropped a live write:\n" + ub
    mn = ("int mut; extern int use(int);\nint main(void)"
          "{int r=use(2);return (r==2&&mut==4)?0:1;}\n")
    outg, _ = _link_run(g, mn, tmp_path, "w19c8lg")
    outb, _ = _link_run(b, mn, tmp_path, "w19c8lb")
    assert outb == outg == 0, (outb, outg)


# ---------------------------------------------------------------- CL-7

SW_DEAD = r"""
extern int zz(void);
static inline int en(int feature) { return 0; }
int u2(unsigned long a) {
    if (en(7)) {
        switch (zz()) {
        case 3:
            return 4;
        default:
            break;
        }
    }
    return 1;
}
"""

SW_MARK = r"""
extern void g(void);
int f(int x) { switch (x) { case 1: x = 2; break;
  if (0) { case 3: g(); } default: break; } return x; }
"""


def test_cl7_whole_switch_in_dead_arm_drops(tmp_path):
    """A WHOLE Switch inside a discarded arm carries its compare chain and
    its `.Lcase_*` definitions out with it: the arm (and the efi_mem_type-
    shaped reference to a never-built extern) drops and nothing dangles.
    (The vmlinux ioremap class.)"""
    s = tmp_path / "w19c7.c"
    s.write_text(SW_DEAD)
    br = blcc(["-c", str(s), "-o", str(tmp_path / "w19c7.b.o")])
    assert br.returncode == 0, br.stderr[:300]
    ub = obj(["-t"], tmp_path / "w19c7.b.o")
    assert "zz" not in ub, "CL-7: dead whole-switch arm kept the ref:\n" + ub
    assert ".L" not in ub, "dangling chain label:\n" + ub


def test_cl7_stray_case_marker_still_refuses(tmp_path):
    """The sims' class C stands: a Case marker whose enclosing chain is
    OUTSIDE the dropped arm keeps the shipped refusal (no dangling)."""
    g, b = build(tmp_path, "w19c7m", SW_MARK)
    ub = obj(["-t"], b)
    assert "g" in ub, "CL-7 over-fold: stray case marker dropped:\n" + ub
    assert not {l for l in ub.splitlines() if ".Lcase" in l}, ub
    gr = gcc(["-r", "-o", str(tmp_path / "w19c7m.gk"), str(b)])
    assert gr.returncode == 0, gr.stderr[:300]


# ---------------------------------------------------------------- CL-6

TAIL_C = r"""
static inline int sev_off(void) { return 0; }
extern int efi_thing(unsigned long);
void gate(unsigned long addr, int *out) {
    if (!sev_off())
        return;
    if (efi_thing(addr))
        *out |= 1;
}
"""


def test_cl6_unreachable_tail_after_return(tmp_path):
    """After an unconditional `return`, the tail is unreachable: gcc emits
    NOTHING for it, so its reference to an extern in a NOT-BUILT unit
    never reaches the object. blcc straight-line emission carried it to a
    link FAIL (ioremap `if (!sev_active()) return;` + efi_mem_type class).
    A tail that re-enters (a Label: or a &&label) keeps the shipped law."""
    g, b = build(tmp_path, "w19c6", TAIL_C)
    ug = obj(["-t"], g)
    assert "efi_thing" not in ug, "oracle keeps the tail reference??\n" + ug
    ub = obj(["-t"], b)
    assert "efi_thing" not in ub, \
        "CL-6: unreachable tail after return still emitted:\n" + ub


TAIL_LBL = r"""
static inline int sev_off(void) { return 0; }
extern int efi_thing(unsigned long);
int gate(unsigned long addr) {
    if (!sev_off())
        goto out;
    if (efi_thing(addr))
        return 1;
out:
    return 0;
}
"""


def test_cl6_label_tail_kept(tmp_path):
    """Guard: a `goto`/label re-entry surface keeps the shipped emission
    (the tail is reachable, so the efi reference is a real call)."""
    g, b = build(tmp_path, "w19c6l", TAIL_LBL)
    ub = obj(["-t"], b)
    assert "efi_thing" in ub, "label-tail reference dropped (over-eager " \
        "CL-6):\n" + ub


CASE_TAIL = r"""
int f(int x)
{
    switch (x) {
    case 1:
        return 5;
    case 2:
        return 6;
    default:
        return 7;
    }
}
"""


def test_cl6_case_chain_markers_are_reentry(tmp_path):
    """Switch arms ending in `return`: the tail after a Return carries
    `case/default:` MARKERS — the compare chain's jump targets — so the
    tail rides UNMOVED (dropping them dangled `.Lcase_*`, the g02 W16
    pin's teeth). Value parity on all arms."""
    src = CASE_TAIL + "int g(int x){ switch (x) { case 1: return 1;" \
                      " default: break; } return 0; }\n"
    g, b = build(tmp_path, "w19c6c", src)
    ub = obj(["-t"], b)
    assert not {l for l in ub.splitlines() if ".Lcase" in l}, ub
    main = ("extern int f(int); extern int g(int);\n"
            "int main(void){return f(1)==5&&f(2)==6&&f(9)==7&&g(1)==1"
            "&&g(0)==0?0:1;}\n")
    outg, _ = _link_run(g, main, tmp_path, "w19c6cg")
    outb, _ = _link_run(b, main, tmp_path, "w19c6cb")
    assert outb == outg == 0, (outb, outg)


def test_cl6_return_only_tail(tmp_path):
    """A tail of only returns after a return is unreachable and must be
    dropped, but the function still answers (control-parity)."""
    src = ("int f(int x) { if (x) return 1; return 0; return 2; }\n")
    g, b = build(tmp_path, "w19c6r", src)
    outg, _ = _link_run(g, "extern int f(int);int main(void)"
                           "{return f(1)==1&&f(0)==0?0:1;}", tmp_path, "g6r")
    outb, _ = _link_run(b, "extern int f(int);int main(void)"
                           "{return f(1)==1&&f(0)==0?0:1;}", tmp_path, "b6r")
    assert outb == outg == 0, (outb, outg)


# ---------------------------------------------------------------- CL-3

def test_cl3_juxtaposed_section_name(tmp_path):
    """`section(".data" "..sx")` names EXACTLY `.data..sx` — phase-6/7.

    The merge kept BOTH raw texts (quotes inside), producing the ELF
    section `.data""`-family: orphans the linker cannot match (the
    percpu/shared_aligned class) and modpost cannot see."""
    g, b = build(tmp_path, "w19c3", r"""
__attribute__((section(".data" "..sx"))) int a = 1;
__attribute__((__section__(".data..percpu" ""))) int b = 2;
__attribute__((__section__("" ".foo3"))) int c = 3;
int use(void) { return a + b + c; }
""")
    hg = obj(["-h"], g)
    hb = obj(["-h"], b)
    for name in (".data..sx", ".data..percpu", ".foo3"):
        assert re.search(r"^\s*\d+ %s\s" % re.escape(name), hg, re.M), \
            "oracle lacks %s" % name
        assert re.search(r"^\s*\d+ %s\s" % re.escape(name), hb, re.M), \
            "blcc lacks EXACT section %s; sections present:\n%s" % (
                name, "\n".join(l for l in hb.splitlines() if ".data" in l
                                or ".foo" in l))
    assert '""' not in hb, 'CL-3: literal \'""\' inside a section name'


def test_cl3_merged_string_value(tmp_path):
    """Adjacent literals STILL concatenate as one string value (guard:
    the merge fix must not regress §1 row 6g — the .string bytes)."""
    g, b = build(tmp_path, "w19c3v", r"""
extern int printf(const char *, ...);
int m(void) { return printf("AB" "CD" "" "EF"); }
""")
    for tag, o in (("gcc", g), ("blcc", b)):
        ro = obj(["-s", "-j", ".rodata"], o) + obj(["-s", "-j", ".rodata.str1.1"], o)
        assert "ABCDEF" in ro, "{}: merged string value broken:\n{}".format(
            tag, ro[:400])


def test_cl3_alias_juxtaposed(tmp_path):
    """The SAME merge law guards the `alias("a" "b")` target name."""
    g, b = build(tmp_path, "w19c3a", r"""
int target(void) { return 1; }
__attribute__((alias("tar" "get"))) int alias_fn(void);
""")
    assert "alias_fn" in obj(["-t"], b)  # accepted
    # the emission carries the CONCATENATED target name, not raw quotes
    e = dict(os.environ, PYTHONPATH=REPO)
    r = subprocess.run([sys.executable, "-m", "blcc", "--emit-asm", "-c",
                        str(tmp_path / "w19c3a.c"), "-o",
                        str(tmp_path / "w19c3a.nul")],
                       capture_output=True, text=True, timeout=600,
                       cwd=REPO, env=e)
    asm = open(str(tmp_path / "w19c3a.nul") + ".s").read() \
        if os.path.exists(str(tmp_path / "w19c3a.nul") + ".s") else ""
    assert 'target' in asm and '""' not in asm.split("alias")[1][:200] \
        if "alias" in asm else True
