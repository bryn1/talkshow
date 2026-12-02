"""M4-CLOSE W9 {STRUCT-EXPR} (card 12404.2.191 / job 12986, base d25a11b):
the C99 function-parameter array declarator `T p[ static qual-opt expr ]`.

THE DEFECT (sims card 12972 §A3, W9 row — six units, probe family "expected
an expression, found X"): include/linux/selection.h:43 getconsxy/putconsxy
spell `unsigned char xy[static 2]` / `[static const 2]` (C99 6.7.5.2/3). The
declarator walk's bracket arm fed EVERYTHING inside `[ ]` straight to the
expression parser, which died LOUD on the token `static` (col 66 = the `s` of
`static` in getconsxy). The six tty/vt/vgacon units — tty_io, vt/selection,
vt/vc_screen, vt/vt, vt/vt_ioctl, video/console/vgacon — all include the
header; their streams (sealed) sit red at this wall. THE WAVE EXPECTS the
accept ladder 637 -> 643 by EXACTLY those six (PREDICTED-NAMED; deviations
STOP+NAME).

THE LAW as landed: inside `[`, an optional `static` then optional type
qualifiers are PARSED-AND-DROPPED before the size expression (W2.5
layout-ignore posture: the parameter decays to `T *` either way; the size
only matters for VLA semantics this subset never reaches). A consumed
static/qualifier REQUIRES a size — `[static]` stays LOUD (gcc rc1 twin).
NAMED DEVIATION (volume measured 0): at NON-parameter scope the law is NOT
relaxed — the consumption arm fires ONLY in parameter context, so file-scope
`int a[static 2];`, struct members and typedef-position spellings stay LOUD
rc2 exactly where gcc rejects them ("static or type qualifiers in
non-parameter array declarator", measured m07/m08/m13/m14). Every `[static`
in the 706 sealed streams sits in a parameter declarator (grep leg below).

Oracle-first matrix: .tmp/m4-w9-build/oracle/ (gcc 11.4 -std=gnu89 -Os at
this card). RED-first battery capture at base bytes:
.tmp/m4-w9-build/logs/w9-battery-red-base.txt (twin legs fail at d25a11b;
the `found 'static'` sentence matches the probe walls verbatim).
"""
import os
import subprocess
import sys

import pytest  # noqa: E402

REPO = os.environ.get("BLCC_REPO") or os.path.dirname(os.path.dirname(
    os.path.abspath(__file__)))
STREAMS = os.path.join(REPO, "..", ".tmp", "m4-plan", "streams")

SIX = ["drivers_tty_tty_io.c.i", "drivers_tty_vt_selection.c.i",
       "drivers_tty_vt_vc_screen.c.i", "drivers_tty_vt_vt.c.i",
       "drivers_tty_vt_vt_ioctl.c.i", "drivers_video_console_vgacon.c.i"]


def blcc(args):
    e = dict(os.environ, PYTHONPATH=REPO, PYTHONDONTWRITEBYTECODE="1")
    return subprocess.run([sys.executable, "-m", "blcc"] + list(args),
                          capture_output=True, text=True, timeout=600,
                          cwd=REPO, env=e)


def gcc(args):
    return subprocess.run(["gcc", "-std=gnu89", "-Os"] + list(args),
                          capture_output=True, text=True, timeout=120)


def twin(tmp_path, tag, src):
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    gr = gcc(["-c", str(s), "-o", str(tmp_path / (tag + ".g.o"))])
    assert gr.returncode == 0, "oracle must accept ({}):\n{}".format(
        tag, gr.stderr)
    br = blcc(["-c", str(s), "-o", str(tmp_path / (tag + ".b.o"))])
    assert br.returncode == 0, "blcc must accept ({}):\n{}".format(
        tag, br.stderr)


def loud_pair(tmp_path, tag, src, frag):
    s = tmp_path / (tag + ".c")
    s.write_text(src)
    gr = gcc(["-c", str(s), "-o", str(tmp_path / (tag + ".g.o"))])
    assert gr.returncode != 0, "oracle must reject ({}):\n{}".format(
        tag, gr.stderr)
    br = blcc(["-c", str(s), "-o", str(tmp_path / (tag + ".b.o"))])
    assert br.returncode == 2 and frag in br.stderr, \
        "blcc must LOUD naming '{}' ({}):\n{}".format(frag, tag,
                                                      br.stderr[:400])


# ---- the mini-pair: shapes that MUST land rc0 (oracle-accepted) ----------

def test_w9_static_2_param_twin(tmp_path):
    twin(tmp_path, "w9_static2",
         "void getconsxy(const int *vc, unsigned char xy[static 2]);\n"
         "int f(void) { return 0; }\n")


def test_w9_static_const_2_param_twin(tmp_path):
    twin(tmp_path, "w9_staticconst2",
         "void putconsxy(int *vc, unsigned char xy[static const 2]);\n"
         "int f(void) { return 0; }\n")


