from __future__ import annotations

# §6 call ABI: the first six args; beyond them codegen raises (§6 pin).
REG_ARGS = ("%rdi", "%rsi", "%rdx", "%rcx", "%r8", "%r9")
_SETCC = {"==": "sete", "!=": "setne", "<": "setl", "<=": "setle",
          ">": "setg", ">=": "setge"}
_SETCC_U = {"==": "sete", "!=": "setne", "<": "setb", "<=": "setbe",
            ">": "seta", ">=": "setae"}       # §2.2: unsigned compare flavors
_ARITH = {"+": "addq", "-": "subq", "&": "andq", "|": "orq", "^": "xorq"}
# §2.2 re-intern templates: the width+sign wrap turning a raw 64-bit slot
# into the value of the named type ({r}{e}{b}{w} = the register family).
_CONV = {
    "int": ("movl {e}, {e}", "movslq {e}, {r}"),
    "unsigned int": ("movl {e}, {e}",),
    "char": ("movsbq {b}, {r}",), "signed char": ("movsbq {b}, {r}",),
    "unsigned char": ("movzbq {b}, {r}",),
    "short": ("movswq {w}, {r}",), "unsigned short": ("movzwq {w}, {r}",),
    # M4 W2 COMMIT-0 (MC 12545): the _Bool conversion IS the 0/1
    # normalization — same measured law as _store (test*; setne), and the
    # canonical internment of a _Bool VALUE is the byte 0/1 zero-filled.
    "_Bool": ("testq {r}, {r}", "setne {b}", "movzbl {b}, {e}"),
    "long": (), "unsigned long": (), "long long": (),
    "unsigned long long": (), "void": (),        # (void)expr: value dropped
}
_REGFAM = {"%rax": ("%rax", "%eax", "%al", "%ax"),
           "%rcx": ("%rcx", "%ecx", "%cl", "%cx"),
           "%rdx": ("%rdx", "%edx", "%dl", "%dx")}
