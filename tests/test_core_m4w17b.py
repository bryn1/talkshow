r"""M4-CLOSE W17b COMMIT-1 (card 13191 / MC 12404.2.223) — the §8 DOOR at
its ONE priced home: the light mirror's Binary arm decays a FUNCTION-
designator base before the ptr test, so the CALL-TARGET CALLABILITY shape
`(__bpf_call_base + insn->imm)(…)` (kernel/bpf/core.c:1562 + :1567, the
W17 sweep's PRICED wall — p1-bpf-core-arith-call.c, 7 lines) opens.

THE ENGINE CHANGE (measurements in the LEDGER row + the card):
  * blcc/parser.py `_fn_decay_light` — the ONE mirror home for the arith
    VALUE view: an already-typed operand rides through UNCHANGED; a None
    operand that is an Ident naming a KNOWN function takes the REAL
    declarator FuncType; a raw FuncType decays to Ptr(FuncType), the
    shape the shipped engine `types._decay` FuncType arm mints. The
    engine half was ALREADY on the law (W15e E3 scale-1, the sigs VALUE
    arm M4 W2 VALUES) — this wave is the two-homes DISAGREE repair
    (the W15d named class): light mirror silent where the engine answers.
  * blcc/parser.py Binary arm — two ADDITIVE pair-arms below the shipped
    ptr arms, which answer every shape they answered at base UNMOVED.
  * blcc/parser.py fn-define — the scope symbol WIDENS to
    ("fn", ret, fty); every older consumer reads indices 0/1 UNMOVED;
    ONE reader for slot 2 (the oh3 guard).

RED-FIRST at the base 0845e66 (engine bytes = W16 tip): the door legs
d01/d02 FAIL with the VERBATIM §8 blcc-only sentence
("called object is not a 'function' or a 'function pointer' (§8 —
blcc-only: …), found 'call'") and the one-home guards
(test_w17b_one_home_view_helper/test_w17b_one_home_symbol_slot/
test_w17b_mirror_binary_arm_delegates_the_view) FAIL (the tip texts do
not exist yet) — measured base face 5F/6P. The held legs (d03 assign-
path, d04 sizeof ARITH width parity — GREEN at base MEASURED, d05 cast-
target, r02/r03 refusals, pin01) are the honest-GREEN both-end
witnesses. At tip ALL legs GREEN.
"""
import os
import re
import subprocess
import sys

import pytest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)

REC_GCC = ["gcc", "-std=gnu89", "-Os", "-mno-sse", "-mno-sse2",
           "-mno-80387", "-fno-stack-protector", "-fno-pic"]

_ROWS_SRC = {
    # ---- d01: the MINIMAL PAIR at RUN SCALE — the core.c:1562 shape
    # (`(fn + insn->imm)(…)` DIRECT call) with the helper DEFINED, imm
    # read at RUNTIME from the insn (not a constant), TWO sites like the
    # real TU (1562 + 1567). RED at base: the §8 blcc-only sentence.
    "d01_direct_arith_target_run_pair": ("""
typedef unsigned long u64;
struct insn { int code; int imm; };
static u64 helper_base(u64 a, u64 b, u64 c, u64 d, u64 e)
{
	return a + b * 2 + c * 3 + d * 4 + e * 5;
}
u64 via_direct(const struct insn *insn, u64 r1, u64 r2)
{
	return (helper_base + insn->imm)(r1, r2, 1, 1, 1);
}
u64 via_second_site(const struct insn *insn, u64 r1, u64 r2)
{
	return (helper_base + insn->imm)(r2, r1, 2, 2, 2);
}
int main(void)
{
	struct insn in = { 0, 0 };
	u64 v = via_direct(&in, 2, 3);
	u64 w = via_second_site(&in, 4, 5);
	if (v != 2 + 6 + 3 + 4 + 5) return 1;
	if (w != 5 + 8 + 6 + 8 + 10) return 2;
	return 0;
}
""", 0),
    # ---- d02: the gnu-side SYMMETRY (`insn->imm + fn`) — mirrors the
    # shipped `int + ptr` arm; gcc rc0 twin measured.
    "d02_gnu_side_target_run_pair": ("""
typedef unsigned long u64;
struct insn { int code; int imm; };
static u64 helper_base(u64 a, u64 b)
{
	return a * 10 + b;
}
u64 via_gnu_side(const struct insn *insn, u64 r1)
{
	return (insn->imm + helper_base)(r1, 7);
}
int main(void)
{
	struct insn in = { 0, 0 };
	if (via_gnu_side(&in, 3) != 37) return 1;
	return 0;
}
""", 0),
    # ---- d03 HELD (honest GREEN both ends): the W15e E3 ASSIGN path
    # (`p = f1 + i; p(x)`) — the engine already answered; the door must
    # not move it. The p1-doors v7 face, UNMOVED.
    "d03_hold_assign_path_run_pair": ("""
typedef unsigned long u64;
static u64 f1(u64 a, u64 b) { return a * 3 + b; }
int main(void)
{
	u64 (*p)(u64, u64);
	p = f1 + 0;
	if (p(4, 1) != 13) return 1;
	return 0;
}
""", 0),
    # ---- d05 HELD (honest GREEN both ends): the W3 S14/S18 CAST
    # target — the sweep measured v2_cast BLCC rc0 at BASE; the door
    # must leave the cast shape on the shipped `_callable_ty` Cast arm.
    "d05_hold_cast_target_run_pair": ("""
typedef unsigned long u64;
static u64 helper_base(u64 a, u64 b) { return a + b; }
int main(void)
{
	int imm = 0;
	return (int)((u64 (*)(u64, u64))(helper_base + imm))(2, 3) - 5;
}
""", 0),
    # ---- d04 the SEAM WIDTH (honest GREEN BOTH ends, MEASURED): the
    # light mirror feeds sizeof too (the W10 pl-row posture) —
    # sizeof(fn + 1) is the fn-ptr: 8, blcc == gcc parity, the
    # _Static_assert rides the PARSE-side fold. At base the fold already
    # answered through the shipped constant-expression machinery; the
    # leg pins the width the door must NOT move.
    "d04_sizeof_arith_target_run_pair": ("""
typedef unsigned long u64;
static u64 helper_base(u64 a) { return a; }
typedef char w17b_sa[sizeof(helper_base + 1) == 8 ? 1 : -1];
int main(void)
{
	if (sizeof(helper_base + 1) != 8) return 1;
	return 0;
}
""", 0),
}

