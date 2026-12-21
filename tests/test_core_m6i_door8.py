# LINES reason: one wave of legs (M6i DOOR-8 combo pair — newline macro
# invocation + the measured-withdrawal pin of the bitfield-width door,
# card 13632 / MC 12404.26): the two door classes were measured together,
# and the refusal pin is only honest beside the law it did NOT open.
r"""M6i {DOOR-8 COMBO PAIR} — two named defconfig doors, measured to
their true prices (card 13632 / MC 12404.26; m6h combo precedent).

  LEVER-2 — SHIPPED HERE (8 defconfig files, exemplar
  drivers/acpi/acpica/dsobject.o, wall `parse: expected an expression,
  found 'struct'`): actypes.h:501-502 `ACPI_CAST_PTR/ACPI_CAST_INDI-
  RECT_PTR` are invoked with the arg-list `(` on the LINE AFTER the
  macro name (Linus-collapsed acpica style):
      acpi_tb_validate_rsdp(ACPI_CAST_PTR
                    (struct acpi_table_rsdp, mem_rover));
  The pp invocation gate (pp_expand/expander.py) only looked for `(`
  inside the CURRENT logical line, so the name was never invoked and the
  parser met `(struct ...` where an expression was expected. THE LAW
  measured at gcc 11.4 -E (probes p_ppnl/p_ppdir/p_ppexp, own hands):
    F\n(t,p)          -> INVOKED (blank lines between do not stop it);
    F\n <directive>   -> NOT invoked (a directive line ends the search);
    F\n <other-token> -> NOT invoked (first code token after the name
                         must be `(` — even when a later line holds it);
    A(->F)\n(t,p)     -> INVOKED for the EXPANSION-PRODUCED fn-like name
                         too (the gate rides the TOKEN stream, not the
                         source text);
    object-like names are unchanged (never consult `(` at all).
  THE FIX: when a function-like name ends the stream, PEEK (without
  consuming) at the following logical lines; a directive line or any
  other first token keeps the shipped not-invoked posture BYTE-IDENTI-
  CAL; `(` pulls the continuation through the SHIPPED `more()` mechanism
  (the R2 multi-line-invocation law) and invokes. One law, one mechanism.

  LEVER-1 — MEASURED, NAMED, PRICED, DELIBERATELY NOT OPENED (9 i915
  files, exemplar drivers/gpu/drm/i915/display/intel_combo_phy.o, wall
  `sema: bitfield width, found '('`): the width is the 5.10 FIELD_FIT/
  __BF_FIELD_CHECK chain — BUILD_BUG_ON_ZERO over a condition that
  feeds `__bf_shf` = `__builtin_ctzll` of a constant mask; fold_truthy
  (blcc/parse_fold.py) has no ctz arm, so the fold answers None and the
  width LOUDs. A ctz arm WAS built and measured this wave (logs/
  door8-red-at-base.txt, retraction block): it unlocks NOTHING — the
  i915 members then fail one fold deeper on the comparison
  `((u32)mask) + (1ULL << ctz) > ((u32)~0U)`, whose correct truth needs
  the §4 WIDTH/WRAP fold surface (unsigned logical `>>`, cast-width
  wrap, unsigned comparison truth). That is the SAME surface the M4WH-
  GB2 sealed door (test_core_m4whgb2.py::test_parse_time_fold_door_is_
  a_different_door) holds in REFUSE posture ("refuses rather than mis-
  answers"). Answering comparisons wrong is WORSE than the wall, and
  opening a sealed door is not this wave's grant — the arm was RE-
  TRACTED because keeping it would churn the nine files' census
  sentence (`bitfield width` -> `negative width`) without unlocking
  one. leg m6i_e20 below PINS the refusal posture (gcc builds, blcc
  refuses with the door's own sentence) so a future half-arm cannot
  churn the sentence without paying the full wrap-law price.

  SUPERSEDED (M6l {DOOR-11}, card 13690 / MC 12404.29, LEAD GRANT
  2026-12-21 in-card): the full price IS paid — the ONE-SHOT numeric
  wrap law (C1 unsigned LOGICAL `>>`, C2 cast-width wrap mod 2^N
  unsigned, C3 unsigned comparison truth, ONE law with the M6j-pattern
  ctz arm) shipped in blcc/parse_fold.py and the e20 witness above
  RETARGETED to ACCEPTANCE form BY NAME (refusal rc=2 at base banked:
  .tmp/m6l-build/logs/leg2-clause-probes-base.txt c4 row). The law +
  the 9 opened i915 bitfield files are named in the SUPERSEDED-MARKER
  header of tests/test_core_m4whgb2.py.
"""
import os
import subprocess

REPO = os.environ.get("BLCC_REPO") or os.path.dirname(
    os.path.dirname(os.path.abspath(__file__)))

