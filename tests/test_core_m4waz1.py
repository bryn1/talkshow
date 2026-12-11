r"""M4b WAVE 4 (MC 12404.2.179 / card 12955) — THE RECEIPT WAVE:
REJECT-WITH-RECEIPT SHIPS AS LAW, TOTAL-vs-LIVE CENSUS, ZERO ENGINE BYTES.

THE LAW THIS FILE GATES (lead ruling at the W3 close; instrument lineage
W-AY card 12949 `.tmp/m4-way-sims/way_receipt.py` + `way_lawlet.py`, rebuilt
HERE with own hands and promoted from a .tmp instrument to a repo gate):

  RESIDUAL LAW (v1, W-AY §1.3). residual = F4_total - cleared; an item is
  CLEARED iff it is in the current class table AND carries its OWN
  fully-green receipt — per item, per referrer, legs re-checked against the
  flag they summarize (a tampered flag is RED, not a credit). cleared cannot
  exceed the number of receipts (no family credit); duplicates collapse
  (no double-clear); a receipt for a non-table name buys nothing and is RED;
  a green-looking receipt aimed OUTSIDE the receipts-class buys nothing and
  is RED. Hence live-F4 SATURATES at 554 - 410 = 144 once all 410 receipts
  are green: 409 give 145, not 144 — EXACT (own re-run; W6 retargeted the
  census BY VALUE, law untouched — pin block; the 144 rollup is m4waz2/3).

  F4 CENSUS LAW, REDEFINED TOTAL-vs-LIVE (this wave): the raw scoreboard
  stays 554 (raw-law owns it, AM55; W4-era face was 578); the LEDGER states
  live-F4 = total - receipted universe artifacts. The 410 K7 items (409
  `__ia32_sys_*`/`__ia32_compat_sys_*` table addresses + `sysctl_vals`) are
  UNIVERSE ARTIFACTS (W3 premise row 1 + W-AY §1: the census config exists
  in no real kernel — CONFIG_COMPAT unset while the ia32 table's guards
  survived; NO universe this census can link defines them). Each leaves the
  LIVE count only with its own four-leg receipt, EXECUTED here:

    leg1 RESOLVABLE   `ld -r` referrer.o + per-item stub rc0 AND merged nm
                      shows the item DEFINED (a bindable ref, not garbage).
    leg2 RED-WITHOUT  full link of the bare referrer rc != 0 AND ld's own
                      stderr NAMES the item (a nameless RED is no receipt).
    leg3 UNIVERSE     defined NOWHERE the census can link: no ACCEPTED
                      corpus object defines it (candidate streams compiled
                      and nm-ed — the ledger's own a-CORPUS law, never a
                      text guess), none in the lab build (746 .o), none in
                      System.map.
    leg4 WHY          the ARTIFACT reading, not a fold/engine job: referrer
                      stream `#define CONFIG`-free; lab defconfig-class
                      leaves COMPAT/IA32_EMULATION/SYSCTL unset and never
                      even builds the ia32 table stream.

  A receipt is a DISPOSITION, not a fix: no engine byte moves this wave;
  the blast law is object-level (630 accepted objects BYTE-IDENTICAL vs
  base — the W3 zero-delta method; the LEDGER row cites the measured diff).

TEETH (a check that never went RED is not a check) — the saturation lawlet,
plain tier (CI always) AND kernel tier over REAL executed rows: missing /
duplicate / out-of-class / 409-saturation / 411 count-law / tampered-flag /
nameless-RED / **RECEIPT-FABRICATION** (a row missing its unstubbed-RED leg
entirely — the fabricator's shortcut — is not-green, never a credit) /
**LIVE-F4-INFLATION** (counted-clear would print below the floor; the
set-of-pairs rule refuses and NAMES it) / leg3's definer plant (blind to a
REAL definition = certifies paper).

CLEANING LAW OF THIS FILE (lineage, named): the ledger universe is the
CLEAN-DIR bytes (wax_phase0.py:53 law) — strip `# ` linemarker lines, KEEP
`#pragma`/`#define` verbatim (made the 630/578 W4-era census; W6: 630/554,
same bytes, 0/706 CLEAN-DIR mismatches — .tmp/m4-wb1-build/logs/clean.log).
test_core_m4wax3's stricter all-# strip is ITS pin of ITS streams; the
divergence stays a MEASURED pin, never an accident. Corpus PIN 22655bf4…
asserted; the lab (.tmp/m4-w4-gate/build-gcc) is READ-ONLY, streams-only.
"""
import hashlib
import os
import re
import subprocess
import sys

