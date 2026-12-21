"""blcc/parse_fold.py — THE parse-side constant-fold kernel, one home
(MC 12775 clean-code split of parser.py; methods MOVED VERBATIM — zero
behavior change). ParseFoldMixin rides blcc.parser.Parser. fold_truthy is
the arithmetic/sizeof/comparison kernel the kernel's __inttype/__typefits
controls need; None = NOT foldable here and the caller LOUDs (never
silently chooses). The bswap arm rides the ONE types.bswap_const home
(MC 12774 AM31 law).

M6l {DOOR-11} (card 13690 / MC 12404.29) SHIPS THE WIDTH/WRAP LAW HERE —
the surface the M4WHGB2 door held in refuse posture. THE LEAD GRANT
2026-12-21 (card 13690) opened the sealed door for the ONE-SHOT numeric
wrap law, all three clauses together (one law, no partials — the m6i
LEVER-1 measured retraction proved a half-arm churns the nine files'
census sentence without unlocking one):
  C1 a shift happens in its PROMOTED LEFT type and `>>` on an UNSIGNED
     operand is a LOGICAL shift (arithmetic only for signed) — including
     the 64-bit unsigned carry `~0UL >> n` of the GENMASK door chain
     (NAMED delta vs the codegen door's `car[0] < 64` legacy exclusion,
     WHG-B-pinned there; here the named carrier answers at EVERY width,
     the signed 64-bit answers the legacy law already produced);
  C2 a cast/truncation to width N wraps modulo 2^N (unsigned space —
     the W21h `_convert`-mirror law, same `_wrapw` home);
  C3 comparisons evaluate in the COMMON type with UNSIGNED truth (no
     sign-extension through the wrap).
Every arm rides the SHIPPED law homes — blcc.types TYPE_SIZE/_RANK/
UNSIGNED_NAMES imported never copied, TypeMap._wrapw staticmethod, the
M6j `_BIT_BUILTINS` table, the parser light mirror's `_promote_light`/
`_arith_ty_light` UAC (extracted `_uac_name_light`, one text). A type the
fold cannot name answers UNWRAPPED like before (the legacy 64-bit law,
no second guess — the WHG-B doctrine, verbatim). The sealed-door witness
test_parse_time_fold_door_is_a_different_door is RETARGETED BY NAME to
acceptance form in tests/test_core_m4whgb2.py (SUPERSEDED header).
"""
from __future__ import annotations

from typing import Optional

from blcc import ast


