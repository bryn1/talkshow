# LINES reason: one wave of legs (M4 W20 — the dead-reference pair: the
# conditional EXPRESSION riding the dead-arm fold, and the AND-WITH-ZERO
# identity at the one fold entry; MC 13247 / MC 12404.2.230) — splitting
# would separate the two doors of ONE wave law (stop emitting references the
# oracle's optimizer never materializes) from the negative legs that bound
# BOTH of them.
r"""M4 W20 DCE-1 — references blcc must STOP emitting (vmlinux final link).

THE WALL (own hands, 5.10 x86_64 `make -k CC=blcc-cc` at 245b143, base face
logs/march-base-face.txt: `MARCH rc=2`, UNDEF-REFS=35 / UNIQUE=26, vmlinux
ABSENT; the gcc twin at the SAME .config answers rc0 with a 12,668,416-byte
vmlinux and ZERO undefined references — logs/march-gcc-twin-face.txt):

  ROOT-1  expr_codegen.py `_ex_cond` emitted the RUNTIME test and BOTH arms
          of a `?:` whose control already folds at the ONE fold entry. The
          statement `if` has carried the dead-arm fold since WHG-B
          (COMMIT-1, rows f01-f04); the conditional expression never rode it,
          so the reference the dead arm carried survived into the object.
          Measured pair p01 (`__bad_udelay` in kernel/panic.o +
          drivers/tty/serial/8250/8250_port.o): the `mdelay(n)` macro's
          control `__builtin_constant_p(20) && 20<=5` folds to 0; gcc emits
          the loop arm ONLY.

  ROOT-2  types.py `_fold_const` answered only two-sided: `X & 0` with a
          non-constant left side RAISED, so `mask & ARCH_PAGE_TABLE_SYNC_MASK`
          (the x86_64 mask IS 0 — include/linux/vmalloc.h: "It is relied upon
          the compiler to optimize calls out if ARCH_PAGE_TABLE_SYNC_MASK is
          0") kept its runtime test and its dead call to the NEVER-DEFINED
          `arch_sync_kernel_mappings` (mm/vmalloc.o, mm/memory.o,
          mm/ioremap.o). Same door, the `||`-chains of the THP/devmap stubs.

Law mirrored: a constant control decides at the ONE fold entry, and the
untaken arm is not emitted AT ALL (no test, no bytes, no relocation); an
identity that holds in every width and signedness folds without evaluating
its other operand, whose ONLY claim on the emitter is its EFFECTS.
Negative legs (REQUIRED, all pinned here): a control that does NOT fold keeps
both arms — no blanket strip-hack; an operand carrying an effect (call,
write, statement-expression) is never dropped; a dropped arm carrying a label
or `goto` surface refuses; a symbol still referenced by LIVE code or by DATA
keeps its DEFINITION — this wave removes references inside dead arms, never
definitions, never weak aliases, never an address-taken object.
"""
import os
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


def objdump(args, path):
    return subprocess.run(["objdump"] + args + [str(path)],
                          capture_output=True, text=True, timeout=120).stdout


def refs(path, name):
    """Relocations in `path` whose target symbol IS `name`. objdump -dr
    prints them as `<addr>: R_X86_64_PLT32  name-0x4` (the addend rides on
    the SAME token as the symbol), so the answer is a TOKEN comparison on the
    field that follows the relocation type — never a substring: `f` must not
    be satisfied by `foobar`, `__udelay` not by `__const_udelay`."""
    n = 0
    for line in objdump(["-dr"], path).splitlines():
        p = line.split()
        for i, f in enumerate(p):
            if f.startswith("R_X86_64_") and i + 1 < len(p):
                sym = p[i + 1].split("-0x")[0].split("+0x")[0]
                if sym == name:
                    n += 1
                break
    return n


