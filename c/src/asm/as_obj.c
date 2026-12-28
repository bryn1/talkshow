#include "blcc/asm.h"
#include "blcc/asm_int.h"
#include <stdio.h>

/* ELF64 relocatable writer, byte-faithful to GNU as 2.38 (DESIGN §5.2):
 * header order NULL, content sections in first-mention order with
 * .rela.X immediately after its owner, then .symtab/.strtab/.shstrtab.
 * File layout: content sections from 0x40, then symtab/strtab/shstrtab,
 * then rela sections, then section headers (8-aligned). */

static void put16(unsigned char *b, unsigned v) { b[0] = v; b[1] = v >> 8; }
static void put32(unsigned char *b, unsigned v) { for (int i = 0; i < 4; i++) b[i] = v >> (8 * i); }
static void put64(unsigned char *b, unsigned long long v) { for (int i = 0; i < 8; i++) b[i] = v >> (8 * i); }

int blcc_asm_assemble(const char *text, size_t len, unsigned char **out,
		      size_t *out_len, char *err, size_t err_cap) {
    static AsAsm a; /* large; static to avoid stack overflow */
    memset(&a, 0, sizeof a);
    if (as_parse(&a, text, len) < 0) {
        if (err) snprintf(err, err_cap, "%s", a.err[0] ? a.err : "asm: parse error");
        return -1;
    }
    if (as_encode_all(&a) < 0) {
        if (err) snprintf(err, err_cap, "%s", a.err[0] ? a.err : "asm: encode error");
        return -1;
    }
    if (as_write_elf(&a, out, out_len) < 0) {
        if (err) snprintf(err, err_cap, "asm: elf write error");
        return -1;
    }
    return 0;
}

typedef struct { int name; int type, flags, link, info; long long addr, off, size, align, entsize; } Sh;

