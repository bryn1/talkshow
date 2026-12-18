"""M6f DOOR-5 (card 13557 / MC 12404.23): the jump_label asm-goto
PARAM-'i' family — the W-P inline-splice map COMPLETES the S5/L4 imm
closure it already rides: an argument that is a constant ADDRESS folds
through the shipped `_asm_sym` symbol arms to ("sym", name, off) and
answers `"i" (param)` post-splice exactly as the literal (row i03) did.

THE WALL (defconfig re-census DOOR-1 row, 351 files, exemplar
arch/x86/entry/vsyscall/vsyscall_64.o): include/asm/jump_label.h under
CONFIG_JUMP_LABEL (HAVE_JUMP_LABEL_BATCH, 5.10.274):

	static __always_inline bool arch_static_branch(struct static_key
	*key, bool branch)
	{
		asm_volatile_goto("1:" ... ".quad %c0 + %c1 - .\n\t" ...
			: : "i" (key), "i" (branch) : : l_yes);
		return false;
	l_yes:
		return true;
	}

called through `static_key_false(&(__tracepoint_x).key)` — a TWO-level
static-inline chain whose `key` argument is a constant symbol address.
gcc 11.4 compiles the family rc0 and prints `.quad mykey + 0 - .`
(probes p1/p2, .tmp/m6f-build/probes/ — RUN-pairs 6/6, 14/14). blcc
walled EVERY face with the census sentence VERBATIM —

  asm: constraint 'i' operand is not a compile-time constant (S5/L4:
  the closure is {int, symbol, symbol+off}), found 'i'

(logs/leg2-exemplar.txt at base; RED-at-base battery face
logs/door5-red-at-base.txt). Root cause, TWO gaps under ONE missing
completion of a shipped law (NO parallel mechanism):
  * `_splice_call` entered the map with `_asm_const` — the INTEGER fold
    only. W-P row i03 stored the literal (`.word 245`); an `&symbol`
    argument never entered the map, so the spliced body's `"i" (key)`
    fell to the slot and the S5/L4 refusal answered (instrument probe
    inl_dbg.py: arch_static_branch IS in the splice universe, map=True,
    slot_only=set() — the entry, not the guard, was the gap);
  * `_asm_sym` had no MEMBER-ADDRESS arm: the real sites are
    `&(__tracepoint_x).key` (dot-of-global) — the closure PROMISES
    symbol+off but only the Index arm computed it, so even a direct
    `"i" (&g.field)` operand walled (gcc rc0, `$wr+8` measured).
The entry now rides the ONE closure engine the operand answers with
(`_asm_fold`), int-first INSIDE it (the fold engine's own guard,
`_fold_const`: "A symbol closure (tuple) is NOT an int fold", keeps
tuples out of every int context); the new arm rides the shipped layout
law `_member_off` (ONE offsetof home; a bit-field address folds to the
honest None, never a silent 0) and the shipped recursion (Index-arm
posture): a runtime base keeps the S5/L4 refusal UNMOVED. The W-W
rename law, the W20b alt-constraint mask, the slot-only imm-guard and
the W-AI defer materialization all ride UNTOUCHED (legs e07..e10, e14).
"""
import os
import subprocess
import sys

REPO = os.environ.get("BLCC_REPO") or os.path.dirname(
    os.path.dirname(os.path.abspath(__file__)))

CENSUS_SENTENCE = (
    "constraint 'i' operand is not a compile-time constant "
    "(S5/L4: the closure is {int, symbol, symbol+off}), found 'i'")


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
    assert gr.returncode == 0, \
        "oracle must accept ({}):\n{}".format(tag, gr.stderr)
    br = blcc(["-c", str(s), "-o", str(tmp_path / (tag + ".b.o"))])
    assert br.returncode == 0, \
        "blcc must accept ({}):\n{}".format(tag, br.stderr[:400])


def loud_pair(tmp_path, tag, src, frag, gcc_must="reject"):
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
    assert br.returncode == 2 and frag in br.stderr, \
        "blcc must LOUD naming '{}' ({}):\n{}".format(frag, tag,
                                                      br.stderr[:400])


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
    d = os.path.join(REPO, ".tmp", "itest_m6f")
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


def blcc_run(asm_text, tag, extra_objs=()):
    objs = [_as_file(asm_text, tag)] + list(extra_objs)
    out = _fresh(tag)
    r = subprocess.run(["ld", "-static", "-e", "_start", "-o", out] + objs,
                       cwd=REPO, capture_output=True, text=True, timeout=60)
    assert r.returncode == 0, "ld failed (blcc side):\n" + r.stderr
    p = subprocess.run([out], capture_output=True, text=True, timeout=60)
    return p.stdout, p.returncode