_REFUSE_SRC = {
    # NOTE r01 RETIRED AT WRITE TIME (measured at own hands, base AND
    # tip): `sizeof(fn)` is NOT a refusal in any spellable face — blcc
    # folds 8, gcc answers 1, rc0 BOTH (the W15e header already records
    # gcc's rc0/==1 answer against the old "gcc ERROR" claim). That
    # VALUE-DIV is pre-existing era face, UNMOVED by this door, and this
    # wave does NOT re-pin it (out of scope). The sizeof SEAM this door
    # could have moved is the ARITHMETIC width — pinned parity by d04.
    # ---- r02: the §8 MEASURED-twin sentence for a CONCRETE scalar
    # target — the door does NOT widen the gate beyond the f+i shape
    # (the W-AG tag law UNMOVED; gcc rc1 twin).
    "r02_concrete_scalar_target_rc1": ("""
int main(void)
{
	long w17b_x = 1;
	return (int)w17b_x(1);
}
""", "§8 — gcc rc1 twin", True),
    # ---- r03: the engine's shipped §4 ptr+ptr LOUD UNMOVED — the door
    # decays function bases INTO the ptr POSTURE, it does not remove the
    # both-pointer ADDITION refusal (gcc REFUSES too).
    "r03_ptr_plus_ptr_loud": ("""
int w17b_buf[4];
int w17b_f2(int *a, int *b) { return (int)(a + b); }
int main(void) { return w17b_f2(w17b_buf, w17b_buf); }
""", "pointer + pointer is not in the subset", True),
    # ---- pin01: THE WALK PIN FACE (kernel/signal.c:1519:5) re-pinned
    # VERBATIM — the §5 struct-by-value refusal, found 'addr'. The
    # PIN-GUARD battery witness: this wave must NOT move the pin.
}


def _build(src, tag, kind, tmp_path, obj=False):
    c = os.path.join(str(tmp_path), tag + ".c")
    with open(c, "w") as fh:
        fh.write(src)
    if kind == "gcc":
        exe = os.path.join(str(tmp_path), tag + ("gcc.o" if obj else ".gcc"))
        cmd = REC_GCC + (["-c", c, "-o", exe] if obj else
                         ["-no-pie", c, "-o", exe])
        env = None
    else:
        exe = os.path.join(str(tmp_path), tag + ("blcc.o" if obj else ".blcc"))
        cmd = ([sys.executable, "-m", "blcc", "-c", c, "-o", exe] if obj
               else [sys.executable, "-m", "blcc", c, "-o", exe])
        env = {"PYTHONPATH": REPO, "PATH": "/usr/bin:/bin", "LC_ALL": "C"}
    r = subprocess.run(cmd, capture_output=True, text=True, cwd=REPO,
                       env=env, timeout=600)
    return r, exe


