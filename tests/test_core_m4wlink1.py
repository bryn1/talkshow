r"""M4-CLOSE W-LINK-1 COMMIT-1 (card 13198 / MC 12404.2.224) — the
WEAK-BINDING FIDELITY wave: blcc's emitted symbol BINDINGS mirror gcc's,
so the final vmlinux link sees the same duplicate-merge posture as the
control build (the W17 sweep's S-LINKFATE table: 87/121 WEAK-LOSS entries
where gcc emits WEAK and blcc emitted STRONG — WHG-B fold-legal pairs that
turned FATAL in blcc's own universe).

THE ENGINE CHANGE (measurements in the LEDGER row + the card):
  * blcc/parser.py `_skip_gnu_attrs` — `weak` moves from the PARSE+DROP
    class to a CAPTURED binding marker `("weak", None)` on the shipped
    sink rail (the `used` idiom: every other owner filters by name).
    The SAME row's oattr name-filter rides `weak` into fd/vd attrs —
    the ONE capture rail, pinned by oh1.
  * blcc/codegen.py — the THREE binding homes (fn head, external object,
    alias `.set`) answer the mark with the MEASURED gcc emission:
    `.weak name` and NO `.globl` (own-hands probe: the weak mark carries
    the global binding; nm answers W/V). A strong twin then MERGES at
    link (the kernel override model: cond_syscall stubs, cpu_show_*,
    pcibios_*, arch_* defaults — ALL definition-side spellings in 5.10).

NAMED, NOT SILENT:
  * weak `V` vs blcc `W` for WEAK DATA: gcc answers V (STT_OBJECT), blcc's
    object symbols carry no .type (the pre-existing NOTYPE rail — the
    strong letters D/B/R match through section alone, and they keep
    matching). The BINDING CLASS is the law this wave owns; both sides
    answer WEAK. t03 pins the measured pair honestly.
  * `weak__` (gcc: "weak__ attribute ignored" rc0 + STAYS STRONG; blcc's
    underscore-strip answers WEAK): 0 sites in the 5.10 tree (measured)
    and 0 in the corpus — pre-existing over-match of the shipped strip
    rail, UNMOVED here, named.
  * static + weak: gcc rc1 "weak declaration of 'x' must be public"
    (measured twin); 0 in-universe sites (the one grep hit is a symbol
    NAME containing 'static'). blcc keeps rc0 with the mark inert (a
    local strong `t`) — no new refusal, h02.
  * asm `.weak`/`.set` (file-scope TopAsm, the compat_sys_* family):
    ALREADY faithful at base — h04 pins it, this wave does not touch the
    #APP verbatim path.
  * weak PROPAGATION via a prototype (the ONE parity residual,
    arch_perf_update_userpage 86/87 + 122/123): gcc carries `__weak` from
    the extern PROTOTYPE onto a plain later definition; blcc captures at
    the definition site (T there). Link FATE and VALUE stay at parity
    (the fold merges; t07 measures both ends); the attribute-inheritance
    door is a FUTURE wave, stated never hidden.

RED-FIRST at base 58a8f45 (measured face logs/batt-wlink1-REDBASE.txt:
11F/5P): the binding legs t01/t02/t03/t04/t05/t06/t07 FAIL at base (T/D/B
where gcc answers W/V and the two-object link is a FATAL duplicate); h03
(the no-coemission emission form) and h06 (the coexisting marked rails)
ride the TIP law and fail at base too; oh1/oh2 FAIL at base (the tip texts
do not exist yet). The both-end hold legs h01/h02/h04/h05 + pin01 are
GREEN at base AND tip — the honest witnesses that strong stays strong,
local stays local, the #APP `.weak`/`.set` rail and the §2.8 declaration
law are UNMOVED. At tip ALL 16 legs GREEN.
"""
import os
import re
import subprocess
import sys

import pytest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)

REC_GCC = ["gcc", "-std=gnu89", "-Os", "-mno-sse", "-mno-sse2",
           "-mno-80387", "-fno-stack-protector", "-fno-pic"]

# The census class law (nmcensus lineage): these nm LETTERS bind WEAK.
WEAK_CLASS = set("WVvw")