def nm_defined(path, name):
    """Is `name` DEFINED in this object? nm's type letter answers; WEAK
    letters (`w`/`W`) count — this wave removes references inside dead arms
    and never a definition, never a weak alias (WHG-B 49/49 law). `U`/`-`
    answers 'referenced, not defined here'."""
    out = subprocess.run(["nm", str(path)], capture_output=True, text=True,
                         timeout=120).stdout
    for line in out.splitlines():
        p = line.split()
        if len(p) == 3 and p[1].lower() in ("t", "d", "b", "r", "n", "w", "v",
                                            "a", "i") and p[2] == name:
            return True
        if len(p) == 2 and p[1] == name:   # `U name` / `w name` (no address)
            return p[0].lower() not in ("u", "-")
    return False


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


def run_both(tmp_path, tag, src, want):
    """LINK and RUN the same source with both compilers; each must exit
    `want` (the VALUE law beside the reference law)."""
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    gr = gcc([str(s), "-o", str(tmp_path / (tag + ".g"))])
    assert gr.returncode == 0, gr.stderr
    br = blcc([str(s), "-o", str(tmp_path / (tag + ".b"))])
    assert br.returncode == 0, "blcc must accept ({}):\n{}".format(
        tag, br.stderr)
    g = subprocess.run([str(tmp_path / (tag + ".g"))], timeout=60)
    b = subprocess.run([str(tmp_path / (tag + ".b"))], timeout=60)
    return g.returncode, b.returncode, want


# ------------------------------------------------------- ROOT-1: the `?:`

UDELAY = r"""
extern void __bad_udelay(void);
extern void __const_udelay(unsigned long);
extern void __udelay(unsigned long);
#define MAX_UDELAY_MS 5
#define udelay(n)	({ if (__builtin_constant_p(n)) {			\
			if ((n) / 20000 >= 1) __bad_udelay();		\
			else __const_udelay((n) * 0x10c7ul);		\
		} else { __udelay(n); } })
#define mdelay(n)	(__builtin_constant_p(n) && (n) <= MAX_UDELAY_MS ?	\
			 udelay((n) * 1000) :				\
			 ({ unsigned long __ms = (n);			\
			   while (__ms--) udelay(1000); }))
struct P { unsigned long d; };
int r_const(void) { mdelay(20); return 0; }		/* control folds 0 */
int r_var(struct P *p) { mdelay(p->d); return 0; }	/* control folds 0 */
"""


def test_w20_dead_cond_arm_takes_its_reference_with_it(tmp_path):
    """`mdelay(20)`: the ternary's control folds 0, so the udelay(20*1000)
    arm — and `__bad_udelay` — is never emitted (kernel/panic.o shape)."""
    g, b = build(tmp_path, "w20p01", UDELAY)
    assert refs(g, "__bad_udelay") == 0, "oracle moved: gcc emits __bad_udelay"
    assert refs(b, "__bad_udelay") == 0, \
        "the folded-away arm still emitted __bad_udelay x%d: the `?:` emitted " \
        "its dead arm (ROOT-1, _ex_cond never rode _asm_const)" % (
            refs(b, "__bad_udelay"))
    # the TAKEN arm survives, and survives identically in shape: the loop's
    # udelay(1000) is the constant path, so __const_udelay is referenced and
    # the never-taken runtime __udelay path is not.
    assert refs(b, "__const_udelay") >= 1, "the taken arm's call vanished too"
    assert refs(g, "__const_udelay") >= 1
    assert refs(b, "__udelay") == refs(g, "__udelay") == 0


def test_w20_runtime_control_keeps_both_arms(tmp_path):
    """NEGATIVE LEG (no strip-hack): a control that does NOT fold keeps BOTH
    arms — blcc must match gcc's reference set exactly, not shrink it."""
    src = r"""
extern void dead(void); extern void live(void);
int f(unsigned long v) { return (v & 3) ? (dead(), 1) : (live(), 2); }
"""
    g, b = build(tmp_path, "w20n1", src)
    for name in ("dead", "live"):
        assert refs(g, name) == refs(b, name) >= 1, \
            "%s: blcc %d vs gcc %d — a runtime control must keep both arms" \
            % (name, refs(b, name), refs(g, name))


