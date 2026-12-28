"""M8 T10 internal linker (DESIGN-v2 §4.7, §5.3, §7 BC-4b).

Inputs are GNU-as objects (host tool; T10 does not depend on the parked
C assembler). Linking goes through the C binary's --link-static path,
which must call blcc_link (internal), not ld.
"""
import hashlib
import os
import struct
import subprocess
import sys

import pytest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
BLCC = os.path.join(REPO, "c", "build", "blcc")
TMP = os.path.join(REPO, ".tmp", "t10_linker")
os.makedirs(TMP, exist_ok=True)
_seq = [0]


def _build():
    r = subprocess.run(["make", "-C", os.path.join(REPO, "c"), "all"],
                       capture_output=True, text=True, timeout=600)
    assert r.returncode == 0, r.stdout + r.stderr


def _fresh(tag, ext):
    _seq[0] += 1
    return os.path.join(TMP, "t10_%s_%d%s" % (tag, _seq[0], ext))


def _write(path, text):
    with open(path, "w") as fh:
        fh.write(text)
    return path


def as_obj(tag, text):
    s = _write(_fresh(tag, ".s"), text)
    o = _fresh(tag, ".o")
    r = subprocess.run(["as", "--64", "-o", o, s], capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    return o


def link(*objs):
    out = _fresh("exe", "")
    r = subprocess.run([BLCC, "--link-static", *objs, "-o", out],
                       cwd=REPO, capture_output=True, text=True, timeout=60)
    return r, out


def run(path):
    return subprocess.run([path], capture_output=True, text=True, timeout=10)


def c_obj(tag, src):
    p = _write(_fresh(tag, ".c"), src)
    o = _fresh(tag, ".o")
    r = subprocess.run([BLCC, "-c", p, "-o", o], cwd=REPO,
                       capture_output=True, text=True, timeout=60)
    assert r.returncode == 0, r.stderr
    return o


def elf_info(path):
    data = open(path, "rb").read()
    (e_type, e_machine, e_version, e_entry, e_phoff, e_shoff, e_flags,
     e_ehsize, e_phentsize, e_phnum, e_shentsize, e_shnum, e_shstrndx) = \
        struct.unpack_from("<HHIQQQIHHHHHH", data, 16)
    ph = []
    for i in range(e_phnum):
        ph.append(struct.unpack_from("<IIQQQQQQ", data, e_phoff + i * e_phentsize))
    secs = []
    for i in range(e_shnum):
        secs.append(struct.unpack_from("<IIQQQQIIQQ", data, e_shoff + i * e_shentsize))
    shstr = secs[e_shstrndx]
    def name(idx):
        end = data.index(b"\0", shstr[4] + idx)
        return data[shstr[4] + idx:end].decode()
    return dict(type=e_type, machine=e_machine, entry=e_entry, ph=ph,
                secs=[(name(s[0]), s) for s in secs], data=data)


MAIN_RET3 = ".text\n.globl main\nmain:\n movl $3, %eax\n ret\n"
HELPER_S = lambda val: (".text\n.globl helper\nhelper:\n movl $%d, %%eax\n ret\n" % val)


@pytest.fixture(scope="module", autouse=True)
def build():
    _build()


def test_link_m1_shape_runs_exit3():
    o = c_obj("m1", "int main(void){ return 3; }\n")
    r, exe = link(o)
    assert r.returncode == 0, r.stderr
    assert run(exe).returncode == 3


def test_link_layout_et_exec_entry_start_no_dynamic():
    o = c_obj("lay", "int main(void){ return 3; }\n")
    r, exe = link(o)
    assert r.returncode == 0, r.stderr
    info = elf_info(exe)
    assert info["type"] == 2  # ET_EXEC
    assert info["machine"] == 62
    names = [n for n, _ in info["secs"]]
    assert ".dynamic" not in names
    assert [n for n, _ in info["secs"] if n in (".text", ".rodata", ".data", ".bss")]
    # entry must be inside a PT_LOAD segment
    assert any(p[0] == 1 and p[3] <= info["entry"] < p[3] + p[5]
               for p in info["ph"])
    # first LOAD covers ehdr+phdrs at 0x400000
    assert info["ph"][0][3] == 0x400000 and info["ph"][0][0] == 1


def test_link_undefined_loud():
    o = as_obj("undef", ".text\n.globl main\nmain:\n call missing_fn\n ret\n")
    r, _ = link(o)
    assert r.returncode == 3, r.stderr
    assert "missing_fn" in r.stderr


def test_link_strong_dup_loud():
    a = as_obj("dupA", ".text\n.globl dup\ndup:\n ret\n")
    b = as_obj("dupB", ".text\n.globl dup\ndup:\n ret\n")
    r, _ = link(a, b)
    assert r.returncode == 3, r.stderr
    assert "dup" in r.stderr and a in r.stderr  # first definer named


def test_link_weak_strong_resolves_strong():
    weak = as_obj("ws", ".text\n.weak helper\nhelper:\n movl $111, %eax\n ret\n")
    strong = as_obj("ss", ".text\n.globl helper\nhelper:\n movl $42, %eax\n ret\n")
    main = as_obj("wm", ".text\n.globl main\nmain:\n call helper\n ret\n")
    for order in ((weak, strong, main), (strong, weak, main)):
        r, exe = link(*order)
        assert r.returncode == 0, r.stderr
        assert run(exe).returncode == 42


def test_link_weak_weak_first_wins():
    first = as_obj("ww1", ".text\n.weak helper\nhelper:\n movl $11, %eax\n ret\n")
    second = as_obj("ww2", ".text\n.weak helper\nhelper:\n movl $22, %eax\n ret\n")
    main = as_obj("wmm", ".text\n.globl main\nmain:\n call helper\n ret\n")
    r, exe = link(first, second, main)
    assert r.returncode == 0, r.stderr
    assert r.stderr == ""
    assert run(exe).returncode == 11
    r2, exe2 = link(second, first, main)
    assert r2.returncode == 0, r2.stderr
    assert run(exe2).returncode == 22


def test_link_multi_object_argv_order():
    main = as_obj("mo", ".text\n.globl main\nmain:\n call helper\n addl $5, %eax\n ret\n")
    h = as_obj("mh", HELPER_S(10))
    r, exe = link(main, h)
    assert r.returncode == 0, r.stderr
    assert run(exe).returncode == 15
    # merged layout: helper lands after main in .text (argv order)
    info = elf_info(exe)
    text = next(s for n, s in info["secs"] if n == ".text")
    blob = info["data"][text[4]:text[4] + text[5]]
    assert blob.index(bytes.fromhex("b80a000000")) > blob.index(bytes.fromhex("83c005"))
    assert ".text" in [n for n, _ in info["secs"]]


def test_link_data_and_rodata_relocs():
    # main returns *global_data + rodata byte
    o = as_obj("dr", """
        .data
        .globl gdata
        gdata:
        .quad 7
        .section .rodata
        .byte 5
        .text
        .globl main
        main:
        movq gdata(%rip), %rax
        leaq .LC0(%rip), %rsi
        movzbq (%rsi), %rsi
        addq %rsi, %rax
        ret
        .section .rodata
        .LC0:
        .byte 5
    """)
    r, exe = link(o)
    assert r.returncode == 0, r.stderr
    assert run(exe).returncode == 12


def test_bc4b_fixture_c_object_sha_matches_oracle():
    src = _write(_fresh("bc4b", ".c"),
                 "int helper(int x){ return x * 2 + 1; }\n"
                 "int main(void){ return helper(2); }\n")
    c_o = _fresh("bc4b_c", ".o")
    r = subprocess.run([BLCC, "-c", src, "-o", c_o], cwd=REPO,
                       capture_output=True, text=True, timeout=60)
    assert r.returncode == 0, r.stderr
    py_o = _fresh("bc4b_py", ".o")
    r = subprocess.run([sys.executable, "-m", "blcc", "-c", src, "-o", py_o],
                       cwd=REPO, capture_output=True, text=True, timeout=60)
    assert r.returncode == 0, r.stderr
    sha = lambda p: hashlib.sha256(open(p, "rb").read()).hexdigest()
    assert sha(c_o) == sha(py_o), (sha(c_o), sha(py_o))
    # and the linked exe runs
    r2, exe = link(c_o)
    assert r2.returncode == 0, r2.stderr
    assert run(exe).returncode == 5


def test_link_rejects_non_elf_loud():
    bad = _write(_fresh("bad", ".o"), "not an elf\n")
    r, _ = link(bad)
    assert r.returncode == 3, r.stderr


def test_link_unsupported_reloc_loud():
    # GOTPCREL (type 42) is outside the sealed subset: loud rc 3.
    o = as_obj("badrel", ".text\n.globl main\nmain:\n"
              " movq x@GOTPCREL(%rip), %rax\n ret\n"
              " .data\n .globl x\n x: .quad 1\n")
    r, _ = link(o)
    assert r.returncode == 3, r.stderr
    assert "relocation" in r.stderr.lower()
