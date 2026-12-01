r"""M4-CLOSE W7 {PP-PASTE} (MC 12404.2.187 / card 12974, base 25e5465).
THE EMPTY-LEFT `##` PASTE LAW.

Every quiet expectation below was MEASURED against the live oracle (gcc 11.4
-E) at this card — .tmp/m4-w7-build/logs/paste-oracle.txt rows m01..m15 —
never from blcc. RED-first captures: .tmp/m4-w7-build/logs/paste-battery-red-
base.txt (rows 2-6 fail at 25e5465 bytes; row 6 is SILENT at base: rc equal,
tokens wrong).

THE DEFECT (the 8 net units of sims card 12972 §A3, probe family `pasting X
and X does not give a valid preprocessing token,`): a parameter adjacent to
`##` that expands to NOTHING is the EMPTY OPERAND (C11 6.10.3.4p4) — the
paste must emit the right operand ALONE. The base cursor instead popped the
last EMITTED token and pasted with THAT:

  include/net/ipv6.h _DEVINC/_DEVUPD spell `mod##SNMP_INC_STATS64(...)` and
  the no-underscore macro (IP6_INC_STATS, ICMP6_INC_STATS, IP6_UPD_PO_STATS)
  passes mod EMPTY. If the paste sits at body start, out is empty and the
  shipped no-op branch already answered RIGHT (rows 1, 7, 8 — pinned here so
  the law can never regress them). Mid-body the pop grabbed `)` or `;` and
  the join was invalid -> false LOUD (rows 2-4; the 8 probe REDs); if the
  grabbed token joined VALIDLY (an identifier), the paste SILENTLY fused
  two tokens (row 6: gcc `v F(1)`, base `vF(1)`).

  The law changes behavior ONLY where the token before `##` is a parameter
  mapped to an empty expansion. An accepted (rc 0) stream cannot have fired
  a LOUD form; a SILENT form requires a live empty-arg paste invocation in
  an already-gcc-expanded .i — the 630/630 object byte-identity harvest at
  this card's tip PROVES the blast empty (m4-w7-build.log), and rc-identity
  706/706 pins every stream's fate.
"""
import os
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from test_pp_differential_m1 import norm, PINS      # noqa: E402  (SHIPPED)
from test_regress_m1c5 import diff_snippet, loud_pair, write  # noqa: E402


def gcc_run(args):
    return subprocess.run(["gcc", "-E"] + args, capture_output=True,
                          text=True, timeout=120)


def blcc_run(args):
    env = dict(os.environ, PYTHONPATH=REPO)
    return subprocess.run([sys.executable, "-m", "blcc", "-E"] + args,
                          capture_output=True, text=True, timeout=120,
                          env=env)


# ---- rows 1/3/5 kernel-shape quiet pairs (oracle m01/m03/m09/m15) ---------

def test_w7_empty_param_paste_at_body_start(tmp_path):
    # m01: body-start empty-left paste — ALREADY correct at base; pinned so
    # the new law cannot regress the shipped no-op branch.
    diff_snippet(tmp_path, """
#define SNMP_INC_STATS64(a, b) stats_add(a, b)
#define _DEVINC(statname, mod, field) mod##SNMP_INC_STATS64(statname, field)
int f(void) { _DEVINC(ipv6_statistics, , in_receives); return 0; }
""")


def test_w7_empty_param_paste_mid_body_semicolon(tmp_path):
    # m02/m14: mid-body empty left — base popped ';' / ')' and died LOUD on
    # a FALSE pair (the 8 probe REDs); oracle QUIET: right operand alone.
    diff_snippet(tmp_path, """
#define TAIL(x) t(x)
#define P(mod, x) do { head(x); mod##TAIL(x); } while (0)
void f(void) { P(, 1); }
""")
    diff_snippet(tmp_path, """
#define W(mod, x) (q) mod##F(x)
void g(void) { W(, 1); }
""")


def test_w7_empty_param_paste_statement_expr_kernel_shape(tmp_path):
    # m09: include/net/ipv6.h _DEVUPD VERBATIM shape (both statements share
    # the empty mod) + the basefield##PKTS right-operand paste stays exact.
    diff_snippet(tmp_path, """
#define SNMP_UPD_PO_STATS(mib, basefield, addend) upd(mib, basefield##PKTS, addend)
#define _DEVUPD(net, statname, mod, field, val)                      \\
({                                                                  \\
    int *_idev = (void *)0;                                         \\
    if (_idev)                                                      \\
        mod##SNMP_UPD_PO_STATS(_idev, field, (val));                \\
    mod##SNMP_UPD_PO_STATS((net)->mib.statname##_statistics, field, (val)); \\
})
struct s { struct { long in_pkts, in_octets; } mib; };
void f(struct s *net) { _DEVUPD(net, ipv6, , IPSTATS_MIB_IN, 1); }
""")


def test_w7_nonempty_paste_still_joins(tmp_path):
    # m15: the __-spelling control — non-empty operand still JOINS (one
    # token). The law must never split what base joined correctly.
    diff_snippet(tmp_path, """
#define F(x) f_(x)
#define __F(x) sf_(x)
#define W(mod, x) w mod##F(x)
void g(void) { W(__, 1); W(, 2); }
""")


def test_w7_empty_left_silent_join(tmp_path):
    # m13 SILENT AT BASE (rc 0 BOTH, tokens differ): base fused `v` with `F`
    # by pasting with the EMITTED token. RED-first as a TOKEN mismatch, not
    # an rc flip — the silent class is exactly what an rc-only screen hides.
    diff_snippet(tmp_path, """
#define W(mod, x) v mod##F(x)
void g(void) { W(, 1); }
""")


def test_w7_empty_left_ppnum_and_operators(tmp_path):
    # m04/m05/m06: empty left + pp-number / '+' / '%' right stays QUIET
    # (the result IS the right operand — a valid token standing alone).
    diff_snippet(tmp_path, "#define E1(mod) mod##42\nint v = E1( );\n")
    diff_snippet(tmp_path, "#define E2(mod) mod##+\nint v = 1 E2( ) 2;\n")
    diff_snippet(tmp_path, "#define E3(mod) mod##%\nint v = 7 E3( ) 2;\n")


def test_w7_empty_right_and_both_quiet(tmp_path):
    # m07/m08: empty RIGHT and empty-both stay QUIET (shipped posture,
    # pinned against the new branch).
    diff_snippet(tmp_path, "#define E4(mod) +##mod\nint v = 1 E4( ) 0;\n")
    diff_snippet(tmp_path, "#define E5(mod) mod##mod\nint v;\nE5( )\n;\n")


def test_w7_invalid_joins_stay_loud(tmp_path):
    # The M1-c5 matrix boundary UNMOVED: a NON-empty invalid join still
    # errors BOTH sides naming the operands. The new law is not a laxing.
    loud_pair(tmp_path, "#define L1(a, b) a##b\nint v = L1(%, -);\n",
              "does not give a valid preprocessing token")
    loud_pair(tmp_path, "#define L2(a, b) a##b\nint v = L2(1, +);\n",
              "does not give a valid preprocessing token")


def test_w7_comma_swallow_matrix_unmoved(tmp_path):
    # GNU `, ## __VA_ARGS__` idiom (the adjacent posture this law walks
    # past: the token before ## there is a COMMA, not a parameter).
    diff_snippet(tmp_path, """
#define C(fmt, args...) printf(fmt, ##args)
void f(void) { C("x"); C("x%d", 1); }
""")
