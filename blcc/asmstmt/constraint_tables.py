from __future__ import annotations

from typing import List

# §3.2 pool: allocatable set (rsp/rbp NEVER enter — N2). Greedy order; A16
# re-runs the allocator under PERMUTED orders — pool order must not change
# correctness (an operand never occupies a clobber-named reg).
POOL: List[str] = ["rax", "rcx", "rdx", "rbx", "rsi", "rdi",
                   "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15"]

# §6/§3.6-T: callee-saved regs; T brackets save/restore them around any
# asm statement that writes them.
CALLEE_SAVED = ("rbx", "r12", "r13", "r14", "r15")

# §3.10: register-asm bind classes. STABLE = persistent reg (C-read rides
# the reg); SCRATCH = everything else (shadow slot is the C value's home).
STABLE_BIND = frozenset(("rbx", "r12", "r13", "r14", "r15", "rsp", "rbp"))

# §3.5/L2: fixed constraint letters → physical register.
FIXED = {"a": "rax", "c": "rcx", "d": "rdx", "S": "rsi", "D": "rdi",
         "b": "rbx"}

# ---------------------------------------------------------------- §3.2-N --
_REG_ALIAS = {}
for _p, _names in (("rax", ("ax", "eax", "rax")),
                   ("rbx", ("bx", "ebx", "rbx")),
                   ("rcx", ("cx", "ecx", "rcx")),
                   ("rdx", ("dx", "edx", "rdx")),
                   ("rsi", ("si", "esi", "rsi")),
                   ("rdi", ("di", "edi", "rdi")),
                   ("rsp", ("sp", "esp", "rsp")),
                   ("rbp", ("bp", "ebp", "rbp"))):
    for _n in _names:
        _REG_ALIAS[_n] = _p
for _r in ("r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15"):
    for _s in (_r, _r + "d", _r + "b", "%" + _r):
        _REG_ALIAS[_s] = _r

# --------------------------------------------------------- §3.2 implicit --
# (mnemonic stem, implicit USES, implicit DEFS) — the contract's F-5 table.
# Suffix-tolerant word match ("idivq" ⊢ "idiv"). Rows are pinned so a future
# site that does NOT declare its implicit regs stays SOUND by construction:
# every use/def reg leaves the FREE pool; DEFS ∩ callee-saved join T.
_IMPLICIT = (
    ("cmpxchg16b", ("rax", "rdx"), ("rax",)),
    ("cmpxchg8b", ("rax", "edx"), ("rax",)),
    ("cmpxchg", ("rax",), ("rax",)),
    ("idiv", ("rdx", "rax"), ("rax", "rdx")),
    ("div", ("rdx", "rax"), ("rax", "rdx")),
    ("imul", ("rax",), ("rdx", "rax")),
    ("mul", ("rax",), ("rdx", "rax")),
    ("rdtscp", (), ("rax", "rdx", "rcx")),
    ("rdtsc", (), ("rax", "rdx")),
    ("rdpmc", ("rcx",), ("rax", "rdx")),
    ("rdmsr", ("rcx",), ("rax", "rdx")),
    ("wrmsr", ("rcx", "rax", "rdx"), ()),
    ("cpuid", ("rax", "rcx"), ("rax", "rbx", "rcx", "rdx")),
    ("xgetbv", ("rcx",), ("rax", "rdx")),
    ("xsetbv", ("rcx", "rax", "rdx"), ("rax",)),
    ("mulx", ("rdx",), ()),
    ("shlx", (), ()), ("shrx", (), ()), ("sarx", (), ()),
    ("lahf", ("rax",), ()), ("sahf", ("rax",), ()),
    ("monitor", ("rax", "rcx", "rdx"), ("rax", "rcx", "rdx")),
    ("mwait", ("rax", "rcx"), ("rax", "rcx", "rdx")),
    ("loopne", ("rcx",), ("rcx",)), ("loope", ("rcx",), ("rcx",)),
    ("loop", ("rcx",), ("rcx",)),
    ("syscall", ("rcx", "r11", "rax"), ("rcx", "r11", "rax")),
    ("sysret", ("rcx", "r11", "rax"), ("rcx", "r11", "rax")),
    ("repnz", ("rcx", "rsi", "rdi"), ("rcx", "rsi", "rdi")),
    ("repne", ("rcx", "rsi", "rdi"), ("rcx", "rsi", "rdi")),
    ("repz", ("rcx", "rsi", "rdi"), ("rcx", "rsi", "rdi")),
    ("repe", ("rcx", "rsi", "rdi"), ("rcx", "rsi", "rdi")),
    ("rep", ("rcx", "rsi", "rdi"), ("rcx", "rsi", "rdi")),
    # ud2 / int3: NONE — operand-less volatile traps (§1.3 measured 4 sites).
)

