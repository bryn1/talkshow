# tests/test_c_rewrite_parity.py — T11-pre census gate (MC 13792):
# the C engine (c/build/blcc -c) over the 672 sealed-accepted streams,
# rc 0 AND object sha == tests/fixtures/m4waz2/accepted-672-shas-m6o.json.
# RED-first: written against the 1/672 census (.tmp/T11-census.md).
import hashlib
import json
import os
import subprocess
from concurrent.futures import ThreadPoolExecutor

import pytest

from test_core_m4waz1 import STREAMS, _ledger_clean_src

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BLCC = os.path.join(ROOT, "c", "build", "blcc")
MANIFEST = json.load(open(os.path.join(
    ROOT, "tests", "fixtures", "m4waz2", "accepted-672-shas-m6o.json")))
pytestmark = pytest.mark.skipif(
    not (os.path.exists(BLCC) and os.path.isdir(STREAMS)),
    reason="C engine or stream corpus absent")


def _one(stream, tmp_path):
    src = tmp_path / (stream + ".clean.c")
    src.write_text(_ledger_clean_src(stream), encoding="utf-8")
    obj = tmp_path / (stream + ".o")
    r = subprocess.run([BLCC, "-c", str(src), "-o", str(obj)],
                       capture_output=True, text=True, timeout=180)
    if r.returncode != 0:
        return stream, r.returncode, (r.stdout + r.stderr)[:200], None
    sha = hashlib.sha256(obj.read_bytes()).hexdigest()
    return stream, 0, "", sha


def test_c_engine_compiles_all_672_sealed_streams(tmp_path_factory):
    assert len(MANIFEST) == 672
    tmp = tmp_path_factory.mktemp("parity")
    with ThreadPoolExecutor(max_workers=8) as ex:
        rows = list(ex.map(lambda s: _one(s, tmp), sorted(MANIFEST)))
    bad = [r for r in rows if r[1] != 0 or r[3] != MANIFEST[r[0]]]
    assert not bad, "C census RED: %d/672 rc/sha mismatch; first: %s" % (
        len(bad), bad[:5])
