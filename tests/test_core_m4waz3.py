r"""M4b WAVE 6 (card 12967 / MC 12404.2.184) — THE 549-ERA TEETH FILE (plain
tier; CI always runs it): the revived saturation lawlet at the TWIN-RECEIPT
count-law scale (the W4 411-style law, re-run on the 554/549 shape), the three
FABRICATION forms incl. the LEAK-FORM-RETARGET lesson, and the two NEW plants
the brief commissions:

  FILTER-BLINDNESS: an item whose only provided-face is a System.map `?`-type
  (lds-provided; the sims MEASURED the P3 leg: a `?`-type ref LINKS, rc=0)
  MUST be seen as provided by the instrument. Run the same item through the
  ledger's OLD TDRBVW-blind face and it lands back as a twin-dead RECEIPT or
  as ENGINE-REQUIRED — depending on its twin face both outcomes are wrong:
  clearing a link-provided item is an over-clear, blaming the engine for an
  lds-provided symbol is a false blame. The instrument's provided face is
  RAW; the plant shows the blind face diverges, on synthetics AND on the real
  `__init_end` specimen with its face re-verified from the lab map at runtime.

  TWIN-DEAD-INFLATION: a receipt for an item whose OWN twin references it (the
  twin is LIVE on the name) is a fabrication: verdict_law answers
  ENGINE-REQUIRED, the receipt buys no clear, and the count-law refuses the
  floor — the instrument names it.

LEAK-FORM-RETARGET LESSON (sims §8.5): the first FAB-1 specimen leaked because
it was never verified twin-LIVE before being claimed dead. Every kernel-tier
plant here RE-VERIFIES the live face at runtime before claiming RED; if the
specimen ever loses its face the test says "retarget" instead of passing.
"""
import os

import pytest

from test_core_m4waz1 import lawlet, saturation
from test_core_m4waz2 import (RECEIPTS, S2REL, TMP, TOTAL_F4, K7_COUNT,
                             TWIN_RECEIPTS, PROVIDED_ITEMS, LIVE_F4, _HAVE,
                             _twin_symbols, _lab_universe_raw, verdict_law,
                             instr_class, W13_DEAD_TWIN, W15C_DEAD_TWIN)

K7C = "K7-NONTEXT-REF"
TWC = "TWIN-DEAD(twin-nm)"
PRC = "LEDGER-ARTIFACT(link-provided)"

# ---- synthetic era-table, SAME SHAPE as 554: 20 K7 + 10 twin + 2 provided --
S_TABLE = {}
for _i in range(20):
    S_TABLE[("a.c.i", "k7_%d" % _i)] = K7C
for _i in range(10):
    S_TABLE[("b.c.i", "td_%d" % _i)] = TWC
for _i in range(2):
    S_TABLE[("b.c.i", "pv_%d" % _i)] = PRC
S_CLEAR = {p for p, c in S_TABLE.items() if c in (K7C, TWC)}      # 30
S_TOTAL = len(S_TABLE)                                             # 32


def _green_row(referrer, item):
    """Green receipt shape (the m4waz1 lawlet's own row schema)."""
    return {"item": item, "referrer": referrer,
            "stub_rc": 0, "stub_resolved": True,
            "unstub_rc": 1, "unstub_names_item": True,
            "univ_corpus": True, "univ_lab": True, "univ_sysmap": True,
            "why_census_macros_free": True,
            "why_cfg": {"lab_COMPAT_unset": True}, "all_green": True}


def _rows(pairs):
    return [_green_row(*p) for p in sorted(pairs)]


def test_wbz3_plain_saturation_549_era_lawlet():
    live, cleared, reds = lawlet(S_TOTAL, S_TABLE, S_CLEAR, _rows(S_CLEAR))
    assert live == S_TOTAL - len(S_CLEAR) and cleared == S_CLEAR and reds == []


def test_wbz3_plain_lawlet_one_short_saturation_RED():
    live, cleared, reds = lawlet(S_TOTAL, S_TABLE, S_CLEAR,
                                 _rows(S_CLEAR - {("b.c.i", "td_9")}))
    assert live == 3 and len(cleared) == 29
    assert (("b.c.i", "td_9"), "missing-receipt") in reds, reds


