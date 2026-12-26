r"""M8 T5d (MC 13792 / card 13835) — the C STATEMENT differential.

Port surface: blcc/parser/parser_core.py (5,130 gate-measured LOC) slice
B — statements / blocks / control flow / externals (+ the parse_stmt_expr
+ se_lvalue carry-over the T5b census deferred, + the W-U TU-end extern
bind the T5c ledger deferred) → c/src/parser_stmt.c; parser.h EXTENDED.

MECHANISM (stateful, T5c law extended): ONE script feeds BOTH faces
THROUGH ONE SESSION — one era Parser and one C BlccParser replay it in
order. `D` loops parse_decl to eof; `S +`/`S -` push/pop a scope pair;
`E` runs parse_comma_expression; NEW `T` loops parse_block_item to eof
(the statement face); NEW `U` runs parse_translation_unit (externals:
file-scope asm, the trailing-pending drain, the TU-end extern bind).
stdout (preorder rows; stmt nodes ride the era field order; FuncDecl
carries its body as the LAST kid; StmtExpr hides its value behind the
has-value bit; LabelDecl mints Q rows) AND the §8 stderr bytes must
match EXACTLY. The C fold stays literal-only (T5b/T5c law); the switch
label-width mirror answers the driven arms only — the full expr_type
face rides T5e. Full CENSUS + DEFERRED ranges: .tmp/T5d-evidence.md.
"""
import os
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("BLCC_REPO") or os.path.dirname(HERE)
TEST_MAIN = os.path.join(REPO, "c", "build", "test_main")
from blcc import ast                                               # noqa: E402
from blcc.lexer import DiagError, Lexer, SourceLine, TokenStream   # noqa: E402
from blcc.parser import Parser                                     # noqa: E402


def _build():
    r = subprocess.run(["make", "-C", os.path.join(REPO, "c"), "test_main"],
                       capture_output=True, text=True, timeout=300)
    assert r.returncode == 0, "c/ build FAILED:\n" + r.stdout + r.stderr


def _run_c(script):
    inp = "\n".join(script) + "\n"
    r = subprocess.run([TEST_MAIN, "stmt"], input=inp.encode(),
                       capture_output=True, timeout=120)
    return r.stdout.decode("utf-8", "replace"), r.stderr.decode("utf-8", "replace")


# ---- serializer (the pinned row law; expression branches copied
# VERBATIM from tests/test_c_rewrite_expr_parser.py (T5b) and
# tests/test_c_rewrite_parser_decl.py (T5c), statement branches added) ----

def _lit_idx(n):
    return str(_m64(n.value)) if type(n).__name__ == "IntLit" else "!"


def _kids(n):
    k = type(n).__name__
    if k in ("Unary", "IncDec", "BcpDeferred"):
        return [n.operand] if k != "BcpDeferred" else [n.arg]
    if k == "Select":
        return [n.base]
    if k == "Binary":
        return [n.left, n.right]
    if k in ("Assign", "AssignOp"):
        return [n.target, n.value]
    if k == "Cast":
        return [n.type, n.operand]
    if k in ("Sizeof", "Alignof"):
        return [n.typ] if n.typ is not None else [n.arg]
    if k == "Overflow":
        return [n.a, n.b, n.ptr]
    if k == "Cond":
        return [n.test] + ([n.arm1] if n.arm1 is not None else []) + [n.arm2]
    if k == "Comma":
        return [n.left, n.right]
    if k == "Call":
        return [n.callee] + list(n.args)
    if k == "Index":
        return [n.base, n.index]
    if k == "PtrType" or k == "Qualified":
        return [n.inner]
    if k == "ArrayType":
        return [n.inner] + ([n.size] if n.size is not None else [])
    if k == "FuncType":
        return [n.ret] + [p.type for p in n.params]
    if k == "VarDecl":
        return [n.type] + ([n.init] if n.init is not None else [])
    if k == "TypedefDecl":
        return [n.type]
    if k == "FuncDecl":
        return ([n.ret_type] + [p.type for p in n.params]
                + ([n.body] if n.body is not None else []))
    if k == "StructDecl":
        return [m.type for m in n.members] if n.members is not None else []
    if k in ("EnumDecl", "ZeroFill", "BuiltinType", "StructType", "Ident",
             "IntLit", "CharLit", "StrLit", "WStrLit", "LabelAddr",
             "TopAsm", "Break", "Continue"):
        return []
    if k == "InitList":
        return list(n.items)
    if k == "Desig":
        return [n.value]
    if k == "CompoundLit":
        return [n.ty, n.init]
    if k == "Generic":
        out = [n.control]
        for ty, ex in n.assocs:
            out += [ty, ex]
        if n.default is not None:
            out.append(n.default)
        return out
    # ---- statements (this card) ----
    if k == "Compound":
        return list(n.body)
    if k == "ExprStmt":
        return [] if n.expr is None else [n.expr]
    if k == "Return":
        return [] if n.value is None else [n.value]
    if k == "If":
        return [n.cond, n.then] + ([n.orelse] if n.orelse is not None else [])
    if k == "While":
        return [n.cond, n.body]
    if k == "DoWhile":
        return [n.body, n.cond]
    if k == "For":
        return ([x for x in (n.init, n.cond, n.step) if x is not None]
                + [n.body])
    if k == "Switch":
        return [n.control] + list(n.body)
    if k == "Case":
        return [] if n.stmt is None else [n.stmt]
    if k == "CaseRange":
        return [] if n.stmt is None else [n.stmt]
    if k == "Default":
        return [] if n.stmt is None else [n.stmt]
    if k == "Goto":
        return []
    if k == "ComputedGoto":
        return [n.target]
    if k == "Label":
        return [n.stmt]
    if k == "LabelDecl":
        return []
    if k == "StmtExpr":
        return list(n.stmts)
    if k == "TranslationUnit":
        return list(n.decls)
    raise AssertionError("unserialized node %s" % k)