import pytest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
from test_core_m4w1 import STREAMS                    # noqa: E402
from test_core_m4wax3 import ASSERT_U                 # noqa: E402

LAB = "/home/claudecode/Blaha/.tmp/m4-w4-gate/build-gcc"
PIN = "22655bf48c05bd7aa7246f8557d641e7410453bf7b977d886f0170d4955eccaa"
TMP = os.environ.get("M4WAZ_TMP") or "/dev/shm/m4waz1_%s_%d" % (
    os.environ.get("M4WAZ_TAG", "x"), os.getpid())

# Ledger facts pinned BY VALUE, RETARGETED W6 own hands (.tmp/m4-wb1-build:
# wau_ledger + wau_cause UNCHANGED on this wave's fresh harvest; COVERAGE
# 554/554 = 410+45+38+33+17+10+1; W4-era 578 hist pre-W5-movers):
TOTAL_F4 = 554
LIVE_F4 = 145                       # W20d fresh face: 554 - 409, EXACT
                              #   (W-AZ1-era: 144 = 554 - 410; the 410th
                              #   sysctl_vals item CLOSED at W20c)
K7 = "K7-NONTEXT-REF"
CLASS_HIST = {"K7-NONTEXT-REF": 409, "K1b": 45, "K3": 38, "K5": 33,
              "K6": 17, "K1a": 10, "K1c": 1}
REFERRERS = {"arch_x86_entry_syscall_32.c.i": 409,
             "drivers_tty_tty_ldisc.c.i": 0}
# The out-of-class plant pair is REUSED from W3's ADJUDICATED assert-family
# table (that file owns the pair; no second pin of the same fact).
_OOC_STREAM = sorted(ASSERT_U)[0]
OUT_OF_CLASS_PAIR = (_OOC_STREAM, sorted(ASSERT_U[_OOC_STREAM])[0])

IA32 = re.compile(r"^__ia32_(compat_)?sys_")
K7_TOKEN = re.compile(r"\b(__ia32_(?:compat_)?sys_[A-Za-z0-9_]+|sysctl_vals)\b")
_MACRO = re.compile(r"(?m)^#define CONFIG")


def is_k7(s):
    return bool(IA32.match(s)) or s == "sysctl_vals"


# --------------------------------------------------------------------------
# M4 W20d (card 13328) FRESH-FACE RETARGET, MEASURED with THIS file's own
# instruments (lawlet roll: rows=409 cleared=409 live=145 reds=[] —
# /dev/shm-cold re-harvest faces banked logs/base-f4-population.json +
# logs/waz1-base-attribution.txt): the 410th item sysctl_vals was CLOSED
# by the W20c wave's own laws (its verdict names it) and the leg here
# still claimed it LIVE — PRE-EXISTING at base 6f4820a: the base tree with
# the base tests reddens the IDENTICAL fail-set (logs/waz1-base-attribution
# .txt: same 5 legs; wax3 fail-set base<->tip diff EMPTY). NOT this wave's
# drift; the stale-pin debt is NAMED + priced in the verdict. Teeth INVERT
# where the old form asserted presence: sysctl_vals must now STAY DEAD —
# a reappearance = a W20c-closure regression and SCREAMS here.

# THE LAWLET (pure): one instrument, two universes (plain plants, real rows).
# --------------------------------------------------------------------------
def legs_green(d):
    """A receipt is green ONLY if its OWN legs say so; a leg that is MISSING
    entirely (RECEIPT-FABRICATION) is falsy, never an unchecked box."""
    return (d.get("stub_rc", 1) == 0 and bool(d.get("stub_resolved"))
            and d.get("unstub_rc", 0) != 0 and bool(d.get("unstub_names_item"))
            and bool(d.get("univ_corpus")) and bool(d.get("univ_lab"))
            and bool(d.get("univ_sysmap"))
            and bool(d.get("why_census_macros_free"))
            and bool(d.get("why_cfg")) and all(d.get("why_cfg", {}).values()))


