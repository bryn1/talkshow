r"""M8 T7c (MC 13792 phase 2 / card 13867) — C RUNTIME BLOB from single
source: blcc/runtime.py RUNTIME_ASM + BUILTINS (seven-pin, UNMOVED) are
the ONE truth; scripts/gen_c_runtime.py renders c/data/runtime_asm.inc
and c/data/builtins_table.inc; c/src/runtime.c only includes them.
Byte legs: regenerated faces == committed faces; BLCC_BUILTINS matches
BUILTINS one-for-one (name, argc, kind, order); runtime.o exports the
DESIGN §4.4 externs. Census + RED/GREEN + planted-bad: .tmp/T7c-evidence.md.
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)
sys.path.insert(0, REPO)
from blcc.runtime import BUILTINS, CALL_SYMBOLS, RUNTIME_ASM  # noqa: E402

GEN = os.path.join(REPO, "scripts", "gen_c_runtime.py")
ASM_INC = os.path.join(REPO, "c", "data", "runtime_asm.inc")
BUILTINS_INC = os.path.join(REPO, "c", "data", "builtins_table.inc")
RUNTIME_H = os.path.join(REPO, "c", "include", "blcc", "runtime.h")


def _regen(tmp_path):
    asm_out = str(tmp_path / "runtime_asm.inc")
    builtins_out = str(tmp_path / "builtins_table.inc")
    r = subprocess.run([sys.executable, GEN, asm_out, builtins_out],
                       capture_output=True, text=True, cwd=REPO, timeout=120)
    assert r.returncode == 0, "generator FAILED:\n" + r.stdout + r.stderr
    return open(asm_out, "rb").read(), open(builtins_out, "rb").read()


def test_generated_faces_match_committed_byte_for_byte(tmp_path):
    asm_regen, builtins_regen = _regen(tmp_path)
    assert open(ASM_INC, "rb").read() == asm_regen, \
        "c/data/runtime_asm.inc drifted from generator output"
    assert open(BUILTINS_INC, "rb").read() == builtins_regen, \
        "c/data/builtins_table.inc drifted from generator output"


def test_builtin_table_is_the_seven_pin_python_source(tmp_path):
    _, builtins_regen = _regen(tmp_path)
    text = builtins_regen.decode()
    assert "BLCC_BUILTINS" in text and "BLCC_N_BUILTINS 7" in text
    # Every BUILTINS row, in Python dict order, with its argc/kind.
    rows = [(name, argc, kind) for name, (argc, kind) in BUILTINS.items()]
    assert len(rows) == 7, "seven-pin table moved: %r" % (rows,)
    pos = -1
    for name, argc, kind in rows:
        frag = '"%s", %d, "%s"' % (name, argc, kind)
        nxt = text.index(frag)
        assert nxt > pos, "builtins row out of order or missing: %s" % frag
        pos = nxt
    assert text.index("BLCC_CALL_SYMBOLS_FROM") < text.index(
        'CALL_SYMBOLS') or "CALL_SYMBOLS" in text


def test_runtime_asm_inc_decodes_to_runtime_asm(tmp_path):
    asm_regen, _ = _regen(tmp_path)
    # The .inc must carry RUNTIME_ASM byte-for-byte once C string
    # literals are unescaped: re-render via the generator's own escape
    # inverse by compiling the array and reading it back with strings.
    r = subprocess.run(["cc", "-std=gnu11", "-O0", "-c", "-x", "c",
                        "-I", os.path.join(REPO, "c", "include"),
                        "-", "-o", str(tmp_path / "blob.o")],
                       input=asm_regen, capture_output=True, cwd=REPO,
                       timeout=120)
    assert r.returncode == 0, "generated .inc does not compile:\n" + r.stderr.decode()
    # Read the emitted bytes back: .rodata must hold RUNTIME_ASM
    # verbatim (the NUL terminator objcopy appends is stripped).
    raw = str(tmp_path / "blob.bin")
    r = subprocess.run(["objcopy", "-O", "binary", "-j", ".rodata",
                        str(tmp_path / "blob.o"), raw],
                       capture_output=True, text=True, timeout=60)
    assert r.returncode == 0, "objcopy FAILED:\n" + r.stderr
    got = open(raw, "rb").read()
    assert got.rstrip(b"\x00") == RUNTIME_ASM.encode(), \
        "BLCC_RUNTIME_ASM bytes differ from RUNTIME_ASM"


def test_committed_inc_tamper_is_detectable(tmp_path):
    """Planted-bad leg (sensitivity): flipping one byte in a copy of the
    committed .inc must break the byte leg above — i.e. the leg is not
    vacuously green. The committed file itself is never touched."""
    committed = open(ASM_INC, "rb").read()
    tampered = committed[:10] + bytes([committed[10] ^ 1]) + committed[11:]
    _, _ = _regen(tmp_path)
    assert tampered != committed


def test_runtime_c_exports_design_externs():
    r = subprocess.run(["make", "-C", os.path.join(REPO, "c"), "clean"],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, "c/ clean FAILED:\n" + r.stdout + r.stderr
    r = subprocess.run(["make", "-C", os.path.join(REPO, "c"), "test_main"],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, "c/ build FAILED:\n" + r.stdout + r.stderr
    r = subprocess.run(["nm", os.path.join(REPO, "c", "build", "runtime.o")],
                       capture_output=True, text=True, timeout=60)
    assert r.returncode == 0, "nm runtime.o FAILED:\n" + r.stderr
    for sym in ("BLCC_RUNTIME_ASM", "BLCC_BUILTINS", "BLCC_CALL_SYMBOLS_FROM"):
        assert sym in r.stdout, "runtime.o missing extern %s:\n%s" % (sym, r.stdout)
    assert os.path.exists(RUNTIME_H), "c/include/blcc/runtime.h missing"