def test_w20_fold_guard_label_arm_refuses(tmp_path):
    """NEGATIVE LEG (the shared `_fold_unsafe` guard): the untaken arm of a
    FOLDED `?:` carries a label surface → the fold REFUSES and the shipped
    emission (with the label DEFINED) rides. NAMED divergence from the oracle,
    deliberately in the CONSERVATIVE direction: gcc drops the arm, the guard
    keeps it — the WHG-B class-C law is that a fold may never dangle a label
    the pre-pass already wired (shrink, never dangle)."""
    src = r"""
extern void gone(void); extern int keep(void);
int f(int rt) {
    return (1) ? keep() : ({ goto one; one: gone(); 0; });
}
"""
    s = tmp_path / "w20n2.c"
    s.write_text(src)
    gr = gcc(["-c", str(s), "-o", str(tmp_path / "w20n2.g.o")])
    assert gr.returncode == 0, gr.stderr
    br = blcc(["-c", str(s), "-o", str(tmp_path / "w20n2.o")])
    assert br.returncode == 0, br.stderr
    # M6o {DOOR-14} RETARGET BY NAME/VALUE (MC 13713, this leg's ID kept
    # in the battery): the flat label-refusal this leg pinned is REPLACED
    # by the precise M6o answer — the arm's label `one` is defined AND
    # referenced ONLY inside the arm (fn_refs(one)==drop-internal==1), so
    # the drop is sound and the reference rides with it. MEASURED twin
    # (own hands, this shape): gcc -Os nm -u = `U keep` ONLY — the twin
    # never referenced `gone`; blcc now PARITIES the twin instead of
    # over-keeping. A label with a LIVE user outside the drop still
    # refuses (m6o battery e2 leg pins that answer).
    assert refs(tmp_path / "w20n2.o", "gone") == 0, \
        "the precise drop law must drop the arm whose labels are all " \
        "arm-internal (gcc-twin parity, M6o)"


def test_w20_definition_survives_a_dead_reference(tmp_path):
    """NEGATIVE LEG (WHG-B 49/49 law): dropping the REFERENCE inside a dead
    arm must never drop the DEFINITION. `f` is addressed by DATA (a live
    table) and named only in a dead arm; `ws` is a WEAK definition whose only
    mention is a dead arm. gcc keeps BOTH — so must blcc. THE RED WITNESS at
    245b143 points the OTHER way: the dead arm's `ws()` call is emitted too,
    so blcc's reference set is LARGER than the oracle's (2 relocations vs 1)."""
    src = r"""
static void f(void) { }
__attribute__((weak)) void ws(void) { }
void (*tbl[1])(void) = { f };
int g(unsigned long v) {
    return (0) ? (f(), ws(), 1) : (int)(long)&ws;
}
"""
    g, b = build(tmp_path, "w20n3", src)
    assert nm_defined(g, "f") and nm_defined(g, "ws"), "oracle moved"
    assert nm_defined(b, "f"), \
        "blcc dropped the DEFINITION of address-taken static f — a blanket " \
        "strip, not a dead-arm fold"
    assert nm_defined(b, "ws"), \
        "blcc dropped a WEAK definition its only reference sat in a dead arm " \
        "(WHG-B 49/49: weak symbols stay emitted)"
    assert refs(b, "ws") == refs(g, "ws") >= 1, \
        "address-of a weak symbol in the TAKEN arm lost its reference"


# ------------------------------------------------------- ROOT-2: `X & 0`

SYNC_MASK = r"""
#define ARCH_PAGE_TABLE_SYNC_MASK	0
extern void arch_sync_kernel_mappings(unsigned long, unsigned long,
                                       unsigned long);
struct vm_area_struct { unsigned long vm_flags; };
void unmap_kernel_range_noflush(unsigned long start, unsigned long size,
                                unsigned long mask) {
    unsigned long end = start + size;
    if (mask & ARCH_PAGE_TABLE_SYNC_MASK)
        arch_sync_kernel_mappings(start, end, mask);
}
"""


