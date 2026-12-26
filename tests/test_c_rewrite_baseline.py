r"""M8 T1 (MC 13792 / T1, record card 13822) — the C-rewrite BASELINE gate.

Three faces pinned here (PLAN-v2 §T1, DESIGN-v2 §3 row C-SKELETON):
 (a) `c/build/blcc --version` — a NAMED NEW C-engine-ONLY product face
     (C2/F6): exit 0 + the pinned version-string literal below. The
     Python engine's loud-reject face is UNCHANGED (blcc/driver.py and
     blcc/__main__.py carry no --version; the era face lives only at
     blcc/cc_wrapper.py:100, off the compile path).
 (b) The BC-2 golden asm corpus (tests/fixtures/m8_asm_golden/): harvest
     rows [stream, rc, first_wall, text_sha, obj_sha, file] — the
     tools/accept_guard.py row-schema lineage (6-field jsonl) with the
     two BC-2 deltas: text-sha + gz-file replace obj-path + syms (the
     corpus is the TEXT→OBJECT contract; PLAN-v2 §BC-2). Every accepted
     row's obj_sha MUST equal the sealed BC-1 face
     tests/fixtures/m4waz2/accepted-672-shas-m6o.json; every row's
     text_sha is RE-HASHED from the committed gz at test time (the
     corpus self-attests). Objects were assembled via GNU as ON VM350 at
     harvest time (scripts/harvest_asm_golden.py) — oracle fidelity.
 (c) Non-vacuity (C2/F4): harvest row count == 706 (the streams
     universe; the accepted face is the 672-row m6o manifest) AND the
     external-state precondition legs are asserted MECHANICALLY here —
     never a silent skip. A kernel-tier `_HAVE` skip (the
     tests/test_core_m4waz2.py:288 class) means the gate did not run;
     this file records ZERO skips under `pytest -rs`.
"""
import gzip
import hashlib
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)
from test_core_m4w1 import STREAMS                                  # noqa: E402

# Absolute test constant, mirroring tests/test_core_m4waz2.py:143.
LAB = "/home/claudecode/Blaha/.tmp/m4-w4-gate/build-gcc"
C_DIR = os.path.join(REPO, "c")
C_BUILD = os.path.join(C_DIR, "build")
BLCC = os.path.join(C_BUILD, "blcc")
TEST_MAIN = os.path.join(C_BUILD, "test_main")
GOLDEN = os.path.join(HERE, "fixtures", "m8_asm_golden")
MANIFEST = os.path.join(GOLDEN, "manifest.jsonl")
TEXTS = os.path.join(GOLDEN, "texts")
SEALED_PATH = os.path.join(HERE, "fixtures", "m4waz2",
                           "accepted-672-shas-m6o.json")
SEALED = json.load(open(SEALED_PATH))

# Pinned C-engine-only face (C2/F6): the literal is the contract; main.c
# carries the SAME literal and test_main.c re-checks it in-process.
VERSION_STRING = "blcc 0.8.0-c-skeleton"


def _streams():
    return sorted(f for f in os.listdir(STREAMS) if f.endswith(".i"))


def _build():
    """DEV-HOST build only (c/Makefile header): VM350 gcc 11.4, a SEEDING
    -host act — never the final path (PLAN-v2 §SEEDING)."""
    r = subprocess.run(["make", "-C", C_DIR], capture_output=True,
                       text=True, timeout=300)
    assert r.returncode == 0, "c/Makefile build FAILED:\n" + r.stdout + r.stderr


# ---- (c) external-state precondition (C2/F4) — asserted, NEVER skipped ----

def test_external_state_precondition():
    # Leg 1: the 706-stream corpus is present OUTSIDE the repo, in full.
    assert len(_streams()) == 706, (
        "streams universe != 706 (found %d under %s) — BLOCKED leg 1"
        % (len(_streams()), STREAMS))
    # Leg 2: the repo-relative resolution REPO/../.tmp/m4-plan works —
    # a fresh worktree must CREATE the symlink (setup row, not a skip).
    link = os.path.join(REPO, "..", ".tmp", "m4-plan")
    assert os.path.exists(link), (
        "missing .tmp/m4-plan -> /home/claudecode/Blaha/.tmp/m4-plan "
        "symlink in this worktree — BLOCKED leg 2")
    # Leg 3: the gcc lab (absolute constant, test_core_m4waz2.py:143).
    assert os.path.isdir(LAB), "gcc lab missing at %s — BLOCKED leg 3" % LAB


# ------------------------ (a) the pinned C-engine face ---------------------

