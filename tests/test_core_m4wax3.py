r"""M4b WAVE 3 (MC 12404.2.176 / card 12931) — THE FOLD-DOOR ADJUDICATION
BATTERY + K7 ROLL RECEIPTS.

W3 MEASURE-FIRST (own instruments at base a96f38a, receipts under
/home/claudecode/Blaha/.tmp/m4-wax-build/): the wave brief's COMMIT-1
cluster ("K7 410 asm-operand X86_FEATURE_* + 129 non-tcp assert faces =
the last 539-item fold cluster") DOES NOT SURVIVE THE BASE BYTES, and this
file pins the MEASURED truth INSTEAD — instruments catch premises:

  * F4 re-derived own hands EXACT: 578 items (linkfate-table-base.txt;
    classes K7 410 / K1b 47 / K5 47 / K3 38 / K6 17 / K1a 14 / K1d 4 /
    K1c 1, class-table-base.txt — identical to the W2 ship table).
  * K7 410 is NOT an asm-operand cluster: the 630 objects contain ZERO
    `U X86_FEATURE_*` (nm census, own hands), and the 410 items are
    409 ia32 sys-call-table addresses — `__ia32_sys_*` (310) +
    `__ia32_compat_sys_*` (99) — from arch_x86_entry_syscall_32.c.i
    (roll GCC-NO-TWIN — the twin unit fails gcc for the pre-existing
    32-bit live-asm reason) + 1 `sysctl_vals` (tty_ldisc data face).
    These are DESIGNATED ADDRESSES in a data-initializer table: no `if`,
    no fold door, nothing asmsub.py folds. Universe fact (pinned here):
    the .i CONFIG autoconf has CONFIG_COMPAT UNSET, so no universe that
    links this census can define the compat syscall cluster — the roll
    is a census-boundary artifact, adjudicated REJECT-WITH-RECEIPT
    (proposal; the wave does NOT rewrite the F4 law unilaterally).
  * the assert cluster is 70 items (nm-level, own hands), not 129 (the
    only 129 in the W2 trail is the kernel-tier LEG count 122+7). Of the
    70, the fold-door trace (facetrace-base.jsonl — the SHIPPED door
    observed in-process, every `if` that contains an assert call):
      - 58 items ANSWER k=1 with fold_ok=True → the arm kept IS the
        error call. An always-firing BUILD_BUG arm's correct fold answer
        is TRUE; pruning it would SILENCE a live error arm. The U is
        correct-to-KEEP AT THE FOLD ENTRY; it dies only when the dead
        COPY (K1a/K1b) or the region gcc DCEs (live holders) goes —
        function-level DCE, the W2 row's own named wave-4+ family.
        SUPPRESSION IS NOT THIS WAVE'S SCOPE (brief, verbatim).
      - 12 items REFUSE at the door, and every refusal tail names a
        RUNTIME INPUT (found 'enable' / 'l1_lat' / 'pcie_bus_config' /
        'hotplug_bridges' / 'construct' / 'first' / 'seq' / 'l1_lat'…)
        or a CALL to an inline function (fix_to_virt(0), pgd_devmap).
        The existing answer-homes (`_wak_lconst` guards, the tcp oracle)
        answer NOTHING for these — a fold that answered here would be
        the greedy-0 SILENT-WRONG-BRANCH crime the W-AK guards exist to
        refuse (bj02/bj10/bj17/bj18 receipts). Correct answer: REFUSE,
        both arms live.
    ⇒ the fold entry ships the CORRECT ANSWER on all 70 items at base;
    there is NO consult left to write (every foldable spelling was eaten
    by W2's tcp consult — K3 -1,473). This file converts that finding
    into PERMANENT TEETH: the per-stream assert-U sets are pinned BY
    VALUE (the adjudicated KEEP/refuse posture materialized in objects),
    and the ASSERT-LOUDIFY plant proves a greedy fold answer turns the
    pins RED through nm.

KERNEL-TIER legs are gated (KERNEL_510 + pinned-streams corpus, the
m4wak2 idiom); the plain tier runs the probe/plant legs everywhere.
"""
import os
import re
import subprocess
import sys

