"""M4b WAVE 5 COMMIT-2 (card 12957 / MC 12404.2.181) — EMITTER-SEAM:
the WHG-B class-C label law EXTENDED to the constant-dispatched switch
drop path (blcc/codegen.py `_switch_const`).

THE BUG (own-hands .s truth, base ab50f9d): `_switch_const` indexed
the flattened marker list with a WALK-VISIT COUNTER (`mi`) while the
dispatch selection `sel` indexes the FLATTENED SOURCE-ORDER list from
`_switch_marks`. The parser nests a stacked label group — `case 1:
case 2: case 4: A; break;` is Case(1).stmt=Case(2), Case(2).stmt=
Case(4) — and the walk's dead-arm `continue` ("dead arm: label AND
body") skipped the whole nested chain. When the SELECTED arm sits
inside that chain (the census face: virtio_blk's folded
`switch (sizeof(...))` ×12), its minted label is never DEFINED while
the forward `jmp <sel label>` was already emitted, and the matched
arm BODY vanishes with it — a dangling `.Lcase_*` relocation in an
object that -c accepts and NO universe can link (m4-way-sims.md §3:
`.L` names defined = 0 in census/lab/System-map; a stub cannot export
them; the whole-census bundle link returns rc=1 naming 12/12). The
counter desync ALSO mis-classes later markers (Default visited at
count 1 against marks index 3) — same one mechanism.

THE FIX (same walk, not a new one): markers are identified by IDENTITY
(`{id(nd): i for i, (_k, nd) in enumerate(marks)}`), and the dead-arm
`continue` descends the marker CHAIN first (`dead_markers`) — a dead
arm's BODY stays dead, but a nested marker is still a marker: the
walk must reach the sel marker so its label is DEFINED and its arm
emitted (fall-in reaches it ONLY through that label; bodies under
dead markers stay unreachable text never executed). WHG-B class-C
law, verbatim posture: every minted label is DEFINED-or-NEVER-
REFERENCED at the end of the dispatch. Universe: only the constant
dispatch path changes; the runtime compare chain (non-foldable
control) is UNTOUCHED (row l05 pairs it).

RED-FIRST at base ab50f9d (logs/battery2-red-base.log): l01/l02/l03/
l06 are the NAMED RED legs (dangling `.L*` reloc — the object cannot
link, and the arm body is missing); l04/l05/l07 are green-at-base
controls that MUST stay green (total-drop posture keeps zero `.L`
references; runtime chain posture untouched; simple non-nested folded
switch byte-stable).
"""
import os
import re
import subprocess
import sys

import pytest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)
TMP = os.environ.get("M4WBA2_TMP") or "/dev/shm/m4wba2"
GCC_REC = ["-std=gnu89", "-Os", "-mno-sse", "-mno-sse2", "-mno-80387",
           "-fno-stack-protector", "-fno-pic"]

# the exact census shape (virtio_blk's virtio_cread ×12): a folded
# constant switch whose SELECTED arm lives inside a stacked label
# chain, inside a ({...}) group inside a do/while — the group wrapper
# kept at stub scale by the StmtExpr legs.
SW = """
int st;
int rd(void){ int v = 0; do { ({ switch (4) { case 1: case 2:
case 4: v = 4 * 7; break; default: v = -1; } 1; }); } while (0);
return v; }
int answer(void){ return rd() + 1; }
int main(void){ return answer(); }
"""