def gcc_run(src_text, tag, extra_srcs=(), opt="-O0"):
    # M6f: the door class is an INLINE-posture fact — gcc -O0 keeps the
    # always_inline copy and answers LOUD `impossible constraint` on
    # "i"(param) (MEASURED at this card; W-P measured the whole inline
    # law at -Os). The pair runs the OPTIMIZED posture, `-Os` (the W-P
    # probe posture, probes/p1 run=6 measured); blcc has no -O knob —
    # its splice law is the -Os answer by construction.
    src = _write(_fresh(tag) + ".c", src_text)
    rt = _as_file(RUNTIME_S, tag + "_rt")
    objs = [rt] + [_as_file(t, tag + "_t%d" % i)
                   for i, t in enumerate(extra_srcs)]
    out = _fresh(tag)
    r = subprocess.run(["gcc", opt, "-w", "-static", "-nostdlib",
                        "-ffreestanding", "-e", "_start",
                        "-o", out, str(src)] + objs,
                       cwd=REPO, capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, "gcc link failed:\n" + r.stderr
    p = subprocess.run([out], capture_output=True, text=True, timeout=60)
    return p.stdout, p.returncode


def pair_exit(src_text, tag, want, opt="-O0"):
    """run-pair with exit-code law: both engines run, exit codes equal
    EACH OTHER and equal the measured `want` (m6d/m6e house idiom)."""
    asm = blcc_asm_text(src_text, tag)
    b_out, b_rc = blcc_run(asm, tag)
    g_out, g_rc = gcc_run(src_text, tag, opt=opt)
    assert b_out == g_out, "stdout diverge:\nblcc={!r}\ngcc={!r}".format(
        b_out, g_out)
    assert b_rc == g_rc == want, "exit blcc={} gcc={} want={}".format(
        b_rc, g_rc, want)


# ---- the shared face: the jump_label two-level chain, distilled ---------

JL_PRELUDE = """
struct static_key { char pad; int enabled; };

#define asm_volatile_goto(x...) do { asm goto(x); asm(""); } while (0)

static inline __attribute__((always_inline)) int
arch_static_branch(struct static_key *key, int branch)
{
	asm_volatile_goto("1:"
		".byte 0x0f,0x1f,0x44,0x00,0\\n\\t"
		".pushsection __jump_table,  \\"aw\\" \\n\\t"
		".balign 8\\n\\t"
		".long 1b - ., %l[l_yes] - . \\n\\t"
		".quad %c0 + %c1 - .\\n\\t"
		".popsection \\n\\t"
		: :  "i" (key), "i" (branch) : : l_yes);
	return 0;
l_yes:
	return 1;
}

static inline __attribute__((always_inline)) int
static_key_false(struct static_key *key)
{
	return arch_static_branch(key, 0);
}
"""


# e01 THE door, MINIMAL (probe p1): two-level chain, &symbol argument.
# RED at base with the census sentence VERBATIM (door5-red-at-base.txt).
E01 = JL_PRELUDE + """
struct static_key mykey = { 0, 0 };
int f(void)
{
	if (static_key_false(&mykey))
		return 5;
	return 6;
}
int main(void) { return f(); }
"""


def test_m6f_e01_symbol_arg_pair(tmp_path):
    twin(tmp_path, "m6f_e01", E01)


# e02 THE door at the RUNTIME seam: the spliced chain must answer the
# false arm (key never patched) — pair-exit 6 (measured gcc -O0 run).
def test_m6f_e02_symbol_arg_run_pair():
    pair_exit(E01, "m6f_e02", 6, opt="-Os")


# e03 THE MEMBER face (probe p2): &wrapper.key — dot-of-global member
# address, off != 0 (key is at +1 in this layout: pad precedes). The
# emitted entry MUST carry the symbol+off text gcc prints.
E03 = JL_PRELUDE + """
struct wrapper { char pre; struct static_key key; };
struct wrapper w1 = { 7, { 0, 0 } };
#define static_branch_likely(x) static_key_false(&(x)->key)
int g(void)
{
	if (static_branch_likely(&w1))
		return 5;
	return 6;
}
int main(void) { return g(); }
"""


def test_m6f_e03_member_symbol_text(tmp_path):
    twin(tmp_path, "m6f_e03", E03)
    asm = blcc_asm_text(E03, "m6f_e03")
    assert ".quad w1+4 + 0 - ." in asm, \
        "member+off text missing (gcc -Os prints `w1+4 + 0` MEASURED):\n" + asm


# e04 the RUN face of the member chain — pair-exit 6.
def test_m6f_e04_member_run_pair():
    pair_exit(E03, "m6f_e04", 6, opt="-Os")


# e05 the second spelling: off != 0 through a SIBLING member (the second
# static_key in the wrapper: sym+16) — the off rides the shipped layout
# law, no new arithmetic home. RED at base (member arm absent).
E05 = JL_PRELUDE + """
struct pair { struct static_key a; struct static_key b; };
struct pair pr = { { 0, 0 }, { 0, 0 } };
int h(void)
{
	if (static_key_false(&pr.b))
		return 7;
	return 8;
}
int main(void) { return h(); }
"""


def test_m6f_e05_sibling_member(tmp_path):
    twin(tmp_path, "m6f_e05", E05)
    asm = blcc_asm_text(E05, "m6f_e05")
    assert ".quad pr+8 + 0 - ." in asm, \
        "sibling member `pr+8 + 0` missing (gcc -Os MEASURED):\n" + asm
    pair_exit(E05, "m6f_e05r", 8, opt="-Os")


# e06 the jump spelling (arch_static_branch_jump): `%l[l_yes] - 2f`
# inside the template + the SAME symbol map — RED at base.
E06 = """
struct static_key { int enabled; };
struct static_key jk = { 0 };

#define asm_volatile_goto(x...) do { asm goto(x); asm(""); } while (0)

static inline __attribute__((always_inline)) int
arch_static_branch_jump(struct static_key *key, int branch)
{
	asm_volatile_goto("1:"
		".byte 0xe9\\n\\t .long %l[l_yes] - 2f\\n\\t"
		"2:\\n\\t"
		".pushsection __jump_table,  \\"aw\\" \\n\\t"
		".balign 8\\n\\t"
		".quad %c0 + %c1 - .\\n\\t"
		".popsection \\n\\t"
		: :  "i" (key), "i" (branch) : : l_yes);
	return 0;
l_yes:
	return 1;
}
int jf(void)
{
	return arch_static_branch_jump(&jk, 0) ? 5 : 6;
}
int main(void) { return jf(); }
"""


def test_m6f_e06_jump_spelling_run_pair():
    # MEASURED (m6e arithmetic-bug precedent honored): the JUMP spelling
    # BRANCHES at runtime — both engines take the l_yes arm, exit 5.
    pair_exit(E06, "m6f_e06", 5, opt="-Os")


# e07 TEETH (both ends GREEN): the runtime-arg refusal stands — a
# caller that passes a SLOT (its own param) cannot feed the closure;
# the S5/L4 sentence answers VERBATIM and the leg pins it UNMOVED.
E07 = """
struct static_key { int enabled; };

#define asm_volatile_goto(x...) do { asm goto(x); asm(""); } while (0)

static inline __attribute__((always_inline)) int
arch_static_branch(struct static_key *key, int branch)
{
	asm_volatile_goto("1: .quad %c0 + %c1 - .\\n\\t"
		: :  "i" (key), "i" (branch) : : l_yes);
	return 0;
l_yes:
	return 1;
}
int caller(struct static_key *p)
{
	return arch_static_branch(p, 0);
}
"""


def test_m6f_e07_runtime_arg_refusal(tmp_path):
    # gcc -Os LOUD too: `impossible constraint in asm` (MEASURED at
    # this card) — the runtime-arg class is a LOUD twin, not a
    # blcc-only refusal, and blcc answers its house sentence.
    loud_pair(tmp_path, "m6f_e07", E07, CENSUS_SENTENCE)


# e08 TEETH (both ends GREEN): a param the body WRITES stays SLOT-ONLY
# (the shipped imm-guard) — the map widening must not leak through a
# written param even when the caller's argument WOULD fold.
E08 = """
struct static_key { int enabled; };
struct static_key kk = { 0 };

#define asm_volatile_goto(x...) do { asm goto(x); asm(""); } while (0)

static inline __attribute__((always_inline)) int
w(struct static_key *p)
{
	p = 0;
	asm goto("1: .quad %c0 - .\\n\\t" : : "i" (p) : : l);
	return 0;
l:
	return 1;
}
int z(void) { return w(&kk); }
"""


def test_m6f_e08_written_param_slot_only(tmp_path):
    loud_pair(tmp_path, "m6f_e08", E08, CENSUS_SENTENCE, gcc_must="accept")


# e09 TEETH (both ends GREEN): member of a RUNTIME base — the new arm
# answers only a symbol-foldable base; a pointer slot stays the refusal.
E09 = JL_PRELUDE + """
struct wrapper { struct static_key k; };
int r(struct wrapper *p)
{
	return static_key_false(&p->k);
}
"""


def test_m6f_e09_runtime_member_refusal(tmp_path):
    loud_pair(tmp_path, "m6f_e09", E09, CENSUS_SENTENCE)


# e10 LOUD twin: address-of-BITFIELD folds to the honest None (never a
# silent 0) — gcc is LOUD at the source, blcc answers the house S5/L4
# sentence at the operand. Both ends GREEN.
E10 = """
struct b { int x : 1; int y : 1; };
struct b bs;
int q(void)
{
	int v;
	asm("mov %1, %0" : "=r"(v) : "i" (&bs.y));
	return v;
}
"""


def test_m6f_e10_bitfield_address_honest(tmp_path):
    loud_pair(tmp_path, "m6f_e10", E10, CENSUS_SENTENCE,
              gcc_must="reject")


# e11 DIRECT operand (no splice): `"i" (&g.field)` on a global — the
# closure arm stands ALONE (the map is not involved). RED at base (no
# member arm); at ship the `$sym+off` imm prints.
E11 = """
struct st { char a; long b; };
struct st gs = { 1, 2 };
int d(void)
{
	long v;
	asm("mov %1, %0" : "=r"(v) : "i" (&gs.b));
	return v != 0;
}
int main(void) { return 0; }
"""


def test_m6f_e11_direct_member_imm(tmp_path):
    twin(tmp_path, "m6f_e11", E11)
    asm = blcc_asm_text(E11, "m6f_e11")
    assert "$gs+8" in asm, "direct $gs+8 imm missing:\n" + asm


# e12 THE carrier, VERBATIM-shaped (the vsyscall_64.i face): the batch
# spelling with the `_Bool` branch arg and the .balign/5-byte-nop body,
# called the way tracepoints call it — `static_key_false(&(__tp).key)`.
# RED at base: the census sentence; at ship: rc0 + pair-exit.
E12 = """
struct static_key { char pad; int enabled; };
struct tracepoint { struct static_key key; };
struct tracepoint __tracepoint_msr = { { 0, 0 } };

#define asm_volatile_goto(x...) do { asm goto(x); asm(""); } while (0)

static inline __attribute__((__always_inline__)) __attribute__((gnu_inline__))
int arch_static_branch(struct static_key *key, int branch)
{
	asm_volatile_goto("1:"
		".byte " "0x0f,0x1f,0x44,0x00,0" "\\n\\t"
		".pushsection __jump_table,  \\"aw\\" \\n\\t"
		" .balign 8 " "\\n\\t"
		".long 1b - ., %l[l_yes] - . \\n\\t"
		" .quad " " %c0 + %c1 - .\\n\\t"
		".popsection \\n\\t"
		: :  "i" (key), "i" (branch) : : l_yes);
	return 0;
l_yes:
	return 1;
}

static inline __attribute__((__always_inline__)) __attribute__((gnu_inline__))
int static_key_false(struct static_key *key)
{
	return arch_static_branch(key, 0);
}

int tp(void)
{
	if (static_key_false(&__tracepoint_msr.key) == 0)
		return 6;
	return 5;
}
int main(void) { return tp(); }
"""


def test_m6f_e12_carrier_run_pair():
    pair_exit(E12, "m6f_e12", 6, opt="-Os")


# e13 TWO sites, TWO keys: per-site maps are FRESH (the W-W rename +
# W-R mint laws ride — no cross-site bleed, no `__blccinl` leak).
# RED at base (both sites wall).
E13 = JL_PRELUDE + """
struct static_key k1 = { 0, 0 };
struct static_key k2 = { 0, 0 };
int two(void)
{
	int a = static_key_false(&k1);
	int b = static_key_false(&k2);
	return a + b * 0 + 6 - a;
}
int main(void) { return two(); }
"""


def test_m6f_e13_two_sites_fresh_maps(tmp_path):
    twin(tmp_path, "m6f_e13", E13)
    asm = blcc_asm_text(E13, "m6f_e13")
    assert "k1 + 0" in asm and "k2 + 0" in asm, \
        "per-site symbol texts missing:\n" + asm[:4000]
    assert "__blccinl" not in asm, "rename leak into .s"


# e14 ORDER PIN (both ends GREEN): an INT-literal argument still answers
# the literal (W-P row i03) — the widening kept int-first INSIDE the
# fold engine; a symbol must not steal an int answer.
E14 = """
#define asm_volatile_goto(x...) do { asm goto(x); asm(""); } while (0)

static inline __attribute__((always_inline)) int
lit(int feat)
{
	int v;
	asm("mov %1, %0" : "=r"(v) : "i" (feat));
	return v;
}
int main(void) { return lit(4) - 4; }
"""


def test_m6f_e14_int_first_stands(tmp_path):
    twin(tmp_path, "m6f_e14", E14)
    asm = blcc_asm_text(E14, "m6f_e14")
    assert "$4" in asm, "literal $4 answer lost:\n" + asm[:4000]
    pair_exit(E14, "m6f_e14", 0, opt="-Os")