def test_w20_and_zero_drops_the_config_disabled_hook(tmp_path):
    """`mask & 0` IS 0 in every width: the arch hook the header says the
    compiler must optimize away is optimized away (mm/vmalloc.o shape)."""
    g, b = build(tmp_path, "w20p02", SYNC_MASK)
    assert refs(g, "arch_sync_kernel_mappings") == 0
    assert refs(b, "arch_sync_kernel_mappings") == 0, \
        "arch_sync_kernel_mappings emitted x%d: `X & 0` did not fold at the " \
        "one fold entry (ROOT-2)" % refs(b, "arch_sync_kernel_mappings")


def test_w20_and_with_real_mask_stays(tmp_path):
    """NEGATIVE LEG: the SAME shape with a NON-zero mask keeps the call —
    blcc's set must equal gcc's, not shrink it."""
    src = SYNC_MASK.replace("#define ARCH_PAGE_TABLE_SYNC_MASK\t0",
                            "#define ARCH_PAGE_TABLE_SYNC_MASK\t0x8000")
    g, b = build(tmp_path, "w20n4", src)
    assert refs(g, "arch_sync_kernel_mappings") >= 1
    assert refs(b, "arch_sync_kernel_mappings") == refs(
        g, "arch_sync_kernel_mappings"), "mask 0x8000 must stay live"


def test_w20_and_zero_value_and_effects(tmp_path):
    """The identity folds the VALUE to 0 and keeps every EFFECT: `inc() & 0`
    still runs inc() (the impure operand is never dropped), and the folded
    value is 0 for a plain lvalue. Both compilers, by running the program."""
    src = r"""
static int count;
static int inc(void) { count++; return 5; }
int main(void) {
    int v = 7;
    int a = (v & 0);
    int b = (inc() & 0);
    if (a != 0 || b != 0 || count != 1) return 1;
    if ((v & 0) + 3 != 3) return 2;
    return 0;
}
"""
    g, b, want = run_both(tmp_path, "w20n5", src, 0)
    assert g == want, "oracle moved: gcc rc=%d" % g
    assert b == want, "blcc rc=%d — the AND-0 value law or the effect " \
        "preservation (impure operand refused) broke" % b


def test_w20_or_chain_of_folded_stubs(tmp_path):
    """The kernel's THP spell: `(a || b || c)` of closed stubs whose folded
    0s gate a call to a function no built unit defines (mm/memory.o's
    zap_huge_pmd class)."""
    src = r"""
static int pmd_trans_huge(int p) { return 0; }
static int is_swap_pmd(int p) { return 0; }
extern void zap_huge_pmd(void);
int zap_pmd_range(int pmd) {
    if (pmd_trans_huge(pmd) || is_swap_pmd(pmd))
        zap_huge_pmd();
    return 0;
}
"""
    g, b = build(tmp_path, "w20p03", src)
    assert refs(g, "zap_huge_pmd") == 0
    assert refs(b, "zap_huge_pmd") == 0, \
        "zap_huge_pmd emitted x%d: the folded stub chain still gated a live " \
        "call (ROOT-2 family)" % refs(b, "zap_huge_pmd")


# ------------------------------------------------- ROOT-3: constprop thru --

DAX_STORE = r"""
#define unlikely(x) (x)
typedef _Bool bool;
enum { false = 0, true = 1 };
struct address_space { int a; };
static inline bool dax_mapping(struct address_space *m) { return false; }
extern void dax_delete_mapping_entry(struct address_space *m, long i);
bool truncate_exceptional_pvec_entries(struct address_space *mapping,
                                       long *indices, long n)
{
	bool dax, lock;
	long j;
	dax = dax_mapping(mapping);
	lock = !dax && indices[0] < n;
	for (j = 0; j < n; j++) {
		if (unlikely(dax)) {
			dax_delete_mapping_entry(mapping, indices[j]);
			continue;
		}
	}
	return lock;
}
"""


