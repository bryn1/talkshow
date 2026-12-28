r"""M8 T9 (MC 13792 / card 13869) — internal assembler, sha-faithful to sealed 672.

Assembles EVERY status-0 row of tests/fixtures/m8_asm_golden/manifest.jsonl
with the internal assembler (c/build/blcc-as) and requires the output sha256
to equal the manifest target (col 4). No external `as`/`ld`/`gcc` is invoked:
the test runs with a PATH stub that asserts those tools are never called.
"""
import gzip
import hashlib
import json
import os
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
C_DIR = os.path.join(REPO, "c")
BLCC_AS = os.path.join(C_DIR, "build", "blcc-as")
FIX = os.path.join(HERE, "fixtures", "m8_asm_golden")


def _build():
    r = subprocess.run(["make", "-C", C_DIR, "all"], capture_output=True,
                       text=True, timeout=600)
    assert r.returncode == 0, "make -C c all FAILED:\n" + r.stdout + r.stderr


def _sealed_rows():
    rows = []
    with open(os.path.join(FIX, "manifest.jsonl")) as fh:
        for line in fh:
            row = json.loads(line)
            if row[1] == 0:  # sealed corpus: status == 0
                rows.append(row)
    return rows


def _stub_path(tmp_path):
    """PATH stub: any external as/ld/gcc invocation fails loudly."""
    stub = tmp_path / "stub"
    stub.mkdir(exist_ok=True)
    for tool in ("as", "ld", "gcc", "cc"):
        p = stub / tool
        p.write_text("#!/bin/sh\necho STUBBED $0 >&2\nexit 99\n")
        p.chmod(0o755)
    return str(stub)


def test_internal_assembler_sha_faithful_672(tmp_path):
    _build()
    assert os.path.isfile(BLCC_AS), "c/build/blcc-as missing after make -C c all"
    env = dict(os.environ)
    env["PATH"] = _stub_path(tmp_path) + ":/usr/bin:/bin"
    rows = _sealed_rows()
    assert len(rows) == 672, "sealed corpus must have 672 rows, got %d" % len(rows)
    bad = []
    for row in rows:
        data = gzip.decompress(open(os.path.join(FIX, "texts", row[5]), "rb").read())
        r = subprocess.run([BLCC_AS], input=data, capture_output=True,
                           env=env, timeout=60)
        if r.returncode != 0:
            bad.append("%s rc=%d %s" % (row[0], r.returncode,
                                        r.stderr.decode(errors="replace")[:120]))
        elif hashlib.sha256(r.stdout).hexdigest() != row[4]:
            bad.append("%s sha" % row[0])
    assert not bad, "%d/%d sha-equal; first failures:\n%s" % (
        len(rows) - len(bad), len(rows), "\n".join(bad[:15]))
