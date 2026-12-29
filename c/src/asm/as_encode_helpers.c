#include "blcc/asm.h"
#include "blcc/asm_int.h"
#include <ctype.h>
#include <stdio.h>

#include "../data/opcode_table.inc"

int g_sizing; /* sizing pass: no reloc recording */
int g_prefix;
int g_enc_sec;
int g_suppress_rex; /* pending F0/F2/F3 prefix for next insn */
int g_0f; /* emit 0x0F between REX and pre in emit_mem */
int g_pass;
int g_force_size; /* emit pass: settled branch size (2=short) from relax fixpoint */

void as_put16(unsigned char *b, long v) { b[0] = (unsigned char)v; b[1] = (unsigned char)(v >> 8); }
void as_put32(unsigned char *b, long v) { for (int i = 0; i < 4; i++) b[i] = (unsigned char)(v >> (8 * i)); }
void as_put64(unsigned char *b, long long v) { for (int i = 0; i < 8; i++) b[i] = (unsigned char)(v >> (8 * i)); }

int as_reg_num(const char *name, int *width, int *is_reg) {
    static const struct { const char *n; int num, w; } T[] = {
        {"al",0,1},{"cl",1,1},{"dl",2,1},{"bl",3,1},{"ah",4,1},{"ch",5,1},
        {"dh",6,1},{"bh",7,1},{"spl",4,1},{"bpl",5,1},{"sil",6,1},{"dil",7,1},
        {"r8b",8,1},{"r9b",9,1},{"r10b",10,1},{"r11b",11,1},
        {"r12b",12,1},{"r13b",13,1},{"r14b",14,1},{"r15b",15,1},
        {"ax",0,2},{"cx",1,2},{"dx",2,2},{"bx",3,2},{"sp",4,2},{"bp",5,2},
        {"si",6,2},{"di",7,2},{"r8w",8,2},{"r9w",9,2},{"r10w",10,2},{"r11w",11,2},
        {"r12w",12,2},{"r13w",13,2},{"r14w",14,2},{"r15w",15,2},
        {"eax",0,4},{"ecx",1,4},{"edx",2,4},{"ebx",3,4},{"esp",4,4},{"ebp",5,4},
        {"esi",6,4},{"edi",7,4},{"r8d",8,4},{"r9d",9,4},{"r10d",10,4},{"r11d",11,4},
        {"r12d",12,4},{"r13d",13,4},{"r14d",14,4},{"r15d",15,4},
        {"rax",0,8},{"rcx",1,8},{"rdx",2,8},{"rbx",3,8},{"rsp",4,8},{"rbp",5,8},
        {"rsi",6,8},{"rdi",7,8},{"r8",8,8},{"r9",9,8},{"r10",10,8},{"r11",11,8},
        {"r12",12,8},{"r13",13,8},{"r14",14,8},{"r15",15,8},
        {"rip",-1,8},
    };
    for (unsigned i = 0; i < sizeof T / sizeof T[0]; i++)
        if (!strcmp(name, T[i].n)) { if (width) *width = T[i].w; if (is_reg) *is_reg = 1; return T[i].num; }
    if (is_reg) *is_reg = 0;
    return -1;
}

int as_width_of(const char *suf) {
    if (!strcmp(suf, "q")) return 8;
    if (!strcmp(suf, "l")) return 4;
    if (!strcmp(suf, "w")) return 2;
    if (!strcmp(suf, "b")) return 1;
    return 0;
}

int as_suffix_of(const char *mnem, char *base, size_t cap) {
    if (!strcmp(mnem, "call") || !strcmp(mnem, "syscall")) {
        strncpy(base, mnem, cap - 1); base[cap - 1] = 0; return 0;
    }
    static const char *SUF[] = {"q", "l", "w", "b"};
    static const int W[] = {8, 4, 2, 1};
    size_t n = strlen(mnem);
    for (int i = 0; i < 4; i++) {
        if (n > 1 && !strcmp(mnem + n - 1, SUF[i])) {
            if (n - 1 < cap) memcpy(base, mnem, n - 1);
            base[n - 1] = 0;
            return W[i];
        }
    }
    strncpy(base, mnem, cap - 1); base[cap - 1] = 0;
    return 0;
}