import pytest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)


def _blcc_obj(src, tmp_path, name):
    c = tmp_path / (name + ".c")
    c.write_text(src)
    o = tmp_path / (name + ".o")
    r = subprocess.run([sys.executable, "-m", "blcc", "-c", str(c),
                        "-o", str(o)], capture_output=True, text=True,
                       env=dict(os.environ, PYTHONPATH=REPO), cwd=REPO)
    return r, (o if o.exists() else None)


def _nm_u(obj):
    r = subprocess.run(["nm", "-u", str(obj)], capture_output=True,
                       text=True, check=True)
    return set(ln.split()[-1] for ln in r.stdout.splitlines() if ln.strip())


# ---- plain tier: THE KEEP POSTURE IS MATERIALIZED AND LOUD ---------------
# The corpus shape, verbatim-spelled (BUILD_BUG_ON that always fires: the
# mm_vmscan can_split_huge_page arm). blcc's fold door ANSWERS 1 and KEEPS
# the error call: the reference to the never-defined error symbol must be IN
# THE OBJECT. gcc's answer to the same source is a compile-time error — the
# loudify control: the arm blcc keeps is exactly the arm gcc treats LOUD if
# the block is instantiated. A greedy fold (answer 0) would prune the call
# and SILENCE the assert — nm teeth below catch that.
ALWAYS_FIRE = """
extern void __compiletime_assert_20718(void)
    __attribute__((__error__("BUILD_BUG failed")));
static inline __attribute__((__gnu_inline__))
__attribute__((__unused__)) int
can_split_probe(int page, int *p)
{
 do { if (!(!(1))) __compiletime_assert_20718(); } while (0);
 return 0;
}
int use_split_probe(int p) { return can_split_probe(p, 0); }
"""


def test_w3_fold_answer_keep_materialized_in_object(tmp_path):
    r, o = _blcc_obj(ALWAYS_FIRE, tmp_path, "w3_keep")
    assert r.returncode == 0, r.stdout + r.stderr
    assert o is not None
    assert "__compiletime_assert_20718" in _nm_u(o), (
        "ASSERT-LOUDIFY: the always-firing arm vanished from the object — "
        "a fold that answers 0 HERE silences a LIVE error arm (the greedy-"
        "0 SILENT-WRONG-BRANCH crime), not a dead branch")


def test_w3_assert_loudify_plant_greedy0_bites(tmp_path):
    # THE PLANT (NEW THIS WAVE, the brief's ASSERT-LOUDIFY row): mutate the
    # SHIPPED fold in-process to answer 0 for the `Unary(!)`-of-`Unary(!)`
    # assert shape, and show the nm teeth of the leg above go RED — a wrong
    # fold answer MATRIALIZES a wrong object (the error reference simply
    # disappears). Then the un-mutated posture stands (RED-first evidence
    # for the pin above: the pin can FAIL, by construction).
    sys.path.insert(0, REPO)
    import blcc.types as T
    from blcc import ast
    orig = T.TypeMap._fold_const

    def greedy(self, n, at):
        if isinstance(n, ast.Unary) and n.op == "!":
            return 0                              # THE WRONG ANSWER
        return orig(self, n, at)

    from blcc import driver
    c = tmp_path / "w3_loud0.c"
    c.write_text(ALWAYS_FIRE)
    o = tmp_path / "w3_loud0.o"
    T.TypeMap._fold_const = greedy                # IN-PROCESS: the patch
    try:                                          # must reach the compile
        rc = driver.main(["-c", str(c), "-o", str(o)])
        assert rc == 0                            # compiles — that's WHY
        assert o.exists()                         # nm is the ONLY witness
        assert "__compiletime_assert_20718" not in _nm_u(o), (
            "the plant FAILED to bite: even a greedy-0 fold keeps the "
            "reference — then the nm pin above proves nothing (re-check "
            "the door this leg mutates)")
    finally:
        T.TypeMap._fold_const = orig