def test_wbz3_plain_lawlet_411_style_count_law_RED():
    expect = {"a.c.i": 20, "b.c.i": 12}
    assert saturation(expect, expect)
    assert not saturation({"a.c.i": 19, "b.c.i": 12}, expect)   # one short
    assert not saturation({"a.c.i": 21, "b.c.i": 12}, expect)   # above class
    assert not saturation({"a.c.i": 20}, expect)                # stream gone


def test_wbz3_plain_lawlet_fabrications_RED():
    good = _rows(S_CLEAR)
    idx = {(r["referrer"], r["item"]): i for i, r in enumerate(good)}
    # (1) TAMPERED FLAG
    tam = dict(good[0])
    tam["stub_resolved"] = False
    _, cl, reds = lawlet(S_TOTAL, S_TABLE, S_CLEAR, [tam] + good[1:])
    assert any("not-green" in r[1] for r in reds) and len(cl) == 29
    # (2) NAMELESS RED (the RED never named the item)
    nn = dict(good[idx[("b.c.i", "td_0")]])
    nn["unstub_names_item"] = False
    _, cl, reds = lawlet(S_TOTAL, S_TABLE, S_CLEAR,
                         good[:idx[("b.c.i", "td_0")]] + [nn]
                         + good[idx[("b.c.i", "td_0")] + 1:])
    assert any("not-green" in r[1] for r in reds) and len(cl) == 29
    # (3) RECEIPT-FABRICATION: the unstubbed-RED leg REMOVED ENTIRELY while
    # all_green claims otherwise — an unexecuted leg is not-green
    fab = {k: v for k, v in good[idx[("b.c.i", "td_1")]].items()
           if k not in ("unstub_rc", "unstub_names_item")}
    _, cl, reds = lawlet(S_TOTAL, S_TABLE, S_CLEAR, [fab] + good[1:])
    assert any("not-green" in r[1] for r in reds) and len(cl) == 29


def test_wbz3_plain_lawlet_live_f4_inflation_RED():
    """The counted-clear cannot move the law: duplicates and out-of-class
    receipts (the provided pair — out of the clear class BY LAW) buy NOTHING;
    live is derived from the cleared SET. An instrument that certified these
    would print live below the floor."""
    good = _rows(S_CLEAR)
    live, cleared, reds = lawlet(
        S_TOTAL, S_TABLE, S_CLEAR,
        good + [dict(good[0]), _green_row("b.c.i", "pv_0"),
                _green_row("z.c.i", "sys_ni_plant")])
    assert len(cleared) == 30 and live == 2
    kinds = [r[1] for r in reds]
    assert any("duplicate" in k for k in kinds) \
        and any(k.startswith("cleared-outside-class-table") for k in kinds) \
        and any(k.startswith("receipt-for-non-table-pair") for k in kinds)


# ---- the verdict law: precedence, provided face, refusals -------------------

def test_wbz3_plain_verdict_law_precedence_leak_form():
    # R0 FIRST (TU-outside wins even over provided/dead faces — leak-form
    # lesson: precedence guessed = plant leaks past the very face it plants).
    assert instr_class(verdict_law(False, True, True, True)) == \
        "RECEIPTABLE-DEAD(TU-outside-vmlinux-link)"
    # PROVIDED before R1/R2: an item the link supplies is NEVER a twin-dead
    # receipt (this is FAB-2's exact form, the leak form retargeted).
    assert instr_class(verdict_law(True, True, True, True)) == \
        "LEDGER-ARTIFACT(link-provided)"
    assert instr_class(verdict_law(True, False, True, True)) == \
        "RECEIPTABLE-DEAD(twin-nm)"
    # twin LIVE on the name -> NOTHING receipts it; it stays live, NAMED.
    assert instr_class(verdict_law(True, False, False, True)) == \
        "ENGINE-REQUIRED(nothing provides)"


def test_wbz3_plain_plant_filter_blindness_RED():
    """The FILTER-BLINDNESS plant (?-type face). Twin-DEAD name whose ONLY
    provided-face is System.map `?`: RAW face -> LEDGER-ARTIFACT (COMMIT-2's
    disposition). The OLD TDRBVW-blind face -> RECEIPTABLE-DEAD: the ledger
    would have cleared an item the real link PROVIDES (measured P3 rc=0) —
    an over-clear. fixed != blind or the plant is vacuous and this REDs."""
    raw_types = ["?"]
    provided_raw = bool(raw_types)                          # COMMIT-2 raw law
    provided_blind = any(t in "TDRBVW" for t in raw_types)  # the old filter
    fixed = instr_class(verdict_law(True, provided_raw, True, True))
    blind = instr_class(verdict_law(True, provided_blind, True, True))
    assert fixed == "LEDGER-ARTIFACT(link-provided)"
    assert blind == "RECEIPTABLE-DEAD(twin-nm)"            # the disease, shown
    assert fixed != blind, "plant vacuous: the filter fix changed nothing"