def _m64(v):
    v &= (1 << 64) - 1
    return v - (1 << 64) if v >= (1 << 63) else v


def _dump(n, out):
    k = type(n).__name__
    s = "N %s %d %d %d" % (k, n.line, n.col,
                           0 if k in ("EnumDecl", "LabelDecl")
                           else len(_kids(n)))
    if k in ("Unary", "Binary", "AssignOp", "Overflow"):
        s += " " + n.op
    elif k == "IncDec":
        s += " %s %d" % (n.op, int(n.prefix))
    elif k in ("Ident", "LabelAddr", "BuiltinType"):
        s += " " + n.name
    elif k == "Qualified":
        s += " " + n.qual
    elif k == "Select":
        s += " %d %s" % (int(n.arrow), n.field)
    elif k == "IntLit":
        s += " %d %s" % (_m64(n.value), n.itype)
    elif k == "CharLit":
        s += " %d" % n.value
    elif k in ("StrLit", "WStrLit"):
        s += " " + n.value.encode("latin-1").hex()
    elif k == "TopAsm":
        s += " " + n.text.encode("latin-1").hex()
    elif k == "Cond":
        s += " %d" % int(n.gnu)
    elif k == "StructType":
        s += " %s %d" % (n.tag, int(n.is_union))
    elif k == "ArrayType":
        s += " %d" % int(n.fam)
    elif k == "FuncType":
        s += " %d %d" % (int(n.variadic), int(n.no_proto))
    elif k == "VarDecl":
        s += " %s %d %d" % (n.name, int(n.is_static), int(n.is_extern))
    elif k == "TypedefDecl":
        s += " " + n.name
    elif k == "FuncDecl":
        s += " %s %d %d %s" % (n.name, int(n.is_static), int(n.variadic),
                               n.inline_kind or "-")
    elif k == "StructDecl":
        s += " %s %d %d" % (n.tag, int(n.is_union),
                            int(n.members is not None))
    elif k == "Desig":
        parts = []
        for d in n.desigs:
            if d[0] == "f":
                parts.append("f:" + d[1])
            elif d[0] == "i":
                parts.append("i:" + _lit_idx(d[1]))
            else:
                parts.append("r:%s-%s" % (_lit_idx(d[1]), _lit_idx(d[2])))
        s += " " + "|".join(parts)
    elif k == "Case":
        s += " %d" % n.value
    elif k == "CaseRange":
        s += " %d %d" % (n.lo, n.hi)
    elif k in ("Goto", "Label"):
        s += " " + n.name
    out.append(s)
    if k == "FuncType" or k == "FuncDecl":
        _dump(n.ret if k == "FuncType" else n.ret_type, out)
        for p in n.params:
            out.append("P %s" % (p.name or "-"))
            _dump(p.type, out)
        if k == "FuncDecl" and n.body is not None:
            _dump(n.body, out)
        return
    if k == "StructDecl":
        if n.members is not None:
            for m in n.members:
                out.append("M %s %d" % (m.name or "-",
                                        -1 if m.width is None else m.width))
                _dump(m.type, out)
        return
    if k == "EnumDecl":
        for cname, val in n.constants:
            out.append("K %s %d" % (cname, _m64(val)))
        return
    if k == "LabelDecl":
        for nm in n.names:
            out.append("Q %s" % nm)
        return
    for kid in _kids(n):
        _dump(kid, out)


