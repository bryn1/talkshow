"""blcc/pp_tok/ package — the preprocessor stream primitives (MC 12775
clean-code split of pp_expand.py; MOVED VERBATIM — zero behavior change):
the stream-item alias (token text + per-token hidden extras, F-3/MC 12436),
the whitespace test, and the item->text reader. A LEAF package: no blcc
imports — blcc/pp_args.py and blcc/pp_expand.py both build on it.
"""

from blcc.pp_tok.item import Item
from blcc.pp_tok.is_ws import is_ws
from blcc.pp_tok.plain import plain