def test_wbz3_plain_plant_twin_dead_inflation_RED():
    """A receipt row aimed at an item whose own twin REFERENCES it (twin face
    LIVE): the verdict refuses (ENGINE-REQUIRED), the receipt buys no clear,
    and the floor is UNreachable — the fabrication is named, not counted."""
    v = instr_class(verdict_law(True, False, False, True))
    assert v == "ENGINE-REQUIRED(nothing provides)"
    honest = [r for r in _rows(S_CLEAR) if (r["referrer"], r["item"])
              != ("b.c.i", "td_0")]
    live, cleared, _ = lawlet(S_TOTAL, S_TABLE, S_CLEAR, honest)
    assert live == 3 and len(cleared) == 29
    assert live > 2, "inflation would have cleared an engine-needed item"


def test_wbz3_plain_fixture_rollups():
    hist = {}
    for r in RECEIPTS:
        hist[instr_class(r[4])] = hist.get(instr_class(r[4]), 0) + 1
    # W19 (card 13216): face receipts-86 — 58 twin-nm receipts ELIMINATED
    # by the dead-reference laws (ALL gcc-twin-absent; per-item legs re-
    # verified live at tip, LIVE-F4 5->0); TU-outside and provided UNMOVED.
    # M4 W20d (card 13328): receipts-86 -> receipts-82 — FOUR more twin-nm
    # receipts ELIMINATED at the fresh harvest, all FOUR the alternative.c.i
    # retpoline/return-site class (the empty-body in-TU apply_retpolines/
    # apply_returns stubs elide the calls and their extern-array refs;
    # PRE-EXISTING at base 6f4820a — a FRESH-TMP base harvest reddens the
    # same legs with the same numbers, logs/waz2-base-fresh-harvest-red.txt;
    # the SYMTYPE law is INNOCENT, U-face SYMBOL-IDENTICAL base-vs-tip; the
    # gcc REC twin drops the refs TOO -> move is TWIN-EQUAL). 76 -> 72,
    # K7 410 -> 409, TWIN_RECEIPTS 81 -> 78: rollup owes ZERO (493-409-
    # 78-5-1-0), header math rides waz2's TOTAL_F4 block.
    # m6j (card 13633): 31 -> 21 — the TEN PCI __compiletime_assert rows
    # RETIRED BY NAME at the bit-builtin const fold, ALL TEN TWIN-EQUAL GONE
    # (receipts-31-m6j law row in waz2's header; waz3 imports RECEIPTS).
    assert hist == {"RECEIPTABLE-DEAD(twin-nm)": 21,  # W21h: 34 -> 31 — three mm_vmscan assert-dead rows RETIRED
                    "RECEIPTABLE-DEAD(TU-outside-vmlinux-link)": 5,
                    "LEDGER-ARTIFACT(link-provided)": 5}, hist
    assert TOTAL_F4 - K7_COUNT - TWIN_RECEIPTS - PROVIDED_ITEMS \
        - len(W13_DEAD_TWIN) - len(W15C_DEAD_TWIN) == LIVE_F4 == 0, \
        "the rollup owes ZERO live residue — W19 (card 13216) ELIMINATED " \
        "ALL FIVE W8_LIVE_TWIN items (card 12976; twin-law per item, nm-\n" \
        "        verified gone at tip; SUPERSEDED rollup owed the 5 named " \
        "live items minus nothing else — W13 (card 13088) adds the FOURTH bucket: " \
        "the ONE measured twin-DEAD item (W13_DEAD_TWIN, receipt owned by the " \
        "wave gate card), never a silent other; W15c (card 13137) adds the " \
        "FIFTH bucket: the THREE measured twin-DEAD items the block_bio gain " \
        "exposes (W15C_DEAD_TWIN, receipts owned by the wave gate card)"
    assert len({(r[0], r[1]) for r in RECEIPTS}) == 31   # m6j (card 13633): 41 -> 31 — TEN PCI __compiletime_assert rows RETIRED BY NAME (TWIN-EQUAL, waz2 header). W21h: 44 -> 41, three mm_vmscan __compiletime_assert_33x rows RETIRED (see waz2 header). W20d fresh face (42 rows ELIMINATED at the FRESH harvest: 39 pre-existing @6f4820a — the engine-stamp cache law never wiped a MISSING stamp (tmpfs reboot -> stale W19-era harvest rode the legs; base FRESH harvest reddens the SAME numbers, logs/waz2-base-fresh-harvest-red.txt) + the retpoline quartet + the 3 items THIS wave closes by name (convert_to_fxsr, convert_from_fxsr, cpu_llc_shared_map); SYMTYPE population-delta = 0, base-only-minus-tip = EXACTLY those 3, tip-only = [])
    # universe-scope face present PER ITEM (COMMIT-2 dispositions read it):
    assert all(r[0] in S2REL and r[5]["r0"] for r in RECEIPTS)
    assert sum(1 for r in RECEIPTS if "DEAD-VIA-HOLDER" in r[4]) == 11  # W20d fresh face (35 W19-era)
    assert len({r[1] for r in RECEIPTS}) == 27   # m6j (card 13633): 37 -> 27 — the TEN PCI assert names RETIRED (none shared with a kept row). W21h: 39 -> 37 (assert_331/332 retire; 333 stays LIVE via mm_shmem). W20d fresh face (75 W19-era)
    # no twin-dead receipt may name a System.map symbol (raw face): the five
    # provided items are the ONLY map-present rows among the 144.
    assert sum(1 for r in RECEIPTS if r[5]["sysmap_types"]) == 5