def _side(name, src, want_link=True):
    os.makedirs(TMP, exist_ok=True)
    c = os.path.join(TMP, name + ".c")
    with open(c, "w") as fh:
        fh.write(src)
    o = os.path.join(TMP, name + ".blcc.o")
    rb = subprocess.run([sys.executable, "-m", "blcc", "-c", c, "-o", o],
                        capture_output=True, text=True,
                        env=dict(os.environ, PYTHONPATH=REPO), cwd=REPO)
    assert rb.returncode == 0, rb.stderr[:400]
    objr = subprocess.run(["objdump", "-dr", o], capture_output=True,
                          text=True).stdout
    # CLASS-C LAW: no relocation may name a `.L` label — a `.L` symbol
    # is LOCAL-FORM: no symtab entry, no universe defines one, the
    # link SCREAMS (m4-way-sims.md §3 universe rows).
    dangling = re.findall(r"R_X86_64_\S+\s+\.L\S+", objr)
    gx = bx = None
    if want_link:
        gexe = os.path.join(TMP, name + ".gcc")
        rg = subprocess.run(["gcc", "-no-pie"] + GCC_REC + [c, "-o", gexe],
                            capture_output=True, text=True)
        assert rg.returncode == 0, rg.stderr[:400]
        gx = subprocess.run([gexe], capture_output=True,
                            timeout=60).returncode
        l = subprocess.run(["gcc", "-no-pie", "-o", o + ".bin", o],
                           capture_output=True, text=True)
        assert l.returncode == 0, ("class-C: object must link — dangling "
                                   ".L refs %s\n%s" % (dangling[:4],
                                                       l.stderr[:300]))
        bx = subprocess.run([o + ".bin"], capture_output=True,
                            timeout=60).returncode
    return objr, dangling, gx, bx


SRC = {
    # -- the exact folded-chain shape: sel nested inside a dead chain --
    "l01_nested_chain_sel": (
        SW, True),
    "l02_default_via_chain": (          # control selects default, with
        # a dead stacked chain ahead of it
        """int st;
int rd(void){ switch (9) { case 1: case 2: case 4: return 7;
default: return -1; } }
int answer(void){ return rd() + 2; }
int main(void){ return answer(); }""",
        True),
    "l03_chain_in_group_live_body": (   # matched-arm BODY must ride:
        # exit code measures it (missing arm body = 0, correct = 29)
        """int f3(void){ int v = 0; switch (2) { case 1: case 2:
v = 29; break; default: v = -1; } return v; }
int answer(void){ return f3(); }
int main(void){ return answer(); }""",
        True),
    "l06_fallthrough_match": (          # nested chain, NO break: the
        # cascade must continue into the later arm (C semantics)
        """int f6(void){ int v = 0; switch (4) { case 1: case 2:
v += 3; case 4: v += 4; break; default: v = -1; } return v; }
int answer(void){ return f6(); }
int main(void){ return answer(); }""",
        True),
    # -- controls: green at base, must stay green --------------------
    "l04_nomatch_nodefault_totaldrop": (
        """int f4(int c){ switch (1) { case 2: case 3: return 5; }
return 4; }
int answer(void){ return f4(1); }
int main(void){ return answer(); }""",
        True),
    "l05_runtime_control_untouched": (  # non-foldable: the shipped
        # compare chain posture, byte-law untouched
        """int st5;
int f5(int c){ switch (c) { case 1: case 2: return 5;
case 4: return 6; default: return -1; } }
int answer(void){ return f5(st5 + 1); }
int main(void){ return answer(); }""",
        True),
    "l07_simple_folded_byte_stable": (  # non-nested folded switch: the
        # identity map returns the SAME indices — posture preserved
        """int f7(void){ int v = 0; switch (2) { case 1: v = 1;
break; case 2: v = 2; break; default: v = -1; } return v; }
int answer(void){ return f7(); }
int main(void){ return answer(); }""",
        True),
}


@pytest.mark.parametrize("row", sorted(SRC))
def test_w5_seam(row):
    src, want_link = SRC[row]
    objr, dangling, gx, bx = _side(row, src, want_link)
    assert not dangling, (row, "class-C law: `.L` label references must "
                          "be defined-or-never-referenced", dangling[:6])
    if want_link:
        assert gx == bx, (row, "exit-code parity vs gcc-REC twin", gx, bx)