def _cc(src, tag, tmp_path, kind="blcc"):
    c = os.path.join(str(tmp_path), tag + ".c")
    with open(c, "w") as fh:
        fh.write(src)
    if kind == "gcc":
        obj = os.path.join(str(tmp_path), tag + ".gcc.o")
        cmd = REC_GCC + ["-c", c, "-o", obj]
        env = None
    else:
        obj = os.path.join(str(tmp_path), tag + ".blcc.o")
        cmd = [sys.executable, "-m", "blcc", "-c", c, "-o", obj]
        env = {"PYTHONPATH": REPO, "PATH": "/usr/bin:/bin", "LC_ALL": "C"}
    r = subprocess.run(cmd, capture_output=True, text=True, cwd=REPO,
                       env=env, timeout=600)
    return r, obj


def _nm(obj):
    """symbol -> nm LETTER (letters, not offsets — the §6 parity key)."""
    out = subprocess.run(["nm", obj], capture_output=True,
                         text=True).stdout
    d = {}
    for ln in out.splitlines():
        p = ln.split()
        if len(p) == 2 and p[0] in "Uw":
            d[p[1]] = p[0]
        elif len(p) >= 3 and p[0][:1].isdigit():
            d[p[-1]] = p[-2]
    return d


def _asm(src, tag, tmp_path):
    c = os.path.join(str(tmp_path), tag + ".c")
    with open(c, "w") as fh:
        fh.write(src)
    obj = os.path.join(str(tmp_path), tag + ".asm.o")
    r = subprocess.run([sys.executable, "-m", "blcc", "-c", "--emit-asm",
                        c, "-o", obj], capture_output=True, text=True,
                       cwd=REPO,
                       env={"PYTHONPATH": REPO, "PATH": "/usr/bin:/bin",
                            "LC_ALL": "C"}, timeout=600)
    assert r.returncode == 0, r.stderr
    return open(obj + ".s").read()   # the shipped --emit-asm sidecar law


def _link_run(objs, tag, tmp_path):
    exe = os.path.join(str(tmp_path), tag + ".link")
    r = subprocess.run(["gcc", "-no-pie"] + objs + ["-o", exe],
                       capture_output=True, text=True, timeout=600)
    if r.returncode != 0:
        return r, None
    run = subprocess.run([exe], capture_output=True, text=True, timeout=60)
    return r, run


# ---------------------------------------------------------------------------
# THE BINDING LEGS — RED-first at base (the weak mark was STRIPped).
# ---------------------------------------------------------------------------

def test_wlink1_t01_weak_fn_def_letter_pair(tmp_path):
    # THE binding law at its smallest: a `__attribute__((weak))` function
    # definition. gcc emits `.weak wf`, nm answers W; blcc-at-base answers
    # T (the W17 table's class). At tip: W, the measured gcc form.
    src = "__attribute__((weak)) int wf(void) { return 1; }\n"
    br, bo = _cc(src, "t01", tmp_path)
    assert br.returncode == 0, br.stderr
    gr, go = _cc(src, "t01", tmp_path, kind="gcc")
    assert gr.returncode == 0, gr.stderr
    assert _nm(go)["wf"] == "W", "gcc truth:\n" + subprocess.run(
        ["nm", go], capture_output=True, text=True).stdout
    assert _nm(bo)["wf"] == "W", \
        "blcc WEAK-definition letter (the W17 WEAK-LOSS class):\n" + \
        subprocess.run(["nm", bo], capture_output=True, text=True).stdout