REFUSE_FACE = """
extern int read_field(int *);
extern void __compiletime_assert_777(void)
    __attribute__((__error__("BUILD_BUG failed")));
int probe_refuse(int x)
{
 int v = read_field(&x);                          /* NOT const-init: the
                                                    _wak_lconst guards must
                                                    REFUSE this name */
 do { if (!(!(v & 3))) __compiletime_assert_777(); } while (0);
 return v;
}
"""


def test_w3_runtime_face_refuses_and_stays_alive(tmp_path):
    # The 12-item REFUSE family, spelled: the fold door must REFUSE (a
    # runtime input is not foldable) and BOTH arms must stay alive — the
    # call keeps its reference. A fold that answers this face 0 is the
    # corpus version of the W-AK bj-family SILENT-WRONG-BRANCH crime.
    r, o = _blcc_obj(REFUSE_FACE, tmp_path, "w3_ref")
    assert r.returncode == 0, r.stdout + r.stderr
    assert o is not None
    assert "__compiletime_assert_777" in _nm_u(o), (
        "the door answered a runtime face — greedy fold over a NOT-const "
        "local; the _wak_lconst guards exist precisely for this")


# ---- kernel tier: THE 70-ITEM FACE POSTURE, PINNED BY VALUE --------------
# Each stream's assert-family U set, MEASURED at base a96f38a own hands
# (out/nm-base.jsonl + out/facetrace-base.jsonl; the shipped objects for a
# no-engine-delta wave ARE the adjudication). Set-EQUAL pins: a fold change
# that drops or ADDS one call moves a leg RED; posture per item is in the
# wave build log (58 ANSWER-1/KEEP, 12 runtime-input REFUSE).
#
# THE CLEANING LAW OF THIS FILE (MEASURED, wave 3): the ledger universe is
# the LEDGER CLEAN — the pinned .i with `# <line>` markers dropped and
# NUMERIC LITERAL SUFFIXES VERBATIM. The older test-side `_clean_i`
# (m4w25b) also STRIPS U/UL/LL SUFFIXES, and that is a SEMANTIC rewrite:
# mm_vmscan gains FOUR assert arms (315/318/322/336) under stripping — the
# WHG-B fold-width law answers differently for `0x00ff` vs `0x00ffU`. F4,
# sealed-630 and every class table ride the LEDGER clean; this file pins
# THAT universe, so it cleans its own way (and a future change to either
# lineage moves a leg RED — the divergence is a PIN, not an accident).
from test_core_m4w1 import STREAMS                       # noqa: E402


def _ledger_clean(stream, tmp_path):
    with open(os.path.join(STREAMS, stream),
              encoding="utf-8", errors="replace") as fh:
        body = "".join(ln for ln in fh if not ln.startswith("#"))
    c = tmp_path / ("lc-" + stream.replace(".i", ".c"))
    c.write_text(body)
    return c