def test_w20_stored_stub_result_propagates(tmp_path):
    """`dax = dax_mapping(mapping)` with the CONFIG_FS_DAX=n stub `return
    false;`: the CALL folds today (W19 CL-5) but the LOCAL holding its
    result did not answer, so `if (unlikely(dax))` kept its reference to the
    never-built `dax_delete_mapping_entry` (mm/truncate.o)."""
    g, b = build(tmp_path, "w20p06", DAX_STORE)
    assert refs(g, "dax_delete_mapping_entry") == 0
    assert refs(b, "dax_delete_mapping_entry") == 0, \
        "dax_delete_mapping_entry emitted x%d: the store did not propagate " \
        "(ROOT-3)" % refs(b, "dax_delete_mapping_entry")


FXSTATE = r"""
extern void convert_to_fxsr(void *a, void *b);
int __fpu__restore_sig(int rt, void *a, void *b)
{
	int ia32_fxstate = rt;		/* (buf != buf_fx) — signal.c:284 */
	ia32_fxstate &= (0 || 0);	/* IS_ENABLED(X86_32) ||
					   IS_ENABLED(CONFIG_IA32_EMULATION), both off */
	if (!ia32_fxstate)		/* signal.c:332: the 32-bit path has no user;
					   with the local 0 this return is ALWAYS taken */
		return 0;
	convert_to_fxsr(a, b);		/* dead: ia32 frame only */
	return 1;
}
"""


def test_w20_compound_assign_identity_propagates(tmp_path):
    """`ia32_fxstate &= (IS_ENABLED(X86_32) || IS_ENABLED(IA32_EMULATION))`
    with both configs off: the right side IS 0 and `x & 0` IS 0 whatever x
    holds, so the local answers 0, `if (!ia32_fxstate)` at signal.c:332
    decides, and the arm referencing the NOT-BUILT `convert_to_fxsr`
    (arch/x86/kernel/fpu/signal.o) is never emitted."""
    g, b = build(tmp_path, "w20p07", FXSTATE)
    assert refs(g, "convert_to_fxsr") == 0, "oracle moved"
    assert refs(b, "convert_to_fxsr") == 0, \
        "convert_to_fxsr emitted x%d: `x &= 0` did not record the local " \
        "(ROOT-3 riding ROOT-2)" % refs(b, "convert_to_fxsr")


def test_w20_compound_assign_real_mask_stays(tmp_path):
    """NEGATIVE LEG: the SAME statement with a live mask keeps the local
    unknown - both compilers keep the reference."""
    src = FXSTATE.replace("&= (0 || 0)", "&= (0 || 4)")
    g, b = build(tmp_path, "w20n6", src)
    assert refs(g, "convert_to_fxsr") >= 1, "oracle keeps it"
    assert refs(b, "convert_to_fxsr") == refs(g, "convert_to_fxsr"), \
        "a live mask must not answer 0"


def test_w20_loop_backedge_is_not_folded(tmp_path):
    """NEGATIVE LEG (the soundness teeth): the ONLY write of `x` lives INSIDE
    the loop. A constprop that folds `if (x)` with the value from BEFORE the
    loop silences a call on the second iteration — gcc keeps it, so blcc
    must, and this leg is what an over-eager propagation would break."""
    src = r"""
extern void g(void); extern unsigned long rt(void);
int f(long n) {
    long i; int x = 0;
    for (i = 0; i < n; i++) {
        if (x) g();
        x = (int)(rt() & 1);
    }
    return 0;
}
"""
    g, b = build(tmp_path, "w20n7", src)
    assert refs(g, "g") >= 1, "oracle moved"
    assert refs(b, "g") == refs(g, "g"), \
        "the loop back-edge folded a value the second iteration does not " \
        "have (blcc %d vs gcc %d)" % (refs(b, "g"), refs(g, "g"))