# VERBATIM actypes.h:501-502 carrier.
CARRIER_L2 = (
    "typedef unsigned long acpi_uintptr_t;\n"
    "#define ACPI_CAST_PTR(t, p)         ((t *) (acpi_uintptr_t) (p))\n"
    "#define ACPI_CAST_INDIRECT_PTR(t, p)    ((t **) (acpi_uintptr_t) (p))\n")


def blcc(args):
    e = dict(os.environ, PYTHONPATH=REPO, PYTHONDONTWRITEBYTECODE="1")
    return subprocess.run([sys.executable, "-m", "blcc"] + list(args),
                          capture_output=True, text=True, timeout=600,
                          cwd=REPO, env=e)


import sys


def gcc(args, opt="-Os"):
    return subprocess.run(["gcc", "-std=gnu89", opt, "-fno-pic", "-m64"]
                          + list(args),
                          capture_output=True, text=True, timeout=120)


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
    d = os.path.join(REPO, ".tmp", "itest_m6i")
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


def blcc_run(asm_text, tag):
    objs = [_as_file(asm_text, tag)]
    out = _fresh(tag)
    r = subprocess.run(["ld", "-static", "-e", "_start", "-o", out] + objs,
                       cwd=REPO, capture_output=True, text=True, timeout=60)
    assert r.returncode == 0, "ld failed (blcc side):\n" + r.stderr
    p = subprocess.run([out], capture_output=True, text=True, timeout=60)
    return p.stdout, p.returncode


