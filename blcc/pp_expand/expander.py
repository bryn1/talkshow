# LINES reason: the expansion recursion, prescan, substitution and
# paste pass tokens through ONE cursor chain — the retired
# blcc/pp_expand.py law rides this class: splitting the cursor
# further would thread it through two files. MC 12775 split the
# argument-collection/prescan law out to blcc/pp_args.py
# (PpArgsMixin) and the stream-item primitives to blcc/pp_tok.py
# (re-exported through this package's __init__) — both MOVED
# VERBATIM; dead item_ws deleted (D8, zero callers). The audit row
# F-06 ships the class UNTOUCHED at ONE home (its PpArgsMixin base
# IS behavior; the class is not the doctrine violation — the eight
# top-level funcs are); splitting a class across files is NOT a
# mechanical move (method extraction rides the mixin precedent —
# w23b type_map.py / w23c inliner_mixin.py / w23d codegen_core.py /
# w23e parser_core.py / w23f expr_emitter.py law).

from __future__ import annotations

import re
from typing import Callable, Dict, List, Optional, Set

from blcc.lexer import DiagError
from blcc.pp_args import PpArgsMixin
from blcc.pp_tok import Item, is_ws, plain
from blcc.pp_expand.canon_attr import canon_attr
from blcc.pp_expand.decode_string import decode_string
from blcc.pp_expand.escape_string import escape_string
from blcc.pp_expand.is_id import is_id
from blcc.pp_expand.macro import Macro
from blcc.pp_expand.tokenize import tokenize
from blcc.pp_expand._stringify import _stringify
from blcc.pp_expand._wrap import _wrap

_MAX_EXPANSIONS = 4000000      # runaway (doubling) guard, not a depth cap
_PASTE_ONE = re.compile(r"[A-Za-z_][A-Za-z0-9_]*|[0-9][0-9A-Za-z_.]*")
# A paste join that is ONE valid token without being an identifier/pp-number:
# the multi-char operators and the leading-dot pp-number. gcc 11.4 joins
# `&`+`&` to `&&`, `.`+`4` to `.4`, and ERRORS on every join that is not a
# single token (`+`+`-`, `%`+`-`, `.`+`.`, `e`+`+`, `x`+string) — matrix
# measured this card, MC 12454.
_PASTE_JOIN = re.compile(
    r"<<=|>>=|\.\.\.|->|\+\+|--|<<|>>|&&|\|\||==|!=|<=|>=|\+=|-=|\*=|/="
    r"|\.[0-9][0-9A-Za-z_.]*", re.S)


