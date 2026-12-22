"""Type answers for codegen (ARCHITECTURE.md §4): sizes, the decay rule,
struct layout (§4 natural alignment), type-of-expression, and the §6 builtin
result kinds. This is the shared base of blcc.codegen.Codegen: every method
reads tables Codegen collects (structs/enums/globals/sigs/fn.locals/tu)."""

from blcc.types.sizes import (TYPE_SIZE, UNSIGNED_NAMES, _RANK,
                              _UNSIGNED_OF, I128_NAMES)
from blcc.types.is_i128 import is_i128
from blcc.types.is_unsigned import is_unsigned
from blcc.types.bswap_const import bswap_const
from blcc.types._roundup8 import _roundup8
from blcc.types.call_target_ret import call_target_ret
from blcc.types.walk_fields import walk_fields
from blcc.types.what import what
from blcc.types.stmtexprs_in_expr import stmtexprs_in_expr
from blcc.types.stmt_children import stmt_children
from blcc.types.compat_law import CompatLawMixin
from blcc.types._collect_idents import _collect_idents
from blcc.types._fold_unsafe import (_FOLD_UNSAFE,
                                    _FOLD_BARE_DECL, _fold_unsafe,
                                    label_ref_counts)
from blcc.types._fold_pure import _FOLD_IMPURE, _fold_pure
from blcc.types._and_zero_side import _and_zero_side
from blcc.types.type_map import TypeMap