int as_parse_mem(AsAsm *a, const char *s, int *seg, char *base, char *index,
		 int *scale, char *disp, int *is_rip) {
    (void)a;
    *seg = -1; base[0] = index[0] = disp[0] = 0; *scale = 1; *is_rip = 0;
    const char *p = s;
    while (*p == ' ' || *p == '\t') p++;
    int had_pct = (*p == '%');
    if (had_pct) p++;
    if (had_pct && ((p[0] == 'f' && p[1] == 's') || (p[0] == 'g' && p[1] == 's'))) {
        *seg = (p[0] == 'f') ? 0 : 1;
        p += 2; if (*p == ':') p++;
        else if (*p != '(') *seg = -1;
    }
    const char *lp = strchr(p, '(');
    if (!lp) return -1;
    size_t dn = (size_t)(lp - p);
    if (dn >= 63) dn = 63; memcpy(disp, p, dn); disp[dn] = 0;
    const char *rp = strchr(lp, ')');
    if (!rp) return -1;
    size_t in = (size_t)(rp - lp - 1);
    if (in >= 127) return -1;
    char inside[128]; memcpy(inside, lp + 1, in); inside[in] = 0;
    char *comma = strchr(inside, ',');
    if (!comma) { strncpy(base, inside, 63); if (base[0] == '%') memmove(base, base + 1, strlen(base)); if (!strcmp(base, "rip")) *is_rip = 1; return 0; }
    *comma = 0; strncpy(base, inside, 63);
    if (base[0] == '%') memmove(base, base + 1, strlen(base));
    char *r = comma + 1;
    char *comma2 = strchr(r, ',');
    if (comma2) { *comma2 = 0; strncpy(index, r, 63); *scale = (int)strtol(comma2 + 1, NULL, 0); }
    else strncpy(index, r, 63);
    if (!strcmp(base, "rip")) *is_rip = 1;
    return 0;
}

int as_emit_reloc(AsAsm *a, int sec, long off, int type, int sym, long addend) {
    if (g_sizing || a->nrelocs >= AS_MAX_ITEMS * 2) return 0;
    AsReloc *r = &a->relocs[a->nrelocs++];
    r->off = (int)off; r->sym = sym; r->type = type; r->addend = addend; r->owner = sec;
    return 0;
}

int g_numref_defer;
int as_emit_reloc_defer(AsAsm *a, int sec, long off, int type, int sec_idx, long addend) {
    int rc = as_emit_reloc_sec(a, sec, off, type, sec_idx, addend);
    if (!rc && a->nrelocs > 0 && g_numref_defer && (!strcmp(a->secs[sec].name, ".altinstr_replacement") || !strcmp(a->secs[sec_idx].name, ".altinstr_aux")))
        a->relocs[a->nrelocs - 1].defer = 1;
    return rc;
}
int as_emit_reloc_sec(AsAsm *a, int sec, long off, int type, int sec_idx, long addend) {
    for (int i = 0; i < a->nsyms; i++)
        if (a->syms[i].is_section && a->syms[i].sec_idx == sec_idx) {
            if (!g_sizing && a->syms[i].first_reloc_item < 0) a->syms[i].first_reloc_item = a->cur_item;
            return as_emit_reloc(a, sec, off, type, i, addend);
        }
    if (a->nsyms >= AS_MAX_SYMBOLS) return -1;
    AsSym *s = &a->syms[a->nsyms];
    memset(s, 0, sizeof *s);
    strncpy(s->name, a->secs[sec_idx].name, sizeof s->name - 1);
    s->bind = 0; s->type = 3; s->ndx = sec_idx; s->value = 0;
    s->defined = 1; s->is_section = 1; s->sec_idx = sec_idx;
    if (!g_sizing) s->first_reloc_item = a->cur_item; else s->first_reloc_item = -1;
    a->nsyms++;
    return as_emit_reloc(a, sec, off, type, a->nsyms - 1, addend);
}

/* Memory ModRM/SIB/disp. reg field in 0..15 (REX.R folded). Width for
 * REX.W and spl/sil forcing. Handles segment prefixes, RIP-relative. */
