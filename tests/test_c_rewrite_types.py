r"""M8 T5a (MC 13792 / T5a, record card 13831) — the C TYPE SYSTEM gate.

Differential oracle: the era TypeMap (blcc/types/type_map.py), driven
IN-PROCESS at test time on TYPES CONSTRUCTED PROGRAMMATICALLY (no
parsing — T5a is types + layout ONLY). A case script (command lines) is
fed to BOTH faces: the python side parses it into ast type nodes and
answers through the oracle methods; the C side feeds it to
`c/build/test_main types`, whose face parser builds the BlccTy tree and
answers through the port. stdout (the answer rows) and stderr (the §8
diagnostic lines, byte-exact vs DiagError's str) are compared bytes.

CENSUS — which type_map.py laws the port covers (line ranges at the
gate-measured 2,173-LOC file; the full row table is .tmp/T5a-evidence.md):
  COVERED  152-194 _size (all arms; untype-rewrite simplified to a walk)
           924-932  _arrlen length law (fold arm pre-folded, see below)
           1135-1158 _guard_layout/_release_layout (natural-pass arm is
                    attr machinery, unreachable without the deferred rails)
           1222-1303 _malign/_align/_align_impl natural arms
           1305-1312 _decay (array/fn -> ptr: the fn-pointer law)
           1344-1534 _struct_layout + impl: natural struct/union layout,
                    bitfield unpacked byte arms, FAM (row 13), anon
                    promotion (§2.8/T+7)
           1536-1555 _bf_unit (§1 row 12, unpacked)
           blcc/types/sizes.py 1-33 IN FULL (TYPE_SIZE, UNSIGNED_NAMES,
                    _RANK, _UNSIGNED_OF, I128_NAMES) + is_i128/is_unsigned
           parser/parser_core.py:52-54 the __int128_t/__uint128_t
                    builtin typedefs (bound live: the expected side reads
                    them off a Parser([]) scope, never a retyped copy)
           what.py TYPE-node arms (BuiltinType/Ptr/Array/Func/Struct/
                    Qualified) as the `_size` fallback found-string law
  DEFERRED (stated gaps, not silent): _untype TypeOf/__auto_type arms
           (58-131, need _ty expression typing — T5b/T5c surface);
           _sizeof_obj_law extern-incomplete law (196-226, needs the
           globals table); array-size FOLD arm of _arrlen (IntLit lengths
           arrive pre-folded; the fold family is T5e); ALL §1 row 9 attr
           machinery (packed rails, tag/name/member `aligned` raise,
           _fold_natural, W-F packed bit cursor 1462-1477, W8 name-rail
           + natural-key 1246-1255/1292-1301); expression typing and
           promotions (1595+ — T5b+). The C-subset itself FORBIDS the
           attr rails for c/ sources (DESIGN-v2 §4.9: `c/` needs none),
           so the deferral never hides a consumer inside c/.

Stated readings (same text in the evidence file):
  - `at or self.tu` fallbacks: BlccTu does not exist until T5c, so the
    C port attributes to the queried node (`at ? at : ty`); the harness
    always passes at = the queried node, which IS the oracle path.
  - untype: the oracle REWRAPS Ptr/Array nodes through _untype; only the
    Qualified strip is observable to size/align/layout, so the C port
    walks instead of rewriting (node identity is never observed here).
  - error precedence in `_size(ArrayType)`: element size LOUDs BEFORE
    the negative/cap length laws and before the FAM wall (oracle line
    order 174-185: esz first, then the None/fam arms, then _arrlen).

Faces pinned (DESIGN-v2 §3 PARSER-SEMA row + §4.4, PLAN-v2 §T5a):
  c/include/blcc/types.h, c/src/types.c, c/src/type_layout.c
  + c/src/type_map.c (HY3, card 13843: the registry + §2.13-guard split
  the type_layout.c reason line scheduled); wiring in c/Makefile + the
  c/src/test_main.c harness (HY3: the mode-face family, §3 C-SKELETON
  row). The §4.4
  sketch `blcc_ty_size(BlccTy *t)` is the prose ellipsis every T-wave
  refines: the C surface carries (BlccTyMap*, ty, at) so the §8 channel
  and the struct registry have an owner, matching every other §4
  signature's BlccCtx-first shape.
  §4.9 subset greps + ≤400-LOC hygiene ride the T3/T4 pattern.
ZERO skips: every leg runs on this host.
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)
from blcc import ast                                                 # noqa: E402
from blcc.lexer import DiagError                                     # noqa: E402
from blcc.parser import Parser                                       # noqa: E402
from blcc.types import TypeMap                                       # noqa: E402
from blcc.types.sizes import (_RANK, _UNSIGNED_OF, I128_NAMES,       # noqa: E402
                              TYPE_SIZE, UNSIGNED_NAMES)

C_DIR = os.path.join(REPO, "c")
BUILD = os.path.join(C_DIR, "build")
TEST_MAIN = os.path.join(BUILD, "test_main")

# The §3 row's T5a file set (files not named never exist) + the wiring
# the lead's brief allows (state in evidence). BANNED_GREP is the §4.9
# file set: product C only (test_main.c is the pinned dev-host
# furniture and carries the libc face by law).
NAMED = [
    "c/include/blcc/types.h", "c/src/types.c", "c/src/type_layout.c",
    "c/src/type_map.c",
    "tests/test_c_rewrite_types.py", "c/Makefile",
    # HY3 (card 13843): the T1 harness seam is the mode-face family now.
    "c/include/blcc/harness_int.h", "c/src/test_main.c",
    "c/src/test_foundation.c", "c/src/test_lexer.c", "c/src/test_pp.c",
    "c/src/test_types.c", "c/src/test_ser.c", "c/src/test_expr.c",
    "c/src/test_decl.c", "c/src/test_stmt.c", "c/src/test_fold.c",
]
GREP_SET = ["c/include/blcc/types.h", "c/src/types.c",
            "c/src/type_layout.c", "c/src/type_map.c"]

# The expected-side typedef table is READ FROM THE ORACLE: a Parser([])
# carries the §2.7 predefined typedef scopes (parser_core.py:46-54).
_TD = Parser([]).scopes[0]
assert _TD["__int128_t"][0] == "typedef" and \
    _TD["__int128_t"][1].name == "__int128"
assert _TD["__uint128_t"][0] == "typedef" and \
    _TD["__uint128_t"][1].name == "unsigned __int128"
PREDEF_TD = {"__int128_t": _TD["__int128_t"][1],
             "__uint128_t": _TD["__uint128_t"][1]}


def _build():
    r = subprocess.run(["make", "-C", C_DIR], capture_output=True,
                       text=True, timeout=300)
    assert r.returncode == 0, "c/Makefile build FAILED:\n" + r.stdout + r.stderr


class _TM(TypeMap):
    """The T5a driver face of the era sema class: the codegen's layout
    tables + the pre-folded IntLit answer for _arrlen (the fold family
    is T5e; an array length reaching here is already an integer
    constant). Everything else runs the SHIPPED oracle methods."""

    def __init__(self):
        self.structs = {}
        self.struct_tag_attrs = {}
        self.tu = ast.TranslationUnit("<none>", 0, 0, ())

    def _fold_ice(self, n, at):
        assert isinstance(n, ast.IntLit)   # harness input is pre-folded
        return n.value


def _mk_ty(toks, i, ln):
    """The expected-side parser of the face grammar (the C face has its
    own parser — the differential IS the pair)."""
    t = toks[i]
    if t == "b":
        return ast.BuiltinType("t.c", ln, 1, toks[i + 1].replace("+", " ")), i + 2
    if t == "p":
        inner, j = _mk_ty(toks, i + 1, ln)
        return ast.PtrType("t.c", ln, 1, inner), j
    if t == "arr":
        if toks[i + 1] == "ok":
            inner, j = _mk_ty(toks, i + 3, ln)
            n = ast.IntLit("t.c", ln, 1, int(toks[i + 2]))
            return ast.ArrayType("t.c", ln, 1, inner, n), j
        inner, j = _mk_ty(toks, i + 2, ln)
        if toks[i + 1] == "inc":
            return ast.ArrayType("t.c", ln, 1, inner, None), j
        return ast.ArrayType("t.c", ln, 1, inner, None, True), j
    if t == "f":
        ret, j = _mk_ty(toks, i + 1, ln)
        return ast.FuncType("t.c", ln, 1, ret), j
    if t == "q":
        inner, j = _mk_ty(toks, i + 1, ln)
        return ast.Qualified("t.c", ln, 1, "const", inner), j
    if t in ("s", "u"):
        return ast.StructType("t.c", ln, 1, toks[i + 1], t == "u"), i + 2
    raise AssertionError("bad face token " + t)


def _slotrow(label, name, off, size, desc):
    row = "LS %s %s %d %d" % (label, "@" if name is None else name, off, size)
    if isinstance(desc, tuple) and desc[0] != "fam":
        row += " BIT %d %d %d %s" % desc
    elif desc == ("fam",):
        row += " FAM"
    return row


def _oracle(lines):
    """(stdout_bytes, stderr_bytes): run the case script through the
    era TypeMap, rendering the SAME row face the C harness prints."""
    tm = _TM()
    out, err, pend = [], [], None

    def size_row(label, ty, at):
        try:
            out.append("S %s %d" % (label, tm._size(ty, at=at)))
        except DiagError as exc:
            out.append("S %s ERR" % label)
            err.append("%s\n" % exc)

    def align_row(label, ty, at):
        try:
            out.append("N %s %d" % (label, tm._align(ty, at)))
        except DiagError as exc:
            out.append("N %s ERR" % label)
            err.append("%s\n" % exc)

    for ln, raw in enumerate(lines, 1):
        p = raw.split()
        cmd, label = p[0], p[1] if p[0] not in ("S", "V", "M", "X") else None
        if cmd == "S":
            tm.structs[p[2]] = None
        elif cmd == "V":
            pend = [p[2], p[1] == "u", []]
        elif cmd == "M":
            has_w = p[-2] == "W"
            w = int(p[-1]) if has_w else None
            ty, j = _mk_ty(p, 2, ln)
            assert j == (len(p) - 2 if has_w else len(p))
            pend[2].append(ast.Member(None if p[1] == "@" else p[1], ty,
                                       (), w))
        elif cmd == "X":
            tm.structs[pend[0]] = tuple(pend[2])
            pend = None
        elif cmd in ("Q", "Y"):
            ty, j = _mk_ty(p, 2, ln)
            assert j == len(p)
            if cmd == "Y":
                d = tm._decay(ty)
                size_row(label, d, ty)
                align_row(label, d, ty)
            else:
                size_row(label, ty, ty)
                align_row(label, ty, ty)
        elif cmd == "L":
            view = ast.StructType("t.c", ln, 1, p[3], p[2] == "u")
            try:
                offs, total, slots = tm._struct_layout(view, view)
            except DiagError as exc:
                out.append("L %s ERR" % label)
                err.append("%s\n" % exc)
                continue
            out.append("L %s OK" % label)
            for name, off in offs.items():
                out.append("LO %s %s %d" % (label, name, off))
            for name, d in tm._bf_cache_get(p[3]).items():
                out.append("LB %s %s %d %d %d %s" % (label, name, d[0],
                                                     d[1], d[2], d[3]))
            for m_name, _mty, m_off, m_sz, desc in slots:
                out.append(_slotrow(label, m_name, m_off, m_sz, desc))
            out.append("LT %s %d" % (label, total))
            align_row(label, view, view)
        elif cmd == "T":
            td = PREDEF_TD.get(p[2])
            if td is None:
                out.append("TD %s MISS" % label)
            else:
                out.append("TD %s OK %d %d" % (label, tm._size(td, at=td),
                                               tm._align(td, td)))
        elif cmd == "P":
            name = p[2].replace("+", " ")
            out.append("PR %s %d %s %d %s" % (
                label, 1 if name in UNSIGNED_NAMES else 0,
                _RANK.get(name) if _RANK.get(name) is not None else "-",
                1 if name in I128_NAMES else 0,
                _UNSIGNED_OF.get(name) if _UNSIGNED_OF.get(name) is not None
                else "-"))
        else:
            raise AssertionError("bad face cmd " + cmd)
    return "\n".join(out).encode() + b"\n", "".join(err).encode()


def _c_types(lines):
    _build()
    r = subprocess.run([TEST_MAIN, "types"],
                       input=("\n".join(lines) + "\n").encode(),
                       capture_output=True, timeout=120)
    return r.stdout, r.stderr, r.returncode


def _diff(lines):
    eo, ee = _oracle(lines)
    co, ce, rc = _c_types(lines)
    assert rc == 0, "C types face rc %d\n%s" % (rc, co.decode("utf-8", "replace"))
    assert (eo, ee) == (co, ce), (
        "C type face drift\n era out %r\n  C  out %r\n era err %r\n  C  err %r"
        % (eo, co, ee, ce))


# ---- corpus builders -------------------------------------------------------

def _scalar_census():
    lines = []
    for k, bid in enumerate(TYPE_SIZE):
        lines.append("Q s%d b %s" % (k, bid.replace(" ", "+")))
        lines.append("P p%d %s" % (k, bid.replace(" ", "+")))
    lines += ["T t0 __int128_t", "T t1 __uint128_t", "T t2 int32_t",
              "T t3 __builtin_va_list"]
    return lines


def _pointer_array_laws():
    return [
        "Q p0 p b int", "Q p1 p p b char", "Q p2 p p p p b int",
        "Q p3 arr ok 4 b char", "Q p4 arr ok 0 b int",
        "Q p5 arr ok 3 b void", "Q p6 arr ok 2 arr ok 5 b int",
        "Q p7 arr inc b int", "Q p8 p arr ok 9 b double",
        "Q n0 arr ok -5 b int", "Q n1 arr ok 268435457 b int",
        "Q n2 arr ok 8388608 arr ok 257 b int",
        "Q n3 arr ok 4 s nope",
        "Y d0 arr ok 4 b char", "Y d1 p b int", "Y d2 b int",
        "Q q0 q b int", "Q q1 q p b int", "Q q2 p q b int",
    ]


def _func_laws():
    return [
        "Q f0 f b int", "Q f1 p f b int", "Q f2 p p f b void",
        "Y f3 f b int", "Y f4 f arr ok 3 b char", "Y f5 f f b int",
        "Q f6 arr ok 2 f b int", "Q f7 q f b int",
        "Q f8 f s nope",
    ]


# struct/union layout: natural law (§ P2-2), unions (§2.8), anon promotion,
# empty-defined vs incomplete, i128 joins align.
_STRUCT_CASES = [
    ("S1", "s", [("c", "b char", None), ("i", "b int", None),
                 ("d", "b char", None)]),
    ("U1", "u", [("a", "b char", None), ("b", "b int", None)]),
    ("E1", "s", []),
    ("I1", "s", [("c", "b char", None), ("x", "b __int128", None)]),
    ("N1", "s", [("m", "s S1", None), ("z", "b short", None)]),
    ("W1", "s", [("@", "s S1", None), ("c", "b char", None)]),
    ("W2", "u", [("@", "u U1", None), ("c", "b char", None)]),
    ("W3", "s", [("@", "u U1", None), ("@", "s E1", None),
                 ("k", "b long", None)]),
    ("A1", "s", [("a", "arr ok 10 b char", None), ("i", "b int", None)]),
    ("A2", "s", [("i", "b int", None), ("a", "arr ok 2 b double", None)]),
    ("Z1", "s", []),
]


def _struct_laws():
    lines = ["S s Nope"]
    for tag, su, members in _STRUCT_CASES:
        lines.append("V %s %s" % (su, tag))
        for name, texpr, w in members:
            lines.append("M %s %s" % (name, texpr))
        lines.append("X")
    for tag, su, _ in _STRUCT_CASES:
        lines.append("Q q%s %s %s" % (tag, su, tag))
    return lines


def _layout_cases():
    lines = ["S s Nope"]
    for tag, su, members in _STRUCT_CASES:
        lines.append("V %s %s" % (su, tag))
        for name, texpr, w in members:
            lines.append("M %s %s" % (name, texpr))
        lines.append("X")
    for tag, su, _ in _STRUCT_CASES:
        lines.append("L l%s %s %s" % (tag, su, tag))
    lines += ["L lNope s Nope", "Q qNope s Nope", "Q qNope2 u Nope"]
    return lines


def _bitfield_laws():
    bf = [
        ("B1", "s", [("a", "b unsigned+int", 28), ("b", "b unsigned+int", 8)]),
        ("B2", "s", [("x", "b unsigned+short", 3), ("@", "b unsigned+short", 0),
                     ("y", "b unsigned+short", 3)]),
        ("B3", "s", [("@", "b int", 5), ("c", "b char", None)]),
        ("B4", "s", [("x", "b __int128", 4)]),
        ("B5", "u", [("a", "b int", None), ("b", "b int", 9)]),
        ("B6", "s", [("a", "b int", 10), ("@", "s I1", None)]),
        ("B7", "s", [("i", "b int", None), ("@", "s B1", None)]),
        ("B8", "s", [("x", "b _Bool", 1), ("y", "b _Bool", 1)]),
        ("B9", "s", [("a", "b long+long", 60), ("b", "b long+long", 8)]),
    ]
    lines = ["V s I1", "M c b char", "M x b __int128", "X"]
    for tag, su, members in bf:
        lines.append("V %s %s" % (su, tag))
        for name, texpr, w in members:
            lines.append("M %s %s%s" % (name, texpr,
                                        "" if w is None else " W %d" % w))
        lines.append("X")
    for tag, su, _ in bf:
        lines.append("L lb%s %s %s" % (tag, su, tag))
    # bad units: not a scalar INTEGER type
    for bad, texpr in (("float", "b float"), ("void", "b void"),
                       ("dbl", "b double"), ("ptr", "p b int"),
                       ("arr", "arr ok 2 b int"), ("stru", "s S1")):
        lines.append("V s UB_%s" % bad)
        lines.append("M x %s W 3" % texpr)
        lines.append("X")
        lines.append("L lu%s s UB_%s" % (bad, bad))
    # named width-0 is a layout padding member (parser law is T5c scope)
    lines += ["V s NW", "M z b int W 0", "M y b int W 2", "X", "L lnw s NW"]
    return lines


def _fam_laws():
    lines = [
        "V s F1", "M h b int", "M v arr fam b char", "X",
        "V s F2", "M n b int", "M v arr fam b double", "X",
        "V u FU", "M a b int", "M v arr fam b char", "X",
        "V s F3", "M h b char", "M @ arr fam b char", "X",
        "Q qf arr fam b char",
        "L lf1 s F1", "Q qs1 s F1", "L lf2 s F2", "Q qs2 s F2",
        "L lfu u FU", "Q qs3 s FU", "L lf3 s F3",
    ]
    return lines


def _error_laws():
    return [
        "S s Cyc", "V s Cyc", "M me s Cyc", "X",
        "Q z1 s Cyc", "Q z2 u Cyc2", "V u Cyc2", "M me u Cyc2", "X",
        "Q z3 u Cyc2",
        "V s HasBad", "M m s Nope", "X", "Q z4 s HasBad", "L lzb s HasBad",
        "V u UBad", "M m s Nope", "X", "L lub u UBad",
        "V s Re", "M a b char", "X",
        "V s Re", "M b b long", "X",
        "Q z5 s Re", "L lre s Re",
    ]


# ---- the differential legs --------------------------------------------------

def test_named_types_files_exist():
    _build()
    for rel in NAMED:
        assert os.path.isfile(os.path.join(REPO, rel)), (
            "§3 row / T5a brief names it, it does not exist: " + rel)


def test_scalar_census():
    _diff(_scalar_census())


def test_pointer_array_laws():
    _diff(_pointer_array_laws())


def test_func_type_laws():
    _diff(_func_laws())


def test_struct_size_laws():
    _diff(_struct_laws())


def test_layout_laws():
    _diff(_layout_cases())


def test_bitfield_laws():
    _diff(_bitfield_laws())


def test_fam_laws():
    _diff(_fam_laws())


def test_error_laws():
    _diff(_error_laws())


# ---- §4.9 subset greps + hygiene (the T3/T4 pattern) ------------------------

def test_c_subset_no_libc_greps():
    banned = ("#include <", "malloc", "calloc", "realloc", "free(",
              "printf", "float ", "double ", "memcmp", "memcpy(",
              "sizeof ", "__int128 ")
    for rel in GREP_SET:
        path = os.path.join(REPO, rel)
        if not os.path.isfile(path):
            continue  # the existence test reports the miss; no double-fail
        text = open(path, encoding="utf-8").read()
        for bad in banned:
            assert bad not in text, "%s uses out-of-subset %r" % (rel, bad)


def test_c_file_hygiene_400_cap():
    for rel in GREP_SET:
        path = os.path.join(REPO, rel)
        if not os.path.isfile(path):
            continue
        lines = open(path, encoding="utf-8").read().splitlines()
        if len(lines) <= 400:
            continue
        head = "\n".join(lines[:5])
        assert "reason" in head, (
            "%s is %d lines with no header reason line (hygiene law)"
            % (rel, len(lines)))


def test_inprocess_harness_green():
    # c/build/test_main's exit code IS its verdict (T1 harness law);
    # the default face must stay green with the T5a wiring in.
    _build()
    r = subprocess.run([TEST_MAIN], capture_output=True, timeout=120)
    out = r.stdout.decode("utf-8", "replace")
    assert r.returncode == 0, "C harness FAILED:\n" + out
    assert "TEST_MAIN-OK\n" in out, "harness OK marker missing:\n" + out