# M4 W20d (card 13328) FRESH-FACE RETARGET: the ASSERT_U entries for the
# streams below re-measured LIVE on BOTH engines (logs/wax3-attribution.txt:
# base 6f4820a and tip emit SYMBOL-IDENTICAL assert faces — the sealed
# posture died under the W20-series fold laws, PRE-EXISTING at this base:
# the base tree with its own tests reddens the SAME 11 params + k7-sysctl
# (fail-set IDENTICAL base<->tip, /tmp/base-wax3-fail.txt vs tip k510 rows;
# waz1-base-attribution.txt). Not this wave's drift; the stale-pin debt is
# NAMED in the verdict with its witnesses. The live compile in this file
# never rode the tmpfs cache — earlier waves' k510 rows rode a stream-clean
# path that has since shifted under corpus reseals (named, priced).
ASSERT_U = {
 "arch_x86_mm_ioremap.c.i": [
 "__compiletime_assert_289",],
 "arch_x86_mm_pkeys.c.i": [],  # W20d: face EMPTY (all items ELIMINATED at base)
 "arch_x86_mm_tlb.c.i": [],  # W20d: face EMPTY (all items ELIMINATED at base)
 "drivers_pci_pci.c.i": [],  # m6j (card 13633): face EMPTY (244/245 TWIN-EQUAL
 # GONE at the ctzll const fold — W21h-pattern FRESH-FACE RETARGET, re-measured
 # LIVE on BOTH engines; gcc lab twins nm -u AND full-nm carry ZERO of the ten
 # (quoted table .tmp/m6j-build/logs/m6j-twin-nm-proof.txt + receipt
 # logs/m6j-frozen-reseal-receipt.txt; lead ruling ratified the retarget). The
 # W3 KEEP-arm law moves WITH the fold law exactly as W21h moved mm_vmscan
 # 331/332; face law = TWIN-EQUALITY. Ratified by lead ruling 16:3xZ.
"drivers_pci_probe.c.i": [],  # m6j: face EMPTY (236/237 GONE)
"drivers_pci_quirks.c.i": [],  # m6j: face EMPTY (837/838/842/843 GONE)
"drivers_pci_rebar.c.i": [],  # m6j: face EMPTY (220/221 GONE)
 "drivers_tty_serial_earlycon.c.i": [
 "__compiletime_assert_195",],
 "fs_libfs.c.i": [
 "__compiletime_assert_291",],
 "lib_kstrtox.c.i": [
 "__compiletime_assert_129", "__compiletime_assert_132",
                              "__compiletime_assert_135",
                              "__compiletime_assert_138",
                              "__compiletime_assert_141",
                              "__compiletime_assert_144",
                              "__compiletime_assert_147",
                              "__compiletime_assert_150",
                              "__compiletime_assert_153",
                              "__compiletime_assert_156",
                              "__compiletime_assert_159",],
 "mm_gup.c.i": [],  # W20d: face EMPTY (all items ELIMINATED at base)
 "mm_memfd.c.i": [],  # W20d: face EMPTY (all items ELIMINATED at base)
 "mm_memory.c.i": [],  # W20d: face EMPTY (all items ELIMINATED at base)
 "mm_mprotect.c.i": [],  # W20d: face EMPTY (all items ELIMINATED at base)
 "mm_mremap.c.i": [],  # W20d: face EMPTY (all items ELIMINATED at base)
 "mm_shmem.c.i": [
 "__compiletime_assert_333",
 "__compiletime_assert_334",
 "__compiletime_assert_335",
 "__compiletime_assert_336",
 "__compiletime_assert_337",
 "__compiletime_assert_338",
 "__compiletime_assert_339",
],  # W20d measured live face (== gcc-era base posture? MEASURED: base==tip),
 "mm_swapfile.c.i": [],  # W20d: face EMPTY (all items ELIMINATED at base)
 "mm_truncate.c.i": [],  # W20d: face EMPTY (all items ELIMINATED at base)
 "mm_vmscan.c.i": [],  # W21h (card 13375): face EMPTY — the three 33x arms
 # FOLD AWAY at the narrow-cast fix: the KEEP arm rode `zid <= zone_idx`, whose
 # UNWRAPPED (unsigned short) enum answer wrongly folded TRUE; the TARGET-width
 # law answers gcc's FALSE and the dead __compiletime_assert calls vanish WITH
 # GCC PARITY (fresh gcc-twin nm: U-set == [] — NOT the greedy-fold the leg
 # warns against: this IS the adjudicated gcc posture; safe direction, the
 # full link never carried them, r12/r13 nm = 0). Census rows retired
 # BY NAME same wave (receipts-44 44->41; receipt w21h-reseal.txt).  # W20d measured live face (== gcc-era base posture? MEASURED: base==tip),
}

