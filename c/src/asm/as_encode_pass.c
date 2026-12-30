/* reason: the sizing/emit fixpoint plus its T11-pre37 label
 * indexes (by-item and by-name); split scheduled: index builders
 * to an asm_int sibling. */
#include "blcc/asm.h"
#include "blcc/asm_int.h"
#include <ctype.h>
/* Encode passes: sizing, directive handling, and as_encode_all. */
int as_size_insn(AsAsm *a, AsInsn *in, int sec, long off, int *sz) {
    unsigned char buf[64]; int used = 0;
    int saved_sizing = g_sizing, saved_prefix = g_prefix;
    g_sizing = 1; g_enc_sec = sec;
    int rc = as_emit_insn(a, in, sec, off, buf, &used);
    g_sizing = saved_sizing;
    if (rc < 0) { g_prefix = saved_prefix; return -1; }
    /* prefix insns set g_prefix for the NEXT insn; keep it live */
    if (!(!strcmp(in->mnem, "rep") || !strcmp(in->mnem, "repe") ||
          !strcmp(in->mnem, "repne") || !strcmp(in->mnem, "lock")))
        g_prefix = 0;
    if (rc < 0) return -1;
    *sz = used; return 0;
}

int as_emit_mem_reg(AsAsm *a, const char *s, int reg, int width, long off,
		    unsigned char *buf, int *used) {
    return emit_mem(a, s, reg, width, g_enc_sec, off, buf, used, -1);
}
int as_emit_mem_reg_pre(AsAsm *a, const char *s, int reg, int width, long off,
		    unsigned char *buf, int *used, int pre) {
    return emit_mem(a, s, reg, width, g_enc_sec, off, buf, used, pre);
}

void as_align_pad(int is_code, long *pos, int align, unsigned char *buf,
		  size_t *blen, size_t *bcap) {
    (void)buf; (void)blen; (void)bcap; (void)is_code; (void)pos; (void)align;
}

/* GNU as 2.38 multi-byte NOP ladder (§5.2). */
static void emit_nop(AsAsm *a, AsSection *sec, int n, long *pos) {
    static const unsigned char NOP[16][11] = {
        {}, {0x90}, {0x66,0x90}, {0x0F,0x1F,0x00}, {0x0F,0x1F,0x40,0x00},
        {0x0F,0x1F,0x44,0x00,0x00}, {0x66,0x0F,0x1F,0x44,0x00,0x00},
        {0x0F,0x1F,0x80,0x00,0x00,0x00,0x00}, {0x0F,0x1F,0x84,0x00,0x00,0x00,0x00,0x00},
        {0x66,0x0F,0x1F,0x84,0x00,0x00,0x00,0x00,0x00},
        {0x66,0x2E,0x0F,0x1F,0x84,0x00,0x00,0x00,0x00,0x00},
        {0x66,0x66,0x2E,0x0F,0x1F,0x84,0x00,0x00,0x00,0x00,0x00},
    };
    static const int NLEN[16] = {0,1,2,3,4,5,6,7,8,9,10,11,11,11,11,11};
    if (!sec->is_code) { /* zeros */
        for (int i = 0; i < n; i++) { unsigned char z = 0; sec_append(sec, &z, 1); }
        *pos += n; return;
    }
    while (n > 0) {
        int k = n >= 11 ? 11 : n;
        if (n > 11 && n <= 15) { /* 11-byte NOP + ladder(n-11) */
            sec_append(sec, NOP[11], 11); *pos += 11; n -= 11; continue;
        }
        sec_append(sec, NOP[k], NLEN[k]); *pos += NLEN[k]; n -= NLEN[k];
    }
    (void)a;
}

static int split_commas(char *s, char ops[][160], int maxops) {
    int n = 0, depth = 0; char *st = s;
    for (char *p = s; *p; p++) {
        if (*p == '(') depth++;
        else if (*p == ')') depth--;
        else if (*p == ',' && depth == 0) { *p = 0; if (n < maxops) strncpy(ops[n++], st, 159); st = p + 1; }
    }
    if (*st && n < maxops) strncpy(ops[n++], st, 159);
    return n;
}

