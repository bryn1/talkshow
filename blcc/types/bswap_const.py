from __future__ import annotations

def bswap_const(name: str, v: int) -> int:
    """M4 W-Z COMMIT-CL (MC 12774): THE byte-swap-of-a-constant law, at the
    builtin's OWN result width (u16/u32/u64 masks) — one home, TWO doors.
    W-W shipped the 32/64 arm at the codegen folder (the crc32 table);
    W-Z's kill-sim measured the rest of the law's reach: the case-label
    door (`case htons(ETH_P_IP):`, the netdevice.h:4798 walk wall) needs
    the SAME arm at the parse-side folder, and the kernel_extable re-wall
    (`static const __be16 m = bswap16(0xfff0)`, etherdevice.h:80 §4) proved
    the 16-bit member was missing at THIS door. AM31's one-home warning in
    live action: the law is one law; arming one door left the other wall
    standing (sims 12768 §1c). Non-constant operands never reach here —
    each door's own LOUD twin stands (cl14: gcc refuses there too)."""
    if name.endswith("16"):
        v &= 0xFFFF
        return int.from_bytes(v.to_bytes(2, "big"), "little")
    if name.endswith("32"):
        v &= 0xFFFFFFFF
        return int.from_bytes(v.to_bytes(4, "big"), "little")
    v &= (1 << 64) - 1
    return int.from_bytes(v.to_bytes(8, "big"), "little")