def _err(err, exc):
    err.append("!! %s: %s" % (type(exc).__name__, exc))


def _oracle(script):
    """Replay the script through ONE era Parser (the REAL host face)."""
    out, err = [], []
    p = Parser(Lexer([SourceLine("e.c", 1, "int _seed;")]).tokenize())
    depth = 0
    for ln in script:
        if ln.startswith("#") or not ln.strip():
            continue
        kind, rest = ln[0], ln[2:]
        if kind == "S":
            if rest == "+":
                p.scopes.append({})
                p._tag_scopes.append({})
                depth += 1
            else:
                p._tag_scopes.pop()
                p.scopes.pop()
                depth -= 1
            continue
        cid, _, src = rest.partition(" ")
        out.append("%s %s" % (kind, cid))
        toks = Lexer([SourceLine("e.c", 1, src)]).tokenize()
        p.s = TokenStream(toks)
        p.expr.s = p.s
        try:
            if kind == "D":
                while p.s.peek().kind != "eof":
                    for node in p.parse_decl(depth == 0):
                        _dump(node, out)
            elif kind == "T":
                while p.s.peek().kind != "eof":
                    for node in p.parse_block_item():
                        _dump(node, out)
            elif kind == "U":
                _dump(p.parse_translation_unit(), out)
            else:
                node = p.expr.parse_comma_expression()
                t = p.s.peek()
                if t.kind != "eof":
                    raise DiagError("parse", t.file, t.line, t.col,
                                    "expected end of expression", t.text)
                _dump(node, out)
            out.append("RC 0")
        except DiagError as exc:
            _err(err, exc)
            out.append("RC 2")
    return out, err


def _diff(script):
    """Byte-differential: oracle rows == C rows (stdout AND stderr)."""
    _build()
    exp, exp_err = _oracle(script)
    got, got_err = _run_c(script)
    assert got == "\n".join(exp) + "\n", (
        "C stmt face diverged:\n--- expected ---\n%s\n--- got ---\n%s"
        % ("\n".join(exp), got))
    assert got_err == "".join(e + "\n" for e in exp_err), (
        "stderr bytes differ:\n--- expected ---\n%s\n--- got ---\n%s"
        % ("".join(e + "\n" for e in exp_err), got_err))
    return "\n".join(exp) + "\n" + "".join(e + "\n" for e in exp_err)


def test_stmt_compound_basic():
    out = _diff([
        "T cb01 ;",
        "T cb02 x;",
        "T cb03 x = 1;",
        "T cb04 i++;",
        "T cb05 { }",
        "T cb06 { int b; b = 2; b; }",
        "T cb07 a, b, c;",
        "T cb08 1 + 2 * 3;",
        "T cb09 (a > b) ? c : d;",
        "T cb10 }",
    ])
    assert "N ExprStmt" in out
    assert out.count("RC 2") == 1            # cb10 (era "expected an expression" twin)
    assert "N Compound" in out
    assert "N Comma" in out


def test_control_if_while():
    out = _diff([
        "T cw01 if (a) x;",
        "T cw02 if (a) x = 1; else x = 2;",
        "T cw03 if (a) if (b) x; else y;",
        "T cw04 while (a) { a--; }",
        "T cw05 do { a++; } while (a < 3);",
        "T cw06 do a++; while (a);",
        "T cw07 do a++;",
        "T cw08 if (a, b) x;",
        "T cw09 while ();",
    ])
    assert "N If" in out and "N While" in out and "N DoWhile" in out
    assert out.count("RC 2") == 2            # cw07 missing-while, cw09
    #   expected-an-expression (cw08 drives the W-G comma in a condition)
    assert "expected 'while' after 'do' body" in out