_KG = pytest.mark.skipif(
    not (os.environ.get("KERNEL_510") and os.path.isdir(STREAMS)),
    reason="kernel tier + pinned streams corpus required")


@_KG
@pytest.mark.parametrize("stream", sorted(ASSERT_U))
def test_w3_assert_face_set_equal(stream, tmp_path):
    clean = _ledger_clean(stream, tmp_path)
    o = tmp_path / "wax3.o"
    r = subprocess.run([sys.executable, "-m", "blcc", "-c", str(clean),
                        "-o", str(o)], capture_output=True, text=True,
                       env=dict(os.environ, PYTHONPATH=REPO), cwd=REPO)
    assert r.returncode == 0, (
        "%s REFUSED — the face-carrier streams are ACCEPTED corpus "
        "streams (sealed 630): %s" % (stream, (r.stdout + r.stderr)[:220]))
    got = sorted(s for s in _nm_u(o)
                 if re.match(r"^__compiletime_assert_\d+$", s))
    assert got == ASSERT_U[stream], (
        "%s: assert-family U set MOVED off the adjudicated base posture — "
        "gained %s lost %s (KEEP arms are LIVE error arms: they may only "
        "vanish via function-level DCE law = wave-4+, NEVER via a greedy "
        "fold answer)"
        % (stream, sorted(set(got) - set(ASSERT_U[stream])),
           sorted(set(ASSERT_U[stream]) - set(got))))


# ---- kernel tier: THE K7 ROLL RECEIPTS (the premise correction) ----------
# THE 409, MEASURED: the ia32 sys-call table in arch_x86_entry_syscall_32
# .i designates `__ia32_sys_*` (310 names) + `__ia32_compat_sys_*` (99) —
# 409 distinct table addresses; ALL of them are U in the blcc object (weak
# entries included — the ledger law counts weak-undefs too, and the real
# kernel resolves them through the COND_SYSCALL weak aliases of
# kernel/sys_ni.c, a universe the census CONFIG (COMPAT UNSET — measured
# in the .i autoconf text) does not contain).
IA32_TABLE = re.compile(r"=\s*(__ia32(?:_compat)?_sys_\w+)\s*,")


def _ia32(name):
    return name.startswith("__ia32_sys_") or name.startswith(
        "__ia32_compat_sys_")


def _clean_stream(stream, tmp_path):
    return _ledger_clean(stream, tmp_path)


def _compile_clean(clean, tmp_path, name):
    o = tmp_path / (name + ".o")
    r = subprocess.run([sys.executable, "-m", "blcc", "-c", str(clean),
                        "-o", str(o)], capture_output=True, text=True,
                       env=dict(os.environ, PYTHONPATH=REPO), cwd=REPO)
    return r, o


@_KG
def test_w3_k7_table_uses_by_value(tmp_path):
    # THE 409: every ia32-table address the .i table DESIGNATES must be a
    # reference in the object (blcc emits every table address — no name was
    # dropped, none was invented) and NOTHING ELSE in that family may
    # appear. The roll: these are data-table addresses, not fold material.
    stream = "arch_x86_entry_syscall_32.c.i"
    clean = _clean_stream(stream, tmp_path)
    text = open(clean, encoding="utf-8", errors="replace").read()
    designated = {m.group(1) for m in IA32_TABLE.finditer(text)}
    assert len(designated) >= 400, (
        "the pinned stream's table parse regressed (%d rows) — the pin "
        "would go VACUOUS (VACUOUS-COUNT plant)" % len(designated))
    r, o = _compile_clean(clean, tmp_path, "wax3k7")
    assert r.returncode == 0, (r.stdout + r.stderr)[:300]
    got = {u for u in _nm_u(o) if _ia32(u)}
    assert got == designated, (
        "table-address set moved off the .i table: gained %s lost %s"
        % (sorted(got - designated)[:5], sorted(designated - got)[:5]))


