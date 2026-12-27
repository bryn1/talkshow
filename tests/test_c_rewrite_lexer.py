r"""M8 T3 (MC 13792 / T3, record card 13824) — the C LEXER-AST gate.

Differential oracle: the T0-split Python lexer (blcc.lex_scan.Lexer +
blcc.lex_tables + blcc.lex_model — public face blcc/lexer.py). Every
expectation here is computed FROM THE ORACLE at test time (never a
retyped literal): token streams are lexed with the era Lexer over the
same line-splitting law the era parser uses (parse_text.py:12:
text.splitlines(), 1-based line numbers), and lex diagnostics are the
era DiagError renderings byte-for-byte (str(exc) + "\n" — the
driver.py stderr channel, §8).

Faces pinned (DESIGN-v2 §3 LEXER-AST row + §4.2, PLAN-v2 §T3):
  (a) token stream — kind/text/line/col/len/imm per token, the §2.1
      suffix-typing law (blcc_tok_itype vs Token.itype), the §2.3 escape
      set incl. the _esc_byte byte law (>=0x80 stays ONE byte), the
      M6k K-5 L"wide" arm, the M2/M4-W19 CL-3 juxtaposed-string merge,
      the L1/zero-gap/cross-line concatenation cases;
  (b) invalid tokens + locations — malformed numbers, bad radices,
      octal 08/09, out-of-range constants, unterminated literals and
      block comments (pinned at the OPENER), unknown escapes, stray
      '#', unclassifiable input: rc 2 + the §8 bytes at the exact
      line:col;
  (c) the AST mirror — blcc_ast_kind_name covers EXACTLY the blcc/ast.py
      Node subclasses (both directions), positions pinned in every
      node, arena ownership, the single walker's preorder + child order
      + early-stop contract; constructors only (no parser, no
      preprocessor — those are T5/T4).

Port laws (stated readings, evidence .tmp/T3-evidence.md):
  - Tok.imm carries the literal's 64-bit two's-complement bit pattern
    as `long` (§4.9's single exception, the T3g carrier: the lexer
    accepts unsigned long long literals and stores their value as this
    bit pattern; values >= 2**63 arrive negative — the oracle value is
    mapped the same way here).
  - FLT tokens carry text/line/col only; the era's IEEE-754 bits field
    is intentionally NOT computed by the C port (§4.9(c): the engine is
    FP-free, float/double REJECT-LOUD downstream — nothing consumes
    the bits). str/wstr decode pins through the str-value accessor.
  - line splitting: the C port mirrors str.splitlines() over its ASCII
    boundary set (\n \r\n \r \v \f \x1c \x1d \x1e); Unicode boundaries
    are outside the C byte corpus and are a disclosed non-port.
The C unit checks run IN-PROCESS in c/build/test_main (T1 harness seam,
extended per its own header law); the dev-host Makefile build is the
only build mechanism (SEEDING-host act — the final path never uses it).
ZERO skips: every leg runs on this host.
"""
import os
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)
from blcc.lexer import DiagError, Lexer, SourceLine               # noqa: E402
import blcc.ast                                                   # noqa: E402

C_DIR = os.path.join(REPO, "c")
BUILD = os.path.join(C_DIR, "build")
TEST_MAIN = os.path.join(BUILD, "test_main")

# The §4.2 / §3 LEXER-AST file set (files not named never exist).
# HY1 (MC 13792 phase-2 hygiene sweep / card 13840): the row's
# scheduled table/scan split — §3 names all four .c files now.
NAMED = [
    "c/include/blcc/token.h", "c/include/blcc/ast.h",
    "c/src/lexer.c", "c/src/lex_tables.c", "c/src/lex_number.c",
    "c/src/lex_literal.c", "c/src/ast.c",
]

ORACLE_FILE = "differential.c"


def _build():
    r = subprocess.run(["make", "-C", C_DIR], capture_output=True,
                       text=True, timeout=300)
    assert r.returncode == 0, "c/Makefile build FAILED:\n" + r.stdout + r.stderr


def _run(args=()):
    return subprocess.run([TEST_MAIN] + list(args), capture_output=True,
                          timeout=60)


def _wrap64(v):
    """Oracle int value -> the C `long` two's-complement bit pattern."""
    return (v + (1 << 63)) % (1 << 64) - (1 << 63)


