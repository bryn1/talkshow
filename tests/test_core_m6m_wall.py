# LINES reason: ONE door-wave (M6m card 13709 / MC 12404.30): the LAST two
# defconfig objects, ONE law, legs grouped per clause below — splitting would
# separate each run-pair from its misplacement witness and stay-loud pin.
r"""M6m {DOOR-12 LAST WALL} — the positional-RESUME law, RED-first at 5f01c53.

THE WALL (m6j L-5 RETRACTION / m6l HORIZON, card 13709): the final 2 defconfig
objects, init/main.o + kernel/trace/trace_export.o, are the trace_event_fields
family. `struct trace_event_fields` is

    struct trace_event_fields {
        const char *type;
        union { struct { const char *name; const int size; const int align;
                        const int is_signed; const int filter_type; };
                int (*define_fields)(struct trace_event_call *); };
    };

and `__field_struct_ext` (include/trace/trace_events.h:412) emits an ARRAY
ELEMENT

    { .type = ..., .name = ..., .size = ..., .align = ..., 0, .filter_type = ... }

where the BARE POSITIONAL `0` sits between `.align` and `.filter_type` and must
RESUME positionally INSIDE the anonymous struct at the next member (is_signed).

THE LAW (own-hands, gcc 11.4 ground truth): a positional initializer that
follows a designator which DESCENDED into an anonymous member continues at the
innermost descended subobject (C 6.7.9p18 + the gnu89 hoist), instead of the
flat re-count that answered gcc-legal rows EXCESS. ONE mechanism: the SAME
designator descent + merge the designators themselves ride (parser `_norm_init`
struct branch + the data `_place_desigs` mirror, both homes, lockstep — the
m4wae1 two-home agreement invariant: a change to one home without the other
turns that pin RED).

The RETRACTED risk (m6i/m6j): a half-movement (one walker only) MISPLACES
members SILENTLY. Every leg here proves placement by READ-BACK: a run-pair whose
exit code is a distinct sentinel per member — a misplaced or dropped resume
lands a wrong value, so the run-pair goes RED even when the object COMPILES.
"""
import os
import re
import sys
import subprocess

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
    """gcc and blcc must AGREE on the read-back exit code; the expect value is
    the gcc-measured truth, so blcc only passes when its member placement and
    the positional resume match the oracle."""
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


def _builds(tmp_path, tag, src):
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    o = tmp_path / (tag + ".o")
    r = blcc(["-c", str(s), "-o", str(o)])
    assert r.returncode == 0, "blcc must build:\n" + r.stderr


# The exact struct + the exact element spelling __field_struct_ext produces,
# with the bare positional resume value in the is_signed slot.
FIELDS = (
    "struct trace_event_fields {\n"
    "  const char *type;\n"
    "  union { struct { const char *name; const int size; const int align;\n"
    "                 const int is_signed; const int filter_type; };\n"
    "          int (*define_fields)(void *);\n"
    "  };\n"
    "};\n")

# ---------------------------------------------------------------- e10 ------
def test_m6m_e10_field_struct_ext_builds(tmp_path):
    # RED at base: `sema: excess elements in struct initializer (§4)` (the
    # `0` after `.align` re-counts the OUTER slots). GREEN: builds rc0.
    _builds(tmp_path, "m6m_e10",
            FIELDS + 'static const struct trace_event_fields f = {\n'
            '  .type = "u32", .name = "val", .size = 4, .align = 4, 0,\n'
            '  .filter_type = 1 };\n'
            'int use(void) { return f.is_signed; }\n')


def test_m6m_e11_is_signed_resume_value(tmp_path):
    # The positional `7` must RESUME into is_signed (read back = 7), not be
    # dropped or land in filter_type. Misplacement -> wrong exit -> RED.
    _pair(tmp_path, "m6m_e11",
          FIELDS + 'static const struct trace_event_fields f = {\n'
          '  .type = "u32", .name = "val", .size = 4, .align = 4, 7,\n'
          '  .filter_type = 9 };\n'
          'int main(void) { const struct trace_event_fields *p = &f;\n'
          '  return p->is_signed; }\n', 7)