def test_for_laws():
    out = _diff([
        "T f101 for (i = 0; i < 3; i++) x;",
        "T f102 for (int j = 0; j < 3; j++) x;",
        "T f103 for (;;) x;",
        "T f104 for (i = 0; ; i++) x;",
        "T f105 for (int a = 0, b = 1; ;) x;",
        "T f106 for (i = 0, i; i; i, i++) ;",
        "T f107 for (; a < b; a = a + 1) ;",
    ])
    assert "N For" in out
    assert out.count("RC 2") == 1            # f105 (two declarators)
    assert "'for' init must be a single simple declaration" in out
    assert "N VarDecl" in out


def test_goto_labels_return():
    out = _diff([
        "T gl01 goto done;",
        "T gl02 lab: x = 1;",
        "T gl03 lab2: lab3: ;",
        "T gl04 goto *&&dyn;",
        "T gl05 &&addr;",
        "T gl06 __label__ a, b;",
        "T gl07 break;",
        "T gl08 continue;",
        "T gl09 return;",
        "T gl10 return 5;",
        "T gl11 return a, b;",
        "T gl12 _Static_assert(1, \"ok\");",
        "T gl13 _Static_assert(0, \"boom\");",
    ])
    assert "N Goto" in out and "N ComputedGoto" in out
    assert "N Label" in out
    assert "Q a" in out and "Q b" in out
    assert out.count("RC 2") == 1            # gl13 (the failed assert)
    assert 'static assertion failed: "boom"' in out


def test_switch_laws():
    out = _diff([
        "T sw01 switch (x) { case 1: a; break; default: b; }",
        "T sw02 switch (x) { case 1: case 2: a; }",
        "T sw03 switch (x) { case 1 ... 5: a; break; }",
        "T sw04 switch (x) { case 1: case 1: a; }",
        "T sw05 switch (x) { default: a; default: b; }",
        "T sw06 switch (x) { case 1 ... 5: a; case 3: b; }",
        "T sw07 switch (x) { case 1 ... 5: a; case 4 ... 9: b; }",
        "T sw08 switch (x) { switch (y) { default: a; } default: b; }",
        "T sw09 case 5: x;",
        "T sw10 switch (x) { case 1: }",
        "T sw11 switch (x) { default:",
    ])
    assert "N Case" in out and "N CaseRange" in out and "N Default" in out
    assert out.count("RC 2") == 6            # sw04 dup, sw05 dup-default,
    #   sw06 value-in-earlier-range, sw07 range overlap, sw09 case-outside,
    #   sw11 eof-inside-the-body (the expect '}' LOUD)
    assert "'duplicate case' label value 1 in one switch" in out
    assert ("'duplicate (or overlapping) case' value 3 in one switch "
            "(\u00a72.5)") in out
    assert "range 1 ... 5 overlaps" in out
    assert "'default' appears more than once" in out
    assert "label outside a 'switch' is not in the subset" in out
    assert "expected '}', found '<eof>'" in out


def test_switch_wz_conversion():
    out = _diff([
        "D wz00 int iv;",
        "T wz01 switch (iv) { case 3: a; case 4294967296: b; }",
        "T wz02 switch (iv) { case 0: a; case 4294967296: b; }",
        "T wz03 switch (4294967296) { case 0: a; }",
        "D wz04 unsigned int uv;",
        "T wz05 switch (uv) { case -1: a; }",
        "D wz06 char cv;",
        "T wz07 switch (cv) { case 300: a; }",
        "D wz08 long lv;",
        "T wz09 switch (lv) { case 3: a; case 3: b; }",
    ])
    #   W-Z label conversion against the CONTROL width (own oracle runs):
    assert "N Case 1 15 1 3" in out          # wz01 case 3, int control
    assert "N Case 1 26 1 0" in out          # 4294967296 wraps to 0 (int)
    assert "N Case 1 15 1 4294967295" in out # wz05 case -1 under unsigned
    assert "N Case 1 15 1 300" in out         # wz07 char ctrl promotes: 300
    assert out.count("RC 2") == 2            # wz02 (0 dup post-convert), wz09 dup
    assert "'duplicate case' label value 0 in one switch" in out