def _imm(t):
    # Port law: FLT imm is 0 (bits not computed by the FP-free port);
    # str/eof/id/kw/punct carry no imm. int = wrap64, char = byte 0-255.
    if t.kind == "int":
        return _wrap64(t.value)
    if t.kind == "char":
        return t.value
    return 0


def _oracle_lex(text, fname=ORACLE_FILE):
    """Token list under the era raw-text path (parse_text.py:12 law).
    fname is the §8 path field — the file legs pass the SAME string the
    C harness was handed, so diagnostic bytes compare whole."""
    lines = [SourceLine(fname, i + 1, ln)
             for i, ln in enumerate(text.splitlines())]
    return Lexer(lines).tokenize()


def _oracle_line(t):
    raw = t.text.encode("utf-8", "surrogateescape")
    parts = [t.kind, str(t.line), str(t.col), str(len(raw)), str(_imm(t)),
             raw.hex()]
    if t.kind in ("str", "wstr"):
        parts.append(t.value.encode("utf-8", "surrogateescape").hex())
    if t.kind == "int":
        parts.append(t.itype)
    return " ".join(parts)


def _expect_ok(text, fname=ORACLE_FILE):
    return [_oracle_line(t) for t in _oracle_lex(text, fname)] + ["RC 0"]


def _expect_err(text, fname):
    """(stdout lines, stderr bytes) for an input the oracle REJECTS.
    On rc 2 no token face exists (the era exception loses the list)."""
    try:
        _oracle_lex(text, fname)
    except DiagError as e:
        return ["RC 2"], (str(e) + "\n").encode("utf-8")
    raise AssertionError("oracle accepted a fixture meant to be LOUD: %r"
                         % (text,))


def _harness_lex(tmp_path, name, text):
    path = str(tmp_path / name)
    with open(path, "w", encoding="utf-8", newline="") as fh:
        fh.write(text)
    r = _run(["lex", path])
    assert r.returncode == 0, "lex mode must exit 0 (verdict rides RC):\n" \
        + r.stdout.decode("utf-8", "replace") + r.stderr.decode("utf-8", "replace")
    out = r.stdout.decode("utf-8").splitlines()
    return out, r.stderr, path


# ---- corpus ----------------------------------------------------------------
# Fixture reuse: the M24 suffix matrix (tests/test_core_m2_lex.py
# SUFFIX_TABLE) verbatim; the escape/location shapes from the §2.3 rows.

SUFFIX_LITERALS = [
    "0", "42", "2147483647", "2147483648", "4294967295", "4294967295U",
    "9223372036854775807", "9223372036854775808", "9223372036854775808LL",
    "18446744073709551615", "0xFFFFFFFF", "0x80000000", "0x7FFFFFFF",
    "0xFFFFFFFFFFFFFFFF", "1u", "1U", "1l", "1L", "1ll", "1LL", "1ul",
    "1UL", "1lu", "1LU", "1ull", "1ULL", "1llu", "1Ull", "1lU", "0x1UL",
    "0777", "0U", "010", "0b101", "0", "00", "0x0",
]

KEYWORD_LINE = " ".join([
    "char", "short", "int", "long", "void", "const", "struct", "typedef",
    "enum", "static", "extern", "if", "else", "while", "do", "for",
    "switch", "case", "default", "break", "continue", "return", "sizeof",
    "goto", "float", "double", "union", "unsigned", "signed",
    "__signed__", "__signed", "register", "inline", "__inline__",
    "__int128", "__inline", "__typeof", "_Static_assert", "__auto_type",
    "volatile", "__volatile__", "__label__", "typeof", "__typeof__",
    "__extension__", "_Generic", "asm", "__asm__", "__attribute__",
    "__alignof__", "restrict", "__restrict__", "__restrict", "__alignof",
    "_Alignof", "_Bool",
]) + " bool alignof __int128_t __uint128_t __Bool foo"