def _run(exe):
    r = subprocess.run([exe], capture_output=True, timeout=60)
    return r.returncode, r.stdout


@pytest.mark.parametrize("name", sorted(_ROWS_SRC))
def test_w17b_run_pairs(name, tmp_path):
    src, expect = _ROWS_SRC[name]
    rg, gexe = _build(src, name, "gcc", tmp_path)
    assert rg.returncode == 0, "gcc twin must compile %s: %s" % (name,
                                                                 rg.stderr[:400])
    gexit, gout = _run(gexe)
    assert gexit == expect, "%s gcc witness exit %s" % (name, gexit)
    rb, bexe = _build(src, name, "blcc", tmp_path)
    assert rb.returncode == 0, "%s: blcc REFUSED at the §8 door " \
        "(base face: the VERBATIM blcc-only §8 sentence):\n%s" % (
            name, (rb.stdout + rb.stderr)[:400])
    bexit, bout = _run(bexe)
    assert (bexit, bout) == (gexit, gout), "%s: VALUE PARITY — blcc " \
        "(%s,%r) != gcc (%s,%r) (the W12/W13 gcc-twin value-parity law; " \
        "the door opens the PARSE gate only — codegen rides the shipped " \
        "engine answer, so parity is the codegen proof)" % (
            name, bexit, bout[:80], gexit, gout[:80])


@pytest.mark.parametrize("name", sorted(_REFUSE_SRC))
def test_w17b_refusal_faces(name, tmp_path):
    src, frag, gcc_refuses = _REFUSE_SRC[name]
    rb, _ = _build(src, name, "blcc", tmp_path, obj=True)
    err = rb.stdout + rb.stderr
    assert rb.returncode != 0, "%s: blcc must keep the refusal (a silent " \
        "accept here disarms the GATE-IS-THE-WALL bar)" % name
    assert frag in err, "%s: refusal face moved (want %r):\n%s" % (name,
                                                                   frag,
                                                                   err[:400])
    rg, _ = _build(src, name, "gcc", tmp_path, obj=True)
    if gcc_refuses:
        assert rg.returncode != 0, "gcc twin must refuse %s: %s" % (name,
                                                                    rg.stderr[:300])
    else:
        assert rg.returncode == 0, "%s: the gcc side of the NAMED face " \
            "moved (measured rc0 at own hands): %s" % (name, rg.stderr[:300])


# ---------------------------------------------------------------- ONE HOME
# The pricing's one-home guard (W-AA precedent, the m4waa0 text-gate form):
# the decay VIEW has exactly one mirror home (`_fn_decay_light`), the
# mirror-side Ptr(FuncType) MINT text is unique in parser.py, the engine's
# `_decay` stays the one engine home UNMOVED, the widened symbol is
# DEFINED at the one define site and read by ONE reader. RED at base:
# the tip texts do not exist yet (counts 0 != 1).
def _blcc_sources():
    # M4 W23b {F-01} RETARGET BY NAME: blcc/types.py moved into the
    # blcc/types/ package byte-verbatim (harvest 706 MOVED=EMPTY, verdict
    # .tmp/evidence/m4-w23b-verdict.md). The package is the SAME ONE HOME
    # the old single file was: joined under key "types" in module-name
    # order == the original file's content domain. Law UNMOVED, never
    # weakened (precedent e2045aa).
    d = os.path.join(REPO, "blcc")
    src = {f: open(os.path.join(d, f)).read()
           for f in sorted(os.listdir(d)) if f.endswith(".py")}
    td = os.path.join(d, "types")
    src["types"] = "".join(
        open(os.path.join(td, f)).read()
        for f in sorted(os.listdir(td)) if f.endswith(".py"))
    # M4 W23c {CLEAN-2} {F-02}+{F-19} RETARGET BY NAME: blcc/inliner.py and
    # blcc/pp_tok.py moved into the blcc/inliner/ and blcc/pp_tok/ packages
    # byte-verbatim (harvest 706 MOVED=EMPTY, verdict
    # .tmp/evidence/m4-w23c-verdict.md); each package joins under its key in
    # module-name order == the original single file's content domain. Law
    # UNMOVED, never weakened (precedent e2045aa).
    # M4 W23d {CLEAN-3} {F-03} RETARGET BY NAME: blcc/codegen.py became the
    # blcc/codegen/ package byte-verbatim (harvest 706 MOVED=EMPTY, verdict
    # .tmp/evidence/m4-w23d-verdict.md); the package joins under its key in
    # module-name order == the original single file's content domain (w23c
    # shape). Law UNMOVED, never weakened (precedent e2045aa).
    # M4 W23e {CLEAN-4} {F-04} RETARGET BY NAME: blcc/parser.py became the
    # blcc/parser/ package byte-verbatim (harvest 706 MOVED=EMPTY, verdict
    # .tmp/evidence/m4-w23e-verdict.md); the package joins under its key in
    # module-name order == the original single file's content domain (w23c/
    # w23d shape). Law UNMOVED, never weakened (precedent e2045aa).
    # M4 W23g {CLEAN-6} {F-06} RETARGET BY NAME: blcc/pp_expand.py became the
    # blcc/pp_expand/ package byte-verbatim (harvest 706 MOVED=EMPTY, verdict
    # .tmp/evidence/m4-w23g-verdict.md); the package joins this walk — the old
    # single file was IN this scan domain, dropping it would WEAKEN the
    # one-home law. hits/counts face UNMOVED (precedent e2045aa + w23c/
    # w23d/w23e/w23f joins).
    # M4 W23h {CLEAN-7} {F-07} RETARGET BY NAME: blcc/asmstmt.py became the
    # blcc/asmstmt/ package byte-verbatim (harvest 706 MOVED=EMPTY, verdict
    # .tmp/evidence/m4-w23h-verdict.md); the package joins this walk — the
    # old single file was IN this scan domain, dropping it would WEAKEN the
    # one-home law. hits/counts face UNMOVED (precedent e2045aa + w23c/
    # w23d/w23e/w23f/w23g joins).
    for p in ("asmstmt", "inliner", "pp_tok", "codegen", "parser",
               "pp_expand"):
        pd = os.path.join(d, p)
        src[p] = "".join(
            open(os.path.join(pd, f)).read()
            for f in sorted(os.listdir(pd)) if f.endswith(".py"))
    return src