int as_write_elf(AsAsm *a, unsigned char **out, size_t *out_len) {
    /* group relocs by owner, preserving order */
    int nsec = a->nsecs;
    /* header entries: 0 NULL, then for each section: section + rela if any */
    int hdr_n = 1 + nsec;
    int *rela_hdr = as_xrealloc(NULL, sizeof(int) * (nsec + 1));
    int *nrel = as_xrealloc(NULL, sizeof(int) * (nsec + 1));
    for (int i = 0; i < nsec; i++) { rela_hdr[i] = -1; nrel[i] = 0; }
    for (int i = 0; i < a->nrelocs; i++) nrel[a->relocs[i].owner]++;
    for (int i = 0; i < nsec; i++) if (nrel[i] > 0) hdr_n++;
    int have_symtab = a->nsyms > 0;
    hdr_n += have_symtab ? 3 : 1; /* symtab, strtab, shstrtab */
    int symtab_hdr = have_symtab ? hdr_n - 3 : -1, strtab_hdr = have_symtab ? hdr_n - 2 : -1, shstrtab_hdr = hdr_n - 1;
    /* map section index -> header index */
    int *sec_hdr = as_xrealloc(NULL, sizeof(int) * (nsec + 1));
    int h = 1;
    for (int i = 0; i < nsec; i++) {
        sec_hdr[i] = h++;
        if (nrel[i] > 0) rela_hdr[i] = h++;
    }
    /* final symtab order: section symbols, then defined locals, then
     * undefined symbols, then defined globals/weak */
    int *final_sym = as_xrealloc(NULL, sizeof(int) * (a->nsyms + 2));
    int nf = 0;
    /* section symbols and defined locals merged by first-content /
     * label-definition item position; section symbols with no content
     * (first_content_item < 0) go first in shndx order */
    {
        int loc_sym[AS_MAX_SYMBOLS], loc_pos[AS_MAX_SYMBOLS]; int nl = 0;
        for (int i = 0; i < a->nsyms; i++) if (!a->syms[i].is_section && a->syms[i].bind == 0 && a->syms[i].defined) {
            loc_sym[nl] = i; loc_pos[nl] = a->syms[i].create_item; nl++;
        }

        int sec_sym[AS_MAX_SYMBOLS], sec_pos[AS_MAX_SYMBOLS]; int ns2 = 0;
        for (int si = 3; si < nsec; si++)
            for (int j = 0; j < a->nsyms; j++) if (a->syms[j].is_section && a->syms[j].ndx == si) { sec_sym[ns2] = j; sec_pos[ns2] = a->secs[si].first_content_item; ns2++; break; }
        for (int si = 0; si < 3 && si < nsec; si++)
            for (int j = 0; j < a->nsyms; j++) if (a->syms[j].is_section && a->syms[j].ndx == si) final_sym[nf++] = j;
        /* stable insertion sort of section symbols by pos, -1 first */
        for (int i = 1; i < ns2; i++) { int ts = sec_sym[i], tp = sec_pos[i]; int j = i - 1; while (j >= 0 && sec_pos[j] > tp) { sec_sym[j+1] = sec_sym[j]; sec_pos[j+1] = sec_pos[j]; j--; } sec_sym[j+1] = ts; sec_pos[j+1] = tp; }

        int li = 0, si2 = 0;
        while (li < nl || si2 < ns2) {
            if (si2 < ns2 && (sec_pos[si2] < 0 || li >= nl || sec_pos[si2] <= loc_pos[li])) final_sym[nf++] = sec_sym[si2++];
            else final_sym[nf++] = loc_sym[li++];
        }
    }
    /* globals/weak in symbol-creation order (defined and undefined interleaved) */
    for (int i = 0; i < a->nsyms; i++) if (!a->syms[i].is_section && a->syms[i].bind > 0) final_sym[nf++] = i;
    int first_global = nf; /* 1-based index in symtab (0 is null) */
    for (int k = 0; k < nf; k++) if (a->syms[final_sym[k]].bind > 0) { first_global = k + 1; break; }
    /* strtab: NUL + named names in final order; pass 1 adds every name
     * (exact-dedup), pass 2 resolves suffix reuse against the complete
     * table, preferring the latest strictly-longer entry (GNU as) */
    unsigned char *strtab = NULL; size_t str_len = 0, str_cap = 0;
    int *sym_name_off = as_xrealloc(NULL, sizeof(int) * (a->nsyms + 2));
    for (int i = 0; i < a->nsyms; i++) sym_name_off[i] = -1;
    #define STR_APPEND(s) do { const char *s_ = (s); size_t l_ = strlen(s_) + 1; \
        if (str_len + l_ > str_cap) { str_cap = str_len + l_ + 64; strtab = as_xrealloc(strtab, str_cap); } \
        memcpy(strtab + str_len, s_, l_); str_len += l_; } while (0)
    STR_APPEND("");
    int entry_start[AS_MAX_SYMBOLS]; int entry_sym[AS_MAX_SYMBOLS]; int nentry = 0;
    for (int k = 0; k < nf; k++) {
        AsSym *sy = &a->syms[final_sym[k]];
        if (sy->is_section) continue;
        /* skip if the name is a suffix of any other symbol's name */
        int suffixable = 0;
        for (int m = 0; m < nf && !suffixable; m++) {
            AsSym *o = &a->syms[final_sym[m]];
            if (o->is_section || o == sy) continue;
            size_t ol = strlen(o->name), nl = strlen(sy->name);
            if (ol > nl && !strcmp(o->name + ol - nl, sy->name)) suffixable = 1;
        }
        if (!suffixable) {
            entry_start[nentry] = (int)str_len; entry_sym[nentry++] = final_sym[k];
            sym_name_off[final_sym[k]] = (int)str_len; STR_APPEND(sy->name);
        }
    }
    /* pass 2: suffix resolution against the complete table; shortest
     * containing entry wins, latest on ties (GNU as) */
    for (int k = 0; k < nf; k++) {
        AsSym *sy = &a->syms[final_sym[k]];
        if (sy->is_section) continue;
        size_t nl = strlen(sy->name); long best_off = -1; size_t best_len = 0;
        for (long jj = 1; jj < (long)str_len; jj++) if (strtab[jj] == 0 &&
            nl < (size_t)jj && !strcmp((const char *)strtab + jj - nl, sy->name)) {
            long es = jj - nl; while (es > 0 && strtab[es - 1] != 0) es--;
            size_t elen = (size_t)(jj - es);
            if (best_off < 0 || elen < best_len) { best_len = elen; best_off = jj - nl; }
        }
        if (best_off >= 0) sym_name_off[final_sym[k]] = (int)best_off;
    }
    /* shstrtab */
    unsigned char *shstr = NULL; size_t shstr_len = 0, shstr_cap = 0;
    int *hdr_name_off = as_xrealloc(NULL, sizeof(int) * (hdr_n + 2));
    #define SHSTR_APPEND(s) do { const char *s_ = (s); size_t l_ = strlen(s_) + 1; \
        if (shstr_len + l_ > shstr_cap) { shstr_cap = shstr_len + l_ + 64; shstr = as_xrealloc(shstr, shstr_cap); } \
        memcpy(shstr + shstr_len, s_, l_); shstr_len += l_; } while (0)
    SHSTR_APPEND("");
    /* shstrtab: symtab, strtab, shstrtab first, then headers in order;
     * two-pass suffix dedup against the complete name set (GNU as). */
    {
        /* collect header names in shstrtab order */
        char **names = as_xrealloc(NULL, sizeof(char *) * (hdr_n + 1));
        int *hdrs = as_xrealloc(NULL, sizeof(int) * (hdr_n + 1));
        int nn = 0;
        if (have_symtab) { names[nn] = ".symtab"; hdrs[nn] = symtab_hdr; nn++; names[nn] = ".strtab"; hdrs[nn] = strtab_hdr; nn++; }
        names[nn] = ".shstrtab"; hdrs[nn] = shstrtab_hdr; nn++;
        for (int i = 0; i < nsec; i++) {
            char *rn = NULL;
            if (rela_hdr[i] >= 0) { rn = as_xrealloc(NULL, 64); snprintf(rn, 64, ".rela%s", a->secs[i].name); names[nn] = rn; hdrs[nn] = rela_hdr[i]; nn++; }
            names[nn] = a->secs[i].name; hdrs[nn] = sec_hdr[i]; nn++;
        }
        /* pass 1: add names that are not suffixes of any other name */
        for (int t = 0; t < nn; t++) {
            int suffixable = 0;
            for (int u = 0; u < nn && !suffixable; u++) if (u != t && strlen(names[u]) > strlen(names[t]) && !strcmp(names[u] + strlen(names[u]) - strlen(names[t]), names[t])) suffixable = 1;
            if (!suffixable) { hdr_name_off[hdrs[t]] = (int)shstr_len; SHSTR_APPEND(names[t]); }
        }
        /* pass 2: resolve suffix offsets — first (earliest-offset)
         * containing entry wins (GNU as, shstrtab) */
        for (int t = 0; t < nn; t++) {
            size_t nl = strlen(names[t]); long best_off = -1;
            for (long k = 1; k < (long)shstr_len && best_off < 0; k++) if (shstr[k] == 0 &&
                nl < (size_t)k && !strcmp((const char *)shstr + k - nl, names[t])) {
                best_off = k - nl;
            }
            if (best_off >= 0) hdr_name_off[hdrs[t]] = (int)best_off;
        }
    }
    /* file layout */
    Sh *sh = as_xrealloc(NULL, sizeof(Sh) * (hdr_n + 1));
    memset(sh, 0, sizeof(Sh) * (hdr_n + 1));
    unsigned long long off = 0x40;
    for (int i = 0; i < nsec; i++) {
        AsSection *s = &a->secs[i];
        Sh *d = &sh[sec_hdr[i]];
        d->name = hdr_name_off[sec_hdr[i]]; d->type = (s->flags & ASF_NOBITS) ? 8 : 1;
        d->flags = (s->flags & ASF_WRITE ? 1 : 0) | (s->flags & ASF_ALLOC ? 2 : 0) |
                   (s->flags & ASF_EXEC ? 4 : 0);
        d->align = s->align > 1 ? s->align : 1;
        off = (off + d->align - 1) & ~(d->align - 1);
        d->off = off; d->size = s->len;
        if (!(s->flags & ASF_NOBITS)) off += s->len;
    }
    unsigned long long sym_off = (off + 7) & ~7ULL;
    unsigned long long str_off = sym_off;
    if (have_symtab) {
        sh[symtab_hdr].name = hdr_name_off[symtab_hdr]; sh[symtab_hdr].type = 2;
        sh[symtab_hdr].link = strtab_hdr; sh[symtab_hdr].info = first_global;
        sh[symtab_hdr].off = sym_off; sh[symtab_hdr].size = (nf + 1) * 24;
        sh[symtab_hdr].align = 8; sh[symtab_hdr].entsize = 24;
        str_off = sym_off + sh[symtab_hdr].size;
        sh[strtab_hdr].name = hdr_name_off[strtab_hdr]; sh[strtab_hdr].type = 3;
        sh[strtab_hdr].off = str_off; sh[strtab_hdr].size = str_len; sh[strtab_hdr].align = 1;
    }
    unsigned long long rela_off = have_symtab ? (str_off + str_len + 7) & ~7ULL : off;
    for (int i = 0; i < nsec; i++) if (rela_hdr[i] >= 0) {
        sh[rela_hdr[i]].name = hdr_name_off[rela_hdr[i]]; sh[rela_hdr[i]].type = 4;
        sh[rela_hdr[i]].flags = 0x40; /* SHF_INFO_LINK */
        sh[rela_hdr[i]].link = symtab_hdr; sh[rela_hdr[i]].info = sec_hdr[i];
        sh[rela_hdr[i]].off = rela_off; sh[rela_hdr[i]].size = nrel[i] * 24;
        sh[rela_hdr[i]].align = 8; sh[rela_hdr[i]].entsize = 24;
        rela_off += nrel[i] * 24;
    }
    int any_rela = 0; for (int i = 0; i < nsec; i++) if (rela_hdr[i] >= 0) any_rela = 1;
    unsigned long long shstr_off = any_rela ? rela_off : (have_symtab ? str_off + str_len : off);
    sh[shstrtab_hdr].name = hdr_name_off[shstrtab_hdr]; sh[shstrtab_hdr].type = 3;
    sh[shstrtab_hdr].off = shstr_off; sh[shstrtab_hdr].size = shstr_len; sh[shstrtab_hdr].align = 1;
    unsigned long long ehdr_off = (shstr_off + shstr_len + 7) & ~7ULL;
    size_t total = (size_t)(ehdr_off + 64ULL * hdr_n);
    unsigned char *img = as_xrealloc(NULL, total);
    memset(img, 0, total);
    /* ELF header */
    img[0] = 0x7f; img[1] = 'E'; img[2] = 'L'; img[3] = 'F';
    img[4] = 2; img[5] = 1; img[6] = 1;
    put16(img + 16, 1); put16(img + 18, 62); put32(img + 20, 1);
    put64(img + 40, ehdr_off); put16(img + 52, 64); put16(img + 58, 64);
    put16(img + 60, hdr_n); put16(img + 62, shstrtab_hdr);
    /* section contents */
    for (int i = 0; i < nsec; i++) {
        AsSection *s = &a->secs[i];
        if (!(s->flags & ASF_NOBITS) && s->len && s->data) memcpy(img + sh[sec_hdr[i]].off, s->data, s->len);
    }
    /* symtab */
    if (have_symtab) { unsigned char *sp = img + sym_off;
    for (int k = 0; k < nf; k++) {
        AsSym *sy = &a->syms[final_sym[k]];
        unsigned char *e = sp + (k + 1) * 24;
        put32(e, sy->is_section ? 0 : (unsigned)sym_name_off[final_sym[k]]);
        put64(e + 8, (unsigned long long)sy->value);
        put64(e + 16, (unsigned long long)sy->size);
        e[4] = (unsigned char)((sy->bind << 4) | sy->type);
        e[5] = 0;
        put16(e + 6, sy->is_section ? (unsigned)sec_hdr[sy->sec_idx] : (unsigned)(sy->ndx >= 0 ? sec_hdr[sy->ndx] : 0));
    }
    if (have_symtab) memcpy(img + str_off, strtab, str_len);
    }
    memcpy(img + shstr_off, shstr, shstr_len);
    /* rela sections */
    for (int i = 0; i < nsec; i++) if (rela_hdr[i] >= 0) {
        unsigned char *rp = img + sh[rela_hdr[i]].off;
        int cnt = 0;
        /* non-deferred relocs stable-sorted by offset (GNU as); deferred
         * cross-section branch relocs appended after, in emit order */
        int *idx = as_xrealloc(NULL, sizeof(int) * (a->nrelocs + 1)); int ni = 0;
        for (int j = 0; j < a->nrelocs; j++)
            if (a->relocs[j].owner == i && !a->relocs[j].defer) idx[ni++] = j;
        for (int x = 1; x < ni; x++) { int t = idx[x], y = x - 1;
            while (y >= 0 && a->relocs[idx[y]].off > a->relocs[t].off) { idx[y + 1] = idx[y]; y--; }
            idx[y + 1] = t; }
        for (int j = 0; j < a->nrelocs; j++)
            if (a->relocs[j].owner == i && a->relocs[j].defer) idx[ni++] = j;
        for (int ii = 0; ii < ni; ii++) {
            AsReloc *r = &a->relocs[idx[ii]];
            int final_idx = 0;
            for (int k = 0; k < nf; k++) if (final_sym[k] == r->sym) { final_idx = k + 1; break; }
            unsigned char *e = rp + cnt * 24;
            put64(e, (unsigned long long)(unsigned)r->off);
            put64(e + 8, ((unsigned long long)final_idx << 32) | (unsigned)r->type);
            put64(e + 16, (unsigned long long)r->addend);
            cnt++;
        }
    }
    /* section headers */
    for (int hidx = 0; hidx < hdr_n; hidx++) {
        unsigned char *e = img + ehdr_off + hidx * 64;
        Sh *d = &sh[hidx];
        put32(e, (unsigned)d->name);
        put32(e + 4, (unsigned)d->type);
        put64(e + 8, (unsigned long long)d->flags);
        put64(e + 16, (unsigned long long)d->addr);
        put64(e + 24, (unsigned long long)d->off);
        put64(e + 32, (unsigned long long)d->size);
        put32(e + 40, (unsigned)d->link);
        put32(e + 44, (unsigned)d->info);
        put64(e + 48, (unsigned long long)d->align);
        put64(e + 56, (unsigned long long)d->entsize);
    }
    *out = img; *out_len = total;
    return 0;
}
