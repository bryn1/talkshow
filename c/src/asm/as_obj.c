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

/* BFD elf-strtab.c:346-471 finalize: sort by reverse compare (shorter
 * first on a common suffix), scan from longest backwards merging into
 * the nearest longer suffix container, emit kept entries in creation
 * order. `names` are distinct (caller dedups); offsets[i] is filled. */
static int strrevcmp(const char *a, const char *b) {
    long la = (long)strlen(a), lb = (long)strlen(b), i = la - 1, j = lb - 1;
    while (i >= 0 && j >= 0 && a[i] == b[j]) { i--; j--; }
    if (i < 0 && j < 0) return (int)(la - lb);
    if (i < 0) return -1; /* a is a suffix of b: shorter first */
    if (j < 0) return 1;
    return (unsigned char)a[i] - (unsigned char)b[j];
}
static int is_suffix(const char *a, const char *b) {
    size_t la = strlen(a), lb = strlen(b);
    return la > lb && !memcmp(a + la - lb, b, lb);
}
static void finalize_strtab(char **names, int n, int *offsets) {
    int *ord = as_xrealloc(NULL, sizeof(int) * (n + 1));
    for (int i = 0; i < n; i++) ord[i] = i;
    for (int i = 1; i < n; i++) { int t = ord[i], j = i - 1;
        while (j >= 0 && strrevcmp(names[ord[j]], names[t]) > 0) { ord[j+1] = ord[j]; j--; }
        ord[j+1] = t; }
    int *merged = as_xrealloc(NULL, sizeof(int) * (n + 1));
    for (int i = 0; i < n; i++) merged[i] = -1;
    if (n > 0) {
        int keeper = ord[n - 1];
        for (int k = n - 2; k >= 0; k--) {
            int idx = ord[k];
            if (is_suffix(names[keeper], names[idx])) merged[idx] = keeper;
            else keeper = idx;
        }
    }
    int off = 1;
    for (int i = 0; i < n; i++) if (merged[i] < 0) { offsets[i] = off; off += (int)strlen(names[i]) + 1; }
    for (int i = 0; i < n; i++) if (merged[i] >= 0)
        offsets[i] = offsets[merged[i]] + (int)strlen(names[merged[i]]) - (int)strlen(names[i]);
    free(ord); free(merged);
}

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
        int *loc_sym = as_xrealloc(NULL, sizeof(int) * (a->nsyms + 1));
        int *loc_pos = as_xrealloc(NULL, sizeof(int) * (a->nsyms + 1)); int nl = 0;
        for (int i = 0; i < a->nsyms; i++) if (!a->syms[i].is_section && a->syms[i].bind == 0 && a->syms[i].defined) {
            loc_sym[nl] = i; loc_pos[nl] = a->syms[i].create_item; nl++;
        }

        int *sec_sym = as_xrealloc(NULL, sizeof(int) * (a->nsyms + 1));
        int *sec_pos = as_xrealloc(NULL, sizeof(int) * (a->nsyms + 1)); int ns2 = 0;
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
    int first_global = nf + 1; /* 1-based index of first non-local (0 is null) */
    for (int k = 0; k < nf; k++) if (a->syms[final_sym[k]].bind > 0) { first_global = k + 1; break; }
    /* strtab: BFD elf-strtab.c finalize (reverse-sort, longest-container
     * merge, creation-order emit) over named non-section symbols in
     * final symtab order */
    unsigned char *strtab = NULL; size_t str_len = 0, str_cap = 0;
    int *sym_name_off = as_xrealloc(NULL, sizeof(int) * (a->nsyms + 2));
    for (int i = 0; i < a->nsyms; i++) sym_name_off[i] = -1;
    #define STR_APPEND(s) do { const char *s_ = (s); size_t l_ = strlen(s_) + 1; \
        if (str_len + l_ > str_cap) { str_cap = str_len + l_ + 64; strtab = as_xrealloc(strtab, str_cap); } \
        memcpy(strtab + str_len, s_, l_); str_len += l_; } while (0)
    STR_APPEND("");
    { char **names = as_xrealloc(NULL, sizeof(char *) * (nf + 1));
      int *syms_for = as_xrealloc(NULL, sizeof(int) * (nf + 1)); int nn = 0;
      for (int k = 0; k < nf; k++) {
          AsSym *sy = &a->syms[final_sym[k]];
          if (sy->is_section || !sy->name[0]) continue;
          int dup = 0, dup_of = -1; for (int q = 0; q < nn; q++) if (!strcmp(names[q], sy->name)) { dup = 1; dup_of = syms_for[q]; break; }
          if (!dup) { names[nn] = sy->name; syms_for[nn] = final_sym[k]; nn++; }
          else if (dup_of >= 0) sym_name_off[final_sym[k]] = -3 - dup_of;
      }
      int *offs = as_xrealloc(NULL, sizeof(int) * (nn + 1));
      finalize_strtab(names, nn, offs);
      for (int q = 0; q < nn; q++) { sym_name_off[syms_for[q]] = offs[q];
          if (offs[q] == (int)str_len) { /* kept entry: emit in creation order */
              STR_APPEND(names[q]);
          } }
      /* merged entries are not appended; their offsets point into a kept
       * entry already emitted. Re-emit check: offsets of kept entries are
       * exactly the running str_len values, so the loop above appends in
       * creation order and merged offsets were computed from kept ones. */
      for (int k = 0; k < nf; k++) if (sym_name_off[final_sym[k]] <= -3)
          sym_name_off[final_sym[k]] = sym_name_off[-3 - sym_name_off[final_sym[k]]];
      free(names); free(syms_for); free(offs);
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
        /* BFD finalize (reverse-sort, longest-container, creation-order
         * emit) over header names in shstrtab order */
        { int *offs = as_xrealloc(NULL, sizeof(int) * (nn + 1));
          finalize_strtab(names, nn, offs);
          for (int t = 0; t < nn; t++) {
              hdr_name_off[hdrs[t]] = offs[t];
              if (offs[t] == (int)shstr_len) SHSTR_APPEND(names[t]);
          }
          free(offs); }
    }
    /* file layout */
    Sh *sh = as_xrealloc(NULL, sizeof(Sh) * (hdr_n + 1));
    memset(sh, 0, sizeof(Sh) * (hdr_n + 1));
    unsigned long long off = 0x40;
    for (int i = 0; i < nsec; i++) {
        AsSection *s = &a->secs[i];
        Sh *d = &sh[sec_hdr[i]];
        d->name = hdr_name_off[sec_hdr[i]]; d->type = (s->flags & ASF_NOBITS) ? 8 : (!strncmp(s->name, ".note", 5) ? 7 : 1);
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
