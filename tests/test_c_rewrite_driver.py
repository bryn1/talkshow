r"""M8 T8 (MC 13792 / card 13868) — C driver, depfile, kbuild wrapper.

Ported from era tests/test_driver.py, tests/test_depfile_m4.py,
tests/test_cc_wrapper_m4.py (case census in .tmp/T8-evidence.md) plus
the DESIGN-v2 §4.1 mode-arity REDs: -E/-c/link-one with n_ins 0 or >=2
-> rc 2 usage; --link-static with any non-.o operand -> LOUD rc 2
naming the operand; missing -o on -c/--link-static -> rc 2.
The C binary is c/build/blcc (make -C c all); the wrapper is
c/bin/blcc-cc (execs c/build/blcc-cc). gcc/as/ld are host tools HERE
(T11 deletes the shell-outs).
"""
import glob
import os
import re
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
C_DIR = os.path.join(REPO, "c")
BLCC = os.path.join(C_DIR, "build", "blcc")
BLCC_CC = os.path.join(C_DIR, "bin", "blcc-cc")
TMP = os.path.join(REPO, ".tmp")
RETURN3 = "int main(void){ return 3; }\n"


def _build():
    r = subprocess.run(["make", "-C", C_DIR, "all"], capture_output=True,
                       text=True, timeout=600)
    assert r.returncode == 0, "make -C c all FAILED:\n" + r.stdout + r.stderr


def blcc(*args):
    return subprocess.run([BLCC] + list(args), cwd=REPO, capture_output=True,
                          text=True, timeout=60)


def src_file(tag, text):
    os.makedirs(TMP, exist_ok=True)
    p = os.path.join(TMP, "t8_%s.%d.c" % (tag, os.getpid()))
    with open(p, "w") as fh:
        fh.write(text)
    return p


def test_link_success_exit0_runs_scratch_cleaned():
    _build()
    src = src_file("ok", RETURN3)
    out = os.path.join(TMP, "t8_ok_out.%d" % os.getpid())
    r = blcc(src, "-o", out)
    assert r.returncode == 0, r.stderr
    assert subprocess.call([out]) == 3
    assert not glob.glob(os.path.join(TMP, "t8_ok_out.*.s"))
    assert not glob.glob(os.path.join(TMP, "t8_ok_out.*.o"))
    os.remove(out); os.remove(src)


def test_usage_errors_exit2():
    _build()
    assert blcc("--wat").returncode == 2
    assert blcc("samples/hello.c").returncode == 2  # no -o
    r = blcc("-o", "x")  # no input
    assert r.returncode == 2
    assert "usage" in r.stderr


def test_missing_main_exit2():
    _build()
    src = src_file("nomain", "int f(void){ return 0; }\n")
    r = blcc(src, "-o", os.path.join(TMP, "t8_x.%d" % os.getpid()))
    assert r.returncode == 2 and "main" in r.stderr
    os.remove(src)


def test_diagnostic_exit2_names_file_line_col():
    _build()
    src = src_file("nosemi", "int main(void){ return 1 }\n")
    r = blcc(src, "-o", os.path.join(TMP, "t8_x.%d" % os.getpid()))
    assert r.returncode == 2
    assert re.search(r"t8_nosemi\.\d+\.c:\d+:\d+: (lex|pp|parse|sema):", r.stderr), r.stderr
    os.remove(src)


def test_emit_asm_keeps_output_s():
    _build()
    src = src_file("emit", RETURN3)
    out = os.path.join(TMP, "t8_emit_out.%d" % os.getpid())
    r = blcc(src, "-o", out, "--emit-asm")
    assert r.returncode == 0, r.stderr
    assert "_start:" in r.stdout
    with open(out + ".s") as fh:
        assert "_start:" in fh.read()
    os.remove(out); os.remove(out + ".s"); os.remove(src)


def test_verbose_echoes_no_external_commands():
    """T11: the as/ld shell-outs are DELETED — -v must not echo any
    external tool command line (no `as --64`, no `ld -static`)."""
    _build()
    src = src_file("verb", RETURN3)
    out = os.path.join(TMP, "t8_verb_out.%d" % os.getpid())
    r = blcc(src, "-o", out, "-v")
    assert r.returncode == 0, r.stderr
    assert not re.search(r"^as --64", r.stdout, re.M)
    assert not re.search(r"^ld -static", r.stdout, re.M)
    os.remove(out); os.remove(src)