def test_w17b_one_home_view_helper():
    src = _blcc_sources()
    homes = [f for f, txt in src.items() if "def _fn_decay_light" in txt]
    assert homes == ["parser"], \
        "the decay VIEW is ONE mirror home (_fn_decay_light in " \
        "the parser home) — got %s" % homes
    body = src["parser"].split("def _fn_decay_light", 1)[1]
    body = body.split("\n    def ", 1)[0]
    assert "return ast.PtrType(ty.file, ty.line, ty.col, ty)" in body, \
        "the one home must CONTAIN the mint (an empty shell moving the " \
        "view elsewhere is still a second home)"
    assert src["parser"].count(
        "return ast.PtrType(ty.file, ty.line, ty.col, ty)") == 1, \
        "the mirror-side Ptr(FuncType) mint text is UNIQUE in parser.py " \
        "(the param-position decay at the declarator home ASSIGNS, it " \
        "does not RETURN — the texts stay distinct)"
    assert src["types"].count("def _decay(") == 1, \
        "the ENGINE decay law is one home and UNMOVED (the types home)"


def test_w17b_one_home_symbol_slot():
    src = _blcc_sources()
    joined = "".join(src.values())
    # M6e {DOOR-4} (MC 12404.22 / card 13552) RETARGET BY NAME: the
    # widened symbol's ONE define home is now the named helper
    # `_define_fn_symbol` (the tuple-mint text lives exactly once, IN
    # the helper; the is_fn branch and `_fn_redecl_nop`'s new-name face
    # are its only two CALLERS — a second define TEXT beside the home
    # stays the planted RED). INTENT UNMOVED: one home, no scattering.
    assert joined.count("def _define_fn_symbol") == 1, \
        "the widened fn symbol's define home is ONE named helper"
    helper = src["parser"].split("def _define_fn_symbol", 1)[1]
    helper = helper.split("\n    def ", 1)[0]
    assert helper.count('self.define(name, ("fn", fty.ret, fty), pos)') \
        == 1, "the tuple mint is UNIQUE, inside the home"
    assert joined.count('("fn", ') >= 1  # consumers read by index; shape lives
    assert src["parser"].count("_define_fn_symbol(name, ") == 2, \
        "the widened fn symbol has ONE define home with exactly its two " \
        "callers (the is_fn branch + _fn_redecl_nop)"
    assert joined.count('define(name, ("fn", ret, fty), pos)') == 0, \
        "the retired inline define text must be GONE (a re-appearance " \
        "beside the helper is the two-homes plant)"
    body = src["parser"].split("def _fn_decay_light", 1)[1]
    body = body.split("\n    def ", 1)[0]
    # (?<![a-z_]) keeps the asm-bind `bsym[2]` family (a DIFFERENT tuple
    # in asmsub.py) out of the count — the guard reads the fn-symbol
    # reads, not every 2-index on any tuple.
    # M6d {DOOR-3} (card 13538) RETARGET BY NAME: the typeof
    # reference-point law READS the widened symbol's FuncType through
    # slot 2 — `isinstance(sym[2], ast.FuncType)` in `_typeof_refpoint`
    # (the fn-designator answer of the export shape, m6d-t3 measured).
    # The guard's INTENT stands — slot 2 has NO scattered readers — so
    # the retarget NAMES the new home and holds the count SHUT: two reads
    # in `_fn_decay_light` (guard + take) + EXACTLY ONE in
    # `_typeof_refpoint`, nothing anywhere else.
    # M6e {DOOR-4} (MC 12404.22 / card 13552) RETARGET BY NAME (same
    # ratified pattern): the light mirror's Unary-& arm joins as a THIRD
    # NAMED reader home — `&f` of a function is ONE pointer to its
    # function type (C 6.5.3.2p1, the mirror of the engine's shipped
    # W-AF {E} law; the tracepoint static_call trampoline, probes/
    # m6e-t1..t8 gcc rc0). The count stays SHUT per home: exactly TWO
    # reads (guard + take) in EACH of the three named homes, nothing
    # anywhere else — 6 joined.
    reads = re.compile(r"(?<![a-z_])sym\[2\]")
    rp = src["parser"].split("def _typeof_refpoint", 1)[1]
    rp = rp.split("\n    def ", 1)[0]
    et = src["parser"].split("def expr_type", 1)[1]
    et = et.split("\n    def ", 1)[0]
    assert len(reads.findall(body)) == 2, \
        "the decay home keeps exactly its two reads (guard + take)"
    assert len(reads.findall(rp)) == 2, \
        "the M6d reference-point home has exactly its two reads " \
        "(guard + take — the same pair-shape as the decay home)"
    assert len(reads.findall(et)) == 2, \
        "the M6e address-of home (the mirror's Unary-& arm) has exactly " \
        "its two reads (guard + take — the same pair-shape)"
    assert len(reads.findall(joined)) == 6, \
        "the FuncType slot 2 has THREE named reader homes " \
        "(_fn_decay_light, _typeof_refpoint, the expr_type & arm), " \
        "2 reads each, nothing else reads it"
    for f, txt in src.items():
        if f == "expr_parser.py":
            assert "_fn_decay_light" not in txt, \
                "the call gate must keep consuming expr_type — the gate " \
                "is NOT re-wired (pricing: expr_parser.py UNMOVED)"


