"""Token-stream macro expansion for the M1 preprocessor (plan R7–R9, R14,
R15, R18, R19).

Concern: given pre-tokenized tokens + the macro table,
produce the fully expanded token list — `##` paste (result rescanned), `#`
stringify (prescan-exempt operand, whitespace runs collapse), GNU variadic
`...` spellings with `, ## __VA_ARGS__` comma-swallow, blue-paint self-
reference hiding, and the __LINE__/__FILE__/__COUNTER__/_Pragma/__has_attribute
builtin hooks fired at the USE SITE inside the rescan. No directives, no
files, no expression grammar. stdlib-only.

Oracle posture (gcc 11.4, probed this card): arguments of a plain parameter
are prescanned with a FRESH hidden set (F(F(1)) → 1+1+1); the replacement
list is spliced into the stream and rescanned IN PLACE, blue paint carried
PER TOKEN (mutual cycles stop silently, the identifier survives, exit 0 —
test_paste/ga rows pin it; a name PRODUCED by an expansion is a fresh token
with the producing chain's extras, never painted by them — F-3/MC 12436);
a paste operand is used RAW (no prescan). A runaway (non-cyclic, doubling)
expansion still raises the §8 pp diagnostic.
"""

from blcc.pp_tok import Item, is_ws, plain
from blcc.pp_expand.tokenize import _CHUNK_RE, tokenize
from blcc.pp_expand.is_id import _ID_RE, is_id
from blcc.pp_expand.macro import Macro
from blcc.pp_expand.canon_attr import canon_attr
from blcc.pp_expand._wrap import _EMPTY, _wrap
from blcc.pp_expand.escape_string import escape_string
from blcc.pp_expand.decode_string import decode_string
from blcc.pp_expand._stringify import _stringify
from blcc.pp_expand.decode_string_raw import decode_string_raw
from blcc.pp_expand.expander import (_MAX_EXPANSIONS, _PASTE_JOIN,
                                       _PASTE_ONE, Expander)