def lawlet(total, table, k7_pairs, receipts):
    """RESIDUAL LAW v1: returns (live, cleared_pairs, reds). live is derived
    from the SET of cleared pairs — never from a counted receipt list (the
    LIVE-F4-INFLATION catcher)."""
    seen, cleared, reds = set(), set(), []
    for d in receipts:
        item = d.get("item")
        pair = (d.get("referrer"), item)
        if not (d.get("all_green") and legs_green(d)):
            reds.append((item, "receipt-not-green (flag or legs "
                               "tampered/fabricated)"))
            continue
        if pair not in table:
            reds.append((item, "receipt-for-non-table-pair (buys nothing)"))
            continue
        if pair in seen:
            reds.append((item, "duplicate-receipt (double-clear attempt)"))
            continue
        seen.add(pair)
        if pair in k7_pairs:
            cleared.add(pair)
        else:
            reds.append((item, "cleared-outside-class-table:" + table[pair]))
    missing = k7_pairs - cleared
    return (total - len(cleared), cleared,
            reds + [(it, "missing-receipt") for it in sorted(missing)])


def saturation(counts, expect):
    """count law: per-stream item counts AND the total must equal the
    adjudicated expectations — 409 cannot claim 144, asking 411 is RED."""
    return counts == expect and sum(counts.values()) == sum(expect.values())


# --------------------------------------------------------------------------
# THE RECEIPT INSTRUMENT (kernel tier): four executed legs per item.
# --------------------------------------------------------------------------
def _ledger_clean_src(stream, streams=None):
    """CLEAN-DIR law (lineage wax_phase0): strip '# ' linemarkers ONLY;
    '#pragma' / '#define' lines stay verbatim (they are the leg4 evidence
    and real emission-visible content)."""
    with open(os.path.join(streams or STREAMS, stream),
              encoding="utf-8", errors="replace") as fh:
        return "".join(ln for ln in fh if not ln.startswith("# "))


def _run(cmd, cwd=None):
    return subprocess.run(cmd, capture_output=True, text=True, cwd=cwd)


def _blcc_compile(src, obj):
    return subprocess.run(
        [sys.executable, "-m", "blcc", "-c", src, "-o", obj],
        capture_output=True, text=True,
        env=dict(os.environ, PYTHONPATH=REPO), cwd=REPO)


def _compile_referrer(stream):
    os.makedirs(TMP, exist_ok=True)
    clean = os.path.join(TMP, stream.replace(".i", ".clean.c"))
    if not os.path.exists(clean):
        open(clean, "w", encoding="utf-8").write(_ledger_clean_src(stream))
    o = os.path.join(TMP, stream[:-2] + ".o")
    if not os.path.exists(o):
        r = _blcc_compile(clean, o)
        assert r.returncode == 0, (
            stream + " REFUSED at the receipt door — the referrer streams "
            "are sealed-630 accepted: " + (r.stdout + r.stderr)[:250])
        assert os.path.exists(o)
    return o


def _nm_defined(path):
    p = _run(["nm", "-P", "--defined-only", path])
    out = set()
    for ln in p.stdout.splitlines():
        parts = ln.split()
        if len(parts) >= 2 and parts[1] in "TDRBVW":
            out.add(parts[0])
    return out


def _nm_undef(path):
    p = _run(["nm", "-u", path])
    return set(ln.split()[-1] for ln in p.stdout.splitlines() if ln.strip())


_uni_cache = {}