# ------------------------------------------------------- constraint model --
_IMMO = {"i": (-2 ** 31, 2 ** 31 - 1),          # imm32
         "I": (0, 63), "N": (0, 255), "n": (0, 255)}   # range-checked L4

# "=@cc<cond>" flag outputs — the CC_OUT family (rmwcc.h __GEN_RMWcc,
# cmpxchg.h try_cmpxchg/cmpxchg_double, bitops): 8788 sites / 7340 call-
# reachable / 312 of 369 .i streams (census MC 12499). Accepted-spelling
# table = EXACTLY these 28, gcc-11.4 gnu89 order, RE-MEASURED per-candidate
# at -O0 AND -Os (MC 12506: fix-f1 shipped 27 while its claim text said
# 28 — 'le' was missing; pe/po REJECTED by the oracle too). Lowering =
# setcc into the operand's own colour immediately after the template (mov
# never touches flags), movzbl for C widths > 1 (gcc's own emit), then the
# shipped write-back path — see asmgen stage (6cc). Set-equality to the
# oracle set is TABLE-LAW tested (test_regress_m3fix, two directions).
CC_OUTPUTS = frozenset(
    "o no b nae ae nb nc c e z ne nz be na a nbe s ns p np l nge le ge nl "
    "ng nle g".split())

# ------------------------------------------------------ §3.5 size names --
# ------------------------------------------------------ S3.5 size names --
_HIGH8 = {"rax": "%ah", "rcx": "%ch", "rdx": "%dh", "rbx": "%bh"}
_NAMES = {  # reg -> (64, 32, 16, 8) spellings; %b/%w/%q/%k ride the table
    "rax": ("%rax", "%eax", "%ax", "%al"),
    "rbx": ("%rbx", "%ebx", "%bx", "%bl"),
    "rcx": ("%rcx", "%ecx", "%cx", "%cl"),
    "rdx": ("%rdx", "%edx", "%dx", "%dl"),
    "rsi": ("%rsi", "%esi", "%si", "%sil"),     # sil/dil/bpl/spl need REX
    "rdi": ("%rdi", "%edi", "%di", "%dil"),     # (as encodes it; %k forces)
    "rbp": ("%rbp", "%ebp", "%bp", "%bpl"),
    "rsp": ("%rsp", "%esp", "%sp", "%spl"),
    "r8": ("%r8", "%r8d", "%r8w", "%r8b"),
    "r9": ("%r9", "%r9d", "%r9w", "%r9b"),
    "r10": ("%r10", "%r10d", "%r10w", "%r10b"),
    "r11": ("%r11", "%r11d", "%r11w", "%r11b"),
    "r12": ("%r12", "%r12d", "%r12w", "%r12b"),
    "r13": ("%r13", "%r13d", "%r13w", "%r13b"),
    "r14": ("%r14", "%r14d", "%r14w", "%r14b"),
    "r15": ("%r15", "%r15d", "%r15w", "%r15b"),
}
_WIDX = {8: 0, 4: 1, 2: 2, 1: 3}