def test_w20_address_taken_local_is_not_folded(tmp_path):
    """NEGATIVE LEG: `g(&x)` hands the slot to code the emitter cannot see.
    A tracked value there is a WRONG value, so an address-taken name is
    never tracked — the read stays a load in both compilers."""
    src = r"""
extern void g(int *); extern void live(void);
int f(void) { int x = 0; g(&x); if (x) live(); return 0; }
"""
    g, b = build(tmp_path, "w20n8", src)
    assert refs(g, "live") >= 1 and refs(g, "g") >= 1, "oracle moved"
    assert refs(b, "live") == refs(g, "live"), \
        "an address-taken local answered a constant (blcc %d vs gcc %d)" % (
            refs(b, "live"), refs(g, "live"))


def test_w20_volatile_local_is_not_folded(tmp_path):
    """NEGATIVE LEG: a `volatile` read must happen. The map never tracks a
    volatile-declared local, so the test and the call stay."""
    src = r"""
extern void live(void);
int f(void) { volatile int v = 0; if (v) live(); return 0; }
"""
    g, b = build(tmp_path, "w20n9", src)
    assert refs(g, "live") >= 1, "oracle moved"
    assert refs(b, "live") == refs(g, "live"), \
        "a volatile read folded (blcc %d vs gcc %d)" % (
            refs(b, "live"), refs(g, "live"))


def test_w20_reentry_body_is_not_tracked(tmp_path):
    """NEGATIVE LEG (the re-entry guard): the write `x = 5` is ON ONE PATH
    into `out:`; a naive last-write map answers 5 at the label and SILENCES
    `gone()` on the other path. A body carrying a label/goto is never
    tracked: the reference stays, exactly as the oracle keeps it."""
    src = r"""
extern void gone(void);
int f(int rt) {
    int x = 0;
    if (rt)
        goto out;
    x = 5;
out:
    if (!x)
        gone();
    return 0;
}
"""
    g, b = build(tmp_path, "w20n10", src)
    assert refs(g, "gone") >= 1, "oracle moved"
    assert refs(b, "gone") == refs(g, "gone"), \
        "a goto/label body folded a value one path never wrote (blcc %d " \
        "vs gcc %d)" % (refs(b, "gone"), refs(g, "gone"))


def test_w20_stored_value_is_the_stored_width(tmp_path):
    """The recorded value is the value AS STORED: `char c = 300;` holds 44,
    so `if (c)` decides TRUE — and a wrap the emitter would not perform
    never answers. Run it, both compilers."""
    src = r"""
int main(void) {
    char c = 300;
    unsigned char u = 300;
    if (c != 44 || u != 44) return 1;
    if (!c) return 2;
    return 0;
}
"""
    g, b, want = run_both(tmp_path, "w20n11", src, 0)
    assert g == want, "oracle moved: gcc rc=%d" % g
    assert b == want, "blcc rc=%d — the recorded value is not the stored " \
        "value (width/sign)" % b



# ------------------------------------------------- ROOT-3 asm law (W20b) --

ASM_CLOBBER = r"""
#define unlikely(x) __builtin_expect(!!(x), 0)
typedef _Bool bool;
enum { false = 0, true = 1 };
static inline bool dax_mapping(void *m) { return false; }
extern void dax_delete_mapping_entry(void *m, long i);
bool f(void *mapping, long *indices, long n)
{
	bool dax, lock;
	long j;
	dax = dax_mapping(mapping);
	lock = !dax && indices[0] < n;
	for (j = 0; j < n; j++) {
		if (lock)
			__asm__ __volatile__("" ::: "memory");
		if (unlikely(dax)) {
			dax_delete_mapping_entry(mapping, indices[j]);
			continue;
		}
	}
	return lock;
}
"""