# Each entry: (name, source). Every fixture is compared token-for-token.
FIXTURES = [
    ("suffix-matrix",
     "".join("int x = %s;\n" % lit for lit in SUFFIX_LITERALS)),
    ("keywords", KEYWORD_LINE + "\n"),
    ("locations", "int\n\tfoo(int a, char *b);\n\nchar c = 'x';\n"),
    ("comments", "int a; // trailing\n/* open */ int b;\n"
                 "/* spans\n   lines */ int c;\n// gone\nint d;\n"),
    ("crlf", "int x;\r\nint y;\r\n"),
    ("vt-ff", "int\vx;\fint y;\x1cint z;\n"),
    ("punct-soup", "a...b->c++--<<x>>=y&&z||e==f!=g<=h>=i+=j-=k*=l/=m%=n&=o|=p^=q\n"
                   "++++x (~? : ; , . + - * / % = ! < > & | ^ ) ( { } [ ] )\n"),
    ("juxtapose-gap", 'f("a" "b");\n'),
    ("juxtapose-zero", 'f("abc""def");\n'),
    ("juxtapose-line", 'puts("WARNING: ... "\n "may be limited!\\n");\n'),
    ("juxtapose-three", 'f("a" /* mid */ "b" "c" "d");\n'),
    ("juxtapose-commentonly", 'f("a"\n\n "b");\n'),
    ("wstr", 'wchar_t *p = L"DUMMY";\nw = L"e\\n" L"g\\n";\n'),
    ("char-escapes", "c = 'a'; d = '\\n'; e = '\\\\'; g = '\\x41'; "
                     "h = '\\101'; i = '\\0'; j = '\\''; k = '\"';\n"),
    ("str-bytes", 's = "a\\nb\\\\c\\x80\\x41z\\e\\400\\?";\n'),
    ("flt-shapes", "x = 1.5; y = 1e3; z = 1.5f; w = 1.; q = 0x1.5;\n"),
    ("empty", ""),
    ("no-eof-newline", "int x;"),
    ("numbers-edge", "a = 007; b = 0B11; c = 0XfFu; d = 1lU;\n"),
]

# (name, source) pairs the oracle MUST reject: rc 2 + exact §8 bytes.
BAD_FIXTURES = [
    ("bad-hex-empty", "int x = 0xZ;\n"),
    ("bad-bin-empty", "int x = 0b2;\n"),
    ("bad-octal-9", "int x = 09;\n"),
    ("bad-octal-89", "int x = 089;\n"),
    ("bad-suffix-1", "int x = 1x;\n"),
    ("bad-suffix-2", "int x = 1zz;\n"),
    ("bad-suffix-3", "int x = 1lz;\n"),
    ("out-of-range", "int x = 99999999999999999999;\n"),
    ("unterm-str", 'f("abc\n'),
    ("unterm-char", "f('a\n"),
    ("unterm-esc", 'f("a\\\n'),
    ("unknown-esc-u", 'f("a\\u1234");\n'),
    ("unknown-esc-q", 'f("a\\q");\n'),
    ("esc-x-nodigit", 'f("A\\x");\n'),
    ("empty-char", "f('');\n"),
    ("char-long", "f('abc');\n"),
    ("stray-hash", '# 1 "f.h"\nint x;\n'),
    ("unclassifiable", "int @x;\n"),
    ("unterm-block-comment", "int x; /* open\nmore lines\n"),
    ("block-open-pos", "\n\n  /* a\nb\n"),
]

# A hand-built mirror tree the C harness constructs (walker contract):
# preorder (kind line col nkids) — the SAME list the C code builds.
ASTWALK_EXPECT = [
    "TranslationUnit 1 1 2",
    "VarDecl 1 1 1",
    "BuiltinType 1 1 0",
    "FuncDecl 3 1 2",
    "Ident 3 5 0",
    "Compound 3 12 2",
    "Return 4 3 1",
    "IntLit 4 10 0",
    "If 5 3 2",
    "Binary 5 7 2",
    "Ident 5 7 0",
    "IntLit 5 13 0",
    "Call 6 3 2",
    "Ident 6 3 0",
    "StrLit 6 8 0",
]


# ---- Step 1 RED legs: named files + the §4.9 subset greps ------------------

def test_named_lexer_ast_files_exist():
    _build()
    for rel in NAMED:
        assert os.path.isfile(os.path.join(REPO, rel)), (
            "§3 LEXER-AST row names it, it does not exist: " + rel)


def test_c_subset_no_libc_no_malloc_greps():
    # §4.9(b)/(c) greps over the T3 file set (same banned face as the T2
    # leg; the §4.9 census rows for these files land in T3-evidence.md).
    banned = ("#include <", "malloc", "calloc", "realloc", "free(",
              "printf", "float ", "double ", "memcmp", "memcpy(",
              "sizeof ", "__int128 ")
    for rel in NAMED:
        path = os.path.join(REPO, rel)
        if not os.path.isfile(path):
            continue  # the existence test reports the miss; no double-fail
        text = open(path, encoding="utf-8").read()
        for bad in banned:
            assert bad not in text, "%s uses out-of-subset %r" % (rel, bad)