def test_wlink1_t02_link_fate_fold_pair(tmp_path):
    # THE wave's behavior: the WHG-B fold at a REAL link. TU-A carries a
    # WEAK stub def (the cond_syscall posture), TU-B the strong override;
    # both objects blcc-built, gcc orchestrates the link. AT BASE the
    # link is a FATAL duplicate definition (blcc made both STRONG — the
    # S-LINKFATE FATAL class); AT TIP it MERGES (weak+strong folds to the
    # strong) and the program RETURNS THE STRONG VALUE. gcc-compiled twin
    # links and answers the same exit value (VALUE PARITY).
    a = ("__attribute__((weak)) int foo(void) { return 1; }\n")
    b = ("int foo(void) { return 100; }\n"
         "int main(void) { return foo() == 100 ? 0 : 1; }\n")
    ra, ao = _cc(a, "t02a", tmp_path)
    rb, bo = _cc(b, "t02b", tmp_path)
    assert ra.returncode == 0 and rb.returncode == 0
    r, run = _link_run([ao, bo], "t02", tmp_path)
    assert r.returncode == 0, \
        "blcc weak+strong MUST fold at link (base face: multiple " \
        "definition):\n" + r.stderr
    assert run.returncode == 0, "the strong override wins the fold"
    ga, ao_g = _cc(a, "t02a", tmp_path, kind="gcc")
    gb, bo_g = _cc(b, "t02b", tmp_path, kind="gcc")
    assert ga.returncode == 0 and gb.returncode == 0
    rg, rung = _link_run([ao_g, bo_g], "t02g", tmp_path)
    assert rg.returncode == 0 and rung.returncode == 0, rg.stderr or ""
    assert run.returncode == rung.returncode, "fold VALUE blcc==gcc"


def test_wlink1_t03_weak_data_def_class_pair(tmp_path):
    # WEAK DATA: gcc answers V (weak STT_OBJECT); blcc answers W — the
    # BINDING CLASS (weak) is the parity law (NAMED letter fact: blcc
    # object symbols ride the shipped no-.type NOTYPE rail; its strong
    # letters D/B/R match gcc through the section; see header). At base
    # blcc answers the STRONG class D — the wave's loss.
    src = "__attribute__((weak)) int wdat = 5;\nint main(void){return 0;}\n"
    br, bo = _cc(src, "t03", tmp_path)
    assert br.returncode == 0, br.stderr
    gr, go = _cc(src, "t03", tmp_path, kind="gcc")
    assert gr.returncode == 0, gr.stderr
    g = _nm(go)["wdat"]
    b = _nm(bo)["wdat"]
    assert g == "V", "gcc truth (nm -V line):\n" + subprocess.run(
        ["nm", go], capture_output=True, text=True).stdout
    assert b in WEAK_CLASS, \
        "blcc weak-data definition binds WEAK (class parity): got %r" % b


def test_wlink1_t04_weak_alias_pair(tmp_path):
    # `__weak __alias(...)` (blake2s-generic's shape, 5.10 in-universe):
    # gcc emits `.weak alias` + `.set`; nm W. Base blcc: the §6 alias
    # block emitted `.globl`+`.set` = STRONG. The §6 law stands: the
    # alias rides `.set`, never a second body; the BINDING follows the
    # alias' own declaration.
    src = ("int target(void) { return 7; }\n"
           "__attribute__((weak)) int aliasfn(void) "
           "__attribute__((alias(\"target\")));\n")
    br, bo = _cc(src, "t04", tmp_path)
    assert br.returncode == 0, br.stderr
    gr, go = _cc(src, "t04", tmp_path, kind="gcc")
    assert gr.returncode == 0, gr.stderr
    assert _nm(go)["aliasfn"] == "W"
    assert _nm(bo)["aliasfn"] == "W", \
        "weak alias binds WEAK (.set + .weak, gcc form):\n" + \
        subprocess.run(["nm", bo], capture_output=True,
                       text=True).stdout