class Expander(PpArgsMixin):
    """Stateless per call except the shared __COUNTER__; one instance owns
    one translation unit's counter."""

    def __init__(self, macros: Dict[str, Macro], warn: Callable[[int, int, str], None],
                 counter: List[int], main_file: str, date: str, time: str,
                 emit_pragmas: bool):
        self.macros = macros
        self.warn = warn            # warn(line, col, message)
        self.counter = counter
        self.main_file = main_file
        self.date = date
        self.time = time
        self.emit_pragmas = emit_pragmas
        self._budget = [_MAX_EXPANSIONS]

    # -- public ---------------------------------------------------------------

    def expand(self, toks: List[str], path: str, line: int,
               more: Optional[Callable[[List], bool]] = None,
               protect: bool = False,
               peek: Optional[Callable[[], Optional[str]]] = None
               ) -> List[str]:
        self._budget[0] = _MAX_EXPANSIONS
        return [plain(it) for it in
                self._expand_items(toks, set(), path, line, more, protect,
                                   peek)]

    # -- core recursion --------------------------------------------------------

    def _expand_items(self, toks: List[Item], hidden: Set[str], path: str,
                      line: int, more, protect: bool = False,
                      peek=None) -> List[Item]:
        """Scan `toks` to exhaustion. A stream item is a plain token (blue
        against the region `hidden` set) or a (token, extras) tuple —
        extras are the macro names THIS token may never answer to. An
        expansion SPLICES its replacement list into the stream and keeps
        scanning from the replacement head (C's re-scan model): a macro
        name PRODUCED by an expansion — the object-like alias
        `#define cpu_to_le16 __cpu_to_le16` whose call must then expand,
        or a paste-built invocation head CAT(ID, 4) -> ID4(...) — sees the
        following '(' on the next step (verdict-c2 F-3, MC 12436: the old
        emit-then-advance boundary emitted those calls UN-expanded,
        silently). Blue paint hides only the macros named in a token's
        extras, never a name merely produced by their bodies, so the
        oracle's termination posture (identifier survives, rc 0) holds. The
        result keeps its ITEMS: the argument-prescan boundary must carry the
        produced tokens' extras into the substituted argument, or a
        self-referential macro (`#define inline inline __gnu_inline
        __inline_maybe_unused notrace`, compiler_types.h:144) re-expands the
        keyword it produced at EVERY substitution site and SILENTLY doubles
        its tail — the mm/interval_tree.c 72-token divergence (MC 12438).
        The public expand() is the flattening boundary."""
        out: List[Item] = []
        i, n = 0, len(toks)
        while i < n:
            item = toks[i]
            if isinstance(item, str):
                t, hid = item, hidden
            else:
                t, hid = item[0], hidden | item[1]
            if protect and t == "defined" and not self.macros.get("defined"):
                out.append(item)
                i += 1
                j = i
                while j < n and is_ws(plain(toks[j])):
                    out.append(toks[j])
                    j += 1
                if j < n and plain(toks[j]) == "(":
                    depth = 0
                    while j < n:
                        out.append(toks[j])
                        pt = plain(toks[j])
                        depth += pt in "([{"
                        depth -= pt in ")]}"
                        j += 1
                        if depth == 0:
                            break
                elif j < n:
                    out.append(toks[j])
                    j += 1
                i = j
                continue
            macro = self.macros.get(t) if is_id(t) else None
            if macro is None or t in hid:
                out.append(item)            # ITEM survives, not just the
                i += 1                      # text (MC 12438: flattening here
                continue                    # dropped the blue paint emitted
            self._budget[0] -= 1            # by every splice)
            if self._budget[0] <= 0:
                raise DiagError("pp", path, line, 1,
                                "macro expansion limit exceeded (runaway "
                                "'#define')", "macro expansion")
            if macro.kind != "std":
                repl = self._builtin(macro, toks, i, path, line, more, hid)
                if repl is None:            # not expandable right here
                    out.append(item)
                    i += 1
                    continue
                out.extend(repl)
                i = self._last_consumed
                continue
            if macro.params is None:        # object-like: ONE substitution
                subst = self._substitute(macro, [], path, line)
                # (and paste) pass with an EMPTY mapping, then splice + rescan
                # (C11 6.10.3.4: `##` in an object-like body joins the RAW
                # body tokens BEFORE the rescan — the old bare splice left
                # `X ## Y` for the rescan, which then prescanned the operands
                # and never joined them: verdict-c3 F-A, MC 12454).
                toks = _wrap(subst, hid | {t}) + toks[i + 1:]
                i, n = 0, len(toks)
                continue
            k = i + 1
            while k < n and is_ws(plain(toks[k])):
                k += 1
            if (k >= n and peek is not None and more is not None
                    and peek() == "("):
                # M6i (MC 12404.26): the arg-list `(` of a function-like
                # invocation may BEGIN ON THE NEXT LINE — gcc scans tokens,
                # not lines (the acpica collapsed-cast style, actypes.h:
                # 501-502; MEASURED p_ppnl: blank lines between the name
                # and `(` do not stop the invocation; p_ppdir: a directive
                # line or ANY other first token DOES stop it — the shipped
                # not-invoked posture below is UNTOUCHED for those). The
                # continuation rides the shipped R2 `more()` mechanism —
                # one law, one mechanism.
                while k >= n and more(toks):
                    n = len(toks)
                while k < n and is_ws(plain(toks[k])):
                    k += 1
                    while k >= n and more(toks):
                        n = len(toks)
            if not (k < n and plain(toks[k]) == "("):
                out.append(item)            # function-like name not invoked
                i += 1
                continue
            args, close = self._collect_args(toks, k, path, line, macro, more)
            args = self._check_args(args, macro, path, line)
            sub_raw = self._prescan_args(args, macro, path, line, more,
                                         protect)
            subst = self._substitute(macro, sub_raw, path, line)
            toks = _wrap(subst, hid | {t}) + toks[close + 1:]
            i, n = 0, len(toks)
        return out

    # -- builtin hooks (fire at the USE SITE, once per occurrence) -------------

    def _builtin(self, macro: Macro, toks: List[str], i: int, path: str,
                 line: int, more, hidden) -> Optional[List[str]]:
        kind = macro.kind
        if kind == "line":
            self._last_consumed = i + 1
            return [str(line)]
        if kind == "file":
            self._last_consumed = i + 1
            return [escape_string(path)]
        if kind == "base":
            self._last_consumed = i + 1
            return [escape_string(self.main_file)]
        if kind == "counter":
            self._last_consumed = i + 1
            tok = str(self.counter[0])
            self.counter[0] += 1
            return [tok]
        if kind == "date":
            self._last_consumed = i + 1
            return [escape_string(self.date)]
        if kind == "time":
            self._last_consumed = i + 1
            return [escape_string(self.time)]
        if kind == "hasattr":
            args, close = self._need_one_arg(toks, i, path, line, macro, more)
            self._last_consumed = close + 1
            if args is None:
                return None
            name = next((plain(t) for t in args if not is_ws(plain(t))),
                        None)
            if name is None or not is_id(name):
                self._last_consumed = i + 1
                return ["0"]
            from blcc.pp_predefines import HAS_ATTRIBUTE   # table lives there
            return ["1" if HAS_ATTRIBUTE.get(canon_attr(name)) == 1 else "0"]
        if kind == "pragma":
            args, close = self._need_one_arg(toks, i, path, line, macro, more)
            self._last_consumed = close + 1
            if args is None:
                return None
            args = [plain(it) for it in
                    self._expand_items(args, set(), path, line, more)
                    ]                               # R14: the
            # argument is FULLY EXPANDED, not stringified; the result must
            # be exactly one string-literal token.
            toks_a = [t for t in args if not is_ws(t)]
            if len(toks_a) != 1 or not toks_a[0].startswith('"'):
                self.warn(line, 1, "_Pragma requires a single string literal")
                return [""]              # consumed, emits nothing
            text = decode_string(toks_a[0])
            if not self.emit_pragmas:
                return [""]
            return tokenize("#pragma " + text)
        return None

    # -- substitution + paste ----------------------------------------------------

    def _substitute(self, macro: Macro, args: List[List[Item]], path: str,
                    line: int) -> List[Item]:
        mapping: Dict[str, List[Item]] = {}
        named = macro.params or []
        start = len(named) - (1 if (macro.variadic and
                                    macro.var_name in named) else 0)
        for idx, arg in enumerate(args[:start]):
            mapping[named[idx]] = arg
        if macro.variadic:                        # the tail ALWAYS answers,
            tail = args[start:]                   # even when the call is
            rest: List[Item] = list(tail[0]) if tail else []
            for arg in tail[1:]:                  # ONE contiguous range:
                rest.append(",")                  # groups rejoined by index,
                rest.extend(arg)                  # ws trimmed at the ENDS
            while rest and is_ws(plain(rest[0])):  # only (oracle, P2a)
                rest = rest[1:]
            while rest and is_ws(plain(rest[-1])):
                rest = rest[:-1]
            mapping[macro.var_name] = rest
        raw_names = {n for n, u in self._param_usage(macro).items()
                     if u == "raw"}
        out: List[Item] = []
        body = list(macro.body)        # local copy: paste splices back into it
        i, n = 0, len(body)
        while i < n:
            t = body[i]
            if t == "#" and i + 1 < n:
                j = i + 1
                while j < n and is_ws(body[j]):
                    j += 1
                if j < n and body[j] in mapping and body[j] in raw_names:
                    out.append(_stringify(mapping[body[j]]))
                    i = j + 1
                    continue
            if t == "##":
                i = self._paste(out, body, i, mapping, macro, path, line)
                n = len(body)
                continue
            if t in mapping:
                out.extend(mapping[t])
                i += 1
                continue
            out.append(t)
            i += 1
        return [t for t in out if t != ""]

    def _paste(self, out: List[Item], body: List[Item], i: int,
                mapping: Dict[str, List[Item]], macro: Macro, path: str,
                line: int) -> int:
        # EMPTY-LEFT operand law (card 12974, oracle rows m01-m15): when the
        # BODY token adjacent to '##' is a parameter whose argument expands
        # to NOTHING, that parameter IS the left operand and it is EMPTY —
        # the paste emits the right operand alone and must NEVER reach back
        # into emitted context. Base popped the last OUTPUT token instead:
        # mid-body it grabbed ')' / ';' and raised a FALSE invalid-paste (the
        # 8 net units, include/net/ipv6.h _DEVINC/_DEVUPD empty-`mod` spell-
        # ings), and with a grabbable identifier it SILENTLY fused `v`+`F`.
        k = i - 1
        while k >= 0 and is_ws(plain(body[k])):
            k -= 1
        if k >= 0 and body[k] in mapping and not [
                t for t in mapping[body[k]] if not is_ws(plain(t))]:
            left = None
        else:
            while out and is_ws(plain(out[-1])):
                out.pop()
            left = out.pop() if out else None
        j = i + 1
        while j < len(body) and is_ws(plain(body[j])):
            j += 1
        # collapse a duplicated '## ##' (gcc joins the operands instead): the
        # popped left goes BACK so the collapsed cursor pastes against the
        # SAME left operand (`X## ##Y` -> XY, oracle-measured, MC 12454).
        if j < len(body) and plain(body[j]) == "##":
            if left is not None:
                out.append(left)
            return self._paste(out, body, j, mapping, macro, path, line)
        right: Optional[str] = None
        tail: List[Item] = []
        variadic_operand = False
        if j < len(body):
            if body[j] in mapping and mapping[body[j]] and not is_ws(
                    plain(mapping[body[j]][0])):
                right = plain(mapping[body[j]][0])
                tail = mapping[body[j]][1:]
                variadic_operand = (macro.variadic and
                                    body[j] == macro.var_name)
                # NO mapping shrink here: the parameter's FULL argument must
                # survive for every later occurrence/paste of the same
                # parameter in this body (verdict-c2 F-2, MC 12436 — the old
                # `mapping[p] = tail` silently turned asm("rsp") into
                # asm("r") and killed the __ATTR_RW chain). The operand's
                # REMAINING tokens are emitted RAW right here (below) — they
                # are ARGUMENT text, and gcc never re-substitutes parameter
                # names inside it: `#define e(f, a...) p(f, ##a)` called as
                # e(fmt, ..., f->num) must keep the caller's `f`, not expand
                # it to the fmt argument again (block/partitions/ldm.c,
                # silent, MC 12436 sweep).
                j += 1                           # continue PAST the param
            elif body[j] in mapping:       # empty operand for this paste
                j += 1
            else:
                right = plain(body[j])
                j += 1
        if left is not None and plain(left) == "," and right is None:
            return j                       # GNU comma-swallow (R8)
        if left is not None and right is not None:
            joined = plain(left) + right
            if _PASTE_ONE.fullmatch(joined) or _PASTE_JOIN.fullmatch(joined):
                out.append(joined)
            elif plain(left) == "," and variadic_operand:
                # GNU `, ## __VA_ARGS__` with a NON-empty tail: the comma
                # swallower suppresses the paste and gcc emits the TWO
                # tokens with no diagnostic (rmwcc.h COUNT_LAST shape, 1309
                # sites in linux-5.10, rc 0; the same `,`+token paste
                # through a PLAIN parameter IS an error — measured pair,
                # MC 12454).
                out.append(left)
                out.append(right)
            else:
                # C11 6.10.3.4p4: a paste that yields no valid preprocessing
                # token is UB, and gcc 11.4's posture is LOUD: an ERROR
                # (rc != 0) naming the operands. Matrix measured this card:
                # `%`+`-`, `+`+`-`, `%`+`%`, `1`+`+`, `e`+`+`, `.`+`.`,
                # ident+string, string+ident, plain `,`+token, token+`,`
                # ALL error; every single-token join stays quiet.
                raise DiagError(
                    "pp", path, line, 1,
                    "pasting '%s' and '%s' does not give a valid "
                    "preprocessing token" % (plain(left), right),
                    "macro paste")
        elif right is not None:
            out.append(right)              # empty left operand: paste no-op
        elif left is not None:
            out.append(left)
        if tail:
            out.extend(tail)               # raw argument remainder (above)
        return j