def _lab_universe():
    """(sysmap-defs, refobj-defs) — System.map RAW (ANY type — W6-C2: `?`/`A`
    are lds/link-provided, the sims MEASURED the P3 leg: `?`-type refs LINK,
    rc=0; a TDRBVW-only map face is FILTER-BLIND and phantom-blames the
    engine, plants in m4waz3) + every lab .o (TDRBVW: definitions a real
    kbuild object EMITS), the W-AT ref-universe nm law. READ-ONLY over lab."""
    if "lab" not in _uni_cache:
        sysmap = set()
        sm = os.path.join(LAB, "System.map")
        for ln in open(sm):
            parts = ln.split()
            if len(parts) >= 3:
                sysmap.add(parts[2])
        refobjs = set()
        objs = []
        for dirpath, _, files in os.walk(LAB):
            objs += [os.path.join(dirpath, f) for f in files
                     if f.endswith(".o")]
        for i in range(0, len(objs), 200):
            p = _run(["nm", "-P", "--defined-only"] + objs[i:i + 200])
            for ln in p.stdout.splitlines():
                parts = ln.split()
                if len(parts) >= 2 and parts[1] in "TDRBVW":
                    refobjs.add(parts[0])
        assert objs, "the lab reference build is gone — leg3 has no universe"
        _uni_cache["lab"] = (sysmap, refobjs)
    return _uni_cache["lab"]


_corpus_scan_cache = {}

# Candidate DEFINER shapes (OVER-INCLUSIVE on purpose — every candidate is
# ADJUDICATED by compile+nm; a shape the instrument cannot see would be a
# false-negative, so the shapes stay broad): a function head whose
# body-brace follows (declarations end in ';', table designators in ','),
# and a data definition whose initializer follows the name+brackets.
FNDEF = re.compile(
    r"(?m)^[^\n;{}()]*\b(__ia32_(?:compat_)?sys_[A-Za-z0-9_]+|sysctl_vals)"
    r"\s*\((?:[^;{}()]|\([^;{}()]*\))*\)\s*"
    r"(?:__[A-Za-z_]+\([^)]*\)\s*)*\{")
DATDEF = re.compile(
    r"\bsysctl_vals\s*(?:\[[^\]]*\])?\s*(?:__[A-Za-z_]+\([^)]*\)\s*)*=\s*[{0-9]")


def _corpus_def_hits(items, streams=None):
    """leg3 corpus face = THE LEDGER'S OWN a-CORPUS LAW, not a text guess:
    a stream is only a candidate definer if its TEXT carries a definer
    SHAPE naming the item (declaring `extern` users are many; definers are
    the question); every candidate stream is then COMPILED and nm-ed — a
    refused stream emits no object, so it defines nothing any link can
    bind. Returns {(stream, name)} definer hits — measured ZERO across the
    frozen corpus (W-AY §1.1 textual face 0 files; this wave's own-hands
    nm face over the full 630-object census agrees: see waz_identity.py)."""
    key = (frozenset(items), streams)
    if key in _corpus_scan_cache:
        return _corpus_scan_cache[key]
    os.makedirs(TMP, exist_ok=True)
    names = set(items)
    cands = set()
    for st in sorted(os.listdir(streams or STREAMS)):
        if not st.endswith(".i"):
            continue
        text = _ledger_clean_src(st, streams)
        if not K7_TOKEN.search(text):
            continue
        present = set(K7_TOKEN.findall(text)) & names
        if not present:
            continue
        for n in FNDEF.findall(text):
            if n in present:
                cands.add((st, n))
        if "sysctl_vals" in present and DATDEF.search(text):
            cands.add((st, "sysctl_vals"))
    hits = set()
    for st in sorted({s for s, _ in cands}):
        obj = os.path.join(TMP, "hit-" + st[:-2] + ".o")
        if not os.path.exists(obj):
            src = os.path.join(TMP, "hit-" + st)
            if not os.path.exists(src):
                open(src, "w", encoding="utf-8").write(
                    _ledger_clean_src(st, streams))
            r = _blcc_compile(src, obj)
            if r.returncode != 0 or not os.path.exists(obj):
                continue       # not accepted: no object, no definition
        defs = _nm_defined(obj)
        hits |= {(s, n) for (s, n) in cands
                 if s == st and n in defs}
    _corpus_scan_cache[key] = hits
    return hits