def test_w20_memory_clobber_asm_over_keeps_the_reference_named(tmp_path):
    """CLOSED IN M4 W20b D1a+D2 (MC 12404.2.231 / card 13255). W20 shipped
    this as a NAMED OVER-KEEP: mm/truncate.c:79 `xa_lock_irq()` puts an
    `asm … ::: "memory"` in the SAME body that stores the folded value, so
    ROOT-3's re-entry guard refused the function and the reference stayed
    emitted while the oracle dropped it. The W20 withdrawal (COMMIT-1b ->
    -1c) had measured the price of the plain relaxation: the march face
    went RED-GREP 0 -> 16 (`immediate <4294967295|…> out of range for
    constraint 'ri'` — preempt.h:65/:84, percpu-rwsem.c:74,
    printk_safe.c:313, events/core.c:3557 + the irq_stack.h rows). W20b
    pays BOTH doors and RETARGETS this leg BY NAME to the new truth: the
    barrier asm names no object (the never-track law in
    `_w20_body_facts` guards exactly the operands that NAME a local — the
    `"+m"(dax)` shape stays refused, the sibling leg below pins it), and
    the D2 register-fallback mask keeps a const-propagated operand off
    every ALTERNATIVE constraint, so the `ri` class cannot recur:
    the 5 RED-bearing TUs re-measured rc0 with out-of-range count 0
    (.tmp-m4accept/d2-build.log). blcc now answers the reference the
    SAME as the oracle — parity, not over-keep: blcc 0, gcc 0. The
    leg keeps its teeth: it still FAILS if the fold regresses OR if blcc
    over-keeps again (blcc 1 vs gcc 0 breaks the equality)."""
    g, b = build(tmp_path, "w20p08", ASM_CLOBBER)
    assert refs(g, "dax_delete_mapping_entry") == 0, "oracle moved"
    assert refs(b, "dax_delete_mapping_entry") == refs(
        g, "dax_delete_mapping_entry"), \
        "W20b D1a parity broke: the barrier-asm body fold must match the " \
        "oracle (blcc %d vs gcc %d)" % (
            refs(b, "dax_delete_mapping_entry"),
            refs(g, "dax_delete_mapping_entry"))


ASM_OPERAND = ASM_CLOBBER.replace(
    '\t\t\t__asm__ __volatile__("" ::: "memory");',
    '\t\t\t__asm__ __volatile__("lock addl $0, %0" : "+m"(dax) : : "memory");')


def test_w20_asm_memory_operand_owns_the_local(tmp_path):
    """NEGATIVE LEG (the teeth of the law above): `"+m"(dax)` hands the slot
    to the template — the asm writes the object, so `dax` is no more a
    known 0 than `&dax` would allow. The reference STAYS, exactly as the
    oracle keeps it."""
    g, b = build(tmp_path, "w20n12", ASM_OPERAND)
    assert refs(g, "dax_delete_mapping_entry") >= 1, "oracle keeps it"
    assert refs(b, "dax_delete_mapping_entry") == refs(g, "dax_delete_mapping_entry"), \
        "a memory-constraint asm operand folded a local the template writes " \
        "(blcc %d vs gcc %d)" % (refs(b, "dax_delete_mapping_entry"),
                                 refs(g, "dax_delete_mapping_entry"))


ASM_GOTO = r"""
extern void gone(void); extern void live(void);
int f(int rt)
{
	int x = 0;
	if (!rt)
		__asm__ __volatile__ goto ("jmp %l0" : : : : drop);
	x = 5;
drop:
	if (!x)
		gone();
	live();
	return 0;
}
"""


def test_w20_asm_goto_is_control_reentry(tmp_path):
    """NEGATIVE LEG: `asm goto` jumps to a C label from INSIDE a template —
    control re-enters on a path the linear walk never sees, so the body
    refuses tracking and `gone()` stays emitted, as the oracle keeps it."""
    g, b = build(tmp_path, "w20n13", ASM_GOTO)
    assert refs(g, "gone") >= 1, "oracle keeps it"
    assert refs(b, "gone") == refs(g, "gone"), \
        "an asm-goto body folded a value its jump never wrote (blcc %d vs " \
        "gcc %d)" % (refs(b, "gone"), refs(g, "gone"))


if __name__ == "__main__":
    sys.exit(pytest.main([__file__, "-q"]))
