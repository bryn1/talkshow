from __future__ import annotations

def walk_fields(members, structs):
    """Flat (name, type) view of a member list with anonymous nested
    struct/union members PROMOTED (gcc 11.4 -std=gnu89 measured, MC 12460
    stage T+7: an untagged inline definition with no declarator is an
    anonymous member whose names join the enclosing namespace; a TAGGED
    specifier without declarator is never a Member record at all)."""
    for m in members:
        if m.name is not None:
            yield m.name, m.type
        elif getattr(m, "width", None) is None:
            # §1 row 12 (M45): an ANONYMOUS bitfield has no declarator
            # too, but contributes NO name — only bits (measured).
            nested = structs.get(m.type.tag)
            if nested:
                for pair in walk_fields(nested, structs):
                    yield pair