def test_wlink1_t05_cond_syscall_shape_run_pair(tmp_path):
    # THE kernel form VERBATIM in shape (5.10 syscall-wrapper config, the
    # table's 26-entry sys_ni cluster): a WEAK stub definition calling the
    # shared ni stub + a strong real definition in another TU + a compat
    # asm `.weak`/`.set` alias riding the ALREADY-faithful #APP rail.
    # blcc-built weak TU + blcc-built strong TU + main; gcc orchestrates
    # the link. Base: FATAL duplicate; tip: MERGE, strong wins, the
    # compat alias resolves WEAK onto the ni stub. gcc twin answers the
    # same values.
    ni = ("long sys_ni_syscall(void) { return -38; }\n"
          "__attribute__((weak)) long sys_mlock(void) "
          "{ return sys_ni_syscall(); }\n"
          "asm(\".weak compat_sys_mlock\\n\\t\" "
          "\".set compat_sys_mlock,sys_ni_syscall\");\n")
    real = ("long sys_mlock(void) { return 0; }\n"
            "extern long sys_ni_syscall(void);\n"
            "extern long compat_sys_mlock;\n"
            "int main(void) { if (sys_mlock() != 0) return 1; "
            "if ((long)&compat_sys_mlock == (long)sys_ni_syscall) "
            "return 0; return 2; }\n")
    rn, no = _cc(ni, "t05ni", tmp_path)
    rr, ro = _cc(real, "t05real", tmp_path)
    assert rn.returncode == 0, rn.stderr
    assert rr.returncode == 0, rr.stderr
    r, run = _link_run([no, ro], "t05", tmp_path)
    assert r.returncode == 0, \
        "cond_syscall weak + real strong MUST fold (base: multiple " \
        "definition):\n" + r.stderr
    assert run.returncode == 0, "strong wins the fold; compat alias " \
        "resolves onto the ni stub"
    rn_g, no_g = _cc(ni, "t05ni", tmp_path, kind="gcc")
    rr_g, ro_g = _cc(real, "t05real", tmp_path, kind="gcc")
    assert rn_g.returncode == 0 and rr_g.returncode == 0
    rg, rung = _link_run([no_g, ro_g], "t05g", tmp_path)
    assert rg.returncode == 0 and rung.returncode == run.returncode, \
        "VALUE PARITY: the gcc-orchestrated twin answers the same face"


def test_wlink1_t06_weak_data_fold_run_pair(tmp_path):
    # WEAK DATA at a real link: TU-A a weak tentative definition (blcc:
    # the .bss home now carries the mark), TU-B a strong initialized
    # definition; both blcc-built, gcc orchestrates. Base: FATAL; tip:
    # MERGE with the strong's value, and the program reads IT.
    a = "__attribute__((weak)) int wv;\n"
    b = ("int wv = 42;\nint main(void){ return wv == 42 ? 0 : 1; }\n")
    ra, ao = _cc(a, "t06a", tmp_path)
    rb, bo = _cc(b, "t06b", tmp_path)
    assert ra.returncode == 0 and rb.returncode == 0
    r, run = _link_run([ao, bo], "t06", tmp_path)
    assert r.returncode == 0, \
        "weak .bss def + strong def MUST fold (base face):\n" + r.stderr
    assert run.returncode == 0, "the strong initializer answers"


def test_wlink1_t07_weak_propagation_residual_named(tmp_path):
    # THE ONE NAMED PARITY RESIDUAL (arch_perf_update_userpage, 86/87 +
    # 122/123): gcc's weak attribute PROPAGATES from the `extern void
    # __weak` PROTOTYPE (perf_event.h:1609) onto a PLAIN definition in a
    # later TU (nm W); blcc CAPTURES AT THE DEFINITION SITE and answers
    # T there — a declared NAMED divergence (the attribute-inheritance
    # across-redeclarations door is a FUTURE wave: it must carry the
    # aligned/section/used propagation laws too, never a weak special
    # case). UNIVERSE LAW UNMOVED: the fold still MERGES — blcc's weak
    # literal def (W) + the strong plain def (T) at a real link resolve
    # to the strong body (rc0, VALUE 100), the gcc twin (W+W at kernel
    # link order, arch body first) resolves to the SAME body — link fate
    # and VALUE are at parity even while the arch-side LETTER is not.
    kern = ("__attribute__((weak)) int apuu(void) { return 1; }\n")
    arch = ("extern int __attribute__((weak)) apuu(void);\n"
            "int apuu(void) { return 100; }\n")
    main = ("extern int __attribute__((weak)) apuu(void);\n"
            "int main(void){ return apuu() == 100 ? 0 : 1; }\n")
    letters = {}
    objs = []
    for tag, src in (("kern", kern), ("arch", arch)):
        r, o = _cc(src, "t07" + tag, tmp_path)
        assert r.returncode == 0, r.stderr
        letters[tag] = _nm(o)["apuu"]
        objs.append(o)
    assert letters["kern"] == "W", "literal weak def binds WEAK (t01 law)"
    assert letters["arch"] == "T", \
        "NAMED residual law: prototype-carried weak does NOT propagate " \
        "to the plain definition in blcc (gcc answers W there — the " \
        "propagation door is a future wave, stated never hidden)"
    r, m = _cc(main, "t07main", tmp_path)
    assert r.returncode == 0, r.stderr
    lk, run = _link_run(objs[::-1] + [m], "t07", tmp_path)
    assert lk.returncode == 0, \
        "fold fate: W+T MUST merge at link (base: multiple def):\n" + \
        lk.stderr
    assert run.returncode == 0, "the strong body answers"
    gobjs = []
    for tag, src in (("arch", arch), ("kern", kern), ("main", main)):
        g, go = _cc(src, "t07" + tag, tmp_path, kind="gcc")
        assert g.returncode == 0, g.stderr
        if tag == "arch":
            assert _nm(go)["apuu"] == "W", \
                "gcc truth: weak PROPAGATES via the prototype"
        gobjs.append(go)
    glk, grun = _link_run(gobjs, "t07g", tmp_path)
    assert glk.returncode == 0 and grun.returncode == run.returncode, \
        "VALUE PARITY at kernel link order (arch body first both ends)"


