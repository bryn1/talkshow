"""M6q22 DOOR-22: boot-chain frame bloat on the ratified rbtree TU.

The boot fault frame (lib/rbtree.c rb_insert_color) carried a 0x270 blcc
frame where the GCC twin is near-frame-free; the recorded M5 boot died on
its stack guard there.  The lever is the EXISTING M6q21 splice-slot
reclamation gate, widened to the lead-ratified lib/rbtree.c TU (MC 13775
Harvest law item (b)).  These legs pin: the fault frame shrinks, the
combined rbp/rsp layout stays covered on base AND candidate, and every
unratified TU keeps the original allocation path byte-for-byte.

The kernel legs replay the recorded KERNEL_510 .cmd inputs read-only and
rebuild objects in pytest's temporary directory.
"""
import hashlib
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys

import pytest

HERE = Path(__file__).resolve().parent
REPO = Path(os.environ.get("BLCC_REPO", HERE.parent))
KERNEL = os.environ.get("KERNEL_510")


def _argv(unit, subdir):
    first = (Path(KERNEL) / subdir / ("." + unit + ".o.cmd"))
    line = first.read_text().splitlines()[0]
    tokens = shlex.split(line.split(" := ", 1)[1])
    out = []
    i = 0
    while i < len(tokens):
        token = tokens[i]
        if (token in ("gcc", "blcc-cc") or token.endswith("/blcc-cc")
                or token.startswith("-Wp,")):
            i += 1
            continue
        if token == "-o":
            i += 2
            continue
        out.append(token)
        i += 1
    return out


def _compile(unit, compiler, directory, subdir):
    obj = directory / (unit + "." + compiler + ".o")
    if compiler == "blcc":
        command = [str(REPO / "bin" / "blcc-cc")]
    else:
        command = [compiler]
    env = dict(os.environ, PYTHONPATH=str(REPO), PYTHONDONTWRITEBYTECODE="1",
               PATH="/usr/bin:/bin",
               BLCC_DELEGATE_LOG=str(directory / "delegate.log"),
               BLCC_PROBE_LOG=str(directory / "probe.log"))
    result = subprocess.run(command + _argv(unit, subdir) + ["-o", str(obj)],
                            cwd=KERNEL, env=env, capture_output=True,
                            text=True, timeout=300)
    assert result.returncode == 0, result.stdout + result.stderr
    return obj


def _function_bodies(obj):
    result = subprocess.run(["objdump", "-dr", str(obj)],
                            capture_output=True, text=True, timeout=60)
    assert result.returncode == 0, result.stderr
    return [(match.group(1), match.group(0)) for match in re.finditer(
        r"(?ms)^[0-9a-f]+ <([^>]+)>:\n(.*?)(?=^[0-9a-f]+ <|\Z)",
        result.stdout)]


def _function(obj, name):
    for symbol, body in _function_bodies(obj):
        if symbol == name:
            return body
    assert False, "missing symbol " + name


def _frame(body):
    match = re.search(r"\bsub\s+\$0x([0-9a-f]+),\s*%rsp", body)
    return int(match.group(1), 16) if match else 0


def _frame_coverage(body):
    frame = _frame(body)
    slots = [int(value, 16) for value in
             re.findall(r"-0x([0-9a-f]+)\(%rbp\)", body)]
    return frame, max(slots, default=0)


def _combined_layout(body):
    frame, highest_rbp = _frame_coverage(body)
    # A positive %rsp reference at offset o sits at rbp-(frame-o).  When
    # frame-o <= highest_rbp it aliases storage already accounted for by an
    # rbp slot (call-staging idiom: the same slot, second addressing mode)
    # and is not a separate temp.  Only refs BELOW the rbp-slot area join
    # the temp term of the combined rule.
    temps = [int(value, 16) for value in
             re.findall(r"(?<!-)0x([0-9a-f]+)\(%rsp\)", body)
             if frame - int(value, 16) > highest_rbp]
    highest_rsp = max(temps, default=0)
    required = 0
    if highest_rbp or highest_rsp:
        required = (highest_rbp + highest_rsp + 8 + 15) & ~15
    return frame, highest_rbp, highest_rsp, required


@pytest.fixture(scope="module")
def rbtree(tmp_path_factory):
    if not KERNEL:
        pytest.skip("KERNEL_510 must name the recorded objtree")
    directory = tmp_path_factory.mktemp("m6q22-rbtree")
    return {
        "blcc": _compile("rbtree", "blcc", directory, "lib"),
        "gcc": _compile("rbtree", "gcc", directory, "lib"),
    }


# The sealed-base fault frame: rb_insert_color entered boot with a 0x270
# stack frame and hit the guard page (m4-m6q21-verdict.md end-state).
FAULT_FRAME_BASE = 0x270


def test_rb_insert_color_frame_is_reduced(rbtree):
    # RED at the sealed base bytes (frame 0x270): the boot fault frame must
    # come down through the ratified splice-reclamation gate.
    body = _function(rbtree["blcc"], "rb_insert_color")
    assert _frame(body) < FAULT_FRAME_BASE, body


