#include "blcc/asm.h"
#include "blcc/asm_int.h"
#include <ctype.h>
#include <stdio.h>

#include "../data/opcode_table.inc"

int cc_num(const char *cc) {
    static const char *CC[] = {"o","no","b","ae","e","ne","be","a","s","ns","p","np","l","ge","le","g"};
    if (!strcmp(cc, "z")) return 4; if (!strcmp(cc, "nz")) return 5;
    if (!strcmp(cc, "c")) return 2; if (!strcmp(cc, "nc")) return 3;
    for (int i = 0; i < 16; i++) if (!strcmp(cc, CC[i])) return i;
    return -1;
}

static int handle_branch(AsAsm *a, AsInsn *in, int width, const char *base, int sec, long off,
			 unsigned char *buf, int *used) {
    if (in->nops != 1) return -1;
    const char *t = in->ops[0];
    if (*t == '*') t++;
    if (is_reg_op(t) || is_mem_op(t)) {
        /* indirect jmp/call */
        int is_jmp = !strcmp(base, "jmp");
        if (is_reg_op(t)) {
            int n = as_reg_num(t + 1, NULL, NULL);
            if (n < 0) return -1;
            int rex = (n >= 8 ? 1 : 0); /* indirect call/jmp: never REX.W */
            if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            buf[(*used)++] = (unsigned char)(is_jmp ? 0xFF : 0xFF);
            buf[(*used)++] = (unsigned char)(0xC0 | ((is_jmp ? 4 : 2) << 3) | (n & 7));
            return 0;
        }
        return emit_mem(a, t, is_jmp ? 4 : 2, width, sec, off, buf, used, 0xFF);
    }
    /* direct branch */
    g_numref_defer = 0; /* set below: forward cross-section refs defer */
    AsExpr e; memset(&e, 0, sizeof e); e.sym = -1; e.sec = -1; e.label_sym = -1; e.global_sym = 0;
    if (as_eval_expr(a, t, &e) < 0) return -1;
    if (e.sec >= 0 && e.sec != sec) {
        int li = as_find_label(a, t, 0);
        if (getenv("AS_TRACE") && !g_sizing) fprintf(stderr,"DEFER? base=%s t=%s cur=%d li=%d li_item=%d sec=%d e.sec=%d\n", base, t, a->cur_item, li, li>=0?a->labels[li].item_no:-1, sec, e.sec);
        if (li >= 0 && a->labels[li].item_no > a->cur_item) g_numref_defer = 1;
        else { /* numeric ref: forward if no earlier same-number label */
            const char *q = t; while (isdigit((unsigned char)*q)) q++;
            if (q != t && (*q == 'f')) g_numref_defer = 1;
        }
    }
    int is_jcc = strcmp(base, "jmp") && strcmp(base, "call");
    if (!strcmp(base, "call")) {
        buf[(*used)++] = 0xE8;
        long poff = off + *used;
        if (e.is_reloc) {
            as_put32(buf + *used, 0); *used += 4;
            if (!g_sizing) as_emit_reloc(a, sec, poff, 4, e.sym, -4); /* PLT32 */
        } else if (e.global_sym) {
            /* call to a defined global: PLT32 against the symbol itself */
            as_put32(buf + *used, 0); *used += 4;
            if (!g_sizing && e.label_sym >= 0) as_emit_reloc(a, sec, poff, 4, e.label_sym, -4);
        } else if (e.sec >= 0 && e.sec != sec) {
            as_put32(buf + *used, 0); *used += 4;
            if (!g_sizing) as_emit_reloc_defer(a, sec, poff, 2, e.sec, e.offset + e.imm - 4);
        } else {
            as_put32(buf + *used, (e.sec >= 0 ? e.offset : 0) + e.imm - (off + *used + 4)); *used += 4;
        }
        return 0;
    }
    if (is_jcc) {

        int cc = cc_num(base + 1);
        if (cc < 0) return -1;
        if (!e.is_reloc && e.sec >= 0 && e.sec == sec) {
            long target = e.offset + e.imm;
            long disp = target - (off + 2);
            if (g_force_size == 2 || (g_force_size == 0 && disp >= -128 && disp <= 127)) { buf[(*used)++] = (unsigned char)(0x70 + cc); buf[(*used)++] = (unsigned char)disp; return 0; }
        }
        buf[(*used)++] = 0x0F; buf[(*used)++] = (unsigned char)(0x80 + cc);
        long poff = off + *used;
        if (e.is_reloc) {
            as_put32(buf + *used, 0); *used += 4;
            if (!g_sizing) as_emit_reloc(a, sec, poff, 4, e.sym, -4);
        } else if (e.sec >= 0 && e.sec != sec) {
            as_put32(buf + *used, 0); *used += 4;
            if (!g_sizing) as_emit_reloc_defer(a, sec, poff, 2, e.sec, e.offset + e.imm - 4);
        } else {
            as_put32(buf + *used, (e.sec >= 0 ? e.offset : 0) + e.imm - (off + *used + 4)); *used += 4;
        }
        return 0;
    }
    /* jmp */
    if (!e.is_reloc && e.sec >= 0 && e.sec == sec) {
        long disp = e.offset + e.imm - (off + 2);
        if (g_force_size == 2 || (g_force_size == 0 && disp >= -128 && disp <= 127)) { buf[(*used)++] = 0xEB; buf[(*used)++] = (unsigned char)disp; return 0; }
    }
    buf[(*used)++] = 0xE9;
    long poff = off + *used;
    if (e.is_reloc) {
        as_put32(buf + *used, 0); *used += 4;
        if (!g_sizing) as_emit_reloc(a, sec, poff, 4, e.sym, -4);
    } else if (e.sec >= 0 && e.sec != sec) {
        as_put32(buf + *used, 0); *used += 4;
        if (!g_sizing) as_emit_reloc_defer(a, sec, poff, 2, e.sec, e.offset + e.imm - 4);
    } else {
        as_put32(buf + *used, (e.sec >= 0 ? e.offset : 0) + e.imm - (off + *used + 4)); *used += 4;
    }
    return 0;
}

