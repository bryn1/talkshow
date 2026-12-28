/* reason: one inseparable encoding-family dispatch table (gas tc-i386.c
 * opcode families) — splitting it would break the single mnemonic->family law. */
#include "blcc/asm.h"
#include "blcc/asm_int.h"
#include <ctype.h>
#include <stdio.h>
/* Encoding families: test/lea/push/pop/neg/.../movz-movsx blocks of
 * as_emit_insn. Returns 1 handled, -1 error, 0 not handled (fall through
 * to as_encode_special). */
int as_emit_families(AsAsm *a, AsInsn *in, const char *base, int defw,
                     int width, int sec, long off, unsigned char *buf, int *used) {
    (void)width;
    if (!strcmp(base, "test")) {
        if (in->nops != 2) return -1;
        if (is_imm_op(in->ops[0])) {
            AsExpr e; if (as_eval_expr(a, in->ops[0] + 1, &e) < 0 || e.is_reloc || e.sec >= 0) return -1;
            if (is_reg_op(in->ops[1])) {
                int n = as_reg_num(in->ops[1] + 1, NULL, NULL);
                if (n == 0) {
                    if (defw == 1) { buf[(*used)++] = 0xA8; buf[(*used)++] = (unsigned char)e.imm; }
                    else if (defw == 2) { buf[(*used)++] = 0xA9; as_put16(buf + *used, e.imm); *used += 2; }
                    else { buf[(*used)++] = 0xA9; as_put32(buf + *used, e.imm); *used += 4; }
                    return 1;
                }
                int rex = (defw == 8 ? 8 : 0) | (n >= 8 ? 1 : 0);
                if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                buf[(*used)++] = (unsigned char)(defw == 1 ? 0xF6 : 0xF7);
                buf[(*used)++] = (unsigned char)(0xC0 | (n & 7));
                if (defw == 1) buf[(*used)++] = (unsigned char)e.imm;
                else if (defw == 2) { as_put16(buf + *used, e.imm); *used += 2; }
                else { as_put32(buf + *used, e.imm); *used += 4; }
                return 1;
            }
            if (is_mem_op(in->ops[1])) {
                if (emit_mem(a, in->ops[1], 0, defw, sec, off, buf, used, defw == 1 ? 0xF6 : 0xF7) < 0) return -1;
                if (defw == 1) buf[(*used)++] = (unsigned char)e.imm;
                else if (defw == 2) { as_put16(buf + *used, e.imm); *used += 2; }
                else { as_put32(buf + *used, e.imm); *used += 4; }
                return 1;
            }
            return -1;
        }
        return enc_rm2(a, in->ops[0], in->ops[1], defw, sec, off, buf, used, 0x85, 0x84);
    }
    if (!strcmp(base, "lea")) {
        if (in->nops != 2 || !is_mem_op(in->ops[0]) || !is_reg_op(in->ops[1])) return -1;
        int n = as_reg_num(in->ops[1] + 1, NULL, NULL);
        return emit_mem(a, in->ops[0], n, defw, sec, off, buf, used, 0x8D);
    }
    if (!strcmp(base, "push")) {
        if (in->nops == 1 && is_reg_op(in->ops[0])) {
            int n = as_reg_num(in->ops[0] + 1, NULL, NULL);
            if (defw == 2) buf[(*used)++] = 0x66;
            int rex = (n >= 8 ? 1 : 0); if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            buf[(*used)++] = (unsigned char)(0x50 + (n & 7)); return 1;
        }
        if (in->nops == 1 && is_mem_op(in->ops[0])) { return emit_mem(a, in->ops[0], 6, 4, sec, off, buf, used, 0xFF); }
        if (in->nops == 1 && is_imm_op(in->ops[0])) {
            AsExpr e;
            if (as_eval_expr(a, in->ops[0] + 1, &e) < 0) {
                if (!g_sizing) return -1;
                memset(&e, 0, sizeof e); e.imm = 0;
            }
            if (e.is_reloc || e.sec >= 0) {
                /* push $sym: 68 imm32 with R_X86_64_32S reloc */
                buf[(*used)++] = 0x68;
                if (!g_sizing) {
                    if (e.is_reloc) as_emit_reloc(a, sec, off + *used, 11, e.sym, e.imm);
                    else as_emit_reloc_sec(a, sec, off + *used, 11, e.sec, e.offset + e.imm);
                }
                as_put32(buf + *used, 0); *used += 4;
                return 1;
            }
            if (defw == 8) { buf[(*used)++] = 0x68; as_put32(buf + *used, e.imm); *used += 4; }
            else if (e.imm >= -128 && e.imm <= 127) { buf[(*used)++] = 0x6A; buf[(*used)++] = (unsigned char)e.imm; }
            else { buf[(*used)++] = 0x68; as_put32(buf + *used, e.imm); *used += 4; }
            return 1;
        }
        return -1;
    }
    if (!strcmp(base, "pop")) {
        if (in->nops == 1 && is_reg_op(in->ops[0])) {
            int n = as_reg_num(in->ops[0] + 1, NULL, NULL);
            if (defw == 2) buf[(*used)++] = 0x66;
            int rex = (n >= 8 ? 1 : 0); if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            buf[(*used)++] = (unsigned char)(0x58 + (n & 7)); return 1;
        }
        if (in->nops == 1 && is_mem_op(in->ops[0])) { return emit_mem(a, in->ops[0], 0, 4, sec, off, buf, used, 0x8F); }
        return -1;
    }
    if (!strcmp(base, "neg") || !strcmp(base, "not") || !strcmp(base, "inc") || !strcmp(base, "dec")) {
        int sub = !strcmp(base, "neg") ? 3 : !strcmp(base, "not") ? 2 : !strcmp(base, "inc") ? 0 : 1;
        if (in->nops != 1) return -1;
        return emit_group(a, in->ops[0], defw, sub, sec, off, buf, used,
                          (!strcmp(base, "inc") || !strcmp(base, "dec")) ? 0xFF : 0);
    }
    if (!strcmp(base, "imul")) {
        if (in->nops == 3 && is_imm_op(in->ops[0])) {
            AsExpr e; if (as_eval_expr(a, in->ops[0] + 1, &e) < 0 || e.is_reloc || e.sec >= 0) return -1;
            if (is_reg_op(in->ops[1]) && is_reg_op(in->ops[2])) {
                int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL), n2 = as_reg_num(in->ops[2] + 1, NULL, NULL);
                int rex = (defw == 8 ? 8 : 0) | (n2 >= 8 ? 4 : 0) | (n1 >= 8 ? 1 : 0);
                if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                if (e.imm >= -128 && e.imm <= 127) { buf[(*used)++] = 0x6B; buf[(*used)++] = (unsigned char)(0xC0 | (n2 & 7) << 3 | (n1 & 7)); buf[(*used)++] = (unsigned char)e.imm; }
                else { buf[(*used)++] = 0x69; buf[(*used)++] = (unsigned char)(0xC0 | (n2 & 7) << 3 | (n1 & 7)); as_put32(buf + *used, e.imm); *used += 4; }
                return 1;
            }
            return -1;
        }
        if (in->nops == 2 && is_imm_op(in->ops[0])) {
            AsExpr e; if (as_eval_expr(a, in->ops[0] + 1, &e) < 0 || e.is_reloc || e.sec >= 0) return -1;
            if (is_reg_op(in->ops[1])) {
                int n = as_reg_num(in->ops[1] + 1, NULL, NULL);
                int rex = (defw == 8 ? 8 : 0) | (n >= 8 ? 1 : 0);
                if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                if (e.imm >= -128 && e.imm <= 127) { buf[(*used)++] = 0x6B; buf[(*used)++] = (unsigned char)(0xC0 | (n << 3) | (n & 7)); buf[(*used)++] = (unsigned char)e.imm; }
                else { buf[(*used)++] = 0x69; buf[(*used)++] = (unsigned char)(0xC0 | (n << 3) | (n & 7)); as_put32(buf + *used, e.imm); *used += 4; }
                return 1;
            }
            return -1;
        }
        if (in->nops == 2) {
            if (is_reg_op(in->ops[0]) && is_reg_op(in->ops[1])) {
                int n0 = as_reg_num(in->ops[0] + 1, NULL, NULL);
                int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
                int rex = (defw == 8 ? 8 : 0) | (n1 >= 8 ? 4 : 0) | (n0 >= 8 ? 1 : 0);
                if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                buf[(*used)++] = 0x0F; buf[(*used)++] = 0xAF;
                buf[(*used)++] = (unsigned char)(0xC0 | ((n1 & 7) << 3) | (n0 & 7));
                return 1;
            }
            if (is_mem_op(in->ops[0]) && is_reg_op(in->ops[1])) {
                int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
                int rex = (defw == 8 ? 8 : 0) | (n1 >= 8 ? 4 : 0);
                if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                buf[(*used)++] = 0x0F; buf[(*used)++] = 0xAF;
                g_suppress_rex = 1;
                int rc = emit_mem(a, in->ops[0], n1, defw, sec, off, buf, used, -1);
                g_suppress_rex = 0;
                return rc;
            }
            return -1;
        }
        if (in->nops == 1) {
            return emit_group(a, in->ops[0], defw, 5, sec, off, buf, used, 0);
        }
        return -1;
    }
    if (!strcmp(base, "idiv") || !strcmp(base, "div") || !strcmp(base, "mul")) {
        int sub = !strcmp(base, "idiv") ? 7 : !strcmp(base, "div") ? 6 : 4;
        if (in->nops != 1) return -1;
        return emit_group(a, in->ops[0], defw, sub, sec, off, buf, used, 0);
    }
    if (!strcmp(base, "xchg")) {
        if (in->nops != 2) return -1;
        if (is_reg_op(in->ops[0]) && is_reg_op(in->ops[1])) {
            int n0 = as_reg_num(in->ops[0] + 1, NULL, NULL);
            int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
            if (n0 == 0 || n1 == 0) {
                int other = n0 == 0 ? n1 : n0;
                int rex = (defw == 8 ? 8 : 0) | (other >= 8 ? 1 : 0);
                if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                buf[(*used)++] = (unsigned char)(0x90 + (other & 7));
                return 1;
            }
            int rex = (defw == 8 ? 8 : 0) | (n0 >= 8 ? 4 : 0) | (n1 >= 8 ? 1 : 0);
            if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            buf[(*used)++] = 0x87;
            buf[(*used)++] = (unsigned char)(0xC0 | ((n0 & 7) << 3) | (n1 & 7));
            return 1;
        }
        return enc_rm2(a, in->ops[0], in->ops[1], defw, sec, off, buf, used, 0x87, 0x86);
    }
    if (!strcmp(base, "cmpxchg") || !strcmp(base, "xadd")) {
        if (in->nops != 2) return -1;
        /* reg field = source (ops[0]), rm = destination (ops[1]) */
        int op = !strcmp(base, "cmpxchg") ? (defw == 1 ? 0xB0 : 0xB1) : (defw == 1 ? 0xC0 : 0xC1);
        if (is_reg_op(in->ops[0]) && is_reg_op(in->ops[1])) {
            int n0 = as_reg_num(in->ops[0] + 1, NULL, NULL);
            int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
            int rex = (defw == 8 ? 8 : 0) | (n0 >= 8 ? 4 : 0) | (n1 >= 8 ? 1 : 0);
            if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            buf[(*used)++] = 0x0F; buf[(*used)++] = (unsigned char)op;
            buf[(*used)++] = (unsigned char)(0xC0 | ((n0 & 7) << 3) | (n1 & 7));
            return 1;
        }
        if (is_reg_op(in->ops[0]) && is_mem_op(in->ops[1])) {
            int n0 = as_reg_num(in->ops[0] + 1, NULL, NULL);
            g_0f = 1;
            return emit_mem(a, in->ops[1], n0, defw, sec, off, buf, used, op);
        }
        if (is_mem_op(in->ops[0]) && is_reg_op(in->ops[1])) {
            int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
            g_0f = 1;
            return emit_mem(a, in->ops[0], n1, defw, sec, off, buf, used, op);
        }
        return -1;
    }
    if (!strcmp(base, "shl") || !strcmp(base, "shr") || !strcmp(base, "sar") ||
        !strcmp(base, "rol") || !strcmp(base, "ror") || !strcmp(base, "rcl") || !strcmp(base, "rcr")) {
        int sub = !strcmp(base, "shl") ? 4 : !strcmp(base, "shr") ? 5 : !strcmp(base, "sar") ? 7 :
                  !strcmp(base, "rol") ? 0 : !strcmp(base, "ror") ? 1 : !strcmp(base, "rcl") ? 2 : 3;
        if (in->nops == 1) {
            /* shift by 1: D0/D1 /sub */
            if (is_reg_op(in->ops[0])) {
                int n = as_reg_num(in->ops[0] + 1, NULL, NULL);
                int rex = (defw == 8 ? 8 : 0) | (n >= 8 ? 1 : 0);
                if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                if (defw == 2) buf[(*used)++] = 0x66;
                buf[(*used)++] = (unsigned char)(defw == 1 ? 0xD0 : 0xD1);
                buf[(*used)++] = (unsigned char)(0xC0 | (sub << 3) | (n & 7));
                return 1;
            }
            if (is_mem_op(in->ops[0])) {
                return emit_mem(a, in->ops[0], sub, defw, sec, off, buf, used, defw == 1 ? 0xD0 : 0xD1);
            }
            return -1;
        }
        if (in->nops != 2) return -1;
        if (is_imm_op(in->ops[0])) {
            AsExpr e; if (as_eval_expr(a, in->ops[0] + 1, &e) < 0) return -1;
            if (e.imm == 1) { /* GNU as: shift by 1 uses D0/D1 */
                if (is_reg_op(in->ops[1])) {
                    int n = as_reg_num(in->ops[1] + 1, NULL, NULL);
                    int rex = (defw == 8 ? 8 : 0) | (n >= 8 ? 1 : 0);
                    if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                    buf[(*used)++] = (unsigned char)(defw == 1 ? 0xD0 : 0xD1);
                    buf[(*used)++] = (unsigned char)(0xC0 | (sub << 3) | (n & 7));
                    return 1;
                }
                if (is_mem_op(in->ops[1])) {
                    return emit_mem(a, in->ops[1], sub, defw, sec, off, buf, used, defw == 1 ? 0xD0 : 0xD1);
                }
                return -1;
            }
            if (is_reg_op(in->ops[1])) {
                int n = as_reg_num(in->ops[1] + 1, NULL, NULL);
                int rex = (defw == 8 ? 8 : 0) | (n >= 8 ? 1 : 0);
                if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                if (defw == 2) buf[(*used)++] = 0x66;
                buf[(*used)++] = (unsigned char)(defw == 1 ? 0xC0 : 0xC1);
                buf[(*used)++] = (unsigned char)(0xC0 | (sub << 3) | (n & 7));
            } else if (is_mem_op(in->ops[1])) {
                if (emit_mem(a, in->ops[1], sub, defw, sec, off, buf, used, defw == 1 ? 0xC0 : 0xC1) < 0) return -1;
            } else return -1;
            buf[(*used)++] = (unsigned char)e.imm;
            return 1;
        }
        if (!strcmp(in->ops[0], "%cl")) {
            if (is_reg_op(in->ops[1])) {
                int n = as_reg_num(in->ops[1] + 1, NULL, NULL);
                int rex = (defw == 8 ? 8 : 0) | (n >= 8 ? 1 : 0);
                if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                if (defw == 2) buf[(*used)++] = 0x66;
                buf[(*used)++] = (unsigned char)(defw == 1 ? 0xD0 : 0xD3);
                buf[(*used)++] = (unsigned char)(0xC0 | (sub << 3) | (n & 7));
            } else if (is_mem_op(in->ops[1])) {
                if (emit_mem(a, in->ops[1], sub, defw, sec, off, buf, used, defw == 1 ? 0xD0 : 0xD3) < 0) return -1;
            } else return -1;
            return 1;
        }
        return -1;
    }
    if (!strncmp(base, "set", 3) && in->nops == 1 && is_reg_op(in->ops[0])) {
        int cc = cc_num(base + 3); if (cc < 0) return -1;
        int n = as_reg_num(in->ops[0] + 1, NULL, NULL);
        int rex = (n >= 8 ? 1 : 0) | (n >= 4 && n <= 7 ? 0x40 : 0);
        if (rex) buf[(*used)++] = (unsigned char)(0x40 | (rex & 0xF));
        buf[(*used)++] = 0x0F; buf[(*used)++] = (unsigned char)(0x90 + cc);
        buf[(*used)++] = (unsigned char)(0xC0 | (n & 7));
        return 1;
    }
    if (!strncmp(base, "set", 3) && in->nops == 1 && is_mem_op(in->ops[0])) {
        int cc = cc_num(base + 3); if (cc < 0) return -1;
        /* 0F 90+cc via emit_mem pre: need two-byte opcode, emit 0F first
         * is wrong order (REX must lead); use suppress path. */
        int rex = 0;
        /* emit_mem computes REX from width/reg; setcc width is 1, reg 0 */
        g_suppress_rex = 0;
        /* Write 0x0F then let emit_mem write ModRM with pre = opcode:
         * emit_mem writes REX before pre, so pre must carry 0F+cc — not
         * possible with one byte; emit 0F, then ModRM via a second call
         * is overkill: instead write REX manually then 0F, then call
         * emit_mem with suppress so ModRM follows. */
        if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
        buf[(*used)++] = 0x0F; buf[(*used)++] = (unsigned char)(0x90 + cc);
        g_suppress_rex = 1;
        int rc = emit_mem(a, in->ops[0], 0, 1, sec, off, buf, used, -1);
        g_suppress_rex = 0;
        return rc;
    }
    if (!strncmp(base, "cmov", 4) && in->nops == 2) {
        int cc = cc_num(base + 4); if (cc < 0) return -1;
        if (is_reg_op(in->ops[0]) && is_reg_op(in->ops[1])) {
            int n0 = as_reg_num(in->ops[0] + 1, NULL, NULL), n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
            int rex = (defw == 8 ? 8 : 0) | (n0 >= 8 ? 4 : 0) | (n1 >= 8 ? 1 : 0);
            if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            if (defw == 2) buf[(*used)++] = 0x66;
            buf[(*used)++] = 0x0F; buf[(*used)++] = (unsigned char)(0x40 + cc);
            buf[(*used)++] = (unsigned char)(0xC0 | ((n1 & 7) << 3) | (n0 & 7));
            return 1;
        }
        if (is_mem_op(in->ops[0]) && is_reg_op(in->ops[1])) {
            int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
            if (defw == 2) buf[(*used)++] = 0x66;
            buf[(*used)++] = 0x0F; buf[(*used)++] = (unsigned char)(0x40 + cc);
            return emit_mem(a, in->ops[0], n1, defw, sec, off, buf, used, -1);
        }
        return -1;
    }
    if (!strcmp(base, "bt") || !strcmp(base, "bts") || !strcmp(base, "btr") || !strcmp(base, "btc")) {
        int sub = !strcmp(base, "bt") ? 4 : !strcmp(base, "bts") ? 6 : !strcmp(base, "btr") ? 7 : 5;
        if (in->nops != 2) return -1;
        if (is_imm_op(in->ops[0])) {
            AsExpr e; if (as_eval_expr(a, in->ops[0] + 1, &e) < 0) return -1;
            buf[(*used)++] = 0x0F; buf[(*used)++] = 0xBA;
            if (is_reg_op(in->ops[1])) {
                int n = as_reg_num(in->ops[1] + 1, NULL, NULL);
                int rex = (defw == 8 ? 8 : 0) | (n >= 8 ? 1 : 0);
                if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                if (defw == 2) buf[(*used)++] = 0x66;
                buf[(*used)++] = (unsigned char)(defw == 1 ? 0xC0 : 0xC1);
                buf[(*used)++] = (unsigned char)(0xC0 | (sub << 3) | (n & 7));
            } else if (is_mem_op(in->ops[1])) {
                if (emit_mem(a, in->ops[1], sub, defw, sec, off, buf, used, defw == 1 ? 0xC0 : 0xC1) < 0) return -1;
            } else return -1;
            buf[(*used)++] = (unsigned char)e.imm;
            return 1;
        }
        int op = !strcmp(base, "bt") ? 0xA3 : !strcmp(base, "bts") ? 0xAB : !strcmp(base, "btr") ? 0xB3 : 0xBB;
        if (is_reg_op(in->ops[0]) && is_reg_op(in->ops[1])) {
            int n0 = as_reg_num(in->ops[0] + 1, NULL, NULL);
            int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
            int rex = (defw == 8 ? 8 : 0) | (n0 >= 8 ? 4 : 0) | (n1 >= 8 ? 1 : 0);
            if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            buf[(*used)++] = 0x0F; buf[(*used)++] = (unsigned char)op;
            buf[(*used)++] = (unsigned char)(0xC0 | ((n0 & 7) << 3) | (n1 & 7));
            return 1;
        }
        if (is_reg_op(in->ops[0]) && is_mem_op(in->ops[1])) {
            int n0 = as_reg_num(in->ops[0] + 1, NULL, NULL);
            g_0f = 1;
            return emit_mem(a, in->ops[1], n0, defw, sec, off, buf, used, op);
        }
        if (is_mem_op(in->ops[0]) && is_reg_op(in->ops[1])) {
            int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
            g_0f = 1;
            return emit_mem(a, in->ops[0], n1, defw, sec, off, buf, used, op);
        }
        return -1;
    }
    if (!strcmp(base, "bswap") && in->nops == 1 && is_reg_op(in->ops[0])) {
        int n = as_reg_num(in->ops[0] + 1, NULL, NULL);
        int rex = (defw == 8 ? 8 : 0) | (n >= 8 ? 1 : 0);
        if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
        buf[(*used)++] = 0x0F; buf[(*used)++] = (unsigned char)(0xC8 + (n & 7));
        return 1;
    }
    if (!strcmp(base, "tzcnt")) {
        /* F3 0F BC, reg = dst, rm = src */
        if (in->nops != 2) return -1;
        buf[(*used)++] = 0xF3;
        if (is_reg_op(in->ops[0]) && is_reg_op(in->ops[1])) {
            int n0 = as_reg_num(in->ops[0] + 1, NULL, NULL);
            int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
            int rex = (defw == 8 ? 8 : 0) | (n1 >= 8 ? 4 : 0) | (n0 >= 8 ? 1 : 0);
            if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            buf[(*used)++] = 0x0F; buf[(*used)++] = 0xBC;
            buf[(*used)++] = (unsigned char)(0xC0 | ((n1 & 7) << 3) | (n0 & 7));
            return 1;
        }
        if (is_mem_op(in->ops[0]) && is_reg_op(in->ops[1])) {
            int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
            g_0f = 1;
            return emit_mem(a, in->ops[0], n1, defw, sec, off, buf, used, 0xBC);
        }
        return -1;
    }
    if (!strcmp(base, "bsf") || !strcmp(base, "bsr")) {
        /* AT&T src,dst: reg field = dst (ops[1]), rm = src (ops[0]) */
        if (in->nops != 2) return -1;
        int op = !strcmp(base, "bsf") ? 0xBC : 0xBD;
        if (is_reg_op(in->ops[0]) && is_reg_op(in->ops[1])) {
            int n0 = as_reg_num(in->ops[0] + 1, NULL, NULL);
            int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
            int rex = (defw == 8 ? 8 : 0) | (n1 >= 8 ? 4 : 0) | (n0 >= 8 ? 1 : 0);
            if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            buf[(*used)++] = 0x0F; buf[(*used)++] = (unsigned char)op;
            buf[(*used)++] = (unsigned char)(0xC0 | ((n1 & 7) << 3) | (n0 & 7));
            return 1;
        }
        if (is_mem_op(in->ops[0]) && is_reg_op(in->ops[1])) {
            int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
            g_0f = 1;
            return emit_mem(a, in->ops[0], n1, defw, sec, off, buf, used, op);
        }
        return -1;
    }
    if (!strcmp(base, "shrd") || !strcmp(base, "shld")) {
        int op2 = !strcmp(base, "shrd") ? 0xAC : 0xA4;
        int opimm = !strcmp(base, "shrd") ? 0xAD : 0xA5;
        if (in->nops == 2 && is_reg_op(in->ops[0]) && is_reg_op(in->ops[1])) {
            /* two-operand form: count is implicit %cl */
            int n1 = as_reg_num(in->ops[0] + 1, NULL, NULL), n2 = as_reg_num(in->ops[1] + 1, NULL, NULL);
            int rex = (defw == 8 ? 8 : 0) | (n1 >= 8 ? 4 : 0) | (n2 >= 8 ? 1 : 0);
            if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            buf[(*used)++] = 0x0F; buf[(*used)++] = (unsigned char)opimm;
            buf[(*used)++] = (unsigned char)(0xC0 | ((n1 & 7) << 3) | (n2 & 7));
            return 1;
        }
        if (in->nops == 3 && is_imm_op(in->ops[0]) && is_reg_op(in->ops[1]) && is_reg_op(in->ops[2])) {
            AsExpr e; if (as_eval_expr(a, in->ops[0] + 1, &e) < 0) return -1;
            int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL), n2 = as_reg_num(in->ops[2] + 1, NULL, NULL);
            int rex = (defw == 8 ? 8 : 0) | (n1 >= 8 ? 4 : 0) | (n2 >= 8 ? 1 : 0);
            if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            buf[(*used)++] = 0x0F; buf[(*used)++] = (unsigned char)op2;
            buf[(*used)++] = (unsigned char)(0xC0 | ((n1 & 7) << 3) | (n2 & 7));
            buf[(*used)++] = (unsigned char)e.imm;
            return 1;
        }
        if (in->nops == 3 && !strcmp(in->ops[0], "%cl") && is_reg_op(in->ops[1]) && is_reg_op(in->ops[2])) {
            int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL), n2 = as_reg_num(in->ops[2] + 1, NULL, NULL);
            int rex = (defw == 8 ? 8 : 0) | (n1 >= 8 ? 4 : 0) | (n2 >= 8 ? 1 : 0);
            if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            buf[(*used)++] = 0x0F; buf[(*used)++] = (unsigned char)opimm;
            buf[(*used)++] = (unsigned char)(0xC0 | ((n1 & 7) << 3) | (n2 & 7));
            return 1;
        }
        return -1;
    }
    if (!strcmp(base, "popcnt") && in->nops == 2) {
        /* AT&T src,dst: reg = dst, rm = src; F3 prefix */
        int op = 0xB8;
        if (is_reg_op(in->ops[0]) && is_reg_op(in->ops[1])) {
            int n0 = as_reg_num(in->ops[0] + 1, NULL, NULL);
            int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
            buf[(*used)++] = 0xF3;
            int rex = (defw == 8 ? 8 : 0) | (n1 >= 8 ? 4 : 0) | (n0 >= 8 ? 1 : 0);
            if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            buf[(*used)++] = 0x0F; buf[(*used)++] = (unsigned char)op;
            buf[(*used)++] = (unsigned char)(0xC0 | ((n1 & 7) << 3) | (n0 & 7));
            return 1;
        }
        if (is_mem_op(in->ops[0]) && is_reg_op(in->ops[1])) {
            int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
            buf[(*used)++] = 0xF3; g_0f = 1;
            return emit_mem(a, in->ops[0], n1, defw, sec, off, buf, used, op);
        }
        return -1;
    }
    if (!strcmp(base, "in") || !strcmp(base, "out")) {
        if (in->nops != 2) return -1;
        int w = defw; int is_in = !strcmp(base, "in");
        /* DX port: %dx operand or (%dx) mem form */
        const char *port = is_in ? in->ops[0] : in->ops[1];
        const char *reg = is_in ? in->ops[1] : in->ops[0];
        if (is_reg_op(reg)) {
            int rn = as_reg_num(reg + 1, NULL, NULL);
            if (rn >= 0 && (w == 1 || w == 2 || w == 4 || w == 8)) {
                if (!strcmp(port, "%dx") || !strcmp(port, "(%dx)")) {
                    if (w == 2) buf[(*used)++] = 0x66;
                    int rex = (w == 8 ? 8 : 0) | (rn >= 8 ? 1 : 0);
                    if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
                    buf[(*used)++] = (unsigned char)(is_in ? (w == 1 ? 0xEC : 0xED) : (w == 1 ? 0xEE : 0xEF));
                    return 1;
                }
            }
            if (is_imm_op(port)) {
                AsExpr e; if (as_eval_expr(a, port + 1, &e) < 0) return -1;
                if (w == 1 || w == 2) {
                    buf[(*used)++] = (unsigned char)(is_in ? (w == 1 ? 0xE4 : 0xE5) : (w == 1 ? 0xE6 : 0xE7));
                    buf[(*used)++] = (unsigned char)e.imm;
                    return 1;
                }
            }
        }
        return -1;
    }
    /* movz/movs extension families */
    if (!strncmp(base, "movz", 4) || !strncmp(base, "movs", 4)) {
        /* width from suffix of mnem already defw (dest); source width from
         * mnemonic middle: movzbq (1->8), movzbl (1->4), movzwq (2->8),
         * movzwl (2->4), movsbq (1->8), movswq (2->8), movsbl (1->4) */
        int srcw = 1; char *mid = (char *)base + 4;
        if (mid[0] == 'b') srcw = 1; else if (mid[0] == 'w') srcw = 2;
        else if (mid[0] == 'l') srcw = 4;
        if (srcw == 4) { /* movslq: 0x63, no 0F prefix */
            if (in->nops != 2) return -1;
            int rex = (defw == 8 ? 8 : 0);
            if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            buf[(*used)++] = 0x63;
            if (is_reg_op(in->ops[0]) && is_reg_op(in->ops[1])) {
                int n0 = as_reg_num(in->ops[0] + 1, NULL, NULL);
                int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
                buf[(*used)++] = (unsigned char)(0xC0 | ((n1 & 7) << 3) | (n0 & 7));
                return 1;
            }
            if (is_mem_op(in->ops[0]) && is_reg_op(in->ops[1])) {
                int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
                return emit_mem(a, in->ops[0], n1, defw, sec, off, buf, used, 0x63);
            }
            return -1;
        }
        int op = !strncmp(base, "movz", 4) ? (srcw == 1 ? 0xB6 : 0xB7)
                 : (srcw == 1 ? 0xBE : 0xBF);
        if (in->nops != 2) return -1;
        if (is_reg_op(in->ops[0]) && is_reg_op(in->ops[1])) {
            int n0 = as_reg_num(in->ops[0] + 1, NULL, NULL);
            int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
            int rex = (defw == 8 ? 8 : 0) | (n1 >= 8 ? 4 : 0) | (n0 >= 8 ? 1 : 0);
            if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
            buf[(*used)++] = 0x0F; buf[(*used)++] = (unsigned char)op;
            buf[(*used)++] = (unsigned char)(0xC0 | ((n1 & 7) << 3) | (n0 & 7));
            return 1;
        }
        if (is_mem_op(in->ops[0]) && is_reg_op(in->ops[1])) {
            int n1 = as_reg_num(in->ops[1] + 1, NULL, NULL);
            g_0f = 1;
            int rc = emit_mem(a, in->ops[0], n1, defw, sec, off, buf, used, op);
            return rc;
        }
        return -1;
    }
    int handled = 0;
    if (as_encode_special(a, in, sec, off, buf, used, &handled) != 0) return -1;
    if (handled) return 1;
    return -1;
}