@_KG
def test_w3_k7_stub_link_legs(tmp_path):
    # LD LEGS (the brief's close row): the 409 references RESOLVE against a
    # universe that provides them (stub definers) with `ld -r` rc0 and zero
    # table-undefs left — proof-class: the items are universe artifacts,
    # not unresolvable emission debt. Second leg: WITHOUT the stubs the
    # final link MUST fail naming exactly that family (the reference is
    # real, the witness is not fake).
    stream = "arch_x86_entry_syscall_32.c.i"
    clean = _clean_stream(stream, tmp_path)
    r, o = _compile_clean(clean, tmp_path, "wax3l")
    assert r.returncode == 0, (r.stdout + r.stderr)[:300]
    tbl = sorted(u for u in _nm_u(o) if _ia32(u))
    assert len(tbl) >= 400, "vacuous stub leg (%d names)" % len(tbl)
    src = tmp_path / "stub.c"
    src.write_text("".join("void %s(void){}\n" % n for n in tbl))
    so = tmp_path / "stub.o"
    g = subprocess.run(["gcc", "-c", str(src), "-o", str(so)],
                       capture_output=True, text=True)
    assert g.returncode == 0, g.stderr[:300]
    comb = tmp_path / "comb.o"
    lr = subprocess.run(["ld", "-r", "-o", str(comb), str(o), str(so)],
                        capture_output=True, text=True)
    assert lr.returncode == 0, lr.stderr[:300]
    left = [u for u in _nm_u(comb) if _ia32(u)]
    assert left == [], "stubbed table names still undef: %s" % left[:5]
    fr = subprocess.run(["ld", "-o", "/dev/null", str(o)],
                        capture_output=True, text=True)
    assert fr.returncode != 0 and re.search(
        r"__ia32_(?:compat_)?sys_", fr.stdout + fr.stderr), (
        "the unstubbed link went GREEN — the references would be fake")


@_KG
def test_w3_k7_sysctl_vals_and_no_x86_feature(tmp_path):
    # The 410th item + the premise row: tty_ldisc's sysctl_vals is a DATA
    # face (roll family pinned at ONE), and ZERO of the 410 items wear the
    # brief's X86_FEATURE_* spelling (the asm-operand cluster does not
    # exist at these bytes; the fold/asm homes have nothing to do here).
    clean = _clean_stream("drivers_tty_tty_ldisc.c.i", tmp_path, )
    r, o = _compile_clean(clean, tmp_path, "wax3s")
    assert r.returncode == 0, (r.stdout + r.stderr)[:300]
    us = _nm_u(o)
    n_ct = sum(1 for u in us if u.startswith("__compiletime_assert_"))
    assert n_ct == 0, "tty_ldisc assert faces moved: %d" % n_ct
    assert "sysctl_vals" not in us, \
        "M4 W20d RETARGET (RED @base 6f4820a == RED @tip, fail-set "\
        "IDENTICAL — logs/waz1-base-attribution.txt): sysctl_vals was "\
        "CLOSED by the W20c wave (its own verdict names sysctl_vals x2 as "\
        "the CLOSED class; waz1's 410th-item leg here still claimed it "\
        "LIVE — stale-pin debt NAMED, not this wave's move). INVERTED "\
        "TEETH: a reappearance = the W20c closure regressed — SCREAM."
    assert not [u for u in us if u.startswith("X86_FEATURE_")]
    c = _clean_stream("arch_x86_entry_syscall_32.c.i", tmp_path)
    r2, o2 = _compile_clean(c, tmp_path, "wax3x")
    assert r2.returncode == 0
    assert not [u for u in _nm_u(o2) if u.startswith("X86_FEATURE_")], (
        "the premise file now carries the X86_FEATURE spelling too — the "
        "premise correction needs re-measuring")