def test_func_bodies():
    out = _diff([
        "D fb01 int f0(void) { return 0; }",
        "D fb02 int f1(int a, char *s) { a++; *s; return a; }",
        "D fb03 void f2(void) { char *p = __func__; p; }",
        "D fb04 void f3(void) { static int c; c++; }",
        "D fb05 void f4(void) { struct In { int q; }; struct In v; v.q = 1; }",
        "D fb06 void f5(void) { if (sizeof(struct { int r; }) > 0) return; }",
        "D fb07 int f6(int __func__);",
        "D fb08 void f7(void) { { int b; b; } }",
        "D fb09 int f8(void) { return",
    ])
    assert "N Compound" in out
    assert "N VarDecl 1 15 2 __func__ 1 0" in out   # fb03 injected (W-N)
    assert "N StrLit 1 15 0 6632" in out            # the "f2" name literal
    assert "N StructDecl 1 17 1 In#blk@e.c:1#1 0 1" in out  # fb05 block tag
    assert "<anon@e.c:1#1>" in out                   # fb06 anon BEFORE If
    assert out.count("RC 2") == 2            # fb07 (the __func__ declarator
    #   gate: "not declarable (gcc keyword law, MC 12687)"), fb09 eof
    assert "the implicit function-name object is not declarable" in out
    assert "expected an expression, found '<eof>'" in out


def test_externals():
    out = _diff([
        "D xt00 int defined_after(int);",
        "U xt01 int fv(void) { return 0; }",
        "U xt02 ; ;",
        "U xt03 asm(\"nop\");",
        "U xt04 asm(\"nop\" ; \"nop2\");",
        "U xt05 asm(\"x\" \"y\");",
        "U xt06 asm volatile(\"nop\");",
        "U xt07 asm(nop);",
        "U xt08 5;",
        "D xt09 void fw(void) { extern int never_declared; never_declared = 1; }",
        "U xt10 int bind_host(void) { return 0; }",
        "U xt11 struct TD { int d; }; int tv;",
        "D xt12 void fz(void) { extern int defined_after(int); }",
        "U xt13 int tail(void) { return sizeof(struct { int t; }); }",
    ])
    assert "N TranslationUnit" in out
    assert "N TopAsm" in out
    assert "N TopAsm 1 1 0 6e6f70" in out    # xt03: the literal bytes
    assert "N TopAsm 1 1 0 7879" in out      # xt05: MERGED adjacent parts
    assert "N VarDecl 1 28 1 never_declared 0 1" in out  # W-U TU-end bind
    assert out.count("RC 2") == 4            # xt04 (punct arg), xt06 volatile,
    #   xt07 non-literal, xt08 (5; is not a top-level declaration)
    assert "expected ')', found ';'" in out
    assert "file-scope asm cannot be 'volatile'" in out
    assert "operands/expressions are gcc" in out
    assert "expected a top-level declaration" in out


def test_stmt_expr_door():
    out = _diff([
        "D se00 int gv;",
        "E se01 ({ 5; })",
        "E se02 ({ gv; })",
        "E se03 ({ ({ gv; }); })",
        "E se04 ({ a: gv; })",
        "E se05 ({ ; 5; })",
        "E se06 ({ 5; )",
        "E se07 1 + ({ 2; })",
        "E se08 sizeof({ x; })" ,
    ])
    assert "N StmtExpr" in out
    assert out.count("RC 2") == 2            # se06 (the block-item walk
    #   meets `)` through an expression LOUD), se08 (`{` is not a group
    #   opener for the sizeof TYPE question)
    assert "expected an expression, found ')'" in out
    assert "expected an expression, found '{'" in out


def test_stmt_expr_lvalue():
    out = _diff([
        "D lv00 int v;",
        "D lv01 volatile int vv;",
        "D lv02 struct GG { int a; }; struct GG gg;",
        "D lv02b int ff(void);",
        "E lv03 ({ v; }) = 5",
        "E lv04 ({ ({ v; }); }) += 1",
        "E lv05 (({ gg; }).a) = 4",
        "E lv06 (({ ff(); gg; }).a) = 4",
        "E lv07 ({ v; })",
        "E lv08 ({ 1; 2; }) = 3",
        "E lv09 ({ 5; }) = 3",
        "E lv10 ({ vv; }) += 5",
        "E lv11 ({ ({ 1; v; }); }) = 1",
        "E lv12 ({ v; })++",
    ])
    assert out.count("RC 0") == 9            # 4 decls + lv03/04/05/07/12
    assert out.count("RC 2") == 5            # lv06 (L2: a call in the
    #   body), lv08 (two statements), lv09 (final literal), lv10 (volatile
    #   final, L5), lv11 (the NON-transparent inner group, L2)
    assert "lvalue required as assignment operand" in out
    assert "volatile-qualified, which is never an lvalue" in out
    assert "the body must be ONE expression statement" in out
    assert "is not an lvalue (\u00a72.4e, gcc LOUD twin)" in out


