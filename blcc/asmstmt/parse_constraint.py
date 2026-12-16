from __future__ import annotations

import re

from blcc.asmstmt._loud import _loud
from blcc.asmstmt.cinfo import CInfo
from blcc.asmstmt.constraint_tables import CC_OUTPUTS, FIXED

_CC_RE = re.compile(r"=@cc([A-Za-z]+)$")


def parse_constraint(cstr: str, at) -> CInfo:
    """Parse ONE constraint string. Every unsupported letter/modifier/spelling
    LOUDs naming it (L1/L3/N1 — never silent, never a downgraded class)."""
    ci = CInfo()
    ci.raw = cstr
    m = re.fullmatch(r"\[([A-Za-z_][A-Za-z0-9_]*)\]", cstr.strip())
    if m:
        ci.cls = "match"
        ci.sym = m.group(1)                      # symbolic matching (S9)
        return ci
    if cstr.startswith("=@cc"):
        mn = cstr[4:]
        if not _CC_RE.fullmatch(cstr) or mn not in CC_OUTPUTS:
            _loud(at, "unknown 'asm' flag output '{}' — the gcc-11.4 "
                      "accepted '=@cc…' table is measured (MC 12499): "
                      "'{}' is not in it (pe/po REJECTED by the oracle "
                      "too)".format(cstr, mn or "<empty>"), "@cc")
        ci.cls = "cc"
        ci.cc = mn
        return ci
    if "@" in cstr:
        _loud(at, "invalid punctuation '@' in constraint '{}' (gcc-11.4 "
                  "law, measured: '+'/match onto '=@cc…' is likewise "
                  "rc1)".format(cstr), "@")
    letters = ""
    for ch in cstr:
        if ch in "=+&":
            ci.mods += ch
            continue
        if ch == "!":
            _loud(at, "constraint modifier '!' is not in the §3 SUPPORT set "
                      "(L3/L8 posture — 0 sites)", "!")
        if ch.isdigit():
            ci.cls = "match"
            ci.match = int(ch)                   # numeric matching (S9)
            continue
        letters += ch
    if ci.cls == "match":
        return ci
    lset = set(letters)
    if not lset:
        _loud(at, "constraint '{}' names no operand class (§3 L0)".format(
            cstr), cstr)
    if lset in ({"N", "d"}, {"n", "d"}):
        # io.h BUILDIO (1098 LIVE io.c.i sites): "Nd"/"dN" port = dx-fixed
        # preferred — the gcc-11.4 -Os oracle picks %dx for `outb %0,%w1`
        # (measured this session); the $imm alternative is the contract's
        # L4 class, reserved for a future rdx-busy site (0 today).
        ci.cls = "fixed"
        ci.fixed = "rdx"
        ci.alt = "i"
        return ci
    fixed = lset & set(FIXED)
    if fixed:
        if len(fixed) > 1 or lset - fixed:
            _loud(at, "constraint '{}' mixes a fixed-register letter with "
                      "another class (§3 L2)".format(cstr), cstr)
        ci.cls = "fixed"
        ci.fixed = FIXED[next(iter(fixed))]
        return ci
    if lset <= {"m"}:
        ci.cls = "m"
    elif lset == {"p"}:
        ci.cls = "p"                             # address-only, m-lowering
    elif lset == {"g"}:
        ci.cls = "g"                             # m, then r, then i (S4)
    elif lset <= {"r", "e"}:
        ci.cls = "r"                             # e ⊆ "er" ≡ r (S2)
    elif lset == {"q"}:
        ci.cls = "q"                             # REX-reachable regs (S2)
    elif lset == {"i"}:
        ci.cls = "i"
    elif lset == {"I"}:
        ci.cls = "I"
    elif lset == {"N"}:
        ci.cls = "N"
    elif lset == {"n"}:
        ci.cls = "n"
    elif lset in ({"r", "m"}, {"q", "m"}):
        ci.cls = "m"                             # rm/qm: memory-preferred
        ci.alt = "r" if "r" in lset else "q"
    elif lset == {"i", "q"}:
        ci.cls = "i"
        ci.alt = "q"                             # iq: imm-or-REX-reg (S2)
    elif lset == {"I", "r"}:
        ci.cls = "I"
        ci.alt = "r"                             # Ir: imm-or-reg (bitops)
    elif lset == {"i", "r"}:
        # M4 W-K (MC 12663): the kill-sim-proven letter class — the bitops
        # LOCK bts/btr/btc arms spell "ir", boot.h:141 spells "ri" (SET-
        # EQUAL, this model is set-based). EXACT mirror of the {"i","q"}
        # arm above: foldable -> imm32 through the shipped closure; not
        # foldable -> alt re-parse -> POOL reg (measured gcc 11.4 gnu89
        # -Os: $imm wins const, %rdi-class reg takes runtime, lt_* probes).
        ci.cls = "i"
        ci.alt = "r"                             # ir/ri: imm-or-any-reg
    else:
        _loud(at, "constraint letter(s) '{}' are not in the M3 SUPPORT set "
                  "(§2 S1-S9 / L1: k,x,t,u,z,s,v,o,Z08,A,f,Q,M,J,w are "
                  "guard-inactive or absent)".format("".join(sorted(lset))),
              "".join(sorted(lset)))
    return ci