/* Emit one data value of `width` bytes at sec_idx/pos; handles relocs. */
static void emit_data_value(AsAsm *a, int sec_idx, long pos, const char *expr,
			    int width) {
    AsExpr e; memset(&e, 0, sizeof e); e.sym = -1; e.sec = -1; e.label_sym = -1; e.global_sym = 0;
    if (as_eval_expr(a, expr, &e) < 0) return;
    unsigned char tmp[8]; memset(tmp, 0, sizeof tmp);
    /* "symbol - ." forms emit PC32 against the section/symbol */
    int pc32 = 0;
    { const char *q = expr; while (*q) { if (*q == '-' || *q == '+') { const char *r = q + 1; while (*r == ' ' || *r == '\t') r++; if (*r == '.' && (r[1] == 0 || !(isalnum((unsigned char)r[1]) || r[1] == '_' || r[1] == '.'))) pc32 = 1; } q++; } }
    if (e.is_reloc) {
        if (!g_sizing) as_emit_reloc(a, sec_idx, pos, pc32 ? 2 : (width == 8 ? 1 : width == 4 ? 10 : width == 2 ? 11 : 12), e.sym, pc32 ? e.imm + a->dot_off : e.imm);
    } else if (e.sec >= 0) {
        if (pc32) {
            if (!g_sizing && e.label_sym >= 0 && a->syms[e.label_sym].defined && a->syms[e.label_sym].bind > 0)
                as_emit_reloc(a, sec_idx, pos, 2, e.label_sym, e.imm + a->dot_off);
            else if (!g_sizing) as_emit_reloc_sec(a, sec_idx, pos, 2, e.sec, e.offset + e.imm + a->dot_off);
        } else if (e.label_sym >= 0 && a->syms[e.label_sym].bind > 0) {
            if (!g_sizing) as_emit_reloc(a, sec_idx, pos, width == 8 ? 1 : width == 4 ? 10 : width == 2 ? 11 : 12, e.label_sym, e.imm);
        } else {
            /* local label: section reloc, even within the same section */
            if (!g_sizing) as_emit_reloc_sec(a, sec_idx, pos, width == 8 ? 1 : width == 4 ? 10 : width == 2 ? 11 : 12, e.sec, e.offset + e.imm);
        }
    } else {
        long v = (e.sec >= 0 ? e.offset : 0) + e.imm;
        if (width == 1) tmp[0] = (unsigned char)v;
        else if (width == 2) as_put16(tmp, v);
        else if (width == 4) as_put32(tmp, v);
        else as_put64(tmp, (long long)v);
    }
    data_done:
    AsSection *sec = &a->secs[sec_idx];
    if (!sec->data) sec_ensure_data(sec);
    sec_append(sec, tmp, width);
}