def test_ft_fallthrough_grid():
    out = _diff([
        "T ft01 switch (x) { case 1: { __attribute__((fallthrough)); } "
        "__attribute__((fallthrough)); }",
        "T ft02 switch (x) { case 1: { y; __attribute__((fallthrough)); } "
        "__attribute__((fallthrough)); }",
        "T ft03 switch (x) { case 1: a; __attribute__((fallthrough)); }",
        "T ft04 switch (x) { case 1: __attribute__((fallthrough)); ; "
        "__attribute__((fallthrough)); }",
        "T ft05 switch (x) { case 1: __attribute__((fallthrough)); a; }",
    ])
    assert out.count("RC 2") == 2            # ft01 (transparent compound keeps FT), ft04
    assert out.count("invalid use of attribute 'fallthrough'") == 2
    assert ("a second consecutive fallthrough attribute-declaration "
            "has no preceding statement") in out


def test_malformed_stmts():
    out = _diff([
        "T ms01 int y;",
        "T ms02 struct MS; struct MS z;",
        "T ms03 if (a) int q;",
        "T ms04 while (a) int q;",
        "T ms05 {",
        "T ms06 return 1",
        "T ms07 switch (x) {",
    ])
    assert out.count("RC 2") == 5            # ms03/ms04 (the unbraced
    #   decl wall), ms05/ms06/ms07 (eof shapes); ms01/ms02 are RC0 —
    #   block items ride parse_block_item, declarations included
    assert "'declaration' in an unbraced statement" in out
    assert "expected ';', found '<eof>'" in out
    assert "expected '}', found '<eof>'" in out


FILES = ["c/src/parser_stmt.c", "c/include/blcc/parser.h",
         "c/include/blcc/parser_int.h",
         "c/src/parser_stmt_util.c", "c/src/parser_stmt_type.c",
         "c/src/parser_stmt_width.c", "c/src/parser_stmt_body.c",
         "c/src/parser_stmt_tu.c", "c/src/parser_stmt_switch.c",
         "c/src/parser_stmt_control.c", "c/src/parser_stmt_dispatch.c"]
# HY3 (card 13843): the T1 harness seam named here is the mode-face
# family now (the split of c/src/test_main.c; DESIGN §3 C-SKELETON row).
_HARNESS = ["c/include/blcc/harness_int.h", "c/src/test_main.c",
            "c/src/test_foundation.c", "c/src/test_lexer.c",
            "c/src/test_pp.c", "c/src/test_types.c", "c/src/test_ser.c",
            "c/src/test_expr.c", "c/src/test_decl.c", "c/src/test_stmt.c",
            "c/src/test_fold.c"]
GREP_SET = FILES + _HARNESS + ["c/src/parser_decl.c",
                    "c/src/expr_parser.c"]


def test_files_exist():
    for rel in FILES:
        assert os.path.isfile(os.path.join(REPO, rel)), "%s missing" % rel


def test_c_subset_no_libc_greps():
    banned = ("#include <stdlib", "#include <stdio", "#include <string",
              "#include <stdint", "#include <ctype", "malloc", "free(",
              "unsigned char *", "unsigned int", "unsigned long",
              "_Bool", "for (int ", "static inline")
    for rel in FILES:
        text = open(os.path.join(REPO, rel), encoding="utf-8").read()
        for b in banned:
            assert b not in text, "%s uses %r" % (rel, b)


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
    # the default face must stay green with the T5d wiring in.
    _build()
    r = subprocess.run([TEST_MAIN], capture_output=True, timeout=120)
    out = r.stdout.decode("utf-8", "replace")
    assert r.returncode == 0, "C harness FAILED:\n" + out
    assert "TEST_MAIN-OK\n" in out, "harness OK marker missing:\n" + out