# ---------------------------------------------------------------------------
# HOLD LEGS — honest GREEN at BOTH ends (the negatives this wave must not
# move: strong stays strong, local stays local, the faithful rails stay).
# ---------------------------------------------------------------------------

def test_wlink1_h01_strong_stays_strong_pair(tmp_path):
    # NEGATIVE LEG (the battery pins BOTH sides): a plain external
    # definition keeps `.globl`/T at base AND tip — `weak` capture must
    # not leak into unmarked symbols.
    src = "int plain(void) { return 2; }\nint main(void){return plain();}\n"
    br, bo = _cc(src, "h01", tmp_path)
    assert br.returncode == 0, br.stderr
    assert _nm(bo)["plain"] == "T", subprocess.run(
        ["nm", bo], capture_output=True, text=True).stdout
    txt = _asm(src, "h01", tmp_path)
    assert re.search(r"^\s*\.globl plain$", txt, re.M), txt
    assert ".weak plain" not in txt


def test_wlink1_h02_static_stays_local(tmp_path):
    # NEGATIVE LEG: static keeps LOCAL letters untouched (t/T law UNMOVED)
    # and static+weak stays INERT in blcc (gcc rc1 twin "must be public"
    # — 0 in-universe sites, no new refusal; header NAMED).
    src = ("static int sf(void) { return 1; }\n"
           "static __attribute__((weak)) int sfw(void) { return 2; }\n"
           "int use(void) { return sf() + sfw(); }\n")
    br, bo = _cc(src, "h02", tmp_path)
    assert br.returncode == 0, \
        "static+weak rc0 in blcc (gcc rc1 twin, 0 sites — header):\n" + \
        br.stderr
    letters = _nm(bo)
    assert letters["sf"] == "t" and letters["sfw"] == "t", \
        subprocess.run(["nm", bo], capture_output=True,
                       text=True).stdout


def test_wlink1_h03_no_globl_coemission(tmp_path):
    # The MEASURED gcc emission law: `.weak` REPLACES `.globl` (the weak
    # mark carries the global binding) — never both on one symbol.
    src = "__attribute__((weak)) int wf2(void) { return 1; }\n"
    txt = _asm(src, "h03", tmp_path)
    assert re.search(r"^\s*\.weak wf2$", txt, re.M), txt
    assert ".globl wf2" not in txt, txt


