"""M3 GNU inline asm — grammar, constraints, clobber tables (contract v3.1).

AsmParseMixin (blcc.parser.Parser base) parses the L0 grammar:
    asm [__inline|inline] [volatile|__volatile__] [goto]
        ( template [ : outs [ : ins [ : clobbers [ : labels ]]]] ) ;
The template is ONE merged literal (M1 zero-gap lexer merge + M2 §6g
juxtaposition law — reused here with the same merge). Constraints and
clobber names are kept RAW (parsed at codegen once the target exists).

Tables owned here, consumed by blcc/asmgen.py:
  POOL / CALLEE_SAVED / FIXED  — §3.2/L2 color universe
  norm_clobber()               — §3.2-N: legacy + modern spellings in,
                                 UNKNOWN = §8 `asm:` loud NAMING it
  implicit_regs()              — §3.2 implicit-use table (F-5, 21 rows)
  parse_constraint()           — S1-S9 SUPPORT set; L1/L3 letters LOUD
  reg_name()                   — §3.5 size-modifier register names
"""

from blcc.asmstmt.constraint_tables import (POOL, CALLEE_SAVED,
                                            STABLE_BIND, FIXED,
                                            _IMMO, _IMPLICIT,
                                            _REG_ALIAS, CC_OUTPUTS,
                                            _HIGH8, _NAMES, _WIDX)
from blcc.asmstmt.norm_clobber import norm_clobber
from blcc.asmstmt.implicit_regs import _WORD_RE, implicit_regs
from blcc.asmstmt.cinfo import CInfo
from blcc.asmstmt._loud import _loud
from blcc.asmstmt.parse_constraint import _CC_RE, parse_constraint
from blcc.asmstmt.reg_name import reg_name
from blcc.asmstmt.asm_parse_mixin import AsmParseMixin
