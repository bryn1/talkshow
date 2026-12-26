r"""M8 T2 (MC 13792 / T2, record card 13823) — the C FOUNDATION gate.

Faces pinned here (DESIGN-v2 §3 FOUNDATION row + §4.1 interfaces, PLAN-v2 §T2):
 (a) ARENA ownership — bump allocator, no free anywhere (the §4.1/§4.9 law:
     the arena is the fleet's ONE allocation mechanism in C; exhaustion is
     the §4.1 ICE-diag+halt contract, the ICE line shape ported from the
     blcc/driver.py:288 belt: `path:0:0: phase: internal compiler error,
     found 'Type: msg'`, rc 2 tier).
 (b) DIAGNOSTIC formatting — byte-exact vs the ported era law: the
     blcc/lex_model.py DiagError format string ("{}:{}:{}: {}: {}, found
     '{}'") + the driver.py stderr channel (each diagnostic = message +
     "\n"). The expected bytes here are produced BY THE ERA ORACLE (import
     DiagError) — the C emitter is compared against the Python face, not a
     re-typed copy of it.
 (c) SOURCE offsets — BlccSrc {text,len,path} via blcc_source_read: exact
     len, arena-owned text buffer (NUL at [len]), path field arena-copied
     (ownership rule: nothing returned points outside the caller's arena),
     missing file = rc 2 + `source:` diagnostic.
 (d) ARGV — joined vs separate operands and the §4.1 mode-arity law:
     -E/-c/link-one take exactly one input (0 or ≥2 LOUD rc 2), -c and
     --link-static REQUIRE -o, --link-static inputs are .o-ONLY (any other
     operand is LOUD rc 2 naming the offending operand). rc law 0/2/3:
     argv_parse answers 0 or 2 only.
The C unit checks run IN-PROCESS in c/build/test_main (the T1 harness —
"Every later T-wave extends this harness for its own module", c/src/
test_main.c:6); the dev-host Makefile build (gcc 11.4, SEEDING-host
furniture — the final path never uses it) is the ONLY build mechanism.
ZERO skips: every leg runs on this host.
"""
import os
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)
from blcc.lex_model import DiagError                                   # noqa: E402

C_DIR = os.path.join(REPO, "c")
BUILD = os.path.join(C_DIR, "build")
TEST_MAIN = os.path.join(BUILD, "test_main")

# The §4.1 FOUNDATION file set (§3 row — files not named never exist).
NAMED = [
    "c/include/blcc/blcc.h", "c/include/blcc/arena.h",
    "c/include/blcc/diagnostic.h", "c/include/blcc/source.h",
    "c/include/blcc/argv.h", "c/src/context.c", "c/src/arena.c",
    "c/src/diagnostic.c", "c/src/source.c", "c/src/argv.c",
]

# §4.1 ICE-diag+halt line, emitted byte-exact on arena exhaustion. The
# era belt shape is "{in_path}:0:0: {phase}: internal compiler error,
# found '{Type}: {msg}'" (driver.py:288); the arena carries no in_path
# (the §4.1 signatures pin none) — reading stated in T2 evidence: the
# path field is the engine sentinel "blcc", phase "arena".
ICE_BYTES = ("blcc:0:0: arena: internal compiler error, found "
             "'BlccArena: arena exhausted'\n").encode("utf-8")

# The §8 diagnostic pair the C harness emits in `diag` mode; the expected
# bytes are the ERA ORACLE's own rendering (DiagError + driver.py's
# str(exc) + "\n" stderr law), never a retyped literal.
ORACLE_DIAG_BYTES = (
    str(DiagError("lex", "k.c", 12, 5, "expected ';'", "=")) + "\n"
    + str(DiagError("sema", "t.c", 1, 2,
                    "cannot define the builtin '%s' in LINK mode (\u00a76)"
                    % "strlen", "<eof>")) + "\n").encode("utf-8")


def _build():
    """DEV-HOST build only (c/Makefile header): VM350 gcc 11.4, a SEEDING
    -host act — never the final path (PLAN-v2 §SEEDING)."""
    r = subprocess.run(["make", "-C", C_DIR], capture_output=True,
                       text=True, timeout=300)
    assert r.returncode == 0, "c/Makefile build FAILED:\n" + r.stdout + r.stderr


def _run(args=()):
    r = subprocess.run([TEST_MAIN] + list(args), capture_output=True,
                       timeout=60)
    return r


# ---- Step 1 RED legs: the named file set + the §4.9 subset greps --------

def test_named_foundation_files_exist():
    _build()
    for rel in NAMED:
        assert os.path.isfile(os.path.join(REPO, rel)), (
            "§3 FOUNDATION row names it, it does not exist: " + rel)


def test_c_subset_no_libc_no_malloc_greps():
    # §4.9(b)/(c) greps over the T2 file set: no libc include, no
    # malloc/calloc/realloc/free, no libc stdio, no FP spellings. (The
    # §4.9 census rows for every c/ file land in T2-evidence.md; this leg
    # is the mechanical guard that keeps them true.)
    banned = ("#include <", "malloc", "calloc", "realloc", "free(",
              "printf", "float ", "double ", "memcmp", "memcpy(")
    for rel in NAMED:
        path = os.path.join(REPO, rel)
        if not os.path.isfile(path):
            continue  # the existence test reports the miss; no double-fail
        text = open(path, encoding="utf-8").read()
        for bad in banned:
            assert bad not in text, "%s uses out-of-subset %r" % (rel, bad)


# ---- (a)+(b)+(c)+(d): the in-process harness verdict --------------------

def test_foundation_checks_green():
    # c/build/test_main's exit code IS its verdict (T1 harness law): all
    # arena-ownership / diag byte-law / source-offset / argv-arity CHECKs
    # pass and it prints the OK marker.
    _build()
    r = _run()
    out = r.stdout.decode("utf-8", "replace")
    assert r.returncode == 0, "c foundation harness FAILED:\n" + out
    assert "TEST_MAIN-OK\n" in out, "harness OK marker missing:\n" + out


def test_diag_format_matches_era_oracle_bytes():
    # `diag` mode emits ONE §8 pair on stderr; the bytes must equal the
    # era DiagError renderings byte-for-byte (incl. the §-sign UTF-8).
    _build()
    r = _run(["diag"])
    assert r.returncode == 0, "diag mode must exit 0, got %d\n%s" % (
        r.returncode, r.stderr.decode("utf-8", "replace"))
    assert r.stderr == ORACLE_DIAG_BYTES, (
        "§8 format drift vs the ported era law:\n got %r\nwant %r"
        % (r.stderr, ORACLE_DIAG_BYTES))


def test_arena_ice_halt_rc_law():
    # `ice` mode: allocate past the cap — the §4.1 contract is ICE-diag
    # +halt: the pinned line on stderr, process exit rc 2 (rc law 0/2/3,
    # driver.py: the §8 ICE belt is exit-2 tier, never 0, never 3).
    _build()
    r = _run(["ice"])
    assert r.stderr == ICE_BYTES, (
        "arena ICE diagnostic drift:\n got %r\nwant %r"
        % (r.stderr, ICE_BYTES))
    assert r.returncode == 2, (
        "ICE-halt must exit rc 2 (rc law 0/2/3), got %d" % r.returncode)