def gcc_run(src_text, tag, opt="-Os"):
    src = _write(_fresh(tag) + ".c", src_text)
    rt = _as_file(RUNTIME_S, tag + "_rt")
    out = _fresh(tag)
    r = subprocess.run(["gcc", opt, "-w", "-static", "-nostdlib",
                        "-ffreestanding", "-e", "_start",
                        "-o", out, str(src), rt],
                       cwd=REPO, capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, "gcc link failed:\n" + r.stderr
    p = subprocess.run([out], capture_output=True, text=True, timeout=60)
    return p.stdout, p.returncode


def pair_exit(src_text, tag, want, opt="-Os"):
    """run-pair with exit-code law: both engines run, exit codes equal
    EACH OTHER and equal the measured `want` (m6d..m6h house)."""
    asm = blcc_asm_text(src_text, tag)
    b_out, b_rc = blcc_run(asm, tag)
    g_out, g_rc = gcc_run(src_text, tag, opt=opt)
    assert b_out == g_out, "stdout diverge:\nblcc={!r}\ngcc={!r}".format(
        b_out, g_out)
    assert b_rc == g_rc == want, "exit blcc={} gcc={} want={}".format(
        b_rc, g_rc, want)


def _loud_both(src_text, tmp_path, tag):
    """compile-only twin: BOTH compilers reject — the law's loud side."""
    s = tmp_path / (tag + ".c")
    s.write_text(src_text)
    g = gcc(["-c", str(s), "-o", str(tmp_path / (tag + ".g.o"))])
    b = blcc(["-c", str(s), "-o", str(tmp_path / (tag + ".b.o"))])
    assert g.returncode != 0, "gcc must reject:\n" + g.stderr
    assert b.returncode != 0, "blcc must reject:\n" + b.stderr


def _pp_has(engine, src_text, tmp_path, tag, needle, expect):
    s = tmp_path / (tag + ".c")
    s.write_text(src_text)
    if engine == "gcc":
        r = gcc(["-E", str(s)])
    else:
        r = blcc(["-E", str(s)])
    assert r.returncode == 0, engine + " -E failed:\n" + r.stderr[:400]
    present = needle in r.stdout
    assert present == expect, "{} -E {} {!r}".format(
        engine, "has" if expect else "MUST NOT have", needle)


# ==================== LEVER-2 — the shipped law ==========================

# e10 THE door, MINIMAL carrier (actypes.h:501-502 VERBATIM): the call
# spells the macro name at the line end and the `(` on the next line
# (acpica collapsed style). RED at base: `parse: expected an expression,
# found 'struct'` — the name is left unexpanded and the parser meets the
# cast type where an expression was expected.
def test_m6i_e10_newline_cast_macro_door_carrier(tmp_path):
    src = CARRIER_L2 + \
        "struct node { int x; };\n" \
        "int main(void){ struct node *p = 0;\n" \
        "  struct node **pp = ACPI_CAST_INDIRECT_PTR\n" \
        "  (struct node, &p);\n" \
        "  return (int)(sizeof(pp) - sizeof(acpi_uintptr_t)); }\n"
    pair_exit(src, "m6i_e10", 0)


# e11 the whitespace spellings MEASURED at gcc (probe p_ppnl): blank
# lines and spaces between the name and `(` do NOT stop the invocation.
def test_m6i_e11_blank_lines_still_invoke(tmp_path):
    src = \
        "#define F(t, p) ((t *)(p))\n" \
        "struct S { int a; };\n" \
        "int main(void){ struct S s; s.a = 7;\n" \
        "  struct S *q =\n" \
        "\n" \
        "  F\n" \
        "\n" \
        "\n" \
        "  (struct S, &s);\n" \
        "  return q->a ^ 7; }\n"
    pair_exit(src, "m6i_e11", 0)


# e12 NOT-invoked twin, own hands: a function-like name at the line end
# followed by a line whose first token is NOT `(` stays UNEXPANDED
# (gcc p_ppnl g3; both reject — F is undeclared as a value). This leg
# is GREEN at base and MUST stay GREEN: the fix may never INVOKED-ify
# the shipped not-invoked posture.
def test_m6i_e12_other_token_continuation_stays_loud(tmp_path):
    _loud_both(
        "#define F(t, p) ((t *)(p))\n"
        "int main(void){\n\treturn F\n\t;\n}\n", tmp_path, "m6i_e12")


# e13 DIRECTIVE-in-between twin (gcc p_ppdir fa MEASURED: a directive
# line ends the invocation search even while the macro is still
# defined). GREEN at base; MUST stay GREEN.
def test_m6i_e13_directive_between_stays_loud(tmp_path):
    _loud_both(
        "#define F(t, p) ((t *)(p))\n"
        "#define OTHER 1\n"
        "struct S { int a; };\n"
        "struct S *f(struct S *x) {\n"
        "\treturn F\n"
        "\t#define MORE 2\n"
        "\t(struct S, x);\n"
        "}\n"
        "int main(void){ return 0; }\n", tmp_path, "m6i_e13")


# e14 the -E face of the SAME law (the pp answer surface): the invoked
# spellings carry the expansion; the not-invoked spellings must NOT
# (gcc p_ppdir fb measured the expansion-less face). Presence-of-
# expansion comparison — the two engines' -E layouts legitimately
# differ, the expansion's presence does not.
def test_m6i_e14_pp_expansion_presence(tmp_path):
    _pp_has("gcc", "struct S { int a; };\n#define F(t, p) ((t *)(p))\n"
            "struct S *g(struct S *x) { return F\n"
            "\t(struct S, x); }\n"
            "int main(void){return 0;}\n",
            tmp_path, "m6i_e14a", "((struct S *)(x))", True)
    _pp_has("blcc", "struct S { int a; };\n#define F(t, p) ((t *)(p))\n"
            "struct S *g(struct S *x) { return F\n"
            "\t(struct S, x); }\n"
            "int main(void){return 0;}\n",
            tmp_path, "m6i_e14b", "((struct S *)(x))", True)
    _pp_has("gcc", "struct S { int a; };\n#define F(t, p) ((t *)(p))\n"
            "#define OTHER 1\n"
            "struct S *g(struct S *x) { return F\n"
            "\tOTHER\n"
            "\t(struct S, x); }\n"
            "int main(void){return 0;}\n",
            tmp_path, "m6i_e14c", "((struct S *)(x))", False)
    _pp_has("blcc", "struct S { int a; };\n#define F(t, p) ((t *)(p))\n"
            "#define OTHER 1\n"
            "struct S *g(struct S *x) { return F\n"
            "\tOTHER\n" \
            "\t(struct S, x); }\n"
            "int main(void){return 0;}\n",
            tmp_path, "m6i_e14d", "((struct S *)(x))", False)


# e15 object-like macro at a line end: NEVER consults `(` — the shipped
# posture rides byte-identical (GREEN at base; anti-drift pin).
def test_m6i_e15_object_like_at_eol_unchanged(tmp_path):
    src = "#define OBJ 5\nint main(void){ return OBJ\n;\n}\n"
    pair_exit(src, "m6i_e15", 5)


# e16 the shipped R2 multi-line-invocation law UNMOVED: name AND `(` on
# the first line, argument spans lines (GREEN at base; the fix must not
# disturb it).
def test_m6i_e16_same_line_open_still_spans(tmp_path):
    src = \
        "#define F(t, p) ((t *)(p))\n" \
        "struct S { int a; };\n" \
        "int main(void){ struct S s; s.a = 2;\n" \
        "  struct S *q = F (struct S,\n" \
        "      &s);\n" \
        "  return q->a ^ 2; }\n"
    pair_exit(src, "m6i_e16", 0)


# e17 a function-like name on the file's LAST line: the peek reaches
# EOF and keeps the not-invoked posture (both reject; the peek must
# never hang or invent a line). GREEN at base; anti-drift pin.
def test_m6i_e17_name_at_eof_stays_loud(tmp_path):
    _loud_both(
        "#define F(t, p) ((t *)(p))\n"
        "int main(void){\n\treturn F\n", tmp_path, "m6i_e17")


# e18 the gate rides the TOKEN stream, not the source text (gcc p_ppexp
# MEASURED): an expansion-PRODUCED function-like name at the line end
# is invoked by the next line's `(` too — object-like A->F and the
# double-spell P/Q carriers both expand.
def test_m6i_e18_expansion_produced_name_invokes(tmp_path):
    src = \
        "#define F(t, p) ((t *)(p))\n" \
        "#define A F\n" \
        "struct S { int a; };\n" \
        "#define P(x) ((x)+1)\n" \
        "#define Q P\n" \
        "int main(void){ struct S s; s.a = 4; int v = 9;\n" \
        "  struct S *q =\n" \
        "\tA\n" \
        "\t(struct S, &s);\n" \
        "  return (q->a ^ 4) + (Q\n\t(v) - 10);\n" \
        "}\n"
    pair_exit(src, "m6i_e18", 0)


# e22 TWO newline invocations back-to-back on consecutive lines: after
# the first invocation merges, the scan must find the SECOND name-at-EOL
# + next-line `(` pair in the same run (the merged-stream posture).
def test_m6i_e22_back_to_back_newline_invokes(tmp_path):
    src = \
        "#define F(t, p) ((t *)(p))\n" \
        "struct S { int a; };\n" \
        "int main(void){ struct S s1, s2; s1.a = 1; s2.a = 2;\n" \
        "  struct S *a = F\n" \
        "  (struct S, &s1);\n" \
        "  struct S *b = F\n" \
        "  (struct S, &s2);\n" \
        "  return (a->a ^ 1) + (b->a ^ 2); }\n"
    pair_exit(src, "m6i_e22", 0)


# e23 the arg-list itself spans lines AND begins on the next line (the
# newline-open law and the shipped multi-line-args law COMPOSE):
# F\n(struct S,\n &s); — RED at base.
def test_m6i_e23_newline_open_with_spanning_args(tmp_path):
    src = \
        "#define F(t, p) ((t *)(p))\n" \
        "struct S { int a; };\n" \
        "int main(void){ struct S s; s.a = 3;\n" \
        "  struct S *q = F\n" \
        "  (struct S,\n" \
        "   &s);\n" \
        "  return q->a ^ 3; }\n"
    pair_exit(src, "m6i_e23", 0)


# ============ LEVER-1 — the priced door, OPENED by M6l (M4WHGB2 grant) ===

# e20 THE bitfield-width door — PRICED here at m6i, OPENED by M6l
# {DOOR-11} (card 13690, LEAD GRANT 2026-12-21; SUPERSEDED note in the
# module docstring). Base history kept honest: at m6i and at e67e843 this
# row was the REFUSAL pin (gcc built the ctz-spelled width, blcc LOUDed
# its census sentence — honest wall, never a mis-answer; RED receipt
# .tmp/m6l-build/logs/leg2-clause-probes-base.txt c4). The e20 body now
# rides ACCEPTANCE form BY NAME: the shipped wrap law folds the width.
def test_m6i_e20_bitfield_width_refusal_posture(tmp_path):
    # M6l {DOOR-11} RETARGET BY NAME (card 13690 / MC 12404.29, LEAD
    # GRANT 2026-12-21 in-card): this was the LEVER-1 REFUSAL pin — gcc
    # built the ctz-spelled width, blcc LOUDed the census sentence. The
    # door it priced is now OPENED (the M4WHGB2 wrap law shipped in
    # blcc/parse_fold.py — see the module SUPERSEDED note and
    # tests/test_core_m4whgb2.py's retarget header for the law + the 9
    # i915 files). ACCEPTANCE form now, INTENT preserved (the pin always
    # said: gcc's truth is the answer, half-arms are forbidden): gcc rc0
    # at base AND here; blcc rc2 at base (logs/leg2-clause-probes-base.txt
    # c4 row), blcc rc0 HERE — the width folds 5, the member fits, the
    # posture no longer churns because the FULL law paid the price.
    s = tmp_path / "m6i_e20.c"
    s.write_text(
        "struct S { unsigned int f : (__builtin_ctzll(16ULL) + 1);"
        " unsigned int g; };\n"
        "int main(void){ struct S s; s.f = 31; s.g = 1;\n"
        "  return (int)(sizeof(struct S) == 8 && s.f == 31 && s.g == 1"
        " ? 10 : 1); }\n")
    g = gcc(["-c", str(s), "-o", str(tmp_path / "m6i_e20.g.o")])
    assert g.returncode == 0, "gcc builds it (measured):\n" + g.stderr
    b = blcc(["-c", str(s), "-o", str(tmp_path / "m6i_e20.b.o")])
    assert b.returncode == 0, \
        "the wrap law opened the width fold, rc={}: {}".format(
            b.returncode, b.stderr)