def test_linker_failure_exit3_no_scratch_s():
    """T11: internal linker — undefined symbol is LOUD rc 3 naming it;
    no external-tool scratch .s is left behind."""
    _build()
    src = src_file("link", "long nowhere(void);\nint main(void){ return nowhere(); }\n")
    out = os.path.join(TMP, "t8_link_out.%d" % os.getpid())
    r = blcc(src, "-o", out)
    assert r.returncode == 3 and "nowhere" in r.stderr
    assert not glob.glob(os.path.join(TMP, "t8_link_out.*.s"))
    for f in glob.glob(os.path.join(TMP, "t8_link_out.*")):
        os.remove(f)
    os.remove(src)


def test_E_mode_preprocess_only():
    _build()
    src = src_file("e", "#define X 42\nint main(void){ return X; }\n")
    r = blcc("-E", src)
    assert r.returncode == 0 and "42" in r.stdout, r.stderr
    os.remove(src)


def test_c_mode_produces_object_no_main_gate():
    _build()
    src = src_file("c", "int f(void){ return 0; }\n")
    out = os.path.join(TMP, "t8_c.%d.o" % os.getpid())
    r = blcc("-c", src, "-o", out)
    assert r.returncode == 0, r.stderr
    assert os.path.exists(out)
    os.remove(out); os.remove(src)


def test_c_failure_leaves_no_output():
    _build()
    src = src_file("cfail", "int f(void){ return 1 }\n")
    out = os.path.join(TMP, "t8_cfail.%d.o" % os.getpid())
    if os.path.exists(out):
        os.remove(out)
    r = blcc("-c", src, "-o", out)
    assert r.returncode == 2 and not os.path.exists(out)
    os.remove(src)


# ---- §4.1 mode-arity REDs -------------------------------------------

def test_arity_E_zero_or_two_inputs_rc2():
    _build()
    assert blcc("-E").returncode == 2
    assert blcc("-E", "a.c", "b.c").returncode == 2


def test_arity_c_zero_or_two_inputs_rc2():
    _build()
    assert blcc("-c", "-o", "x.o").returncode == 2
    assert blcc("-c", "a.c", "b.c", "-o", "x.o").returncode == 2


def test_arity_link_one_two_inputs_rc2():
    _build()
    r = blcc("a.c", "b.c", "-o", "x")
    assert r.returncode == 2 and "more than one input" in r.stderr


def test_arity_missing_o_on_c_and_link_static_rc2():
    _build()
    assert blcc("-c", "x.c").returncode == 2
    assert blcc("--link-static", "a.o").returncode == 2


def test_link_static_non_o_operand_loud_rc2_names_operand():
    _build()
    r = blcc("--link-static", "a.o", "bad.c", "-o", "x")
    assert r.returncode == 2 and "bad.c" in r.stderr
    r = blcc("--link-static", "a.txt", "-o", "x")
    assert r.returncode == 2 and "a.txt" in r.stderr


def test_link_static_zero_inputs_rc2():
    _build()
    assert blcc("--link-static", "-o", "x").returncode == 2


def test_link_static_links_objects():
    _build()
    src = src_file("ls", RETURN3)
    obj = os.path.join(TMP, "t8_ls.%d.o" % os.getpid())
    out = os.path.join(TMP, "t8_ls_out.%d" % os.getpid())
    assert blcc("-c", src, "-o", obj).returncode == 0
    r = blcc("--link-static", obj, "-o", out)
    assert r.returncode == 0, r.stderr
    assert subprocess.call([out]) == 3
    os.remove(obj); os.remove(out); os.remove(src)


# ---- depfile ----------------------------------------------------------

def test_depfile_shape_default_target_and_wrap(tmp_path):
    _build()
    (tmp_path / "h.h").write_text("#define H 1\n")
    src = tmp_path / "sub_abc.c"
    src.write_text('#include "h.h"\nint f(void){ return H; }\n')
    r = blcc("-Wp,-MMD,%s" % (tmp_path / "abc.d"), "-c", str(src),
             "-o", str(tmp_path / "zz.o"))
    assert r.returncode == 0, r.stderr
    content = (tmp_path / "abc.d").read_text()
    # default target = source stem .o, NEVER the -o operand
    assert content.startswith("sub_abc.o:"), content
    assert "zz.o" not in content
    assert str(src) in content and str(tmp_path / "h.h") in content
    assert content.endswith("\n")