def test_wlink1_h04_asm_weak_set_rail_untouched(tmp_path):
    # The compat_sys_* family rode the file-scope asm `.weak`/`.set` rail
    # ALREADY PARITY AT BASE (W17 nm: W on both sides) — this wave does
    # not touch the #APP verbatim path: the alias still folds onto the
    # stub VALUE and answers W on both ends.
    src = ("int stub(void) { return 0; }\n"
           "asm(\".weak cal\\n\\t\" \".set cal,stub\");\n")
    br, bo = _cc(src, "h04", tmp_path)
    assert br.returncode == 0, br.stderr
    out = subprocess.run(["nm", bo], capture_output=True,
                         text=True).stdout
    ln = [l for l in out.splitlines() if l.split()[-1] == "cal"]
    assert ln and ln[0].split()[1] in WEAK_CLASS, out
    stub = out.splitlines()
    sv = [l.split()[0] for l in stub if l.split()[-1] == "stub"]
    assert sv and sv[0] == ln[0].split()[0], \
        "the .set folds the alias VALUE onto the stub:\n" + out


def test_wlink1_h05_weak_declaration_not_an_emission(tmp_path):
    # SUPERSEDED {M6o DOOR-14 LEVER-A} RETARGET-BY-NAME — the weak-binding now
    # propagates to the reference. §2.8 said a weak-attributed DECLARATION with
    # no body "emits NO symbol (reference stays a reference)" — that held while
    # the binding was LOST (blcc emitted a PLAIN `U wf3`). LEVER-A emits the
    # trailing `.weak wf3` so a weak-declared-and-CALLED name carries WEAK
    # BINDING: nm shows `w wf3` (weak-UNDEFINED — still not a definition, so
    # "not an emission" is preserved), which is EXACTLY the gcc -Os twin
    # (`w wf3`, measured this card). Same U→w class as the A8 kallsyms
    # crosswalk rows. LEAD GRANT 03:1xZ verbatim: "(2) m4wlink1::test_wlink1_h05
    # (U→w, gcc nm w wf3 identical — same class as A8 crosswalk)".
    src = ("extern int __attribute__((weak)) wf3(void);\n"
           "int ref(void) { return wf3(); }\n")
    br, bo = _cc(src, "h05", tmp_path)
    assert br.returncode == 0, br.stderr
    letters = _nm(bo)
    assert letters.get("wf3", "U") == "w", \
        "a weak-declared-and-called name carries weak binding (`w`), " \
        "gcc-twin parity; still not a definition (no `T`):\n" +\
        subprocess.run(["nm", bo], capture_output=True,
                       text=True).stdout
    assert letters.get("wf3") != "T", \
        "weak declaration must NOT define the symbol:\n" + \
        subprocess.run(["nm", bo], capture_output=True, text=True).stdout


def test_wlink1_h06_marked_rails_coexist(tmp_path):
    # The capture rail stays name-filtered: `used` + `weak` on one def
    # keeps BOTH laws (emission-forcing UNMOVED, binding WEAK); a
    # section-marked STRONG def keeps `.globl` + its section (the W2.5
    # placement law UNMOVED by this wave).
    src = ("__attribute__((used)) __attribute__((weak)) int wfu(void) "
           "{ return 0; }\n"
           "__attribute__((section(\".foo\"))) int secfn(void) "
           "{ return 1; }\n")
    br, bo = _cc(src, "h06", tmp_path)
    assert br.returncode == 0, br.stderr
    assert _nm(bo)["wfu"] in WEAK_CLASS
    assert _nm(bo)["secfn"] == "T"
    txt = _asm(src, "h06", tmp_path)
    assert re.search(r"\.section\s+\.foo", txt), txt
    assert ".globl secfn" in txt and ".weak secfn" not in txt


# ---------------------------------------------------------------------------
# PIN-GUARD + ONE-HOME witnesses.
# ---------------------------------------------------------------------------