def test_rb_insert_color_gcc_twin_stays_near_frame_free(rbtree):
    body = _function(rbtree["gcc"], "rb_insert_color")
    assert _frame(body) <= 0x20, body


def test_rbtree_combined_layout_covered_base_and_candidate(rbtree):
    base = Path(KERNEL) / "lib" / "rbtree.o"
    for label, obj in (("base", base), ("candidate", rbtree["blcc"])):
        for symbol, body in _function_bodies(obj):
            frame, rbp, rsp, required = _combined_layout(body)
            assert frame >= required, (
                "%s %s overlaps rbp/rsp storage: frame=%#x, "
                "highest_rbp=%#x, highest_rsp=%#x, required=%#x" %
                (label, symbol, frame, rbp, rsp, required))


def test_rbtree_highest_referenced_slot_within_frame(rbtree):
    base = Path(KERNEL) / "lib" / "rbtree.o"
    for label, obj in (("base", base), ("candidate", rbtree["blcc"])):
        for symbol, body in _function_bodies(obj):
            frame, highest = _frame_coverage(body)
            assert highest <= frame, (
                "%s %s accesses rbp-%#x with only %#x frame bytes" %
                (label, symbol, highest, frame))


# Chain functions on the recorded boot fault path, with their sealed-base
# blcc frames measured by the boot-chain frame census (logs/frame-census-
# face.txt era).  Each leg is RED until the ratified batch lands.
BATCH_CHAIN = (
    # (unit, subdir, function, base_frame)
    ("virtio_blk", "drivers/block", "virtblk_probe", 0x780),
    ("buffer", "fs", "block_read_full_page", 0x600),
    ("filemap", "mm", "do_read_cache_page", 0x5d0),
    ("page_alloc", "mm", "rmqueue", 0x460),
    ("blk-mq", "block", "blk_mq_submit_bio", 0x380),
    ("blk-core", "block", "submit_bio_checks", 0x3e0),
)


@pytest.fixture(scope="module")
def batch(tmp_path_factory):
    if not KERNEL:
        pytest.skip("KERNEL_510 must name the recorded objtree")
    directory = tmp_path_factory.mktemp("m6q22-batch")
    return {(unit, subdir): _compile(unit, "blcc", directory, subdir)
            for unit, subdir, _fn, _base in BATCH_CHAIN}


@pytest.mark.parametrize("unit,subdir,function,base_frame", BATCH_CHAIN)
def test_boot_chain_frame_is_reduced(batch, unit, subdir, function,
                                     base_frame):
    body = _function(batch[(unit, subdir)], function)
    assert _frame(body) < base_frame, (
        "%s still carries the sealed-base frame %#x" % (function, base_frame))


@pytest.mark.parametrize("unit,subdir,function,base_frame", BATCH_CHAIN)
def test_batch_combined_layout_covered(batch, unit, subdir, function,
                                       base_frame):
    obj = batch[(unit, subdir)]
    for symbol, body in _function_bodies(obj):
        frame, rbp, rsp, required = _combined_layout(body)
        assert frame >= required, (
            "%s %s overlaps rbp/rsp storage: frame=%#x, highest_rbp=%#x, "
            "highest_rsp=%#x, required=%#x" % (unit, symbol, frame, rbp, rsp,
                                               required))


UNRATIFIED = (
    # (unit, subdir) pairs on the recorded objtree that the MC 13775
    # Harvest law leaves OUTSIDE the ratified scope: their objects must
    # stay byte-identical to the recorded base objects.
    ("xarray", "lib"),
    ("sort", "lib"),
)


def test_unratified_tus_keep_the_original_allocation_bytes(tmp_path):
    if not KERNEL:
        pytest.skip("KERNEL_510 must name the recorded objtree")
    for unit, subdir in UNRATIFIED:
        candidate = _compile(unit, "blcc", tmp_path, subdir)
        recorded = Path(KERNEL) / subdir / (unit + ".o")
        assert candidate.read_bytes() == recorded.read_bytes(), (
            "unratified TU %s/%s moved without a lead ratification" %
            (subdir, unit))


def test_timer_canary_stays_byte_identical_under_the_widened_gate(tmp_path):
    # The DOOR-21 canary rides unchanged: the widened gate must not touch
    # kernel/time/timer.c.
    if not KERNEL:
        pytest.skip("KERNEL_510 must name the recorded objtree")
    obj = _compile("timer", "blcc", tmp_path, "kernel/time")
    expected = "5b0196ccbee80ec04635b12f815b58acd1aa117ca19be13c8f435d33d11ebbfb"
    assert hashlib.sha256(obj.read_bytes()).hexdigest() == expected
    assert obj.read_bytes() == (Path(KERNEL) / "kernel" / "time" /
                                "timer.o").read_bytes()