def test_depfile_MT_accumulates_and_escape(tmp_path):
    _build()
    (tmp_path / "sp ace.h").write_text("")
    src = tmp_path / "e.c"
    src.write_text('#include "sp ace.h"\nint f(void){ return 0; }\n')
    r = blcc("-Wp,-MT,aa.o", "-Wp,-MQ,bb.o", "-Wp,-MMD,%s" % (tmp_path / "e.d"),
             "-c", str(src), "-o", str(tmp_path / "e.o"))
    assert r.returncode == 0, r.stderr
    content = (tmp_path / "e.d").read_text()
    assert content.startswith("aa.o bb.o:"), content
    assert r"sp\ ace.h" in content


def test_depfile_write_point_pp_ok_compile_fail_stays(tmp_path):
    _build()
    src = tmp_path / "bad.c"
    src.write_text("int f(void){ return 1 }\n")  # parse fail, pp ok
    r = blcc("-Wp,-MMD,%s" % (tmp_path / "bad.d"), "-c", str(src),
             "-o", str(tmp_path / "bad.o"))
    assert r.returncode == 2
    assert (tmp_path / "bad.d").exists()  # gcc-measured write point
    assert not (tmp_path / "bad.o").exists()


def test_depfile_pp_fail_writes_nothing(tmp_path):
    _build()
    src = tmp_path / "ppfail.c"
    src.write_text('#include "no_such_header_xyz.h"\nint f(void){ return 0; }\n')
    r = blcc("-Wp,-MMD,%s" % (tmp_path / "pp.d"), "-c", str(src),
             "-o", str(tmp_path / "pp.o"))
    assert r.returncode == 2
    assert not (tmp_path / "pp.d").exists()


def test_depfile_bad_wp_rejects_rc2(tmp_path):
    _build()
    src = tmp_path / "x.c"
    src.write_text("int f(void){ return 0; }\n")
    r = blcc("-Wp,-ZZ,foo", "-c", str(src), "-o", str(tmp_path / "x.o"))
    assert r.returncode == 2 and "-Wp" in r.stderr


# ---- cc wrapper -------------------------------------------------------

def _wrap(args, tmp_path, env_extra=None):
    _build()
    env = dict(os.environ,
               BLCC_DELEGATE_LOG=str(tmp_path / "deleg.log"),
               BLCC_PROBE_LOG=str(tmp_path / "probe.log"))
    if env_extra:
        env.update(env_extra)
    return subprocess.run([BLCC_CC] + list(args), capture_output=True,
                          text=True, timeout=60, cwd=str(tmp_path), env=env)


def _rows(tmp_path, name):
    p = tmp_path / name
    return p.read_text().splitlines() if p.exists() else []


def test_wrap_unknown_flag_rejects_naming_it(tmp_path):
    r = _wrap(["-D__KERNEL__", "--frobnicate", "x.c"], tmp_path)
    assert r.returncode == 2 and "--frobnicate" in r.stderr


def test_wrap_ledger_env_required(tmp_path):
    r = _wrap(["--version"], tmp_path,
              {"BLCC_DELEGATE_LOG": "", "BLCC_PROBE_LOG": ""})
    assert r.returncode == 2
    assert "BLCC_DELEGATE_LOG" in r.stderr and "BLCC_PROBE_LOG" in r.stderr


def test_wrap_blcc_path_compiles_and_ledgers(tmp_path):
    (tmp_path / "u.c").write_text("long g(void){ return 0; }\n")
    r = _wrap(["-D__KERNEL__", "-c", str(tmp_path / "u.c"),
               "-o", str(tmp_path / "u.o")], tmp_path)
    assert r.returncode == 0, r.stderr
    assert (tmp_path / "u.o").exists()


def test_wrap_missing_target_delegate_malformed(tmp_path):
    (tmp_path / "a.S").write_text(".text\n.globl _start\n_start: ret\n")
    r = _wrap(["-c", str(tmp_path / "a.S")], tmp_path)
    assert r.returncode == 2 and "MISSING-TARGET" in r.stderr
    rows = _rows(tmp_path, "deleg.log")
    assert rows and rows[0].startswith("delegate  "), rows  # 4-field shape


def test_wrap_probe_writes_only_probe_ledger(tmp_path):
    r = _wrap(["--version"], tmp_path)
    assert r.returncode == 0, r.stderr
    assert _rows(tmp_path, "probe.log")
    assert not _rows(tmp_path, "deleg.log")


def test_wrap_g_rejects_on_blcc_path(tmp_path):
    (tmp_path / "u.c").write_text("long g(void){ return 0; }\n")
    r = _wrap(["-D__KERNEL__", "-g", "-c", str(tmp_path / "u.c"),
               "-o", str(tmp_path / "u.o")], tmp_path)
    assert r.returncode == 2 and "-g" in r.stderr