def test_m6m_e12_full_member_placement(tmp_path):
    # Every member read back with a distinct sentinel: the resume value (7) is
    # is_signed, the designators carry the rest. A silent swap anywhere in the
    # anon struct changes the weighted sum -> RED. gcc==blcc==71629 mapped:
    # is_signed(7)*1 + size(2)*10 + align(3)*100 + filter_type(9)*... kept <256:
    #   is_signed 7 + size 2*10(=20) + align 3*... keep total <256 ->
    #   is_signed*1 + size*20 + align*30 + filter_type*10 = 7+40+90+90=227.
    _pair(tmp_path, "m6m_e12",
          FIELDS + 'static const struct trace_event_fields f = {\n'
          '  .type = "t", .name = "n", .size = 2, .align = 3, 7,\n'
          '  .filter_type = 9 };\n'
          'int main(void) { const struct trace_event_fields *p = &f;\n'
          '  return p->is_signed * 1 + p->size * 20 + p->align * 30\n'
          '         + p->filter_type * 10; }\n', 227)


def test_m6m_e13_trace_fields_array(tmp_path):
    # THE REAL census shape: an ARRAY of the struct, each element a
    # __field_struct_ext-style row with its own bare positional resume. Three
    # rows; the sum of their is_signed values proves every resume landed.
    _pair(tmp_path, "m6m_e13",
          FIELDS + 'static const struct trace_event_fields fields[] = {\n'
          '  { .type = "a", .name = "x", .size = 1, .align = 1, 1,\n'
          '    .filter_type = 0 },\n'
          '  { .type = "b", .name = "y", .size = 1, .align = 1, 2,\n'
          '    .filter_type = 0 },\n'
          '  { .type = "c", .name = "z", .size = 1, .align = 1, 4,\n'
          '    .filter_type = 0 },\n'
          '};\n'
          'int main(void) { int i, s = 0;\n'
          '  for (i = 0; i < 3; i++) s += fields[i].is_signed;\n'
          '  return s; }\n', 7)


def test_m6m_e14_e60_form_acceptance(tmp_path):
    # The m6j e60 hand-minimized form (positional `1` for is_signed). The
    # RETRACTED refusal-pin m6j_e60 asserted this stays LOUD; the LEAD-GRANTED
    # law-implemented posture (this card) is ACCEPTANCE: it BUILDS and the
    # positional `1` reads back as is_signed (run-pair 1).
    _pair(tmp_path, "m6m_e14",
          "struct fields { const char *type; union { struct { const char"
          " *name; int size; int align; int is_signed; int filter_type; };"
          " }; };\n"
          "static const struct fields f = { .type = \"int\", .name = \"x\","
          " .size = 4, .align = 4, 1, .filter_type = 0 };\n"
          "int main(void) { return f.is_signed; }\n", 1)


def test_m6m_e15_resume_then_redesignate_last_wins(tmp_path):
    # C 6.7.9p19: a later designation of the SAME inner member overwrites the
    # positional resume (last wins) — read back = the redesignation (5), not
    # the positional (1). Proves the resume writes the same slot the later
    # designator targets, not a phantom slot.
    _pair(tmp_path, "m6m_e15",
          FIELDS + 'static const struct trace_event_fields f = {\n'
          '  .type = "t", .name = "n", .size = 0, .align = 0, 1,\n'
          '  .is_signed = 5, .filter_type = 0 };\n'
          'int main(void) { const struct trace_event_fields *p = &f;\n'
          '  return p->is_signed; }\n', 5)


# ------------------------------------------------------ fairness pins ------
def test_m6m_e20_true_excess_stays_loud(tmp_path):
    # GREEN both ends (stay-loud fairness): a positional run that exhausts the
    # OUTER slots (no open subobject to resume into) still answers the §4
    # sentence — the law is a RESUME into an open subobject, never a blank
    # accept. gcc WARNS + builds; blcc is the stricter-than-gcc LOUD (unmooved).
    s = tmp_path / "m6m_e20.c"
    s.write_text("struct s { int a; int b; };\n"
                 "static const struct s x = { .a = 1, 2, 3 };\n"
                 "int g(void){return x.a;}\n")
    r = blcc(["-c", str(s), "-o", str(tmp_path / "m6m_e20.o")])
    assert r.returncode != 0 and re.search(
        r"excess elements in struct initializer", r.stderr), r.stderr


def test_m6m_e21_named_slot_outer_resume_unmoved(tmp_path):
    # GREEN both ends: a positional after a DIRECT (non-descending) designator
    # still resumes at the OUTER level (existing law unmooved): {.a=1, 2, 3}
    # -> a=1,b=2,c=3. Weights keep the exit code under 256 (no mod-256 loss).
    _pair(tmp_path, "m6m_e21",
          "struct s { int a; int b; int c; };\n"
          "static const struct s x = { .a = 1, 2, 3 };\n"
          "int main(void){ return x.a + x.b * 4 + x.c * 16; }\n", 57)