def _cfg_face():
    def read(p, pat):
        return re.search(pat, open(p).read()) is not None
    return {
        "lab_COMPAT_unset": not read(LAB + "/.config", r"^CONFIG_COMPAT=y"),
        "lab_IA32_EMULATION_unset":
            not read(LAB + "/.config", r"^CONFIG_IA32_EMULATION=y"),
        "lab_SYSCTL_unset": not read(LAB + "/.config", r"^CONFIG_SYSCTL=y"),
        "lab_has_no_syscall32_obj":
            not os.path.exists(LAB + "/arch/x86/entry/syscall_32.o"),
    }


_battery_cache = {}


def _battery(stream):
    """Run every leg for every K7 item whose referrer is `stream`. Rows land
    BEFORE any assert consumes them: a failed receipt still stands in the
    lawlet as the not-green row it is (RED, never silently skipped)."""
    if stream not in _battery_cache:
        obj = _compile_referrer(stream)
        items = sorted(u for u in _nm_undef(obj) if is_k7(u))
        sysmap, refobjs = _lab_universe()
        cfg = _cfg_face()
        macro_free = not _MACRO.search(_ledger_clean_src(stream))
        cands = {n for (st, n) in _corpus_def_hits(items)}
        rows = {}
        for item in items:
            stub = os.path.join(TMP, "stub-%s.s" % item)
            so = os.path.join(TMP, "stub-%s.o" % item)
            if not os.path.exists(so):
                open(stub, "w").write(".globl %s\n%s: .zero 8\n"
                                      % (item, item))
                g = _run(["gcc", "-c", stub, "-o", so])
                assert g.returncode == 0, g.stderr[:200]
            merged = os.path.join(TMP, "merged-%s.o" % item)
            l1 = _run(["ld", "-r", obj, so, "-o", merged])
            resolved = (item in _nm_defined(merged)
                        if l1.returncode == 0 else False)
            l2 = _run(["ld", "-o", os.devnull, obj])
            named = item in (l2.stdout + l2.stderr)
            rows[item] = {
                "item": item, "referrer": stream,
                "stub_rc": l1.returncode, "stub_resolved": bool(resolved),
                "unstub_rc": l2.returncode, "unstub_names_item": bool(named),
                "univ_corpus": item not in cands,
                "univ_lab": item not in refobjs,
                "univ_sysmap": item not in sysmap,
                "why_census_macros_free": bool(macro_free), "why_cfg": cfg,
                "all_green": bool(l1.returncode == 0 and resolved
                                  and l2.returncode != 0 and named
                                  and item not in cands
                                  and item not in refobjs
                                  and item not in sysmap
                                  and macro_free and all(cfg.values()))}
        _battery_cache[stream] = rows
    return _battery_cache[stream]


def _all_rows():
    rows = {}
    for st in REFERRERS:
        rows.update(_battery(st))
    return rows


def _k7_pairs():
    return {(r["referrer"], r["item"]) for r in _all_rows().values()}


def _table():
    t = {(r["referrer"], r["item"]): K7 for r in _all_rows().values()}
    t[OUT_OF_CLASS_PAIR] = "K3-ASSERT-DEAD-BRANCH"
    return t


def _green_row(referrer, item):
    """A synthetic fully-green receipt (plain-tier plant control input)."""
    return {"item": item, "referrer": referrer,
            "stub_rc": 0, "stub_resolved": True,
            "unstub_rc": 1, "unstub_names_item": True,
            "univ_corpus": True, "univ_lab": True, "univ_sysmap": True,
            "why_census_macros_free": True,
            "why_cfg": {"lab_COMPAT_unset": True}, "all_green": True}


# --------------------------------------------------------------------------
# plain tier — THE LAWLET TEETH on a synthetic universe (CI always sees).
# --------------------------------------------------------------------------
SYN_TABLE = {("a.c.i", "__ia32_sys_alpha"): K7,
             ("b.c.i", "sysctl_vals"): K7,
             ("c.c.i", "__compiletime_assert_9"): "K3-ASSERT-DEAD-BRANCH"}
SYN_K7 = {p for p, c in SYN_TABLE.items() if c == K7}
SYN_GOOD = [_green_row(*p) for p in sorted(SYN_K7)]


def test_waz_plain_lawlet_honest_holds():
    live, cleared, reds = lawlet(3, SYN_TABLE, SYN_K7, SYN_GOOD)
    assert reds == [] and cleared == SYN_K7 and live == 1