# ---- kernel tier: the SAME plants on REAL specimens, faces verified first --

def test_wbz3_kernel_plant_twin_dead_inflation_real_RED():
    """REAL specimen (leak-form-RETARGETED): (mm_truncate.c.i,
    block_invalidatepage) — the twin's own nm is verified to REFERENCE the
    name AT RUNTIME before the claim is made (the sims' first FAB-1 leaked by
    skipping exactly this face). A RECEIPTABLE-DEAD(twin-nm) claim must go
    RED; if the specimen loses its live face the row says RETARGET."""
    pytest.skip("kernel-tier leg") if not _HAVE else None
    st, item = "mm_truncate.c.i", "block_invalidatepage"
    tper, tworld = _twin_symbols()
    twin = tper[os.path.join(TMP, "obj-gcc", st[:-2] + ".o")]
    assert item in twin, \
        "plant specimen lost its LIVE twin face — retarget before claiming"
    v = instr_class(verdict_law(True, False, item not in twin,
                                item not in tworld))
    assert v == "ENGINE-REQUIRED(nothing provides)", \
        "FABRICATION LEAKED: %s claimed twin-dead but the twin is live" % item


def test_wbz3_kernel_plant_filter_blindness_real():
    """REAL specimen: (mm_page_alloc.c.i, __init_end) — System.map
    type `?` ONLY (re-read from the lab map at runtime; the wave REFUSES if
    the face moved). RAW provided face -> LEDGER-ARTIFACT; the TDRBVW-blind
    face -> ENGINE-REQUIRED — the FALSE BLAME the old ledger filter produced
    for an lds-provided symbol (the link never lacked it: P3 rc=0)."""
    pytest.skip("kernel-tier leg") if not _HAVE else None
    st, item = "mm_page_alloc.c.i", "__init_end"
    sysmap, refobjs, vml, _ = _lab_universe_raw()
    types = sysmap.get(item, [])
    assert types and all(t in "?A" for t in types), \
        "specimen face moved (types=%s) — retarget" % types
    assert item not in refobjs and item in vml   # lds face, linked image
    tper, tworld = _twin_symbols()
    twin = tper[os.path.join(TMP, "obj-gcc", st[:-2] + ".o")]
    assert not (item not in twin and item not in tworld), \
        "specimen twin face moved (now twin-dead) — retarget"
    fixed = instr_class(verdict_law(True, True, item not in twin,
                                    item not in tworld))
    blind = instr_class(verdict_law(True, False, item not in twin,
                                    item not in tworld))
    assert fixed == "LEDGER-ARTIFACT(link-provided)"
    assert blind == "ENGINE-REQUIRED(nothing provides)"   # the false blame
    assert fixed != blind