static void handle_directive(AsAsm *a, AsItem *it, long *pos, int sec_idx) {
    AsSection *sec = &a->secs[sec_idx];
    if (!strcmp(it->text, ".align") || !strcmp(it->text, ".balign") ||
        !strcmp(it->text, ".p2align")) {
        AsExpr e; if (as_eval_expr(a, it->label, &e) < 0 || e.imm < 1) return;
        int al = 1 << (it->text[1] == 'p' ? e.imm : 0);
        if (it->text[1] == 'p') al = 1 << e.imm;
        else al = (int)e.imm;
        if (al > 1) {
            long pad = (al - (*pos % al)) % al;
            if (pad) emit_nop(a, sec, (int)pad, pos);
        }
        if (al > sec->align) sec->align = al;
        return;
    }
    if (!strcmp(it->text, ".byte") || !strcmp(it->text, ".word") ||
        !strcmp(it->text, ".short") || !strcmp(it->text, ".long") ||
        !strcmp(it->text, ".quad")) {
        int width = !strcmp(it->text, ".byte") ? 1 : !strcmp(it->text, ".word") ? 2 :
                    !strcmp(it->text, ".short") ? 2 : !strcmp(it->text, ".long") ? 4 : 8;
        /* stream fields (no cap: .byte blobs can exceed 1024 values) */
        char bufcopy[65536]; strncpy(bufcopy, it->label, sizeof bufcopy - 1); bufcopy[sizeof bufcopy - 1] = 0;
        char *p = bufcopy;
        while (1) {
            int depth = 0; char *st = p;
            while (*p && (*p != ',' || depth > 0)) { if (*p == '(') depth++; else if (*p == ')') depth--; p++; }
            char save = *p; *p = 0;
            const char *v = st; while (*v == ' ' || *v == '\t') v++; if (!*v) v = "0";
            emit_data_value(a, sec_idx, *pos, v, width); *pos += width;
            if (!save) break; p++;
        }
        return;
    }
    if (!strcmp(it->text, ".zero") || !strcmp(it->text, ".skip")) {
        AsExpr e; if (as_eval_expr(a, it->label, &e) < 0) return;

        long n = e.imm;
        if (!strcmp(it->text, ".zero") && n == 0) n = 1; /* FIX-G1 */
        if (sec->flags & ASF_NOBITS) { *pos += n; return; }
        unsigned char fill = 0;
        { char lb[2048]; strncpy(lb, it->label, sizeof lb - 1); lb[sizeof lb - 1] = 0; char ops[2][160]; if (split_commas(lb, ops, 2) >= 2) { AsExpr fe; if (as_eval_expr(a, ops[1], &fe) == 0) fill = (unsigned char)fe.imm; } }
        unsigned char z[64]; memset(z, fill, sizeof z);
        long left = n; while (left > 0) { size_t c = left > 64 ? 64 : (size_t)left; sec_append(sec, z, c); left -= c; }
        *pos += n;
        return;
    }
    if (!strcmp(it->text, ".size")) {
        char ops[2][160]; if (split_commas(it->label, ops, 2) >= 2) {
            int si = as_lookup_sym(a, ops[0]);
            if (si >= 0) {
                AsExpr e; a->dot_off = *pos; a->dot_sec = sec_idx;
                if (as_eval_expr(a, ops[1], &e) == 0 && !e.is_reloc)
                    a->syms[si].size = (e.sec >= 0 ? e.offset : 0) + e.imm;
            }
        }
        return;
    }
    if (!strcmp(it->text, ".set")) {
        char lb[2048]; strncpy(lb, it->label, sizeof lb - 1); lb[sizeof lb - 1] = 0;
        char ops[2][160]; if (split_commas(lb, ops, 2) >= 2) {
            int si = as_lookup_sym(a, ops[0]);
            int li = as_find_label(a, ops[1], 0);

            if (si >= 0 && li >= 0) {
                AsLabel *tl = &a->labels[li];
                a->syms[si].defined = 1; a->syms[si].ndx = tl->sec_idx; a->syms[si].value = tl->offset;
                if (tl->sym >= 0) a->syms[si].type = a->syms[tl->sym].type;
            }
        }
        return;
    }
}

/* T11-pre37: label indexes built once per as_encode_all (the
 * per-item/per-branch linear scans over a->labels were O(items *
 * labels) — minutes on the 49 MB radix-tree asm). */
static int *g_by_item;
static int *g_name_head, *g_name_next;

static unsigned long lbl_hash(const char *s) {
    unsigned long h = 1469598103934665603UL;
    while (*s) { h ^= (unsigned char)*s++; h *= 1099511628211UL; }
    return h;
}

static void lbl_index_build(AsAsm *a) {
    int i;
    g_by_item = as_xrealloc(NULL, sizeof(int) * (a->nitems + 1));
    g_name_head = as_xrealloc(NULL, sizeof(int) * 4096);
    g_name_next = as_xrealloc(NULL, sizeof(int) * (a->nlabels + 1));
    for (i = 0; i <= a->nitems; i++) g_by_item[i] = -1;
    for (i = 0; i < 4096; i++) g_name_head[i] = -1;
    for (i = 0; i < a->nlabels; i++) g_name_next[i] = -1;
    for (i = 0; i < a->nlabels; i++) {
        if (a->labels[i].item_no >= 0 && a->labels[i].item_no <= a->nitems)
            g_by_item[a->labels[i].item_no] = i;
        if (!a->labels[i].numeric) {
            int b = (int)(lbl_hash(a->labels[i].name) & 4095UL);
            g_name_next[i] = g_name_head[b];
            g_name_head[b] = i;
        }
    }
}