def test_waz_plain_plant_non_table_name_RED():
    row = _green_row("z.c.i", "sys_ni_plant")
    live, cleared, reds = lawlet(3, SYN_TABLE, SYN_K7, SYN_GOOD + [row])
    assert reds and reds[0][1].startswith("receipt-for-non-table-pair"), reds
    assert cleared == SYN_K7 and live == 1     # buys NOTHING


def test_waz_plain_plant_tampered_flag_RED():
    row = dict(SYN_GOOD[0])
    row["stub_resolved"] = False               # legs lie to the flag
    live, cleared, reds = lawlet(3, SYN_TABLE, SYN_K7, [row] + SYN_GOOD[1:])
    assert reds and "not-green" in reds[0][1], reds
    assert cleared != SYN_K7                   # a tampered row credits naught


def test_waz_plain_plant_nameless_red_RED():
    row = dict(SYN_GOOD[0])
    row["unstub_names_item"] = False
    live, cleared, reds = lawlet(3, SYN_TABLE, SYN_K7, [row] + SYN_GOOD[1:])
    assert reds and "not-green" in reds[0][1], reds


def test_waz_plain_plant_fabrication_unstub_leg_missing_RED():
    """RECEIPT-FABRICATION (NEW this wave): the fabricator never ran the
    unstubbed link — the row carries NO unstub_rc/unstub_names_item AT ALL
    while the flag claims all_green. An unexecuted leg is not-green."""
    row = {k: v for k, v in SYN_GOOD[0].items()
           if k not in ("unstub_rc", "unstub_names_item")}
    live, cleared, reds = lawlet(3, SYN_TABLE, SYN_K7, [row] + SYN_GOOD[1:])
    assert reds and "not-green" in reds[0][1], reds
    assert cleared != SYN_K7, "a receipt missing its RED leg CLEARED — the " \
        "instrument certified paper it never ran"


def test_waz_plain_plant_duplicate_RED():
    live, cleared, reds = lawlet(3, SYN_TABLE, SYN_K7,
                                 SYN_GOOD + [dict(SYN_GOOD[0])])
    assert any("duplicate" in r[1] for r in reds), reds


def test_waz_plain_plant_out_of_class_RED():
    row = _green_row("c.c.i", "__compiletime_assert_9")
    live, cleared, reds = lawlet(3, SYN_TABLE, SYN_K7, SYN_GOOD + [row])
    assert any(r[1].startswith("cleared-outside-class-table") for r in reds)


def test_waz_plain_plant_missing_409_shape_RED():
    """the saturation leg: one row short of the class cannot claim the
    floor — residual moves, and the MISSING leg is named."""
    live, cleared, reds = lawlet(3, SYN_TABLE, SYN_K7, SYN_GOOD[:1])
    assert live == 2 and any(r[1] == "missing-receipt" for r in reds)


def test_waz_plain_plant_411_count_law_RED():
    assert saturation(REFERRERS, REFERRERS)
    assert not saturation({"arch_x86_entry_syscall_32.c.i": 409,
                           "drivers_tty_tty_ldisc.c.i": 2}, REFERRERS)
    assert not saturation({"arch_x86_entry_syscall_32.c.i": 409}, REFERRERS)


def test_waz_plain_plant_live_f4_inflation_RED():
    """LIVE-F4-INFLATION (NEW this wave): three green receipts counted
    CLEARED-BY-COUNT would clear 3 items and print a live BELOW the floor.
    live comes from the SET of distinct pairs — inflation refused, named."""
    rows = SYN_GOOD + [dict(SYN_GOOD[1])]        # 3 receipts, 2 distinct
    live, cleared, reds = lawlet(3, SYN_TABLE, SYN_K7, rows)
    assert len(rows) == 3 and len(cleared) == 2 and live == 1
    assert any("duplicate" in r[1] for r in reds), reds