def test_version_face_pinned():
    # NAMED NEW C-ENGINE-ONLY FACE (C2/F6): rc 0 + the pinned literal.
    _build()
    r = subprocess.run([BLCC, "--version"], capture_output=True,
                       text=True, timeout=60)
    assert r.returncode == 0, "--version must exit 0, got %d" % r.returncode
    assert r.stdout == VERSION_STRING + "\n", (
        "version face drift: %r != pinned %r" % (r.stdout, VERSION_STRING))


def test_usage_face_rejects_everything_else():
    # rc law 0/2/3 (driver.py §8): the skeleton has NO compiler stages, so
    # every non-version invocation is LOUD usage, rc 2 — naming the shape.
    _build()
    for args in ([], ["-c", "x.c", "-o", "x.o"], ["--version", "--version"],
                 ["--emit-asm", "x.c"]):
        r = subprocess.run([BLCC] + args, capture_output=True, text=True,
                           timeout=60)
        assert r.returncode == 2, (
            "args %r must rc 2 (no compiler stages in the skeleton), got %d"
            % (args, r.returncode))
        assert r.stderr.startswith("usage: blcc"), (
            "args %r must print usage to stderr, got %r" % (args, r.stderr))


def test_c_side_test_main_green():
    # The C-side harness (test_main.c) checks the same version literal and
    # usage rc in-process; its rc IS its verdict.
    _build()
    r = subprocess.run([TEST_MAIN], capture_output=True, text=True,
                       timeout=60)
    assert r.returncode == 0, "c test_main FAILED:\n" + r.stdout + r.stderr


# ---------------- (b) the BC-2 golden corpus vs the sealed BC-1 face -------

def _rows():
    rows = []
    with open(MANIFEST, encoding="utf-8") as fh:
        for ln in fh:
            if ln.strip():
                rows.append(json.loads(ln))
    return rows


def test_golden_corpus_row_count_is_the_streams_universe():
    # Non-vacuity (C2/F4): harvest rows == 706 — the WHOLE streams
    # universe, accepted and refused alike (accept_guard lineage: a
    # harvest that ran against a partial corpus cannot pass this).
    assert os.path.isfile(MANIFEST), "BC-2 corpus manifest missing: " + MANIFEST
    rows = _rows()
    assert len(rows) == 706, "harvest rows %d != 706 (streams universe)" % len(rows)
    assert [r[0] for r in rows] == _streams(), (
        "manifest stream order/set != the sorted streams universe")


def test_golden_corpus_matches_sealed_bc1_face():
    rows = {r[0]: r for r in _rows()}
    accepted = {k for k, r in rows.items() if r[1] == 0}
    assert accepted == set(SEALED), (
        "accepted set != sealed m6o face: gained=%s lost=%s"
        % (sorted(accepted - set(SEALED))[:5], sorted(set(SEALED) - accepted)[:5]))
    assert len(accepted) == 672
    for stream in sorted(accepted):
        _, rc, wall, text_sha, obj_sha, fname = rows[stream]
        assert obj_sha == SEALED[stream], (
            "BC-2 row obj_sha != sealed BC-1 sha for %s" % stream)
        assert not wall, "accepted row carries a wall: %s" % stream
        path = os.path.join(TEXTS, fname)
        assert fname == stream + ".s.gz" and os.path.isfile(path), (
            "corpus text file missing/named wrong: " + fname)
        with gzip.open(path, "rb") as gz:
            text = gz.read()
        assert hashlib.sha256(text).hexdigest() == text_sha, (
            "corpus text sha mismatch (frozen text moved): " + stream)
        # MEASURED frozen shape: all 672 accepted texts start with the
        # emitter's opening "    .text" directive line (surveyed row by
        # row at T1 harvest; the emitter law's own first line).
        assert text.startswith(b"    .text\n"), (
            "corpus text is not the frozen emitter shape: " + stream)
    # Exactly the accepted texts exist — no silent extras.
    assert sorted(os.listdir(TEXTS)) == sorted(s + ".s.gz" for s in accepted)


def test_refused_rows_carry_the_first_wall():
    # The 34 refused streams keep the harvest-lineage first_wall field
    # populated (accept_guard row schema): a refused row that lost its
    # wall cannot be re-diagnosed.
    refused = [r for r in _rows() if r[1] != 0]
    assert len(refused) == 706 - 672
    for stream, rc, wall, text_sha, obj_sha, fname in refused:
        assert rc in (2, 3), "rc law 0/2/3 violated at %s: %d" % (stream, rc)
        assert wall and not text_sha and not obj_sha and not fname, (
            "refused row malformed: " + stream)