# ---- (a) token-stream differential vs the era oracle -----------------------

def test_token_stream_matches_oracle(tmp_path):
    _build()
    for name, text in FIXTURES:
        out, err, path = _harness_lex(tmp_path, name + ".c", text)
        want = _expect_ok(text, path)
        assert out == want, (
            "token-stream drift on %s:\n got %r\nwant %r\nstderr %r"
            % (name, out, want, err.decode("utf-8", "replace")))


def test_suffix_typing_matches_oracle(tmp_path):
    # The §2.1 law end-to-end through the C itype accessor: every row of
    # the reused M24 SUFFIX_TABLE matrix types identically both sides.
    _build()
    checks = []
    for lit in SUFFIX_LITERALS:
        t = [x for x in _oracle_lex("int x = %s;" % lit) if x.kind == "int"]
        assert len(t) == 1
        checks.append((lit, t[0].itype, _wrap64(t[0].value)))
    out, _, _ = _harness_lex(tmp_path, "itype.c",
                             "".join("int x = %s;\n" % lit for lit, _, _ in checks))
    want = {}
    for lit, itype, imm in checks:
        want[lit.encode("ascii").hex()] = (str(imm), itype)
    seen = {}
    for line in out:
        p = line.split()
        if p[0] == "int":
            # itype may carry spaces ("unsigned long long"): it is
            # EVERYTHING after the hex column, joined back.
            seen[p[5]] = (p[4], " ".join(p[6:]))
    for raw_hex, pair in want.items():
        assert raw_hex in seen, "literal absent from the C stream: %r" % raw_hex
        assert seen[raw_hex] == pair, (
            "typing drift on hex %s: C %r oracle %r" % (raw_hex, seen[raw_hex],
                                                        pair))


# ---- (b) invalid tokens + locations -----------------------------------------

def test_invalid_tokens_loud_at_exact_location(tmp_path):
    _build()
    for name, text in BAD_FIXTURES:
        out, err, path = _harness_lex(tmp_path, name + ".c", text)
        want_out, want_err = _expect_err(text, path)
        assert out == want_out, "%s: expected rc 2, got stream %r" % (name, out)
        assert err == want_err, (
            "%s: §8 bytes drift:\n got %r\nwant %r" % (name, err, want_err))


# ---- (c) AST mirror --------------------------------------------------------

def test_ast_kinds_mirror_ast_py():
    # Both directions: every C kind name is a blcc/ast.py Node subclass,
    # and every Node subclass has a C kind (the mirror is EXACT).
    _build()
    r = _run(["astkinds"])
    assert r.returncode == 0, "astkinds FAILED:\n" + r.stdout.decode()
    names = r.stdout.decode("utf-8").splitlines()
    assert names[-1] == "END", "astkinds must end with the END marker"
    names = names[:-1]
    era = {c.__name__ for c in vars(blcc.ast).values()
           if isinstance(c, type) and issubclass(c, blcc.ast.Node)
           and c is not blcc.ast.Node}
    assert set(names) == era, (
        "AST kind mirror drift:\n only-C %r\n only-ast.py %r"
        % (set(names) - era, era - set(names)))
    assert len(names) == len(set(names)), "duplicate C kind name"


def test_ast_walk_order_pinned():
    _build()
    r = _run(["astwalk"])
    assert r.returncode == 0, "astwalk FAILED:\n" + r.stdout.decode()
    out = r.stdout.decode("utf-8").splitlines()
    assert out == ASTWALK_EXPECT, (
        "walker preorder/child-order drift:\n got %r\nwant %r"
        % (out, ASTWALK_EXPECT))


# ---- in-process harness (ownership + the pinned constructor laws) ----------

def test_inprocess_harness_green():
    # c/build/test_main's exit code IS its verdict (T1 harness law); the
    # T3 lexer_checks()/ast_checks() blocks ride the same face.
    _build()
    r = _run()
    out = r.stdout.decode("utf-8", "replace")
    assert r.returncode == 0, "C harness FAILED:\n" + out
    assert "TEST_MAIN-OK\n" in out, "harness OK marker missing:\n" + out