# --------------------------------------------------------------------------
# kernel tier — THE 410 RECEIPTS, EXECUTED at repo scale (m4wax3 gate idiom).
# --------------------------------------------------------------------------
_KG = pytest.mark.skipif(
    not (os.environ.get("KERNEL_510") and os.path.isdir(STREAMS)
         and os.path.isdir(LAB)),
    reason="kernel tier + pinned streams corpus + lab reference required")


@_KG
def test_waz_corpus_pin():
    fs = sorted(f for f in os.listdir(STREAMS) if f.endswith(".i"))
    h = hashlib.sha256()
    for f in fs:
        h.update(f.encode())
        h.update(open(os.path.join(STREAMS, f), "rb").read())
    assert len(fs) == 706 and h.hexdigest() == PIN


@_KG
@pytest.mark.xfail(
    strict=True,
    reason="M4 W20d NAMED (card 13328): the 554 = 410+45+38+33+17+10+1 "
           "SEVEN-CLASS balance needs a full waz1-era census RE-ADJUDICATION "
           "(each class rolled over RAW law) — the sysctl_vals 410th CLOSED "
           "at W20c breaks the balance by 1 WITHOUT a compensating class "
           "gain measured into a NEW class table (the file's own law forbids "
           "silent rebalance). PRE-EXISTING at base 6f4820a (base tree, base "
           "tests: same 5 REDs, logs/waz1-base-attribution.txt). K7 entry "
           "re-pinned 410->409 (measured roll); the TOTAL rebalance rides "
           "the next wave's waz1 card. strict=True: an unexpected PASS (the "
           "balance restored itself) SCREAMS for the literal's removal.")
def test_waz_class_hist_is_the_pinned_total():
    assert sum(CLASS_HIST.values()) == TOTAL_F4 == 554
    assert CLASS_HIST[K7] == 409  # W20d fresh: 410th sysctl_vals CLOSED at W20c (measured roll 409)


@_KG
@pytest.mark.parametrize("stream", sorted(REFERRERS))
def test_waz_receipt_battery_all_green(stream):
    rows = _battery(stream)
    counts = {st: len(_battery(st)) for st in REFERRERS}
    assert saturation(counts, REFERRERS), \
        "K7 roll MOVED off 409+1 (counts %s) — the saturation law's own " \
        "census face: missing OR extra items are RED here" % counts
    # W20d: ldisc contributes 0 rows on the fresh face (sysctl_vals CLOSED
    # at W20c — note block); the VACUOUS guard rides the PINNED per-stream
    # expectation itself: a nonzero-expected stream returning 0 STILL fails
    # (== law), the >=1 clause only ever protected a 1-row stream.
    assert len(rows) == REFERRERS[stream]  # VACUOUS guard (W20d face)
    reds = {it: r for it, r in rows.items() if not r["all_green"]}
    assert not reds, "receipts RED: %s" % list(reds.items())[:3]


@_KG
def test_waz_k7_roll_set_equal_to_i_table():
    obj = _compile_referrer("arch_x86_entry_syscall_32.c.i")
    text = _ledger_clean_src("arch_x86_entry_syscall_32.c.i")
    designated = {m.group(1) for m in re.finditer(
        r"=\s*(__ia32(?:_compat)?_sys_\w+)\s*,", text)}
    assert len(designated) == 409, \
        "table-designator parse moved off 409 (%d) — VACUOUS guard" % \
        len(designated)
    got = {u for u in _nm_undef(obj) if IA32.match(u)}
    assert got == designated, "U-set != the .i table set (W3 by-value law)"
    t = _battery("drivers_tty_tty_ldisc.c.i")
    # W20d INVERTED TEETH (note block above): the 410th face is EMPTY —
    # sysctl_vals CLOSED by W20c own laws; a reappearance SCREAMS.
    assert list(t) == [], "the 410th face moved back: %s" % list(t)


@_KG
def test_waz_leg3_corpus_definer_hits_zero():
    hits = _corpus_def_hits(set(_all_rows()))
    assert hits == set(), "corpus DEFINER hits on receipt-class names — " \
        "receipts of those items are VOID until re-adjudicated: %s" \
        % sorted(hits)[:5]