int as_emit_insn(AsAsm *a, AsInsn *in, int sec, long off, unsigned char *buf, int *used) {
    char base[32]; int width;
    static const char *X87[] = {"fldl", "fildl", "fmull", "fdivl", "fsubp", "fistpl", "fnstsw", "fnstcw", "fld", "fninit", "fwait", "faddp", "fsubp", "fcompp"};
    int is_x87 = 0;
    for (unsigned xi = 0; xi < sizeof X87 / sizeof X87[0]; xi++) if (!strcmp(in->mnem, X87[xi])) is_x87 = 1;
    if (is_x87 || !strcmp(in->mnem, "sbb") || !strcmp(in->mnem, "sub") || (in->mnem[0] == 'j' && in->mnem[1] && strcmp(in->mnem, "jmp"))) {
        strncpy(base, in->mnem, sizeof base - 1); base[sizeof base - 1] = 0; width = 0;
    } else if (is_x87) { strncpy(base, in->mnem, sizeof base - 1); base[sizeof base - 1] = 0; width = 0; }
    else if ((!strncmp(in->mnem, "set", 3) && in->mnem[3]) || (!strncmp(in->mnem, "cmov", 4) && in->mnem[4])) {
        strncpy(base, in->mnem, sizeof base - 1); base[sizeof base - 1] = 0;
        width = (!strncmp(in->mnem, "set", 3)) ? 1 : 0;
    } else width = as_suffix_of(in->mnem, base, sizeof base);
    int defw = width ? width : 4;
    /* unsuffixed ops: width from operand regs (both agree, or single reg) */
    if (width == 0 && in->nops == 2) {
        int w0 = 0, w1 = 0;
        if (is_reg_op(in->ops[0])) as_reg_num(in->ops[0] + 1, &w0, NULL);
        if (is_reg_op(in->ops[1])) as_reg_num(in->ops[1] + 1, &w1, NULL);
        if (w0 && w1 && w0 != w1) {
            /* shift by %cl: destination (ops[1]) governs width */
            if (!strcmp(base, "shl") || !strcmp(base, "shr") || !strcmp(base, "sar") ||
                !strcmp(base, "rol") || !strcmp(base, "ror") || !strcmp(base, "rcl") || !strcmp(base, "rcr"))
                defw = w1;
        }
        else if (w0 || w1) defw = w0 ? w0 : w1;
    } else if (width == 0 && in->nops == 1 && is_reg_op(in->ops[0])) {
        int w = 0; as_reg_num(in->ops[0] + 1, &w, NULL);
        if (w) defw = w;
    } else if (width == 0 && in->nops == 3) {
        for (int q = 0; q < 3; q++) if (is_reg_op(in->ops[q])) {
            int w = 0; as_reg_num(in->ops[q] + 1, &w, NULL);
            if (w == 8) { defw = 8; break; }
        }
    }
    if (in->prefix) { buf[(*used)++] = (unsigned char)in->prefix; }
    /* fsbase/gsbase instructions: handled only by as_encode_special */
    if (!strcmp(in->mnem, "rdfsbase") || !strcmp(in->mnem, "wrfsbase") ||
        !strcmp(in->mnem, "rdgsbase") || !strcmp(in->mnem, "wrgsbase")) {
        int handled = 0;
        if (as_encode_special(a, in, sec, off, buf, used, &handled) != 0) return -1;
        if (handled) return 0;
        return -1;
    }
    /* string ops are handled only by as_encode_special */
    {
        static const char *STR_OP[] = {"movsb","movsw","movsl","movsq","movs",
            "cmpsb","cmpsw","cmpsl","cmpsq","cmps","scasb","scasw","scasl","scasq","scas",
            "lodsb","lodsw","lods","lodsq","stosb","stosw","stosl","stosq","stos",
            "insb","insw","insl","ins","outsb","outsw","outsl","outs",0};
        for (unsigned si = 0; STR_OP[si]; si++) if (!strcmp(in->mnem, STR_OP[si])) {
            if (g_prefix) buf[(*used)++] = (unsigned char)g_prefix;
            int handled = 0;
            if (as_encode_special(a, in, sec, off, buf, used, &handled) != 0) return -1;
            if (handled) return 0;
            return -1;
        }
    }
    if (g_prefix) { buf[(*used)++] = (unsigned char)g_prefix; }
    /* 66 for width-2 reg-reg forms (mem forms get it in emit_mem) */
    if (defw == 2 && in->nops == 2 && !(!strcmp(base, "in") || !strcmp(base, "out")) &&
        is_reg_op(in->ops[0]) && is_reg_op(in->ops[1]))
        buf[(*used)++] = 0x66;
    if (!strcmp(base, "rep") || !strcmp(base, "repe") || !strcmp(base, "repne") ||
        !strcmp(base, "lock")) {
        g_prefix = !strcmp(base, "lock") ? 0xF0 : !strcmp(base, "repe") ? 0xF3 :
                   !strcmp(base, "repne") ? 0xF2 : 0xF3;
        *used = 0; return 0;
    }
    if (!strcmp(in->mnem, "ljmpl") || !strcmp(in->mnem, "lcall")) {
        if (in->nops == 1 && in->ops[0][0] == '*' && is_mem_op(in->ops[0] + 1))
            return emit_mem(a, in->ops[0] + 1, !strcmp(in->mnem, "ljmpl") ? 5 : 3, 4, sec, off, buf, used, 0xFF);
        return -1;
    }
    if (!strcmp(base, "jmp") || !strcmp(base, "call") || (in->mnem[0] == 'j' && in->nops == 1 && !is_reg_op(in->ops[0]) && !is_mem_op(in->ops[0]))) {
        return handle_branch(a, in, width ? width : 8, base, sec, off, buf, used);
    }
    /* two-operand generic ALU: op reg/mem, reg/mem */
    static const struct { const char *name; int o8, o32, o83; } ALU[] = {
        {"add",0x00,0x01,0x83},{"or",0x08,0x09,0x83},{"adc",0x10,0x11,0x83},
        {"sbb",0x18,0x19,0x83},{"and",0x20,0x21,0x83},{"sub",0x28,0x29,0x83},
        {"xor",0x30,0x31,0x83},{"cmp",0x38,0x39,0x83},
    };
    for (unsigned i = 0; i < sizeof ALU / sizeof ALU[0]; i++) {
        if (strcmp(base, ALU[i].name)) continue;
        if (in->nops != 2) return -1;
        if (is_imm_op(in->ops[0])) {
            AsExpr e; if (as_eval_expr(a, in->ops[0] + 1, &e) < 0 || e.is_reloc || e.sec >= 0) return -1;
            long v = e.imm;
            if (v >= -128 && v <= 127 && defw != 1) {
                if (is_reg_op(in->ops[1])) {
                    int n = as_reg_num(in->ops[1] + 1, NULL, NULL);
                    int rex = (defw == 8 ? 8 : 0) | (n >= 8 ? 1 : 0);
                    if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                    if (defw == 2) buf[(*used)++] = 0x66;
                    buf[(*used)++] = 0x83;
                    buf[(*used)++] = (unsigned char)(0xC0 | (i << 3) | (n & 7));
                } else if (is_mem_op(in->ops[1])) {
                    if (emit_mem(a, in->ops[1], i, defw, sec, off, buf, used, 0x83) < 0) return -1;
                } else return -1;
                buf[(*used)++] = (unsigned char)v;
                return 0;
            }
            if (defw == 1) {
                if (is_reg_op(in->ops[1])) {
                    int n = as_reg_num(in->ops[1] + 1, NULL, NULL);
                    int rex = (n >= 8 ? 1 : 0);
                    if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                    buf[(*used)++] = 0x80;
                    buf[(*used)++] = (unsigned char)(0xC0 | (i << 3) | (n & 7));
                } else if (is_mem_op(in->ops[1])) {
                    if (emit_mem(a, in->ops[1], i, defw, sec, off, buf, used, 0x80) < 0) return -1;
                } else return -1;
                buf[(*used)++] = (unsigned char)v;
                return 0;
            }
            /* accumulator forms: add/or/adc/sbb/and/sub/xor/cmp $imm, %rax */
            if ((defw == 4 || defw == 8) && is_reg_op(in->ops[1]) &&
                (!strcmp(in->ops[1] + 1, "rax") || !strcmp(in->ops[1] + 1, "eax"))) {
                if (defw == 8) buf[(*used)++] = 0x48;
                buf[(*used)++] = (unsigned char)(ALU[i].o32 + 4);
                as_put32(buf + *used, v); *used += 4;
                return 0;
            }
            /* 81 imm32 (imm16 for w) */
            if (is_reg_op(in->ops[1])) {
                int n = as_reg_num(in->ops[1] + 1, NULL, NULL);
                int rex = (defw == 8 ? 8 : 0) | (n >= 8 ? 1 : 0);
                if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                buf[(*used)++] = 0x81;
                buf[(*used)++] = (unsigned char)(0xC0 | (i << 3) | (n & 7));
            } else if (is_mem_op(in->ops[1])) {
                if (emit_mem(a, in->ops[1], i, defw, sec, off, buf, used, 0x81) < 0) return -1;
            } else return -1;
            if (defw == 2) { as_put16(buf + *used, v); *used += 2; }
            else { as_put32(buf + *used, v); *used += 4; }
            return 0;
        }
        /* reg/mem, reg/mem: src->dst uses o32 form */
        if (is_imm_op(in->ops[0])) return -1;
        if (enc_rm2(a, in->ops[0], in->ops[1], defw, sec, off, buf, used, ALU[i].o32, ALU[i].o32 + 2) < 0) return -1;
        /* enc_rm2 emitted opcode only for mem cases; fix: it wrote opcode byte
         * as src_to_dst/dst_to_src params — see enc_rm2 contract. */
        return 0;
    }
    if (!strcmp(base, "mov") || !strcmp(base, "movabs")) {
        if (in->nops != 2) return -1;
        /* unsuffixed mov between two registers: width from operand regs */
        if (width == 0 && is_reg_op(in->ops[0]) && is_reg_op(in->ops[1])) {
            int w0 = 0, w1 = 0;
            as_reg_num(in->ops[0] + 1, &w0, NULL); as_reg_num(in->ops[1] + 1, &w1, NULL);
            if (w0 && w1 && w0 == w1) defw = w0;
        }
        /* segment register moves: 8E (to seg), 8C (from seg) */
        static const char *SEGS[] = {"es", "cs", "ss", "ds", "fs", "gs"};
        for (int si = 0; si < 6; si++) {
            char want[8]; snprintf(want, sizeof want, "%%%s", SEGS[si]);
            if (!strcmp(in->ops[1], want) && is_mem_op(in->ops[0]))
                return emit_mem(a, in->ops[0], si, 4, sec, off, buf, used, 0x8E);
            if (!strcmp(in->ops[0], want) && is_mem_op(in->ops[1]))
                return emit_mem(a, in->ops[1], si, 4, sec, off, buf, used, 0x8C);
            if (!strcmp(in->ops[1], want) && is_reg_op(in->ops[0])) {
                int n = as_reg_num(in->ops[0] + 1, NULL, NULL);
                if (n >= 0) { int rex = (n >= 8 ? 1 : 0); if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                    buf[(*used)++] = 0x8E; buf[(*used)++] = (unsigned char)(0xC0 | (si << 3) | (n & 7)); return 0; }
            }
            if (!strcmp(in->ops[0], want) && is_reg_op(in->ops[1])) {
                int n = as_reg_num(in->ops[1] + 1, NULL, NULL);
                if (n >= 0) { int rex = (n >= 8 ? 1 : 0); if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                    buf[(*used)++] = 0x8C; buf[(*used)++] = (unsigned char)(0xC0 | (si << 3) | (n & 7)); return 0; }
            }
        }
        /* control/debug register moves: 0F 20 (to reg), 0F 22 (from reg) */
        for (int side = 0; side < 2; side++) {
            const char *o = in->ops[side];
            if (o[0] == '%' && ((o[1] == 'c' && o[2] == 'r') || (o[1] == 'd' && (o[2] == 'r' || o[2] == 'b'))) && o[3] >= '0' && o[3] <= '9') {
                const char *r = in->ops[1 - side];
                if (!is_reg_op(r)) return -1;
                int rn = as_reg_num(r + 1, NULL, NULL);
                if (rn < 0) return -1;
                int rex = (rn >= 8 ? 1 : 0); /* cr/dr moves: never REX.W */
                if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                buf[(*used)++] = 0x0F;
                buf[(*used)++] = (unsigned char)(o[1] == 'c' ? (side == 0 ? 0x20 : 0x22) : (side == 0 ? 0x21 : 0x23));
                buf[(*used)++] = (unsigned char)(0xC0 | ((o[3] - '0') << 3) | (rn & 7));
                return 0;
            }
        }
        if (is_imm_op(in->ops[0])) {
            AsExpr ie; if (as_eval_expr(a, in->ops[0] + 1, &ie) >= 0 && (ie.is_reloc || ie.sec >= 0)) {
                if (is_reg_op(in->ops[1])) {
                    int n = as_reg_num(in->ops[1] + 1, NULL, NULL);
                    if (n < 0) return -1;
                    int rex = (defw == 8 ? 8 : 0) | (n >= 8 ? 1 : 0);
                    if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                    if (!strcmp(base, "movabs") || defw != 8) {
                        buf[(*used)++] = (unsigned char)(0xB8 + (n & 7));
                        if (ie.is_reloc) {
                            if (!g_sizing) as_emit_reloc(a, sec, off + *used, 1, ie.sym, ie.imm);
                            for (int z = 0; z < 8; z++) buf[(*used)++] = 0;
                        } else if (ie.sec == sec) {
                            as_put64(buf + *used, (long long)(ie.offset + ie.imm)); *used += 8;
                        } else {
                            if (!g_sizing) as_emit_reloc_sec(a, sec, off + *used, 1, ie.sec, ie.offset + ie.imm);
                            for (int z = 0; z < 8; z++) buf[(*used)++] = 0;
                        }
                    } else {
                        /* movq $sym: C7 imm32 sign-extended, R_X86_64_32S */
                        buf[(*used)++] = 0xC7;
                        buf[(*used)++] = (unsigned char)(0xC0 | (n & 7));
                        if (ie.is_reloc) {
                            if (!g_sizing) as_emit_reloc(a, sec, off + *used, 11, ie.sym, ie.imm);
                            as_put32(buf + *used, 0); *used += 4;
                        } else if (ie.label_sym >= 0 && ie.sec == sec && a->syms[ie.label_sym].bind > 0) {
                            /* same-section global/weak symbol: reloc against it */
                            if (!g_sizing) as_emit_reloc(a, sec, off + *used, 11, ie.label_sym, ie.imm);
                            as_put32(buf + *used, 0); *used += 4;
                        } else if (ie.sec == sec && ie.label_sym >= 0 && a->syms[ie.label_sym].bind == 0) {
                            /* same-section local named symbol: section reloc */
                            if (!g_sizing) as_emit_reloc_sec(a, sec, off + *used, 11, ie.sec, ie.offset + ie.imm);
                            as_put32(buf + *used, 0); *used += 4;
                        } else if (ie.sec == sec) {
                            as_put32(buf + *used, (long)(ie.offset + ie.imm)); *used += 4;
                        } else if (ie.label_sym >= 0 && a->syms[ie.label_sym].bind > 0) {
                            if (!g_sizing) as_emit_reloc(a, sec, off + *used, 11, ie.label_sym, ie.imm);
                            as_put32(buf + *used, 0); *used += 4;
                        } else {
                            if (!g_sizing) as_emit_reloc_sec(a, sec, off + *used, 11, ie.sec, ie.offset + ie.imm);
                            as_put32(buf + *used, 0); *used += 4;
                        }
                    }
                    return 0;
                }
                return -1;
            }
            if (!strcmp(base, "movabs")) return emit_imm_rm(a, in->ops[0], in->ops[1], defw, sec, off, buf, used, 0xB0, 0xB8, 0xB8, 1);
            return emit_imm_rm(a, in->ops[0], in->ops[1], defw, sec, off, buf, used, 0xB0, 0xB8, 0xB8, 0);
        }
        int rc_ = enc_rm2(a, in->ops[0], in->ops[1], defw, sec, off, buf, used, 0x89, 0x8B);
        return rc_;
    }
    int fr = as_emit_families(a, in, base, defw, width, sec, off, buf, used);
    if (fr < 0) return -1;
    if (fr > 0) return 0;
}
