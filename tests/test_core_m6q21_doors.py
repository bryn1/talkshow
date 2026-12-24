"""M6q21 DOOR-21: scheduler frame high-water and nested-call arguments.

The kernel legs use the recorded KERNEL_510 objtree only as an input.  The
objects are rebuilt in pytest's temporary directory; no recorded object is
modified.  The frame assertion is RED on the sealed base and the wait_bit
assertions pin the nested-call ABI while the frame lever is changed.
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


def _argv(unit, subdir="sched"):
    first = (Path(KERNEL) / "kernel" / subdir / ("." + unit + ".o.cmd"))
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


def _compile(unit, compiler, directory, subdir="sched"):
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


@pytest.fixture(scope="module")
def replay(tmp_path_factory):
    if not KERNEL:
        pytest.skip("KERNEL_510 must name the recorded scheduler objtree")
    directory = tmp_path_factory.mktemp("m6q21-replay")
    return {
        "fair_blcc": _compile("fair", "blcc", directory),
        "fair_gcc": _compile("fair", "gcc", directory),
        "wait_blcc": _compile("wait_bit", "blcc", directory),
    }


def test_update_curr_frame_high_water_is_reduced(replay):
    body = _function(replay["fair_blcc"], "update_curr")
    assert _frame(body) < 160, body


def test_gcc_update_curr_twin_is_frame_free(replay):
    body = _function(replay["fair_gcc"], "update_curr.constprop.0")
    assert _frame(body) == 0, body


def test_frame_reduction_keeps_wait_bit_nested_arguments(replay):
    # This leg is RED on the base through its frame precondition, then keeps
    # the nested calls and all three final argument registers under test.
    assert _frame(_function(replay["fair_blcc"], "update_curr")) < 160
    bit = _function(replay["wait_blcc"], "wake_up_bit")
    var = _function(replay["wait_blcc"], "wake_up_var")
    assert "bit_waitqueue-0x4" in bit
    assert "__wake_up_bit-0x4" in bit
    assert "__var_waitqueue-0x4" in var
    assert "__wake_up_bit-0x4" in var
    for body in (bit, var):
        final = body.split("__wake_up_bit-0x4", 1)[0].splitlines()[-14:]
        for reg in ("%rdi", "%rsi", "%rdx"):
            assert any(re.search(r",\s*" + re.escape(reg) + r"\s*$", line)
                       for line in final), (reg, final)


def test_inline_frame_reclaim_preserves_escaped_compound_literal(tmp_path):
    # Expected: GCC 0 and blcc 0.  The pointer stored by the inline callee
    # still denotes the argument's compound literal after the splice; a later
    # block local must not reuse that storage.
    source = tmp_path / "escaped-inline-arg.c"
    source.write_text(
        "struct S { int x; };\n"
        "static struct S *saved;\n"
        "static inline void save(struct S *p) { saved = p; }\n"
        "int main(void) {\n"
        "  save(&(struct S){ .x = 42 });\n"
        "  { struct S other = { .x = 7 };\n"
        "    return (saved->x == 42 && other.x == 7) ? 0 : 1; }\n"
        "}\n")
    gcc = tmp_path / "escaped-inline-arg.gcc"
    blcc = tmp_path / "escaped-inline-arg.blcc"
    built = subprocess.run(
        ["gcc", "-std=gnu89", "-Os", str(source), "-o", str(gcc)],
        capture_output=True, text=True, timeout=60)
    assert built.returncode == 0, built.stderr
    built = subprocess.run(
        [sys.executable, "-m", "blcc", str(source), "-o", str(blcc)],
        cwd=REPO, env=dict(os.environ, PYTHONPATH=str(REPO),
                           PYTHONDONTWRITEBYTECODE="1", PATH="/usr/bin:/bin"),
        capture_output=True, text=True, timeout=60)
    assert built.returncode == 0, built.stdout + built.stderr
    gcc_run = subprocess.run([str(gcc)], capture_output=True, timeout=30)
    blcc_run = subprocess.run([str(blcc)], capture_output=True, timeout=30)
    assert gcc_run.returncode == blcc_run.returncode == 0, (
        gcc_run.returncode, blcc_run.returncode)


def test_non_scheduler_timer_canary_is_byte_identical(tmp_path):
    if not KERNEL:
        pytest.skip("KERNEL_510 must name the recorded scheduler objtree")
    obj = _compile("timer", "blcc", tmp_path, subdir="time")
    recorded = Path(KERNEL) / "kernel" / "time" / "timer.o"
    expected = "5b0196ccbee80ec04635b12f815b58acd1aa117ca19be13c8f435d33d11ebbfb"
    assert hashlib.sha256(obj.read_bytes()).hexdigest() == expected
    assert obj.read_bytes() == recorded.read_bytes()


def _frame_coverage(body):
    allocated = re.search(r"\bsub\s+\$0x([0-9a-f]+),%rsp", body)
    frame = int(allocated.group(1), 16) if allocated else 0
    slots = [int(value, 16) for value in
             re.findall(r"-0x([0-9a-f]+)\(%rbp\)", body)]
    return frame, max(slots, default=0)


def test_sched_init_frame_covers_live_slots(tmp_path):
    if not KERNEL:
        pytest.skip("KERNEL_510 must name the recorded scheduler objtree")
    candidate = _compile("core", "blcc", tmp_path, subdir="sched")
    gcc = _compile("core", "gcc", tmp_path, subdir="sched")
    base = Path(KERNEL) / "kernel" / "sched" / "core.o"
    for label, obj in (("base", base), ("candidate", candidate), ("gcc", gcc)):
        frame, highest_slot = _frame_coverage(_function(obj, "sched_init"))
        assert highest_slot <= frame, (
            "%s sched_init accesses rbp-%#x with only %#x frame bytes" %
            (label, highest_slot, frame))


def _combined_layout(body):
    frame, highest_rbp = _frame_coverage(body)
    temps = [int(value, 16) for value in
             re.findall(r"(?<!-)0x([0-9a-f]+)\(%rsp\)", body)]
    highest_rsp = max(temps, default=0)
    required = 0
    if highest_rbp or highest_rsp:
        required = (highest_rbp + highest_rsp + 8 + 15) & ~15
    return frame, highest_rbp, highest_rsp, required


def test_fair_inline_splice_combined_layout(replay):
    if not KERNEL:
        pytest.skip("KERNEL_510 must name the recorded scheduler objtree")
    base = Path(KERNEL) / "kernel" / "sched" / "fair.o"
    for label, obj in (("base", base), ("candidate", replay["fair_blcc"])):
        for symbol in ("pick_next_entity", "set_next_entity"):
            frame, rbp, rsp, required = _combined_layout(
                _function(obj, symbol))
            assert frame >= required, (
                "%s %s overlaps rbp/rsp storage: frame=%#x, "
                "highest_rbp=%#x, highest_rsp=%#x, required=%#x" %
                (label, symbol, frame, rbp, rsp, required))


def test_sched_init_combined_layout(tmp_path):
    if not KERNEL:
        pytest.skip("KERNEL_510 must name the recorded scheduler objtree")
    candidate = _compile("core", "blcc", tmp_path, subdir="sched")
    base = Path(KERNEL) / "kernel" / "sched" / "core.o"
    for label, obj in (("base", base), ("candidate", candidate)):
        frame, rbp, rsp, required = _combined_layout(
            _function(obj, "sched_init"))
        assert frame >= required, (
            "%s sched_init overlaps rbp/rsp storage: frame=%#x, "
            "highest_rbp=%#x, highest_rsp=%#x, required=%#x" %
            (label, frame, rbp, rsp, required))


SCHEDULER_UNITS = (
    "clock", "completion", "core", "cputime", "deadline", "fair", "idle",
    "loadavg", "rt", "swait", "wait", "wait_bit",
)


@pytest.fixture(scope="module")
def scheduler_objects(tmp_path_factory):
    if not KERNEL:
        pytest.skip("KERNEL_510 must name the recorded scheduler objtree")
    directory = tmp_path_factory.mktemp("m6q21-scheduler-audit")
    return {unit: _compile(unit, "blcc", directory) for unit in SCHEDULER_UNITS}


def test_all_scheduler_frames_cover_referenced_slots(scheduler_objects):
    failures = []
    for unit, candidate in scheduler_objects.items():
        base = Path(KERNEL) / "kernel" / "sched" / (unit + ".o")
        for label, obj in (("base", base), ("candidate", candidate)):
            for symbol, body in _function_bodies(obj):
                frame, highest_slot = _frame_coverage(body)
                if highest_slot > frame:
                    failures.append(
                        "%s %s %s: rbp-%#x exceeds frame %#x" %
                        (unit, label, symbol, highest_slot, frame))
    assert not failures, "\n".join(failures[:40]) + (
        "\n... %d total frame-coverage failures" % len(failures)
        if len(failures) > 40 else "")