def test_wlink1_pin01_pin_shape_sigval_param_addr_lands(tmp_path):
    # THE WALK PIN FACE (kernel/signal.c:1519:5) — M4 W18 RETARGET
    # (MC 12404.2.225, was ..._addr asserting the §5 refusal rc2): the
    # W18 WALLS-FALL wave opens the INTEGER-class union exclusion at the
    # two by-value homes; THE PIN SITE itself is the wave's target — this
    # verbatim shape now COMPILES rc0 (run-pair receipts and the minimal
    # 32-line reduction: .tmp/evidence/m4-w18-pairs/). RED-first
    # witnessed at tip bytes (.tmp/evidence/m4-w18/logs/L12-*); the
    # WALK-ALLCLEAR ceremony rides the W18 LEDGER rows.
    src = ("union wlink1_sigval { int sival_int; void *sival_ptr; };\n"
           "int wlink1_kill_pid_usb_asyncio(int sig, int errno, "
           "union wlink1_sigval addr)\n{\n\treturn sig + addr.sival_int;"
           "\n}\nint main(void) { return 0; }\n")
    c = os.path.join(str(tmp_path), "pin01.c")
    with open(c, "w") as fh:
        fh.write(src)
    r = subprocess.run([sys.executable, "-m", "blcc", "-c", c,
                        "-o", os.path.join(str(tmp_path), "pin01.o")],
                       capture_output=True, text=True, cwd=REPO,
                       env={"PYTHONPATH": REPO, "PATH": "/usr/bin:/bin",
                            "LC_ALL": "C"}, timeout=600)
    assert r.returncode == 0, r.stdout + r.stderr


def test_wlink1_oh1_one_home_capture():
    # ONE capture home: exactly ONE `sink.append(("weak"` site, exactly
    # ONE oattr filter line carries `weak` (the shipped capture rail —
    # no second binding-marker channel anywhere else in the parser).
    # M4 W23e {CLEAN-4} {F-04} RETARGET BY NAME: blcc/parser.py moved into
    # the blcc/parser/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23e-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c/w23d joins).
    src = "".join(open(os.path.join(REPO, "blcc", "parser", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                       "parser")))
                if f.endswith(".py"))
    assert src.count('sink.append(("weak"') == 1
    assert len(re.findall(r'"aligned", "section", "used", "weak"',
                          src)) == 1


def test_wlink1_oh2_three_binding_homes():
    # The emission law lives at the FOUR binding homes and nowhere
    # else: exactly four `.weak {}` format sites in codegen (fn head,
    # object, alias, + the M6o trailing weak-TU-undefined emitter), ZERO
    # directive emission in the parser (the parser only CAPTURES; binding is
    # codegen's).
    # SUPERSEDED {M6o DOOR-14 LEVER-A} RETARGET-BY-NAME 3→4: LEVER-A added the
    # fourth `.weak {}` emission home in blcc/codegen/codegen_core.py — the
    # trailing-line emitter for weak-TU-undefined names (gcc's `.weak`-tail
    # form), the same lever behind the h05 U→w flip and the A8 kallsyms
    # crosswalk rows. New home = blcc/codegen/codegen_core.py, trailing weak-
    # TU-undefined emitter. LEAD GRANT 03:1xZ verbatim: "(3) m4wlink1::
    # test_wlink1_oh2 (structural pin 3→4, new home = disclosed lever-A emitter,
    # name the file+site in the SUPERSEDED header)".
    # M4 W23d {CLEAN-3} {F-03} RETARGET BY NAME: blcc/codegen.py moved into
    # the blcc/codegen/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23d-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c m4w16 join).
    cg = "".join(open(os.path.join(REPO, "blcc", "codegen", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                        "codegen")))
                if f.endswith(".py"))
    assert cg.count('"    .weak {}"') == 4
    # M4 W23e {CLEAN-4} {F-04} RETARGET BY NAME: blcc/parser.py moved into
    # the blcc/parser/ package byte-verbatim (harvest 706 MOVED=EMPTY,
    # verdict .tmp/evidence/m4-w23e-verdict.md); the joined package is the
    # SAME scan domain — every count below is UNMOVED in scope and value
    # (precedent e2045aa + w23c/w23d joins).
    ps = "".join(open(os.path.join(REPO, "blcc", "parser", f)).read()
                for f in sorted(os.listdir(os.path.join(REPO, "blcc",
                                                       "parser")))
                if f.endswith(".py"))
    assert '.weak {}' not in ps and '.globl {}' not in ps


if __name__ == "__main__":
    sys.exit(pytest.main([__file__, "-v"]))