static int find_label_by_item(AsAsm *a, int item_no) {
    (void)a;
    return (item_no >= 0 && g_by_item) ? g_by_item[item_no] : -1;
}

/* Nearest non-numeric label with this name, by |item_no - ii|. */
static int nearest_named_label(AsAsm *a, const char *name, int ii) {
    int b = (int)(lbl_hash(name) & 4095UL);
    int best = -1;
    long best_d = -1;
    for (int q = g_name_head[b]; q >= 0; q = g_name_next[q]) {
        if (strcmp(a->labels[q].name, name)) continue;
        long d = labs((long)a->labels[q].item_no - (long)ii);
        if (best_d < 0 || d < best_d) { best_d = d; best = q; }
    }
    return best;
}
int as_encode_all(AsAsm *a) {
    as_build_label_index(a);
    lbl_index_build(a);
    /* Phase A: size non-branches; branches seed short (calls always 5). */
    for (int i = 0; i < a->nsecs; i++) { a->secs[i].len = 0; a->secs[i].data = NULL; a->secs[i].cap = 0; a->secs[i].rela_off = -1; }
    {
        long pos[AS_MAX_SECTIONS]; memset(pos, 0, sizeof pos);
        g_prefix = 0;
        for (int ii = 0; ii < a->nitems; ii++) {
            AsItem *it = &a->items[ii];
            int sec_idx = it->cur_sec;
            AsSection *sec = &a->secs[sec_idx];
            a->dot_off = pos[sec_idx]; a->dot_sec = sec_idx; a->cur_item = ii;

            if (it->kind == IT_LABEL) {

                int li = find_label_by_item(a, ii); if (li < 0) li = as_find_label(a, it->label, it->label[0] && (int)strspn(it->label, "0123456789") == (int)strlen(it->label));
                if (li >= 0) {
                    a->labels[li].offset = pos[sec_idx];
                    a->labels[li].sec_idx = sec_idx;
                    if (a->labels[li].sym >= 0) {
                        AsSym *sy = &a->syms[a->labels[li].sym];
                        sy->defined = 1; sy->ndx = sec_idx; sy->value = pos[sec_idx];
                    }
                }
                continue;
            }
            if (it->kind == IT_DIRECTIVE) { long b4 = pos[sec_idx]; handle_directive(a, it, &pos[sec_idx], sec_idx); it->size = (int)(pos[sec_idx] - b4); continue; }
            if (it->kind != IT_INSN) continue;
            AsInsn *in = &a->insns[it->insn_no];
            int is_branch = !strcmp(in->mnem, "jmp") || !strcmp(in->mnem, "call") ||
                            (in->mnem[0] == 'j' && in->mnem[1] && strcmp(in->mnem, "jmp"));
            int sz;
            if (as_size_insn(a, in, sec_idx, pos[sec_idx], &sz) < 0) {
                snprintf(a->err, sizeof a->err, "asm: cannot encode %s", in->mnem);
                return -1;
            }
            if (is_branch && strcmp(in->mnem, "call")) sz = 2;
            it->size = sz;
            pos[sec_idx] += sz;
        }
    }
    /* Phase B: GAS relax fixpoint (write.c:2842-3161 inner chain order,
     * 2170-2198 outer section fixpoint). Regions break only at
     * .align/.balign/.p2align (and .org, unparsed in this corpus);
     * a forward branch to an unvisited label in a different region does
     * not get this pass's stretch added (write.c:2600-2615). */
    {
        int region_of[AS_MAX_SECTIONS]; memset(region_of, 0, sizeof region_of);
        for (int ii = 0; ii < a->nitems; ii++) {
            AsItem *it = &a->items[ii];
            it->frag = region_of[it->cur_sec];
            if (it->kind == IT_LABEL) {
                int li = find_label_by_item(a, ii);
                if (li >= 0) a->labels[li].frag = it->frag;
            }
            if (it->kind == IT_DIRECTIVE &&
                (!strcmp(it->text, ".align") || !strcmp(it->text, ".balign") ||
                 !strcmp(it->text, ".p2align") || !strcmp(it->text, ".org")))
                region_of[it->cur_sec]++;
        }
    }
    long *saved_off = as_xrealloc(NULL, sizeof(long) * (a->nlabels + 1));
    int pass_id = 0;
    for (int outer = 0; outer < 3; outer++) {
        for (int i = 0; i < a->nlabels; i++) saved_off[i] = a->labels[i].offset;
        for (int pass = 0; pass < 256; pass++) {
            g_pass = pass; pass_id++;
            for (int i = 0; i < a->nsecs; i++) { a->secs[i].len = 0; a->secs[i].data = NULL; a->secs[i].cap = 0; a->secs[i].rela_off = -1; }
            long pos[AS_MAX_SECTIONS]; memset(pos, 0, sizeof pos);
            long stretch[AS_MAX_SECTIONS]; memset(stretch, 0, sizeof stretch);
            g_prefix = 0;
            int stretched = 0;
            for (int ii = 0; ii < a->nitems; ii++) {
                AsItem *it = &a->items[ii];
                int sec_idx = it->cur_sec;
                a->dot_off = pos[sec_idx]; a->dot_sec = sec_idx; a->cur_item = ii;
                if (it->kind == IT_LABEL) {
                    int li = find_label_by_item(a, ii); if (li < 0) li = as_find_label(a, it->label, it->label[0] && (int)strspn(it->label, "0123456789") == (int)strlen(it->label));
                    if (li >= 0) {
                        a->labels[li].offset = pos[sec_idx];
                        a->labels[li].stamp = pass_id;
                        a->labels[li].sec_idx = sec_idx;
                        if (a->labels[li].sym >= 0) {
                            AsSym *sy = &a->syms[a->labels[li].sym];
                            sy->defined = 1; sy->ndx = sec_idx; sy->value = pos[sec_idx];
                        }
                    }
                    continue;
                }
                if (it->kind == IT_DIRECTIVE) {
                    long before = pos[sec_idx];
                    handle_directive(a, it, &pos[sec_idx], sec_idx);
                    long growth = (pos[sec_idx] - before) - it->size;
                    if (growth) stretched = 1;
                    it->size = (int)(pos[sec_idx] - before);
                    stretch[sec_idx] += growth;
                    continue;
                }
                if (it->kind != IT_INSN) continue;
                AsInsn *in = &a->insns[it->insn_no];
                int is_branch = !strcmp(in->mnem, "jmp") || !strcmp(in->mnem, "call") ||
                                (in->mnem[0] == 'j' && in->mnem[1] && strcmp(in->mnem, "jmp"));
                int nsz = it->size;
                if (is_branch) {
                    int keep = 0, patched = 0;
                    long saved_target = 0; int target_li = -1;
                    if (in->nops >= 1 && strcmp(in->mnem, "call")) {
                        /* nearest .L definition by item order (as_expr.c) */
                        target_li = nearest_named_label(a, in->ops[0], ii);
                        if (target_li >= 0 && a->labels[target_li].sec_idx == sec_idx &&
                            a->labels[target_li].stamp != pass_id && stretch[sec_idx] != 0) {
                            long est = a->labels[target_li].offset;
                            if (stretch[sec_idx] < 0 || a->labels[target_li].frag == it->frag)
                                est += stretch[sec_idx];
                            else if (est < pos[sec_idx] + 1) keep = 1;
                            if (!keep) { saved_target = a->labels[target_li].offset; a->labels[target_li].offset = est; patched = 1; }
                        }
                    }
                    if (!keep) {
                        if (as_size_insn(a, in, sec_idx, pos[sec_idx], &nsz) < 0) {
                            snprintf(a->err, sizeof a->err, "asm: cannot encode %s", in->mnem);
                            free(saved_off); return -1;
                        }
                        /* relax_frag (write.c) only grows (rlx_more); never shrink */
                        if (nsz < it->size) nsz = it->size;
                    }
                    if (patched) a->labels[target_li].offset = saved_target;
                }
                long growth = (long)nsz - it->size;
                if (growth) stretched = 1;
                it->size = nsz;
                stretch[sec_idx] += growth;
                pos[sec_idx] += nsz;
            }
            if (!stretched) break;
        }
        int moved = 0;
        for (int i = 0; i < a->nlabels; i++) if (saved_off[i] != a->labels[i].offset) { moved = 1; break; }
        if (!moved) break;
    }
    free(saved_off);
    /* emit pass: encode every insn once with settled sizes/offsets */
    {
        a->nrelocs = 0;
        for (int i = 0; i < a->nsecs; i++) { a->secs[i].len = 0; a->secs[i].data = NULL; a->secs[i].cap = 0; a->secs[i].rela_off = -1; }
        long pos[AS_MAX_SECTIONS]; memset(pos, 0, sizeof pos);
        g_prefix = 0;
        for (int ii = 0; ii < a->nitems; ii++) {
            AsItem *it = &a->items[ii];
            int sec_idx = it->cur_sec;
            AsSection *sec = &a->secs[sec_idx];
            a->dot_off = pos[sec_idx]; a->dot_sec = sec_idx; a->cur_item = ii;

            if (it->kind == IT_LABEL) {

                int li = find_label_by_item(a, ii); if (li < 0) li = as_find_label(a, it->label, it->label[0] && (int)strspn(it->label, "0123456789") == (int)strlen(it->label));
                if (li >= 0) {
                    a->labels[li].offset = pos[sec_idx];
                    a->labels[li].sec_idx = sec_idx;
                    if (a->labels[li].sym >= 0) {
                        AsSym *sy = &a->syms[a->labels[li].sym];
                        sy->defined = 1; sy->ndx = sec_idx; sy->value = pos[sec_idx];
                    }
                }
                continue;
            }
            if (it->kind == IT_DIRECTIVE) { handle_directive(a, it, &pos[sec_idx], sec_idx); continue; }
            if (it->kind != IT_INSN) continue;
            AsInsn *in = &a->insns[it->insn_no];
            unsigned char buf[128]; int used = 0;
            g_sizing = 0; g_enc_sec = sec_idx;
            g_force_size = (strcmp(in->mnem, "call") && (!strcmp(in->mnem, "jmp") || (in->mnem[0] == 'j' && in->mnem[1]))) ? it->size : 0;
            if (as_emit_insn(a, in, sec_idx, pos[sec_idx], buf, &used) < 0) {
                snprintf(a->err, sizeof a->err, "asm: cannot encode %s", in->mnem);
                return -1;
            }
            if (strcmp(in->mnem, "rep") && strcmp(in->mnem, "repe") &&
                strcmp(in->mnem, "repne") && strcmp(in->mnem, "lock"))
                g_prefix = 0;
            if (!(sec->flags & ASF_NOBITS)) sec_append(sec, buf, used);
            pos[sec_idx] += used;
        }
        for (int i = 0; i < a->nsecs; i++) a->secs[i].len = pos[i];
    }
    /* .set aliases whose target appeared after the .set line: resolve now */
    for (int ii = 0; ii < a->nitems; ii++) {
        AsItem *it = &a->items[ii];
        if (it->kind == IT_DIRECTIVE && !strcmp(it->text, ".set")) {
            char ops[2][160];
            if (split_commas(it->label, ops, 2) >= 2) {
                int si = as_lookup_sym(a, ops[0]);
                int li = as_find_label(a, ops[1], 0);

                if (si >= 0 && li >= 0) {
                    a->syms[si].defined = 1; a->syms[si].ndx = a->labels[li].sec_idx;
                    a->syms[si].value = a->labels[li].offset;
                    if (a->labels[li].sym >= 0) a->syms[si].type = a->syms[a->labels[li].sym].type;
                }
            }
        }
    }
    return 0;
}