int emit_mem(AsAsm *a, const char *s, int reg, int width, int sec, long off,
		    unsigned char *buf, int *used, int pre) {
    int seg, is_rip, scale; char base[64], index[64], disp[64];
    if (as_parse_mem(a, s, &seg, base, index, &scale, disp, &is_rip) < 0) { return -1; }
    while (base[0] == ' ' || base[0] == '\t') memmove(base, base + 1, strlen(base) + 1);
    while (index[0] == ' ' || index[0] == '\t') memmove(index, index + 1, strlen(index) + 1);
    if (base[0] == '%') memmove(base, base + 1, strlen(base));
    if (index[0] == '%') memmove(index, index + 1, strlen(index));
    int has_base = base[0] != 0 && !is_rip, has_index = index[0] != 0;
    int bnum = has_base ? as_reg_num(base, NULL, NULL) : -1;
    int inum = has_index ? as_reg_num(index, NULL, NULL) : -1;
    if (has_base && bnum < 0) return -1;
    if (has_index && inum < 0) return -1;
    AsExpr e; memset(&e, 0, sizeof e); e.sym = -1; e.sec = -1; e.label_sym = -1; e.global_sym = 0;
    long disp_val = 0; int reloc_kind = 0; /* 1 abs sym, 2 local other-sec, 3 sym via imm */
    long reloc_add = 0; int reloc_sym = -1; int reloc_sec = -1;
    if (disp[0]) {
        if (as_eval_expr(a, disp, &e) < 0) { return -1; }
        if (e.is_reloc) { reloc_kind = 1; reloc_sym = e.sym; reloc_add = e.imm; }
        else if (e.sec >= 0 && e.sec != sec && e.label_sym >= 0 && a->syms[e.label_sym].bind > 0) { reloc_kind = 1; reloc_sym = e.label_sym; reloc_add = e.imm; }
        else if (e.sec >= 0 && e.sec != sec) { reloc_kind = 2; reloc_sec = e.sec; reloc_add = e.offset + e.imm; }
        else if (e.sec >= 0) disp_val = e.offset + e.imm;
        else disp_val = e.imm;
    }
    if (seg >= 0) buf[(*used)++] = seg == 0 ? 0x64 : 0x65;
    /* 32-bit base register in 64-bit mode needs the 67 address-size override */
    if (has_base) { int bw = 0; as_reg_num(base, &bw, NULL); if (bw == 4) buf[(*used)++] = 0x67; }
    if (width == 2) buf[(*used)++] = 0x66;
    int rex = (width == 8 ? 8 : 0) | (reg >= 8 ? 4 : 0) | (bnum >= 8 ? 1 : 0) | (inum >= 8 ? 2 : 0);
    if (rex && !g_suppress_rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
    if (g_0f) { buf[(*used)++] = 0x0F; g_0f = 0; }
    if (pre >= 0) buf[(*used)++] = (unsigned char)pre;
    int need_sib = has_index || bnum == 4 || (!has_base && !is_rip);
    int mod;
    if (is_rip) mod = 0;
    else if (reloc_kind) mod = 2;
    else if (disp_val == 0 && !(need_sib && !has_base)) mod = 0;
    else if (disp_val >= -128 && disp_val <= 127) mod = 1;
    else mod = 2;
    int rmv = need_sib ? 4 : (has_base ? (bnum & 7) : 5);
    buf[(*used)++] = (unsigned char)((mod << 6) | ((reg & 7) << 3) | rmv);
    if (need_sib) {
        int sc = scale == 2 ? 1 : scale == 4 ? 2 : scale == 8 ? 3 : 0;
        int ib = has_index ? (inum & 7) : 4;
        int bb = has_base ? (bnum & 7) : 5;
        buf[(*used)++] = (unsigned char)((sc << 6) | (ib << 3) | bb);
    }
    if (mod == 1) buf[(*used)++] = (unsigned char)disp_val;
    else if (mod == 2 || is_rip) {
        long poff = off + *used;
        if (is_rip) {
            if (reloc_kind == 1) {
                as_put32(buf + *used, 0); *used += 4;
                if (!g_sizing) as_emit_reloc(a, sec, poff, 2, reloc_sym, reloc_add - 4);
            } else if (reloc_kind == 2) {
                as_put32(buf + *used, 0); *used += 4;
                if (!g_sizing) as_emit_reloc_sec(a, sec, poff, 2, reloc_sec, reloc_add - 4);
            } else {
                as_put32(buf + *used, disp_val - (off + *used + 4)); *used += 4;
            }
        } else if (reloc_kind == 1) {
            as_put32(buf + *used, 0); *used += 4;
            if (!g_sizing) as_emit_reloc(a, sec, poff, 1, reloc_sym, reloc_add);
        } else if (reloc_kind == 2) {
            as_put32(buf + *used, 0); *used += 4;
            if (!g_sizing) as_emit_reloc_sec(a, sec, poff, 1, reloc_sec, reloc_add);
        } else {
            as_put32(buf + *used, disp_val); *used += 4;
        }
    }
    return 0;
}

int is_mem_op(const char *op) { return strchr(op, '(') != NULL; }
int is_reg_op(const char *op) { return op[0] == '%' && !strchr(op, '(') && !strchr(op, ':'); }
int is_imm_op(const char *op) { return op[0] == '$'; }

/* reg (src) -> reg/mem (dst) or reverse, given opcode bytes for both
 * directions. enc_rm(a, src, dst, width, op_src_to_dst, op_dst_to_src) */
int enc_rm2(AsAsm *a, const char *src, const char *dst, int width, int sec, long off,
		  unsigned char *buf, int *used, int src_to_dst, int dst_to_src) {
    if (is_reg_op(src) && is_reg_op(dst)) {
        int n0 = as_reg_num(src + 1, NULL, NULL);
        int n1 = as_reg_num(dst + 1, NULL, NULL);
        int rex = (width == 8 ? 8 : 0) | (n0 >= 8 ? 4 : 0) | (n1 >= 8 ? 1 : 0);
        if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
        if (width == 2) buf[(*used)++] = 0x66;
        buf[(*used)++] = (unsigned char)(width == 1 ? src_to_dst - 1
            : src_to_dst);
        buf[(*used)++] = (unsigned char)(0xC0 | ((n0 & 7) << 3) | (n1 & 7));
        return 0;
    }
    if (is_reg_op(src) && is_mem_op(dst)) { /* src reg -> mem */
        int n0 = as_reg_num(src + 1, NULL, NULL);
        return emit_mem(a, dst, n0, width, sec, off, buf, used, width == 1 ? src_to_dst - 1 : src_to_dst);
    }
    if (is_mem_op(src) && is_reg_op(dst)) { /* mem -> reg */
        int n1 = as_reg_num(dst + 1, NULL, NULL);
        return emit_mem(a, src, n1, width, sec, off, buf, used, width == 1 ? dst_to_src - 1 : dst_to_src);
    }
    return -1;
}

int emit_imm_rm(AsAsm *a, const char *src, const char *dst, int width, int sec, long off,
		       unsigned char *buf, int *used, int op8, int op32, int op64,
		       int force64) {
    AsExpr e; if (as_eval_expr(a, src + 1, &e) < 0) return -1;
    if (e.is_reloc || e.sec >= 0) return -1; /* imm label: handled by callers */
    long v = e.imm;
    if (is_reg_op(dst)) {
        int n = as_reg_num(dst + 1, NULL, NULL);
        int rex = (width == 8 ? 8 : 0) | (n >= 8 ? 1 : 0);
        if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
        if (width == 1) { buf[(*used)++] = (unsigned char)(op8 + (n & 7)); buf[(*used)++] = (unsigned char)v; }
        else if (force64 || (width == 8 && (v > 0x7fffffffL || v < -0x80000000L))) {
            buf[(*used)++] = (unsigned char)(op32 + (n & 7)); as_put64(buf + *used, (long long)v); *used += 8;
        } else if (width == 8) {
            buf[(*used)++] = 0xC7;
            buf[(*used)++] = (unsigned char)(0xC0 | (n & 7));
            as_put32(buf + *used, v); *used += 4;
        } else if (width == 2) {
            buf[(*used)++] = (unsigned char)(op32 + (n & 7)); as_put16(buf + *used, v); *used += 2;
        } else {
            buf[(*used)++] = (unsigned char)(op32 + (n & 7)); as_put32(buf + *used, v); *used += 4;
        }
        return 0;
    }
    if (is_mem_op(dst)) {
        if (emit_mem(a, dst, 0, width, sec, off, buf, used, width == 1 ? 0xC6 : 0xC7) < 0) return -1;
        if (width == 1) buf[(*used)++] = (unsigned char)v;
        else if (width == 2) { as_put16(buf + *used, v); *used += 2; }
        else { as_put32(buf + *used, v); *used += 4; }
        return 0;
    }
    return -1;
}

/* group F6/F7 /reg */
int emit_group(AsAsm *a, const char *dst, int width, int sub, int sec, long off,
		      unsigned char *buf, int *used, int op) {
    if (op == 0) op = width == 1 ? 0xF6 : 0xF7;
    if (is_reg_op(dst)) {
        int n = as_reg_num(dst + 1, NULL, NULL);
        int rex = (width == 8 ? 8 : 0) | (n >= 8 ? 1 : 0);
        if (rex) buf[(*used)++] = (unsigned char)(0x40 | rex);
        if (width == 2) buf[(*used)++] = 0x66;
        buf[(*used)++] = (unsigned char)op;
        buf[(*used)++] = (unsigned char)(0xC0 | (sub << 3) | (n & 7));
        return 0;
    }
    if (is_mem_op(dst)) {
        if (emit_mem(a, dst, sub, width, sec, off, buf, used, op) < 0) return -1;
        return 0;
    }
    return -1;
}