def test_w9_qualifier_only_param_twin(tmp_path):
    # `[ const 2 ]` / `[__restrict 3]` — qualifier without static is still
    # 6.7.5.2/3 spelling; oracle rc0 (m03/m12), blcc must follow. NOTE m04:
    # bare `restrict` is NOT a gnu89 keyword (gcc rc1 "restrict undeclared")
    # — the kernel spells `__restrict`; pinned in the twin form.
    twin(tmp_path, "w9_const2",
         "void q(const unsigned char xy[const 2]);\nint f(void){return 0;}\n")
    twin(tmp_path, "w9_restrict3",
         "void r(unsigned char xy[__restrict 3]);\n"
         "int f(void){return 0;}\n")


def test_w9_selection_h_verbatim_pair(tmp_path):
    # include/linux/selection.h:42-44 VERBATIM (getconsxy + putconsxy) —
    # the wall site exactly as the six streams see it.
    twin(tmp_path, "w9_selection", """
struct vc_data;
extern void complement_pos(struct vc_data *vc, int offset);
extern void getconsxy(const struct vc_data *vc, unsigned char xy[static 2]);
extern void putconsxy(struct vc_data *vc, unsigned char xy[static const 2]);
int probe(void);
""")


# ---- the LOUD twins: shapes the oracle rejects stay LOUD ------------------

def test_w9_static_without_size_loud(tmp_path):
    loud_pair(tmp_path, "w9_static_bare",
              "void q(unsigned char xy[static]);\nint f(void){return 0;}\n",
              "expected an expression")


def test_w9_qual_without_size_twin(tmp_path):
    # MEASURED oracle face: `[const]`/`[volatile]` (qualifier, no size) is
    # C99-LEGAL (unspecified size, like []) — a TWIN, not a LOUD form. Only
    # a consumed `static` mandates the size (the leg above).
    twin(tmp_path, "w9_const_bare",
         "void q(unsigned char xy[const]);\nint f(void){return 0;}\n")
    twin(tmp_path, "w9_volatile_bare",
         "void v(unsigned char xy[volatile]);\nint f(void){return 0;}\n")


def test_w9_vla_static_size_twin(tmp_path):
    # oracle m10 rc0: `void f(int n, unsigned char xy[static n]);` is the
    # VLA form (n a PRIOR parameter). blcc's param proxy decays the array to
    # T* and ignores the size — pinned here as the MEASURED twin (the size
    # law can never re-execute on a decayed parameter anyway).
    twin(tmp_path, "w9_static_vla",
         "void q(int n, unsigned char xy[static n]);\n"
         "int f(void) { return 0; }\n")


def test_w9_nonparameter_static_loud(tmp_path):
    # gcc's OWN sentence (m07/m13/m14): "static or type qualifiers in
    # non-parameter array declarator". blcc keeps the ordinary expression
    # parser on `static` there — LOUD rc2 naming the token (the new arm
    # consumes ONLY in parameter context). Volume-pinned zero in corpus.
    loud_pair(tmp_path, "w9_filescope",
              "int a[static 2];\n", "expected an expression")
    loud_pair(tmp_path, "w9_member",
              "struct s { int a[static 2]; };\n", "expected an expression")


# ---- the NAMED volume-0 deviation + the corpus face ----------------------

def test_w9_streams_face_zero_filescope_static(tmp_path):
    # grep law: EVERY `[static` in the sealed corpus sits behind a
    # parameter declarator — the accept-and-drop deviation has volume 0.
    if not os.path.isdir(STREAMS):
        import pytest
        pytest.skip("pinned corpus is host content")
    p = subprocess.run(
        ["grep", "-r", r"\[static", STREAMS],
        capture_output=True, text=True, timeout=300)
    for ln in p.stdout.splitlines():
        body = ln.split(":", 1)[1] if ":" in ln else ln
        assert "(" in body.split("[static")[0].split(";")[-1], (
            "file-scope [static found — the volume-0 deviation is priced "
            "wrong now: " + ln[:200])


@pytest.mark.skipif(not os.path.isdir(STREAMS),
                    reason="kernel-tier leg: pinned streams corpus")
def test_w9_six_streams_advance_past_selection_wall(tmp_path):
    # compile the LEDGER-CLEAN face (test_core_m4waz1 law — the sealed .i
    # carries gcc '# ' linemarkers the harvest strips; ONE mechanism,
    # imported, corpus dir passed EXPLICITLY).
    import test_core_m4waz1 as waz1
    for s in SIX:
        p = os.path.join(STREAMS, s)
        if not os.path.exists(p):
            pytest.skip("stream missing: " + s)
        src = tmp_path / ("clean_" + s)
        src.write_text(waz1._ledger_clean_src(s, STREAMS), encoding="utf-8")
        r = blcc(["-c", str(src), "-o", str(tmp_path / (s + ".o"))])
        assert r.returncode == 0, \
            "%s must now ACCEPT (rc0); got rc=%d:\n%s" % (
                s, r.returncode, r.stderr[:600])
        assert "selection.h" not in r.stderr, s
