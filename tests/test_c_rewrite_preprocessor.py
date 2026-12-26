r"""M8 T4 (MC 13792 / T4, record card 13825) — the C PREPROC gate.

Differential oracle: the era M1 preprocessor (blcc/preproc.py +
pp_text/pp_include/pp_expand/pp_args/pp_eval/pp_predefines — public face
blcc.preproc.Preprocessor), run IN-PROCESS at test time. Expectations
are never retyped literals: the oracle produces (rc, stdout, stderr)
for the same fixture + option surface the C harness is handed, and the
C face is byte-compared against it (stdout = the -E stream: each output
line + "\n"; stderr = the §8 warning tier + the rc-2 diagnostic line,
never reordered; rc = 0/2).

Faces pinned (DESIGN-v2 §3 PREPROC row + §4.3, PLAN-v2 §T4):
  (a) the M1 differential inputs (tests/test_pp_differential_m1.py,
      matrix M01–M23): search order + loud miss, the #if arithmetic +
      defined + suffix matrices (incl. the seeded 200-expression R5
      corpus), splice, paste+rescan+__COUNTER__, stringify, GNU variadic
      comma-swallow, #error/#warning, #line/__FILE__/__BASE_FILE__,
      pragma pass-through + _Pragma, guarded reopen + loud cycle,
      redefinition law, -D/-U order + -include + -isystem, plus every
      samples/*.c through the -E face;
  (b) the generated-predefines byte check: the C table
      (c/data/predefines.inc via pp_predefines.c) matches the Python
      table (blcc/pp_predefines.builtins) ONE FOR ONE for every -std
      spelling — name, kind, params and tokenized body; and the
      generator stays the single source: re-running
      scripts/gen_predefines_table.py reproduces BOTH outputs byte-
      identical (the Python data file must never drift for the era
      engine — the .py face re-hashes here, the .inc face too);
  (c) §4.9 subset greps + the §3 row's file inventory + the ≤400-LOC
      hygiene law (a header `reason:` line is the documented exception
      and schedules the split, coding-discipline).

Port laws (stated readings, evidence .tmp/T4-evidence.md):
  - byte model: the era str-decode (utf-8 else latin-1) and the C byte
    corpus agree on every ASCII and latin-1-embedded byte; UCN/≥0xAA
    identifier spells operate on BYTES (a multi-byte UTF-8 run is one
    merged byte-run that the ASCII name gate LOUD-refuses — the same
    net face; disclosed non-port, no corpus input depends on it).
  - __DATE__/__TIME__: the era reads the host clock (time.localtime);
    the C port has no clock on either build, so BOTH sides take the
    M1 PINS (-D__DATE__=... -D__TIME__=...) — the hook values never
    answer in this gate.
  - os.path.abspath: corpus paths are absolute and normalized; the C
    port keys the include stack on the raw absolute path (a relative
    spelling identity is a disclosed non-port — no corpus input uses
    one).
ZERO skips: every leg runs on this host.
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)
from blcc.lexer import DiagError                                # noqa: E402
from blcc.preproc import PpOpts, Preprocessor                   # noqa: E402
from blcc.pp_expand import tokenize                             # noqa: E402
from blcc.pp_predefines import builtins                         # noqa: E402

C_DIR = os.path.join(REPO, "c")
BUILD = os.path.join(C_DIR, "build")
TEST_MAIN = os.path.join(BUILD, "test_main")

# The §3 PREPROC row's file set (files not named never exist).
# HY1 (MC 13792 phase-2 hygiene sweep / card 13840): the row's
# scheduled concern splits — §3 names all files now.
NAMED = [
    "c/include/blcc/preprocessor.h",
    "c/src/preprocessor.c", "c/src/pp_directives.c", "c/src/pp_define.c",
    "c/src/pp_dump.c",
    "c/src/pp_text.c", "c/src/pp_tok.c", "c/src/pp_emit.c",
    "c/src/pp_include.c",
    "c/src/pp_expand.c", "c/src/pp_macros.c", "c/src/pp_args.c",
    "c/src/pp_subst.c", "c/src/pp_builtin.c",
    "c/src/pp_eval.c", "c/src/pp_eval_num.c", "c/src/pp_predefines.c",
    "c/data/predefines.inc", "scripts/gen_predefines_table.py",
]

# The M1 harness pins (tests/test_pp_differential_m1.py), one mechanism:
# both sides get the SAME -D/-U operands, so the use-site hooks never
# answer and the streams are deterministic.
DATE_PIN = "Mon Nov  3 11:22:33 2025"
TIME_PIN = "11:22:33"
PINS = [("__DATE__=\"%s\"" % DATE_PIN), ("__TIME__=\"%s\"" % TIME_PIN)]


def _build():
    r = subprocess.run(["make", "-C", C_DIR], capture_output=True,
                       text=True, timeout=300)
    assert r.returncode == 0, "c/Makefile build FAILED:\n" + r.stdout + r.stderr


def _run(args=()):
    return subprocess.run([TEST_MAIN] + list(args), capture_output=True,
                          timeout=120)


# ---- the era oracle, run in-process (never a retyped literal) -------------

def _oracle(path, du=(), inc=(), isystem=(), preincl=(), std=None):
    """(rc, stdout_bytes, stderr_bytes, deps) for the -E face: the era
    driver.py law — opts.emit_pragmas=True, warnings streamed to stderr,
    a DiagError answers rc 2 with its §8 line after any warnings, the
    stream is `line.text + \"\\n\"` per SourceLine."""
    opts = PpOpts()
    opts.includes_dir = list(inc)
    opts.isystem = list(isystem)
    opts.preinclude = list(preincl)
    if std is not None:
        opts.std = std
    opts.du = [(op, arg, None) for (op, arg) in du]
    opts.emit_pragmas = True
    warns = []
    pp = Preprocessor(opts, warn_out=warns.append)
    try:
        lines = pp.preprocess_file(path)
    except DiagError as exc:
        return 2, b"", ("".join(warns) + str(exc) + "\n").encode("utf-8"), []
    out = "".join(l.text + "\n" for l in lines).encode("utf-8")
    return 0, out, "".join(warns).encode("utf-8"), list(pp.deps)


def _c_pp(path, du=(), inc=(), isystem=(), preincl=(), std=None):
    """Run the C harness `pp` mode on the same surface, argv ORDER kept
    (the R17 -D/-U order law). Exit code IS the era rc; stdout the -E
    stream; stderr the §8 bytes."""
    args = ["pp", path]
    for d in inc:
        args += ["-I", d]
    for d in isystem:
        args += ["-isystem", d]
    for f in preincl:
        args += ["-include", f]
    for op, operand in du:
        args += ["-" + op, operand]
    if std is not None:
        args += ["-std", std]
    r = _run(args)
    return r.returncode, r.stdout, r.stderr


def _du(inc=(), isystem=(), preincl=(), std=None, extra_du=()):
    """The pinned -E argv: both sides take PINS last (the M1 harness
    order) plus any per-case ("D"|"U", operand) pairs, in order (R17)."""
    du = list(extra_du) + [("D", a) for a in PINS]
    return {"du": du, "inc": inc, "isystem": isystem,
            "preincl": preincl, "std": std}


def _write(tmp_path, name, text):
    path = os.path.join(str(tmp_path), name)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="") as fh:
        fh.write(text)
    return path


def _diff(tmp_path, name, text, **opt):
    """The core differential row: era -E face == C pp face, bytes."""
    _build()
    path = _write(tmp_path, name, text)
    erc, eout, eerr = _oracle(path, **opt)[:3]
    crc, cout, cerr = _c_pp(path, **opt)
    assert (erc, eout, eerr) == (crc, cout, cerr), (
        "%s: C face drift\n era rc %d out %r err %r\n  C  rc %d out %r err %r"
        % (name, erc, eout, eerr, crc, cout, cerr))
    return erc, eout, eerr


# ---- corpus (the M1 differential inputs, tests/test_pp_differential_m1.py) -

M1_FIXTURES = {
    "if-arithmetic": (
        "#define GCC_VERSION (__GNUC__ * 10000 + __GNUC_MINOR__ * 100)\n"
        "#define AHZ (3*1000000)\n"
        "#if 1+2*3==7\nT01\n#endif\n"
        "#if 2+3*4==14\nT02\n#endif\n"
        "#if (1+2)*3==9\nT03\n#endif\n"
        "#if -3 + 2 * (1 + 2) == 3\nT04\n#endif\n"
        "#if GCC_VERSION < 40900\nNO\n#else\nT05\n#endif\n"
        "#if (AHZ % 512) == 0\nNO\n#elif (AHZ % 3) == 0\nT06\n#endif\n"
        "#if 2 + 3 == 6\nNO\n#elif 2 + 3 == 5\nT07\n#endif\n"
        "#if (1 << 10) == 1024\nT09\n#endif\n"
        "#if 3 / 2 == 1 && 7 % -2 == 1\nT10\n#endif\n"
        "#if ~0 == -1 && - -1 == 1 && !0 == 1\nT11\n#endif\n"
        "#if 2 > 1 != 0\nT12\n#endif\n"),
    "defined-matrix": (
        "#define X\n#define Y 1\n"
        "#define ISDEF defined X\n"
        "#if defined X\nD1\n#endif\n"
        "#if defined(X)\nD2\n#endif\n"
        "#if (defined X)\nD3\n#endif\n"
        "#if !defined ZZZ && defined Y || 1\nD4\n#endif\n"
        "#if ISDEF\nD5\n#endif\n"
        "#if defined NOTDEF\nNO\n#else\nD6\n#endif\n"),
    "if-multiline-splice": (
        "#define A 0\n#define B 1\n"
        "#if (defined A) || \\\n    (defined B)\n"
        "SPLICE_BRANCH\n#endif\n"
        "TAIL\n__LINE__\n"),
    "literal-suffix-matrix": (
        "#if 8192UL > 100\nL1\n#endif\n"
        "#if 40900U == 40900\nL2\n#endif\n"
        "#if 0x1F == 31\nL3\n#endif\n"
        "#if 0b1010 == 10\nL4\n#endif\n"
        "#if 010 == 8\nL5\n#endif\n"
        "#if 'a' == 97\nL6\n#endif\n"
        "#if '\\n' == 10\nL7\n#endif\n"
        "#if '\\xff' == -1\nL8\n#endif\n"
        "#if 2U - 3U > 1000000\nL9\n#endif\n"
        "#if 0x7fffffff + 1 < 0\nL10\n#endif\n"
        "#if 9223372036854775807LL + 1 < 0\nL11\n#endif\n"
        "#if (((1)))\nL12\n#endif\n"
        "#if 1l == 1 && 1LL == 1 && 100ull > 99\nL13\n#endif\n"),
    "paste-rescan": (
        "#define __PASTE(a,b) ___PASTE(a,b)\n"
        "#define ___PASTE(a,b) a##b\n"
        "#define DIRECT(a,b) a##b\n"
        "#define NEW 99\n"
        "#define LEFT side\n"
        "DIRECT(LE,FT);\n"
        "DIRECT(NE,W);\n"
        "DIRECT(x,__COUNTER__);\n"
        "__PASTE(y,__COUNTER__);\n"
        "__PASTE(z,__COUNTER__);\n"
        "DIRECT(LEFT, 1);\n"),
    "paste-no-yield-warn": (
        "#define X(a) ## a\nX(1)\n#define Y(a) a ##\nY(2)\nint v;\n"),
    "stringify-two-level": (
        "#define __stringify_1(x...)\t#x\n"
        "#define __stringify(x...)\t__stringify_1(x)\n"
        "A __stringify(FOO) B __stringify(\"lit,with,commas\") C "
        "__stringify(1+  2) D\n"),
    "variadic-comma-swallow": (
        "#define no_printk(fmt, ...) printk(fmt, ##__VA_ARGS__)\n"
        "#define drm_printf(p, fmt, ...) out(p, \"%.*s\" fmt, ##__VA_ARGS__)\n"
        "#define takes(k, v, ...) v\n"
        "no_printk(\"x\");\n"
        "no_printk(\"x\", 1, 2, 3);\n"
        "drm_printf(p, \"m\");\n"
        "drm_printf(p, \"m\", 7, 8);\n"
        "takes(A, B, C, D, E);\n"),
    "error-warning": (
        "#if 0\n#error never seen\n#endif\n"
        "#warning tick tock\nint q;\n"),
    "line-file-counter": (
        "int filler1;\nint filler2;\n"
        "#define MY_BUG(c) do { \\\n"
        "\tprintk(\"at %s:%d\\n\", \\\n"
        "\t\t__FILE__, __LINE__, c); \\\n"
        "} while (0)\n"
        "MY_BUG(x);\n"
        "int __LINE__;\n"
        "char *f = __FILE__;\n"
        "char *bf = __BASE_FILE__;\n"
        "int c0 = __COUNTER__;\n"
        "int c1 = __COUNTER__;\n"
        "int c2 = __COUNTER__;\n"
        '#line 100 "relocated.c"\n'
        "int ln = __LINE__;\n"
        "char *rf = __FILE__;\n"),
    "pragmas": (
        "#pragma pack(1)\n"
        "#pragma GCC diagnostic push\n"
        "#pragma GCC visibility push(hidden)\n"
        "#define D(x) _Pragma(__diag_str(GCC pragma x))\n"
        "#define __diag_str(s) #s\n"
        "D(weak) int f(void);\n"
        "#if 0\n#pragma invisible-in-inactive\n#endif\n"
        "int v;\n"),
    "redefine": "#define N 1\n#define N 2\nint v = N;\n",
    "redefine-identical": "#define M 1\n#define M 1\nint v = M;\n",
    "div-zero-loud": "#if 1/0\nx\n#endif\n",
    "error-loud": "#if 1\n#error boom here\n#endif\n",
    "angle-miss-loud": "#include <nope_m1.h>\nint v;\n",
    "unterminated-if": "#ifdef A\nint v;\n",
    "else-without-if": "#else\nint v;\n",
    "elif-without-if": "#elif 1\nint v;\n",
    "bad-if": "#if 1 ?\nint v;\n",
    "bad-if-tail": "#if 1 2\nint v;\n",
    "bad-if-str": '#if "x" == "x"\nint v;\n',
    "bad-if-frac": "#if 1.5\nint v;\n",
    "bad-ifdef": "#ifdef 1x\n",
    "define-no-name": "#define\nint v;\n",
    "func-noninvocation": "#define F(x) x\nint v = F;\n",
    "multiline-invocation": "#define F(a,b) a##b\nint v = F(1,\n2);\nint w;\n",
    "directive-in-args": (
        "#define F(a,b) a##b\nint v = F(1,\n#define P 4\n2);\nint w;\n"),
    "null-directives": "#\n#  \nint v;\n",
    "comment-directive": "/* c */ #define D 5\nint v = D; // tail\n",
    "gnu-variadic-named": (
        "#define Q(x...) [x]\nQ(1)\nQ(2,3)\n"),
    "empty-body-define": "#define E\nint v = E;\n",
    "obj-paste-error": "#define E ##b\nint v;\n",
    "obj-level-paste": "#define XX 1\n#define YY 2\n#define ZZ XX##YY\nZZ;\n",
    "empty-paste-operand": (
        "#define _DEVINC(a,b...) a ## b\n_DEVINC(v,)\n_DEVINC(v,F)\n"),
    "counter-paste": "#define C(x) x##__COUNTER__\nC(q)\nC(q)\n",
    "defined-nofunc": "#if defined\nx\n#endif\n",
    "selfrefer": "#define cpu_to_le16 __cpu_to_le16\n"
                 "#define __cpu_to_le16(x) (x)\ncpu_to_le16(3);\n",
    "doubling-stop": "#define A A A\nint v = A;\n",
}


def _r5_corpus():
    """The seeded 200-expression R5 corpus (M08, seed 20261112) — the
    SAME source goes to both sides (deterministic random is the corpus
    generator, not the oracle)."""
    import random
    rnd = random.Random(20261112)
    ops = ["+", "-", "*", "/", "%", "&", "|", "^", "<<", ">>",
           "==", "!=", "<", "<=", ">", ">=", "&&", "||"]
    lits = ["0", "1", "2", "3", "7", "0x10", "077", "12u", "5L", "3UL",
            "(1<<8)", "0b101", "0x7fffffff", "1000000007",
            "(__SIZEOF_LONG__ * 8)"]

    def expr(depth):
        if depth <= 0 or rnd.random() < 0.3:
            return rnd.choice(lits)
        kind = rnd.random()
        if kind < 0.12:
            return "!" + expr(depth - 1)
        if kind < 0.24:
            return "(%s)" % expr(depth - 1)
        if kind < 0.36:
            return "-(%s)" % expr(depth - 1)
        op = rnd.choice(ops)
        a, b = expr(depth - 1), expr(depth - 1)
        if op in ("/", "%"):
            b = rnd.choice(["1", "2", "3", "7", "12", "0x10", "1u", "2UL",
                            "5L", "3UL", "-1", "-3", "(1<<8)"])
        if op in ("<<", ">>"):
            b = str(rnd.randrange(0, 32))
        return "%s %s %s" % (a, op, b)

    parts = ["#define DDEF 1\n"]
    for i in range(200):
        parts.append("#if %s\nE%03d\n#else\nZ%03d\n#endif\n"
                     % (expr(3), i, i))
    return "".join(parts)


def test_m1_fixture_matrix(tmp_path):
    opts = _du(extra_du=[("D", "FOO=bar")])
    for name, text in sorted(M1_FIXTURES.items()):
        _diff(tmp_path, name + ".c", text, **opts)
    _diff(tmp_path, "r5-corpus.c", _r5_corpus(), **_du())


def test_search_order(tmp_path):
    _write(tmp_path, "d1/pp_probe.h", "#define PROBE_FIRST 1\nint d1_marker;\n")
    _write(tmp_path, "d2/pp_probe.h", "int d2_marker;\n")
    rc, out, err = _diff(tmp_path, "so.c", "#include <pp_probe.h>\nPROBE_FIRST\n",
                         **_du(inc=[str(tmp_path / "d1"), str(tmp_path / "d2")]))
    assert rc == 0 and b"d1_marker" in out and b"d2_marker" not in out


def test_guarded_double_include(tmp_path):
    _write(tmp_path, "g.h", "#ifndef _G_H\n#define _G_H\nint guarded_body;\n#endif\n")
    _write(tmp_path, "one.h", '#include "g.h"\n')
    _write(tmp_path, "two.h", '#include "g.h"\n')
    rc, out, err = _diff(tmp_path, "gd.c",
                         '#include "one.h"\n#include "two.h"\nint after;\n',
                         **_du())
    assert rc == 0 and out.count(b"guarded_body") == 1


def test_include_cycle_loud(tmp_path):
    _write(tmp_path, "a.h", '#include "b.h"\n')
    _write(tmp_path, "b.h", '#include "a.h"\n')
    rc, out, err = _diff(tmp_path, "m.c", '#include "a.h"\nint v;\n',
                         **_du(inc=[str(tmp_path)]))
    assert rc == 2 and b"include cycle detected" in err


def test_include_macro_expanded_and_tail(tmp_path):
    _write(tmp_path, "inc.h", "int expanded_file;\n")
    _write(tmp_path, "hd.h", "int hd_body;\n")
    _diff(tmp_path, "me.c",
          '#define HFILE "inc.h"\n#include HFILE\n#include "hd.h" junk\n',
          **_du())


def test_include_absolute(tmp_path):
    h = _write(tmp_path, "abs.h", "int abs_body;\n")
    _diff(tmp_path, "ia.c", '#include "%s"\nint v;\n' % h.replace("\\", "\\\\"),
          **_du())


def test_du_order_matrix(tmp_path):
    _diff(tmp_path, "du1.c", "#ifdef FOO\nBAD\n#else\nOFF\n#endif\n",
          **_du(extra_du=[("D", "FOO=1"), ("U", "FOO")]))
    _diff(tmp_path, "du2.c", "#if __STDC__ == 0\nZERO\n#endif\n",
          **_du(extra_du=[("U", "__STDC__"), ("D", "__STDC__=0")]))
    _diff(tmp_path, "du3.c", "int v = SQ(3+1);\n",
          **_du(extra_du=[("D", "SQ(x)=((x)*(x))")]))
    _diff(tmp_path, "du4.c", "int x = FOO == 1;\n",
          **_du(extra_du=[("D", "FOO==1")]))
    _diff(tmp_path, "du5.c", "int x = E;\n", **_du(extra_du=[("D", "E=")]))
    _diff(tmp_path, "du6.c", "int x = V;\n", **_du(extra_du=[("D", "V")]))
    _diff(tmp_path, "du7.c", "int v = 1;\n",
          **_du(extra_du=[("D", "9BAD=1")]))


def test_isystem_and_preinclude(tmp_path):
    _write(tmp_path, "sysdir/only_isystem.h", "int from_isystem;\n")
    _write(tmp_path, "pre.h", "int preinclude_body;\n")
    _diff(tmp_path, "sy.c", "#include <only_isystem.h>\n",
          **_du(isystem=[str(tmp_path / "sysdir")]))
    _diff(tmp_path, "pi.c", "int v;\n",
          **_du(preincl=[os.path.join(str(tmp_path), "pre.h")]))


def test_samples_matrix(tmp_path):
    _build()
    samples = os.path.join(REPO, "samples")
    for name in sorted(os.listdir(samples)):
        if not name.endswith(".c"):
            continue
        path = os.path.join(samples, name)
        erc, eout, eerr = _oracle(path, **_du())[:3]
        crc, cout, cerr = _c_pp(path, **_du())
        assert (erc, eout, eerr) == (crc, cout, cerr), (
            "samples/%s drift:\n era rc %d\n  C  rc %d\n era out %r\n"
            "  C  out %r" % (name, erc, crc, eout[:400], cout[:400]))


def test_std_matrix(tmp_path):
    src = ("#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201710L\n"
           "V17\n#elif defined(__STDC_VERSION__)\nVANY\n#else\nVNONE\n#endif\n"
           "int s = __STDC__;\nint v = __STDC_VERSION__;\n"
           "int c = __SIZEOF_LONG__;\n")
    for std in ("gnu89", "c89", "c99", "gnu99", "c11", "gnu11", "c17",
                "gnu17", "c2x", "gnu2x", "iso9899:199409", "c94", "gnu94",
                ""):
        _diff(tmp_path, "std-%s.c" % (std or "default"), src,
              **_du(std=std if std else None))


# ---- (b) generated predefines: the one-table byte check -------------------

_KIND_FACE = {"std": "S", "line": "L", "file": "F", "base": "B",
              "counter": "C", "date": "T", "time": "M", "hasattr": "A",
              "pragma": "P"}


def _expected_defs(std):
    """The era builtins(std) face — the oracle's OWN assembly, one-for-one
    material: name, kind letter, hex-params (N for object-like), hex of
    the tokenized body joined by 0x01."""
    rows = []
    for name, mac in sorted(builtins(std).items()):
        params = "N" if mac.params is None else \
            "\x01".join(mac.params).encode("utf-8").hex()
        body = "\x01".join(mac.body).encode("utf-8").hex()
        rows.append("%s %s %s %s" % (name.encode("utf-8").hex(),
                                     _KIND_FACE[mac.kind], params, body))
    return rows


def test_predefines_table_matches_python_one_for_one():
    _build()
    for std in ("gnu89", "c89", "c99", "gnu99", "c11", "gnu11", "c17",
                "gnu17", "c2x", "gnu2x", "iso9899:199409", "c94", "gnu94",
                ""):
        r = _run(["ppdefs", std])
        assert r.returncode == 0, "ppdefs %s FAILED:\n%s" % (std, r.stdout)
        got = r.stdout.decode("utf-8").splitlines()
        want = _expected_defs(std)
        assert got == want, (
            "predefines drift for -std=%r:\n only-C %r\n only-er %r"
            % (std, [x for x in got if x not in want][:5],
               [x for x in want if x not in got][:5]))


def test_generator_single_source():
    """The EXTENDED generator is the ONE macro table: re-running it
    reproduces blcc/pp_predefines_data.py byte-identical (the era engine
    keeps its face) AND c/data/predefines.inc byte-identical (the C
    engine's table). A drift on either face is a second source."""
    gen = os.path.join(REPO, "scripts", "gen_predefines_table.py")
    r = subprocess.run([sys.executable, gen], capture_output=True,
                       text=True, cwd=REPO, timeout=300)
    assert r.returncode == 0, "generator FAILED:\n" + r.stderr
    committed = open(os.path.join(REPO, "blcc", "pp_predefines_data.py"),
                    "rb").read()
    assert r.stdout.encode("utf-8") == committed, \
        "generator output drifted from the committed Python table"
    inc_tmp = os.path.join(str(os.curdir), ".tmp", "T4-inc-check.inc")
    os.makedirs(os.path.dirname(inc_tmp), exist_ok=True)
    r2 = subprocess.run([sys.executable, gen, "--inc-out", inc_tmp],
                        capture_output=True, text=True, cwd=REPO, timeout=300)
    assert r2.returncode == 0, "generator --inc-out FAILED:\n" + r2.stderr
    inc_committed = open(os.path.join(REPO, "c", "data", "predefines.inc"),
                        "rb").read()
    assert open(inc_tmp, "rb").read() == inc_committed, \
        "generator .inc output drifted from the committed C table"


# ---- deps face (the §4.3 resolver events, era depfile.py law) -------------

def test_dep_events_match(tmp_path):
    _build()
    _write(tmp_path, "sysdir/sh.h", "int sys_h;\n")
    _write(tmp_path, "dh.h", "int d_h;\n")
    path = _write(tmp_path, "dp.c",
                  '#include "dh.h"\n#include <sh.h>\nint v;\n')
    inc = [str(tmp_path)]
    isys = [str(tmp_path / "sysdir")]
    erc, _, _, edeps = _oracle(path, inc=inc, isystem=isys,
                               du=[("D", a) for a in PINS])
    assert erc == 0
    r = _run(["ppdeps", path] + ["-I", inc[0], "-isystem", isys[0],
                                 "-D", PINS[0], "-D", PINS[1]])
    assert r.returncode == 0, r.stdout.decode("utf-8", "replace")
    got = [tuple(l.split()[1:]) for l in
           r.stdout.decode("utf-8").splitlines()]
    want = [(sp.encode("utf-8").hex(), str(1 if sysh else 0))
            for (sp, sysh) in edeps]
    assert got == want, "dep-event drift:\n got %r\nwant %r" % (got, want)


# ---- (c) §4.9 subset greps + hygiene ---------------------------------------

def test_named_preproc_files_exist():
    _build()
    for rel in NAMED:
        assert os.path.isfile(os.path.join(REPO, rel)), (
            "§3 PREPROC row names it, it does not exist: " + rel)


def test_c_subset_no_libc_no_malloc_greps():
    # §4.9(b)/(c) greps over the T4 file set (the T2/T3 banned face).
    banned = ("#include <", "malloc", "calloc", "realloc", "free(",
              "printf", "float ", "double ", "memcmp", "memcpy(",
              "sizeof ", "__int128 ")
    for rel in NAMED:
        if rel == "c/data/predefines.inc":
            continue  # generated pure data (§4.9 exemption)
        path = os.path.join(REPO, rel)
        if not os.path.isfile(path):
            continue  # the existence test reports the miss; no double-fail
        text = open(path, encoding="utf-8").read()
        for bad in banned:
            assert bad not in text, "%s uses out-of-subset %r" % (rel, bad)


def test_c_file_hygiene_400_cap():
    # coding-discipline: ≤400 lines, or a header `reason:` line (which
    # SCHEDULES the split — named in the line itself).
    for rel in NAMED:
        if not rel.endswith((".c", ".h")):
            continue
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
    # c/build/test_main's exit code IS its verdict (T1 harness law); the
    # T4 pp_checks() block rides the same face.
    _build()
    r = _run()
    out = r.stdout.decode("utf-8", "replace")
    assert r.returncode == 0, "C harness FAILED:\n" + out
    assert "TEST_MAIN-OK\n" in out, "harness OK marker missing:\n" + out
