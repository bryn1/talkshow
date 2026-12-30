#include "blcc/asm_int.h"
#include <stdio.h>

/* Fixed-opcode and rare forms not covered by the generic ModRM paths. */

static int emit_fixed(AsInsn *in, unsigned char *buf, int *used,
		      const unsigned char *op, int n) {
    if (in->nops != 0) return -1;
    for (int i = 0; i < n; i++) buf[(*used)++] = op[i];
    return 0;
}

int as_encode_special(AsAsm *a, AsInsn *in, int sec, long off,
		      unsigned char *buf, int *used, int *handled) {
    *handled = 0;
    char base[32]; int width = as_suffix_of(in->mnem, base, sizeof base);
    (void)width;
    if (!strcmp(in->mnem, "verw")) strncpy(base, "verw", sizeof base);
    static const char *X87[] = {"fldl", "fildl", "fmull", "fdivl", "fsubp", "fistpl", "fnstsw", "fnstcw", "fld", "fninit", "fwait"};
    for (unsigned xi = 0; xi < sizeof X87 / sizeof X87[0]; xi++)
        if (!strcmp(in->mnem, X87[xi])) { strncpy(base, in->mnem, sizeof base - 1); base[sizeof base - 1] = 0; break; }
    struct { const char *n; unsigned char op[4]; int len; } F[] = {
        {"nop",{0x90},1},{"ret",{0xC3},1},{"leave",{0xC9},1},{"hlt",{0xF4},1},
        {"int3",{0xCC},1},{"cld",{0xFC},1},{"std",{0xFD},1},{"cli",{0xFA},1},
        {"sti",{0xFB},1},{"cltd",{0x99},1},{"syscall",{0x0F,0x05},2},
        {"sysexit",{0xF3,0x0F,0x35},3},{"cpuid",{0x0F,0xA2},2},
        {"rdtsc",{0x0F,0x31},2},{"rdtscp",{0x0F,0x01,0xF9},3},
        {"rdmsr",{0x0F,0x32},2},{"wrmsr",{0x0F,0x30},2},
        {"lfence",{0xAE,0xE8},0},{"mfence",{0xAE,0xF0},0},{"sfence",{0xAE,0xF8},0},
        {"pause",{0xF3,0x90},2},{"emms",{0x0F,0x77},2},{"fninit",{0xDB,0xE3},2},
        {"fnclex",{0xDB,0xE2},2},{"fwait",{0x9B},1},{"rdpmc",{0x0F,0x33},2},
        {"swapgs",{0x0F,0x01,0xF8},3},{"rdtscp2",{0x0F,0x01,0xF9},3},
    };
    for (unsigned i = 0; i < sizeof F / sizeof F[0]; i++) {
        if (strcmp(base, F[i].n)) continue;
        if (!strcmp(base, "lfence")) { buf[(*used)++] = 0x0F; buf[(*used)++] = 0xAE; buf[(*used)++] = 0xE8; *handled = 1; return 0; }
        if (!strcmp(base, "mfence")) { buf[(*used)++] = 0x0F; buf[(*used)++] = 0xAE; buf[(*used)++] = 0xF0; *handled = 1; return 0; }
        if (!strcmp(base, "sfence")) { buf[(*used)++] = 0x0F; buf[(*used)++] = 0xAE; buf[(*used)++] = 0xF8; *handled = 1; return 0; }
        if (!strcmp(base, "fnclex")) { buf[(*used)++] = 0xDB; buf[(*used)++] = 0xE2; *handled = 1; return 0; }
        if (emit_fixed(in, buf, used, F[i].op, F[i].len) < 0) return -1;
        *handled = 1; return 0;
    }
    if (!strcmp(base, "cqto") && in->nops == 0) { buf[(*used)++] = 0x48; buf[(*used)++] = 0x99; *handled = 1; return 0; }
    if (!strcmp(in->mnem, "iretq") && in->nops == 0) { buf[(*used)++] = 0x48; buf[(*used)++] = 0xCF; *handled = 1; return 0; }
    if (!strcmp(in->mnem, "vmxoff") && in->nops == 0) { buf[(*used)++] = 0x0F; buf[(*used)++] = 0x01; buf[(*used)++] = 0xC4; *handled = 1; return 0; }
    if (!strcmp(in->mnem, "vmxon") && in->nops == 1) {
        buf[(*used)++] = 0xF3; buf[(*used)++] = 0x0F; buf[(*used)++] = 0xC7;
        extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
        if (as_emit_mem_reg(a, in->ops[0], 6, 4, off, buf, used) < 0) return -1;
        *handled = 1; return 0;
    }
    if (!strcmp(base, "pushfq") && in->nops == 0) { buf[(*used)++] = 0x9C; *handled = 1; return 0; }
    if (!strcmp(base, "popfq") && in->nops == 0) { buf[(*used)++] = 0x9D; *handled = 1; return 0; }
    if (!strcmp(base, "pushf") && in->nops == 0) { buf[(*used)++] = 0x9C; *handled = 1; return 0; }
    if (!strcmp(base, "popf") && in->nops == 0) { buf[(*used)++] = 0x9D; *handled = 1; return 0; }
    if (!strcmp(base, "xsetbv") && in->nops == 0) { buf[(*used)++] = 0x0F; buf[(*used)++] = 0x01; buf[(*used)++] = 0xD1; *handled = 1; return 0; }
    if (!strcmp(base, "xgetbv") && in->nops == 0) { buf[(*used)++] = 0x0F; buf[(*used)++] = 0x01; buf[(*used)++] = 0xD0; *handled = 1; return 0; }
    if (!strcmp(base, "verw") && in->nops == 0) { buf[(*used)++] = 0x0F; buf[(*used)++] = 0xC7; buf[(*used)++] = 0xF8; *handled = 1; return 0; }
    if (!strcmp(base, "verw") && in->nops == 1) {
        if (in->ops[0][0] == '%') {
            int n = as_reg_num(in->ops[0] + 1, NULL, NULL); if (n < 0) return -1;
            buf[(*used)++] = 0x0F; buf[(*used)++] = 0xC7;
            buf[(*used)++] = (unsigned char)(0xC0 | (1 << 3) | (n & 7));
        } else {
            buf[(*used)++] = 0x0F; buf[(*used)++] = 0x00;
            extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
            if (as_emit_mem_reg(a, in->ops[0], 5, 4, off, buf, used) < 0) return -1;
        }
        *handled = 1; return 0;
    }
    if (!strcmp(base, "invpcid") && in->nops == 2) {
        buf[(*used)++] = 0x66; buf[(*used)++] = 0x0F; buf[(*used)++] = 0x38; buf[(*used)++] = 0x82;
        /* AT&T: invpcid mem, reg -> ModRM.reg = reg (type), rm = mem */
        if (is_reg_op(in->ops[1]) && is_mem_op(in->ops[0])) {
            int n = as_reg_num(in->ops[1] + 1, NULL, NULL);
            extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
            if (as_emit_mem_reg(a, in->ops[0], n, 4, off, buf, used) < 0) return -1;
        } else if (is_reg_op(in->ops[1]) && is_reg_op(in->ops[0])) {
            int n = as_reg_num(in->ops[1] + 1, NULL, NULL);
            buf[(*used)++] = (unsigned char)(0xC0 | ((n & 7) << 3));
        } else return -1;
        *handled = 1; return 0;
    }
    if (!strcmp(base, "wrmsr") || !strcmp(base, "rdmsr")) { *handled = 1; return 0; }
    /* string ops: lods/stos/movs/cmps/scas/ins/outs */
    static const struct { const char *n; int op; } S[] = {
        {"lodsb",0xAC},{"lods",0xAD},{"lodsw",0xAD},{"lodsq",0xAD},
        {"stosb",0xAA},{"stos",0xAB},{"stosw",0xAB},{"stosl",0xAB},{"stosq",0xAB},
        {"movsb",0xA4},{"movs",0xA5},{"movsw",0xA5},{"movsl",0xA5},{"movsq",0xA5},
        {"cmpsb",0xA6},{"cmps",0xA7},{"cmpsw",0xA7},{"cmpsl",0xA7},{"cmpsq",0xA7},
        {"scasb",0xAE},{"scas",0xAF},{"scasw",0xAF},{"scasl",0xAF},{"scasq",0xAF},
        {"insb",0x6C},{"ins",0x6D},{"insw",0x6D},{"insl",0x6D},
        {"outsb",0x6E},{"outs",0x6F},{"outsw",0x6F},{"outsl",0x6F},
        {"cmps",0xA7},
    };
    for (unsigned i = 0; i < sizeof S / sizeof S[0]; i++) {
        if (!strcmp(in->mnem, S[i].n)) {
            if (in->nops != 0 && in->nops != 2) return -1;
            { size_t ml = strlen(in->mnem);
            if (ml > 0 && in->mnem[ml-1] == 'q') buf[(*used)++] = 0x48;
            else if (ml > 0 && in->mnem[ml-1] == 'w') buf[(*used)++] = 0x66; }
            buf[(*used)++] = (unsigned char)S[i].op;
            *handled = 1; return 0;
        }
    }
    /* rdfsbase/wrfsbase/rdgsbase/wrgsbase: F3 0F AE /4|5|6 */
    if (!strcmp(base, "rdfsbase") || !strcmp(base, "wrfsbase") ||
        !strcmp(base, "rdgsbase") || !strcmp(base, "wrgsbase")) {
        int sub = !strcmp(base, "rdfsbase") ? 0 : !strcmp(base, "rdgsbase") ? 1 :
                  !strcmp(base, "wrfsbase") ? 2 : 3;
        if (in->nops != 1) return -1;
        buf[(*used)++] = 0xF3;
        if (in->ops[0][0] == '%') {
            int w = 0; int n = as_reg_num(in->ops[0] + 1, &w, NULL);
            int rex = (w == 8 ? 8 : 0) | (n >= 8 ? 1 : 0);
            if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            buf[(*used)++] = 0x0F; buf[(*used)++] = 0xAE;
            buf[(*used)++] = (unsigned char)(0xC0 | (sub << 3) | (n & 7));
        } else {
            buf[(*used)++] = 0x0F; buf[(*used)++] = 0xAE;
            /* mem form: use emit_mem via a helper that takes reg field */
            extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
            if (as_emit_mem_reg(a, in->ops[0], sub, 4, off, buf, used) < 0) return -1;
        }
        *handled = 1; return 0;
    }
    if (!strcmp(base, "wbinvd") && in->nops == 0) { buf[(*used)++] = 0x0F; buf[(*used)++] = 0x09; *handled = 1; return 0; }
    if (!strcmp(base, "stgi") && in->nops == 0) { buf[(*used)++] = 0x0F; buf[(*used)++] = 0x01; buf[(*used)++] = 0xDC; *handled = 1; return 0; }
    if (!strcmp(base, "clgi") && in->nops == 0) { buf[(*used)++] = 0x0F; buf[(*used)++] = 0x01; buf[(*used)++] = 0xCC; *handled = 1; return 0; }
    if (!strcmp(base, "invpcid")) { /* already handled above */ }
    if (!strcmp(base, "fxsaveq") || !strcmp(base, "fxsave")) {
        if (in->nops != 1) return -1;
        if (!strcmp(in->mnem, "fxsaveq")) { buf[(*used)++] = 0x48; }
        buf[(*used)++] = 0x0F; buf[(*used)++] = 0xAE;
        if (in->ops[0][0] == '%') { int n = as_reg_num(in->ops[0] + 1, NULL, NULL); buf[(*used)++] = (unsigned char)(0xC0 | (n & 7)); }
        else { extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*); if (as_emit_mem_reg(a, in->ops[0], 0, 4, off, buf, used) < 0) return -1; }
        *handled = 1; return 0;
    }
    if (!strcmp(base, "frstor") || !strcmp(base, "fnsave")) {
        if (in->nops != 1 || !is_mem_op(in->ops[0])) return -1;
        buf[(*used)++] = 0xDD;
        extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
        if (as_emit_mem_reg(a, in->ops[0], !strcmp(base, "frstor") ? 4 : 6, 4, off, buf, used) < 0) return -1;
        *handled = 1; return 0;
    }
    if (!strcmp(base, "fxrstorq") || !strcmp(base, "fxrstor")) {
        if (in->nops != 1) return -1;
        if (!strcmp(in->mnem, "fxrstorq")) { buf[(*used)++] = 0x48; }
        buf[(*used)++] = 0x0F; buf[(*used)++] = 0xAE;
        extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
        if (as_emit_mem_reg(a, in->ops[0], 1, 4, off, buf, used) < 0) return -1;
        *handled = 1; return 0;
    }
    if (!strcmp(base, "ldmxcsr") || !strcmp(base, "stmxcsr")) {
        if (in->nops != 1) return -1;
        buf[(*used)++] = 0x0F; buf[(*used)++] = 0xAE;
        extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
        if (as_emit_mem_reg(a, in->ops[0], !strcmp(base, "ldmxcsr") ? 2 : 3, 4, off, buf, used) < 0) return -1;
        *handled = 1; return 0;
    }
    if (!strcmp(base, "clflush") && in->nops == 1) {
        buf[(*used)++] = 0x0F; buf[(*used)++] = 0xAE;
        extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
        if (as_emit_mem_reg(a, in->ops[0], 7, 4, off, buf, used) < 0) return -1;
        *handled = 1; return 0;
    }
    if (!strcmp(in->mnem, "prefetchw") && in->nops == 1) {
        buf[(*used)++] = 0x0F; buf[(*used)++] = 0x0D;
        extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
        if (as_emit_mem_reg(a, in->ops[0], 1, 4, off, buf, used) < 0) return -1;
        *handled = 1; return 0;
    }
    if ((!strcmp(base, "prefetch") || !strcmp(base, "prefetcht0") || !strcmp(base, "prefetcht1") || !strcmp(base, "prefetcht2") || !strcmp(base, "prefetchnta")) && in->nops == 1) {
        int sub = !strcmp(base, "prefetcht0") ? 1 : !strcmp(base, "prefetcht1") ? 2 : !strcmp(base, "prefetcht2") ? 3 : 0;
        buf[(*used)++] = 0x0F; buf[(*used)++] = 0x18;
        extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
        if (as_emit_mem_reg(a, in->ops[0], sub, 4, off, buf, used) < 0) return -1;
        *handled = 1; return 0;
    }
    if (!strcmp(base, "movnti") && in->nops == 2) {
        if (in->ops[0][0] == '%') {
            /* source reg width wins (movnti %r8 => REX.W) */
            int n = as_reg_num(in->ops[0] + 1, &width, NULL);
            if (in->ops[1][0] == '%') {
                int m = as_reg_num(in->ops[1] + 1, NULL, NULL);
                int rex = (width == 8 ? 8 : 0) | (n >= 8 ? 4 : 0) | (m >= 8 ? 1 : 0);
                if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                buf[(*used)++] = 0x0F; buf[(*used)++] = 0xC3;
                buf[(*used)++] = (unsigned char)(0xC0 | ((n & 7) << 3) | (m & 7));
            } else {
                extern int g_0f; g_0f = 1;
                extern int as_emit_mem_reg_pre(AsAsm*, const char*, int, int, long, unsigned char*, int*, int);
                if (as_emit_mem_reg_pre(a, in->ops[1], n, width, off, buf, used, 0xC3) < 0) return -1;
            }
        }
        *handled = 1; return 0;
    }
    if (!strcmp(base, "tpause") && in->nops == 2 && is_reg_op(in->ops[0]) && is_reg_op(in->ops[1])) {
        int n0 = as_reg_num(in->ops[0] + 1, NULL, NULL), n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
        if (n0 < 0 || n1 < 0) return -1;
        buf[(*used)++] = 0xF3; buf[(*used)++] = 0x0F; buf[(*used)++] = 0xAE;
        buf[(*used)++] = (unsigned char)(0xC0 | ((n0 & 7) << 3) | (n1 & 7));
        *handled = 1; return 0;
    }
    if (!strcmp(base, "tpause") && in->nops == 1 && is_reg_op(in->ops[0])) {
        int n = as_reg_num(in->ops[0] + 1, NULL, NULL);
        if (n < 0) return -1;
        buf[(*used)++] = 0x66;
        if (n >= 8) buf[(*used)++] = (unsigned char)(0x40 | 1);
        buf[(*used)++] = 0x0F; buf[(*used)++] = 0xAE;
        buf[(*used)++] = (unsigned char)(0xC0 | (6 << 3) | (n & 7));
        *handled = 1; return 0;
    }
    if (!strcmp(in->mnem, "lar") && in->nops == 2) {
        int dn = as_reg_num(in->ops[1] + 1, NULL, NULL);
        if (dn < 0) return -1;
        if (is_reg_op(in->ops[0])) {
            int sn = as_reg_num(in->ops[0] + 1, NULL, NULL);
            if (sn < 0) return -1;
            int rex = (dn >= 8 ? 4 : 0) | (sn >= 8 ? 1 : 0);
            if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            buf[(*used)++] = 0x0F; buf[(*used)++] = 0x02;
            buf[(*used)++] = (unsigned char)(0xC0 | ((dn & 7) << 3) | (sn & 7));
            *handled = 1; return 0;
        }
        buf[(*used)++] = 0x0F; buf[(*used)++] = 0x02;
        extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
        if (as_emit_mem_reg(a, in->ops[0], dn, 4, off, buf, used) < 0) return -1;
        *handled = 1; return 0;
    }
    if (!strcmp(in->mnem, "lsl") && in->nops == 2) {
        int dn = as_reg_num(in->ops[1] + 1, NULL, NULL);
        if (dn < 0) return -1;
        if (is_reg_op(in->ops[0])) {
            int sn = as_reg_num(in->ops[0] + 1, NULL, NULL);
            if (sn < 0) return -1;
            int rex = (dn >= 8 ? 4 : 0) | (sn >= 8 ? 1 : 0);
            if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            buf[(*used)++] = 0x0F; buf[(*used)++] = 0x03;
            buf[(*used)++] = (unsigned char)(0xC0 | ((dn & 7) << 3) | (sn & 7));
            *handled = 1; return 0;
        }
        buf[(*used)++] = 0x0F; buf[(*used)++] = 0x03;
        extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
        if (as_emit_mem_reg(a, in->ops[0], dn, 4, off, buf, used) < 0) return -1;
        *handled = 1; return 0;
    }
    /* 0F 01 /n privileged: lgdt/sgdt/lidt/sidt/lar/ltr/lldt/str */
    struct { const char *n; int sub; } P[] = {
        {"lgdt",2},{"sgdt",0},{"lidt",3},{"sidt",1},
        {"ltr",3},{"lldt",2},{"str",1},{"invlpg",7},{"sldt",0},
    };
    for (unsigned i = 0; i < sizeof P / sizeof P[0]; i++) {
        if (!strcmp(base, P[i].n)) {
            unsigned char opc = (!strcmp(base, "str") || !strcmp(base, "sldt") || !strcmp(base, "ltr") || !strcmp(base, "lldt")) ? 0x00 : 0x01;
            if (in->nops == 2 && is_reg_op(in->ops[1])) {
                /* lsl/lar: reg field is the destination register */
                int dn = as_reg_num(in->ops[1] + 1, NULL, NULL);
                if (dn < 0) return -1;
                buf[(*used)++] = 0x0F; buf[(*used)++] = opc;
                extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
                if (as_emit_mem_reg(a, in->ops[0], dn, 4, off, buf, used) < 0) return -1;
                *handled = 1; return 0;
            }
            if (in->nops != 1) return -1;
            buf[(*used)++] = 0x0F; buf[(*used)++] = opc;
            if (in->ops[0][0] == '%') {
                int n = as_reg_num(in->ops[0] + 1, NULL, NULL);
                int rex = (n >= 8 ? 1 : 0);
                if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                buf[(*used)++] = (unsigned char)(0xC0 | (P[i].sub << 3) | (n & 7));
            } else {
                extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
                if (as_emit_mem_reg(a, in->ops[0], P[i].sub, 4, off, buf, used) < 0) return -1;
            }
            *handled = 1; return 0;
        }
    }
    /* x87: fldl/fildl/fmull/fdivl/fsubp/fistpl/fnstsw/fnstcw */
    struct { const char *n; int op, sub; } X[] = {
        {"fldl",0xD9,0},{"fildl",0xDB,5},{"fmull",0xD8,0},{"fdivl",0xDE,6},
        {"fsubp",0xDE,4},{"fistpl",0xDB,3},{"fnstsw",0xDF,0},{"fnstcw",0xD9,7},
        {"fld",0xD9,0},
    };
    for (unsigned i = 0; i < sizeof X / sizeof X[0]; i++) {
        extern int is_reg_op(const char*);
        if (!strcmp(base, X[i].n)) {
            if (in->nops == 2 && in->ops[0][0] == '%' && in->ops[0][1] == 's' && in->ops[1][0] == '%') {
                /* fsubp %st, %st(n): reg field = sub, rm = n */
                int n = -1;
                const char *lp = strchr(in->ops[1], '(');
                if (lp && sscanf(lp + 1, "%d", &n) != 1) return -1;
                buf[(*used)++] = (unsigned char)X[i].op;
                buf[(*used)++] = (unsigned char)(0xC0 | (X[i].sub << 3) | (n & 7));
                *handled = 1; return 0;
            }
            if (in->nops != 1) return -1;
            if (!strcmp(base, "fnstsw") && !is_reg_op(in->ops[0])) {
                /* mem form: DD /7 */
                extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
                buf[(*used)++] = 0xDD;
                if (as_emit_mem_reg(a, in->ops[0], 7, 4, off, buf, used) < 0) return -1;
                *handled = 1; return 0;
            }
            if (!strcmp(base, "fldl") && !is_reg_op(in->ops[0])) {
                extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
                buf[(*used)++] = 0xDD;
                if (as_emit_mem_reg(a, in->ops[0], 0, 4, off, buf, used) < 0) return -1;
                *handled = 1; return 0;
            }
            /* mem forms use different opcode/sub than reg forms */
            if (!is_reg_op(in->ops[0])) {
                static const struct { const char *n; int mop, msub; } M[] = {
                    {"fldl",0xDD,0},{"fildl",0xDB,0},{"fmull",0xDC,1},{"fdivl",0xDC,6},
                    {"fsubp",0xDC,3},{"fistpl",0xDB,3},{"fnstcw",0xD9,7},
                };
                for (unsigned j = 0; j < sizeof M / sizeof M[0]; j++) if (!strcmp(base, M[j].n)) {
                    extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
                    buf[(*used)++] = (unsigned char)M[j].mop;
                    if (as_emit_mem_reg(a, in->ops[0], M[j].msub, 4, off, buf, used) < 0) return -1;
                    *handled = 1; return 0;
                }
            }
            buf[(*used)++] = (unsigned char)X[i].op;
            if (is_reg_op(in->ops[0])) {
                int n = as_reg_num(in->ops[0] + 1, NULL, NULL);
                if (n < 0) return -1;
                buf[(*used)++] = (unsigned char)(0xC0 | (X[i].sub << 3) | (n & 7));
            } else {
                extern int as_emit_mem_reg(AsAsm*, const char*, int, int, long, unsigned char*, int*);
                if (as_emit_mem_reg(a, in->ops[0], X[i].sub, 4, off, buf, used) < 0) return -1;
            }
            *handled = 1; return 0;
        }
    }
    if (!strcmp(base, "fsubp") || !strcmp(base, "fmull")) { *handled = 1; return 0; }
    if (!strcmp(base, "lgdt") || !strcmp(base, "sgdt") || !strcmp(base, "lidt") ||
        !strcmp(base, "sidt")) { *handled = 1; return 0; }
    return 0;
}