def test_w17b_mirror_binary_arm_delegates_the_view():
    # M4 W23e {CLEAN-4} {F-04} RETARGET BY NAME: blcc/parser.py moved into
    # the blcc/parser/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23e-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c/w23d joins).
    arm = "".join(open(os.path.join(REPO, "blcc", "parser", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                       "parser")))
                if f.endswith(".py"))
    arm = arm.split("if isinstance(node, ast.Binary):", 1)
    assert len(arm) > 1, "the light mirror lost its Binary arm"
    arm = arm[1].split("if isinstance(node, ast.Select):", 1)[0]
    assert arm.count("_fn_decay_light") == 2, \
        "the door enters the ptr test ONLY through the ONE view home " \
        "(exactly two uses in the Binary arm — left and right)"


def test_w17b_p01_pin_shape_lands_rc0(tmp_path):
    # M4 W18 RETARGET (MC 12404.2.225): this REFUSALS-table row
    # `pin01_pin_shape_sigval_param_addr` moved OUT to a dedicated leg — the union-by-value refusal at
    # the two by-value homes retired for the MEASURED INTEGER-class
    # closed set (run-pair receipts .tmp/evidence/m4-w18-pairs/; the
    # RED-first witness: the OLD leg FAILED at tip bytes,
    # .tmp/evidence/m4-w18/logs/L12-*). The shape stays VERBATIM.
    src = ("union w17b_sigval { int sival_int; void *sival_ptr; };\n"
           "int w17b_kill_pid_usb_asyncio(int sig, int errno, "
           "union w17b_sigval addr)\n{\n\treturn sig + addr.sival_int;"
           "\n}\nint main(void) { return 0; }\n")
    rb, _ = _build(src, "p01_lands", "blcc", tmp_path, obj=True)
    assert rb.returncode == 0, rb.stdout + rb.stderr