class ParseFoldMixin:
    def _fold_const(self, n, at) -> int:
        # the fold-side constant law IS fold_truthy; None = the caller's
        # LOUD (a non-constant size can never have been compatible).
        v = self.fold_truthy(n)
        if v is None:
            self._sema(at, "array size in a type-identity comparison is "
                       "not an integer constant (§4)")
        return v

    # ---- M6l {DOOR-11} the width/signedness law, riding SHIPPED homes --

    _FOLD_NO_NAME = frozenset(("void", "float", "double"))

    def _fold_w_light(self, ty):
        """THE (width, signedness) a named integer scalar answers with —
        the SAME answer TypeMap._fold_w / `_switch_label_width` compute
        (tables imported, never copied). None = a type the fold cannot
        name (fp/void/struct/pointer/unresolvable): the legacy 64-bit law
        rides, never a guessed width."""
        from blcc.types import TYPE_SIZE, is_i128, is_unsigned
        if not isinstance(ty, ast.BuiltinType) or ty.name not in TYPE_SIZE \
                or ty.name in self._FOLD_NO_NAME:
            return None
        if is_i128(ty):
            return 128, not is_unsigned(ty)
        return 8 * TYPE_SIZE[ty.name], not is_unsigned(ty)

    def _fold_ty_light(self, n):
        """(width, signedness) of the node's OWN result type, through the
        parser's light mirror — the fold-side twin of TypeMap._fold_ty."""
        ty = self.expr_type(n)
        if ty is None:
            return None
        return self._fold_w_light(self._unqual(ty))

    def _fold_promo_light(self, n):
        """(width, signedness) a UNARY/shift-left operand answers with:
        the PROMOTED operand type (§2.2 — `_fold_promo_w`'s twin on this
        side's `_promote_light`)."""
        ty = self.expr_type(n)
        if ty is None:
            return None
        return self._fold_w_light(self._promote_light(self._unqual(ty)))

    @staticmethod
    def _wrap_light(v, ws):
        from blcc.types import TypeMap
        return TypeMap._wrapw(v, *ws)

    def _fold_cmp_light(self, node):
        """M6l C3: the (width, signedness) a COMPARISON evaluates in — the
        §2.2 common type of the two OPERANDS (`_common_ty`'s question;
        the result type is int, the carrier is not). Same UAC text as the
        shipped light mirror (_uac_name_light, one home). None = legacy."""
        lt = self.expr_type(node.left)
        rt = self.expr_type(node.right)
        if lt is None or rt is None:
            return None
        lt, rt = self._promote_light(self._unqual(lt)), \
            self._promote_light(self._unqual(rt))
        if not isinstance(lt, ast.BuiltinType) or \
                not isinstance(rt, ast.BuiltinType):
            return None
        name = self._uac_name_light(lt.name, rt.name)
        if name is None:
            return None
        return self._fold_w_light(ast.BuiltinType(node.file, node.line,
                                                  node.col, name))

    def fold_truthy(self, node: ast.Node) -> Optional[int]:
        """The arithmetic/sizeof/comparison kernel needed by the kernel's
        `__inttype`/`__typefits` controls (`sizeof(x) <= sizeof(type)` and
        nested arithmetic on literals/enums). Returns None when the control
        is NOT foldable here — the caller LOUDs, never silently chooses.
        M6l {DOOR-11}: the answers carry the SHIPPED width/signedness law
        (module docstring; the WHG-B law on the codegen side)."""
        r = self._fold_num(node)
        return None if r is None else r[0]

    def _fold_num(self, node):
        """(value, ws) — value under the SHIPPED wrap law, ws the named
        (width, signedness) it answers with (None = the legacy 64-bit
        shape rode). The ONE fold; fold_truthy unwraps the value."""
        if isinstance(node, ast.IntLit):
            return node.value, self._fold_ty_light(node)
        if isinstance(node, ast.CharLit):
            return (node.value - 256 if node.value > 127 else node.value), \
                (32, True)
        if isinstance(node, ast.Ident):
            sym = self.lookup(node.name)
            if sym is not None and sym[0] == "enum":
                # enum constants answer `int` (gnu89 measured, the WHG-B
                # ledger's law): the CARRIER lets the wrap law see them.
                return sym[1], (32, True)
            return None
        if isinstance(node, ast.Unary) and node.op in ("-", "+", "!", "~"):
            v = self._fold_num(node.operand)
            if v is None:
                return None
            a, ws = v
            if node.op == "!":
                return (0 if a else 1), (32, True)
            car = self._fold_promo_light(node.operand)
            if car is None:
                if node.op == "-":
                    return -a, ws
                if node.op == "~":
                    v64 = ~a & 0xFFFFFFFFFFFFFFFF
                    return ((v64 + 2 ** 63) % 2 ** 64) - 2 ** 63, ws
                return a, ws
            if node.op == "-":
                return self._wrap_light(-a, car), car
            if node.op == "~":
                return self._wrap_light(~a, car), car
            return self._wrap_light(a, car), car
        if isinstance(node, ast.Cast):
            # M6l C2 — the W21h `_convert`-mirror law, codegen's Cast arm
            # shape: a named scalar target wraps modulo its width (unsigned
            # TARGETS answer the raw masked pattern, signed targets
            # sign-extend); an unnamed target answers UNWRAPPED like before.
            a, ws = self._fold_num(node.operand) or (None, None)
            if a is None:
                return None
            car = self._fold_ty_light(node)
            if car is None:
                return a, ws
            return self._wrap_light(a, car), car
        if isinstance(node, ast.Cond):
            # §1c (MC 12486): constant `?:` folds — TEST first, then ONLY
            # the chosen arm (C11 6.6: the dead arm need not be constant).
            v = self._fold_num(node.test)
            if v is None:
                return None
            if node.gnu:
                return v if v[0] != 0 else self._fold_num(node.arm2)
            r = self._fold_num(node.arm1 if v[0] != 0 else node.arm2)
            if r is None:
                return None
            # W20b SOUNDNESS twin: the VALUE of `?:` is the taken arm
            # CONVERTED TO THE COMMON TYPE OF BOTH ARMS (codegen's synth
            # node convention — nothing evaluates the `+`).
            carrier = self._fold_ty_light(ast.Binary(node.file, node.line,
                                                     node.col, "+",
                                                     node.arm1, node.arm2))
            if carrier is None:
                return r
            return self._wrap_light(r[0], carrier), carrier
        if isinstance(node, ast.Sizeof):
            if node.typ is not None:
                return self._csize(node.typ), None
            if isinstance(node.arg, ast.StrLit):
                # M4 W-J (MC 12655): sizeof("abcd") == 5 — the corpus's
                # 22-stream SA string-size law (`sizeof("softdep_update")
                # - 1 <= (64 - sizeof(unsigned long))`). StrLit.value is
                # DECODED (§4: bytes are rodata's concern); sizeof sees
                # the char[N] type WITHOUT decay — N = bytes + NUL.
                return len(node.arg.value.encode("utf-8")) + 1, None
            ty = self.expr_type(node.arg)
            sz = self._csize(ty) if ty is not None else None
            return (sz, None) if sz is not None else None
        if isinstance(node, ast.Alignof):
            # M4 W2.5 (MC 12557): the alignof mirror of the SAME layout
            # law — `_calign` is the shipped §2.13/offsetof mirror.
            if node.typ is not None:
                return self._calign(node.typ), None
            ty = self.expr_type(node.arg)
            al = self._calign(ty) if ty is not None else None
            return (al, None) if al is not None else None
        if (isinstance(node, ast.Call)
                and isinstance(node.callee, ast.Ident)
                and node.callee.name == "__builtin_types_compatible_p"):
            # M4 W-L (MC 12665): BUILD_BUG_ON_ZERO feeds the bitfield
            # width from the §2.12 identity law — the SAME
            # `_types_compatible` text codegen folds (CompatLawMixin),
            # now answering at PARSE. A TYPE that cannot materialize
            # folds NOT-compatible (0): the safe direction, pinned by
            # the truth-table leg.
            if len(node.args) != 2:
                return None
            return (1 if self._types_compatible(node.args[0],
                                                node.args[1]) else 0), \
                (32, True)
        if (isinstance(node, ast.Call)
                and isinstance(node.callee, ast.Ident)
                and node.callee.name in ("__builtin_bswap16",
                                         "__builtin_bswap32",
                                         "__builtin_bswap64")
                and len(node.args) == 1):
            # M4 W-Z COMMIT-CL (MC 12774): the byte-swap of a constant IS
            # a constant expression — the post-pp kernel feeds case labels
            # the htons-of-constant expansion `case (( __be16)(__u16)
            # __builtin_bswap16((__u16)((0x0800))):` (the WALK wall
            # netdevice.h:4798, the 11-stream corpus crowd, all one
            # byte-identical construct). The swap rides types.bswap_const
            # — the SAME home the codegen door uses (one law, two doors;
            # AM31). None (LOUD) for a non-constant operand — cl14
            # measured gcc refusing at exactly that shape too.
            from blcc.types import bswap_const
            r = self._fold_num(node.args[0])
            if r is None:
                return None
            return bswap_const(node.callee.name, r[0]), None
        if (isinstance(node, ast.Call)
                and isinstance(node.callee, ast.Ident)
                and node.callee.name in _BIT_BUILTINS_PARSE
                and len(node.args) == 1):
            # M6l {DOOR-11} — the PARSE door of the M6j bit-builtin law
            # (card 13633 home text: same table, same patterns). The door
            # chain feeds its width `__bf_shf` = __builtin_ctzll of a
            # constant mask (5.10 bitfield.h); m6i measured that a ctz
            # arm WITHOUT the wrap law unlocks NOTHING (the members then
            # fail one fold deeper on the unsigned truth of the
            # __BF_FIELD_CHECK_REG compare) — so it ships WITH the law,
            # never alone. A zero pattern folds NOT-foldable here (None):
            # on this side None is the honest "not constant-foldable"
            # answer and the CALLER's LOUD speaks (the parse kernel never
            # raises through a fold). The answer is `int`.
            from blcc.types.type_map import _BIT_BUILTINS
            width, kind = _BIT_BUILTINS[node.callee.name]
            r = self._fold_num(node.args[0])
            if r is None:
                return None
            v = r[0] & ((1 << width) - 1)
            if kind == "ffs":
                return (0 if v == 0 else (v & -v).bit_length()), (32, True)
            if v == 0:
                return None
            if kind == "lz":
                return width - v.bit_length(), (32, True)
            return (v & -v).bit_length() - 1, (32, True)
        if isinstance(node, ast.Binary):
            op = node.op
            if op in ("&&", "||"):                      # short-circuit
                a = self._fold_num(node.left)
                if a is None:
                    return None
                if op == "&&" and a[0] == 0:
                    return 0, (32, True)
                if op == "||" and a[0] != 0:
                    return 1, (32, True)
                return self._fold_num(node.right)
            la = self._fold_num(node.left)
            rb = self._fold_num(node.right)
            if la is None or rb is None:
                return None
            a, b = la[0], rb[0]
            if op in ("<", "<=", ">", ">=", "==", "!="):
                # M6l C3 — unsigned truth in the COMMON type: both sides
                # are brought to the carrier and the comparison happens
                # in its space (an unsigned carrier MASKS the wrapped
                # negatives; no sign-extension through the wrap). Legacy
                # when the carrier cannot be named.
                car = self._fold_cmp_light(node)
                if car is not None:
                    a, b = self._wrap_light(a, car), self._wrap_light(b,
                                                                      car)
                    if not car[1]:
                        m = (1 << car[0]) - 1
                        a, b = a & m, b & m
                return (1 if {
                    "<": a < b, "<=": a <= b, ">": a > b, ">=": a >= b,
                    "==": a == b, "!=": a != b}[op] else 0), (32, True)
            if op in ("<<", ">>"):
                if b < 0 or b > 63 or a is None:
                    return None
                # M6l C1 — the shift happens in the PROMOTED LEFT type
                # (codegen's WHG-B law, same shape) and `>>` on an
                # unsigned carrier is a LOGICAL shift; signed keeps the
                # arithmetic `>>`. NAMED delta: the law rides EVERY named
                # width including the 64-bit unsigned carry the GENMASK
                # door chain feeds `(~0UL >> (64 - 1 - hi))` — the
                # signed 64-bit answers the legacy expression already
                # produced, byte for byte.
                car = self._fold_promo_light(node.left)
                if car is not None:
                    w, sgn = car
                    m = (1 << w) - 1
                    if op == "<<":
                        v = ((a & m) << b) & m
                    elif not sgn:
                        v = (a & m) >> b
                    else:
                        v = self._wrap_light(a, (w, True)) >> b
                    return self._wrap_light(v, car), car
                v = (a << b) & 0xFFFFFFFFFFFFFFFF if op == "<<" \
                    else a >> b
                return ((v + 2 ** 63) % 2 ** 64) - 2 ** 63, None
            if op in ("|", "&", "^"):
                v = (a | b) if op == "|" else \
                    ((a & b) if op == "&" else (a ^ b))
                car = self._fold_ty_light(node)
                if car is not None:
                    a, b = self._wrap_light(a, car), self._wrap_light(b,
                                                                      car)
                    v = ((a | b) if op == "|" else
                         ((a & b) if op == "&" else (a ^ b)))
                    return self._wrap_light(v, car), car
                return ((v + 2 ** 63) % 2 ** 64) - 2 ** 63, None
            if op in ("+", "-", "*", "/", "%"):
                # WHG-B COMMIT-2 law shape: convert BOTH operands to the
                # common type, operate, RE-WRAP (codegen's arithmetic
                # arm, same shape — unsigned `/` `%` divide in the
                # unsigned carrier, signed truncates toward zero).
                car = self._fold_ty_light(node)
                if car is not None:
                    a, b = self._wrap_light(a, car), self._wrap_light(b,
                                                                      car)
                res = None
                if op == "+":
                    res = a + b
                elif op == "-":
                    res = a - b
                elif op == "*":
                    res = a * b
                elif b != 0:
                    if car is not None and not car[1]:
                        res = (a // b) if op == "/" else (a % b)
                    else:
                        q = abs(a) // abs(b)
                        if (a < 0) != (b < 0):
                            q = -q
                        res = q if op == "/" else a - b * q
                if res is None:
                    return None
                return (self._wrap_light(res, car), car) if car \
                    is not None else (res, None)
            return None
        return None


# The M6j bit-builtin table's KEYSET, imported once for the fast isinstance
# gate (the LAW itself rides blcc.types.type_map._BIT_BUILTINS, the one
# home — this frozenset never restates a width or a pattern).
_BIT_BUILTINS_PARSE = frozenset((
    "__builtin_clz", "__builtin_clzll", "__builtin_ctz",
    "__builtin_ctzll", "__builtin_ffs",
))
