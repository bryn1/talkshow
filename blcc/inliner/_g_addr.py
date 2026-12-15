from __future__ import annotations

from blcc import ast
from blcc.inliner._g_descend import _g_descend

def _g_addr(body, shadow=()):
    """Names used as VALUES anywhere in the tree (address-decay face of
    the closure seed: every Ident mention minus direct-callee names) —
    the exhaustive counterpart of `_inl_addr_names` for the SAME blind
    spot. SHADOW subtraction (MC 12912, measured on the 12-survivor
    amd_bus family): a name declared by this body itself — a PARAMETER
    or a block VarDecl — is a LOCAL mention where it appears; counting
    it as an address-taken reference to the SAME-named global static
    inline kept dead copies live (the `unsigned int page_shift)` param
    shadowing the gnu-inline helper). Subtracting own declarations is
    the shadow-correct, link-safe direction: over-subtraction could
    only strand a copy whose ONLY address use is inside a body that
    shadows it at the mention — no such shape exists in the 706
    streams (the survivors' only mentions were the shadowed params)."""
    names, callees, local = set(), set(), set(shadow)
    for n in _g_descend(body):
        if isinstance(n, ast.Ident):
            names.add(n.name)
        elif isinstance(n, ast.Call) and isinstance(n.callee, ast.Ident):
            callees.add(n.callee.name)
        elif isinstance(n, (ast.VarDecl, ast.Param)):
            if getattr(n, "name", None):
                local.add(n.name)
    return names - callees - local