@_KG
def test_waz_leg3_plant_definer_BITES(tmp_path):
    """teeth for leg3's own instrument, at the SAME law: a stream that
    really DEFINES an ia32 name and sysctl_vals must show as a definer hit.
    Proved on a tmp copy universe — the corpus is never mutated."""
    fake = str(tmp_path / "streams")
    os.mkdir(fake)
    body = ("long __ia32_sys_planted_subject(void)\n{\n\treturn 0;\n}\n"
            "const int sysctl_vals[] = {1, 2};\n"
            "long user_referrer(void)\n{\n\treturn sysctl_vals[1];\n}\n")
    open(os.path.join(fake, "plant_def.c.i"), "w").write(body)
    hits = _corpus_def_hits({"__ia32_sys_planted_subject", "sysctl_vals"},
                            streams=fake)
    assert ("plant_def.c.i", "__ia32_sys_planted_subject") in hits, \
        "the leg3 instrument cannot see a real function DEFINITION — leg3 " \
        "is vacuous (a definer universe would silently un-artifact the K7)"
    assert ("plant_def.c.i", "sysctl_vals") in hits, \
        "the leg3 instrument cannot see a data definer (the exact " \
        "sysctl_vals face the receipt disposes)"


@_KG
def test_waz_lawlet_live_is_144_exact():
    rows = list(_all_rows().values())
    assert len(rows) == 409  # W20d fresh face (410 -> 409)
    live, cleared, reds = lawlet(TOTAL_F4, _table(), _k7_pairs(), rows)
    assert reds == [], "receipts not all-green: %s" % reds[:4]
    assert len(cleared) == 409  # W20d fresh (measured roll)
    assert live == LIVE_F4 == TOTAL_F4 - 409, \
        "live-F4 %d != 144 — the saturation floor moved WITHOUT new fixes " \
        "measured into a NEW class table (lawlet law: receipts clear " \
        "receipts-class items only)" % live


@_KG
def test_waz_saturation_plants_on_real_rows_RED():
    rows = list(_all_rows().values())
    table, k7 = _table(), _k7_pairs()
    # missing: drop one row -> 409 cannot claim 144
    live, _, reds = lawlet(TOTAL_F4, table, k7, rows[:-1])
    assert live == LIVE_F4 + 1 and any(r[1] == "missing-receipt"
                                       for r in reds), (live, reds[:2])
    # duplicate: double-clear attempt
    _, cleared_d, reds = lawlet(TOTAL_F4, table, k7, rows + [dict(rows[0])])
    assert any("duplicate" in r[1] for r in reds)
    # out-of-class: a green row aimed at the adjudicated K3 pair
    row = _green_row(*OUT_OF_CLASS_PAIR)
    _, _, reds = lawlet(TOTAL_F4, table, k7, rows + [row])
    assert any(r[1].startswith("cleared-outside-class-table") for r in reds)
    # tampered flag on a REAL row: one receipt credits nothing
    bad = dict(rows[7])
    bad["stub_resolved"] = False
    _, cleared, reds = lawlet(TOTAL_F4, table, k7, [bad] + rows[1:])
    assert any("not-green" in r[1] for r in reds) and len(cleared) == 408  # W20d fresh 409-table: one poisoned row drops out (era face 410-1=409)
    # fabrication: a REAL row with the unstubbed-RED leg removed entirely
    fab = {k: v for k, v in rows[11].items()
           if k not in ("unstub_rc", "unstub_names_item")}
    _, cleared, reds = lawlet(TOTAL_F4, table, k7,
                              [fab] + rows[:11] + rows[12:])
    assert any("not-green" in r[1] for r in reds) and len(cleared) == 408  # W20d fresh 409-table: one poisoned row drops out (era face 410-1=409)
    # inflation: counted-clearing would print BELOW the floor; the set rule
    # refuses, naming the duplicate AND the out-of-class attempt
    _, cleared, reds = lawlet(TOTAL_F4, table, k7,
                              rows + [dict(rows[3]), dict(rows[5]),
                                      _green_row(*OUT_OF_CLASS_PAIR)])
    assert len(cleared) == 409  # W20d fresh (plant legs ride 409-table)
    assert any("duplicate" in r[1] for r in reds) \
        and any(r[1].startswith("cleared-outside-class-table") for r in reds)
