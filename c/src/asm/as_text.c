/* reason: the line parser plus the T11-pre37 name->index hash
 * tables for syms/labels (one finder home, indexed once per
 * as_encode_all); split scheduled: index helpers to asm_int sibling. */
#include "blcc/asm.h"
#include "blcc/asm_int.h"
#include <ctype.h>

/* Line parser: strips comments (#, C-style), splits on ';', peels
 * leading `label:` prefixes, and records items. Structural directives
 * (.section/.globl/.type/.weak/.size/.set) act immediately; data and
 * instruction items keep raw operand text for the encode pass. */

static int g_cur_sec;
/* GAS obj-elf.c: previous_section is a single slot swapped by .previous;
 * .pushsection/.popsection keep their own stack carrying prev_seg. */
static int g_prev_sec, g_prev_valid;
static struct { int seg, prev_seg; } g_push_stack[64];
static int g_push_n;
static int g_skip_ifnc; /* inside an .ifnc whose operands compared equal */
struct { char from[128], to[128]; } g_sets[256];
static int g_nsets;

void sec_ensure_data(AsSection *s) {
    if (!s->data) { s->data = as_xrealloc(NULL, 256); s->cap = 256; }
}
void sec_append(AsSection *s, const unsigned char *b, size_t n) {
    if (!s->data) { s->data = as_xrealloc(NULL, 256); s->cap = 256; }
    if (s->len + n > s->cap) {
        while (s->len + n > s->cap) s->cap *= 2;
        s->data = as_xrealloc(s->data, s->cap);
    }
    memcpy(s->data + s->len, b, n); s->len += n;
}

int as_current_section(AsAsm *a) { (void)a; return g_cur_sec; }

int as_find_section(AsAsm *a, const char *name, int *created) {
    for (int i = 0; i < a->nsecs; i++)
        if (!strcmp(a->secs[i].name, name)) { if (created) *created = 0; return i; }
    if (a->nsecs >= AS_MAX_SECTIONS) { as_fail(a, "too many sections"); return -1; }
    AsSection *s = &a->secs[a->nsecs];
    memset(s, 0, sizeof *s); strncpy(s->name, name, sizeof s->name - 1);
    s->rela_off = -1; s->first_content_item = -1; s->first_switch_item = -1;
    if (created) *created = 1;
    return a->nsecs++;
}

static void switch_section(AsAsm *a, int idx) {
    g_prev_sec = g_cur_sec; g_prev_valid = 1;
    g_cur_sec = idx;
    if (a->secs[idx].first_switch_item < 0) a->secs[idx].first_switch_item = a->nitems;
}

/* T11-pre37: name->index hash chains for syms/labels, built once
 * per as_encode_all (parse runs before the build and falls back to
 * the linear scans below). */
static int *g_sym_head, *g_sym_next, *g_lbl_head, *g_lbl_next;
static int g_indexed;

static unsigned long idx_hash(const char *s) {
    unsigned long h = 1469598103934665603UL;
    while (*s) { h ^= (unsigned char)*s++; h *= 1099511628211UL; }
    return h;
}

void as_build_label_index(AsAsm *a) {
    g_sym_head = as_xrealloc(NULL, sizeof(int) * 4096);
    g_sym_next = as_xrealloc(NULL, sizeof(int) * AS_MAX_SYMBOLS);
    g_lbl_head = as_xrealloc(NULL, sizeof(int) * 4096);
    g_lbl_next = as_xrealloc(NULL, sizeof(int) * (a->nlabels + 1));
    for (int i = 0; i < 4096; i++) { g_sym_head[i] = -1; g_lbl_head[i] = -1; }
    for (int i = 0; i < a->nsyms; i++) {
        int b = (int)(idx_hash(a->syms[i].name) & 4095UL);
        g_sym_next[i] = g_sym_head[b]; g_sym_head[b] = i;
    }
    for (int i = 0; i < a->nlabels; i++) {
        int b = (int)(idx_hash(a->labels[i].name) & 4095UL);
        g_lbl_next[i] = g_lbl_head[b]; g_lbl_head[b] = i;
    }
    g_indexed = 1;
}

int as_lookup_sym(AsAsm *a, const char *name) {
    if (g_indexed) {
        int b = (int)(idx_hash(name) & 4095UL);
        for (int i = g_sym_head[b]; i >= 0; i = g_sym_next[i])
            if (!strcmp(a->syms[i].name, name)) return i;
    } else {
        for (int i = 0; i < a->nsyms; i++)
            if (!strcmp(a->syms[i].name, name)) return i;
    }
    if (a->nsyms >= AS_MAX_SYMBOLS) { as_fail(a, "too many symbols"); return -1; }
    AsSym *s = &a->syms[a->nsyms];
    memset(s, 0, sizeof *s); strncpy(s->name, name, sizeof s->name - 1);
    s->ndx = -1; s->create_item = a->nitems;
    int idx = a->nsyms++;
    if (g_indexed) {
        int b = (int)(idx_hash(name) & 4095UL);
        g_sym_next[idx] = g_sym_head[b]; g_sym_head[b] = idx;
    }
    return idx;
}

int as_find_label(AsAsm *a, const char *name, int numeric) {
    if (g_indexed) {
        int b = (int)(idx_hash(name) & 4095UL);
        for (int i = g_lbl_head[b]; i >= 0; i = g_lbl_next[i])
            if (a->labels[i].numeric == numeric && !strcmp(a->labels[i].name, name))
                return i;
        return -1;
    }
    for (int i = 0; i < a->nlabels; i++)
        if (a->labels[i].numeric == numeric && !strcmp(a->labels[i].name, name))
            return i;
    return -1;
}

int as_nearest_label(AsAsm *a, const char *name, int cur_item) {
    int best = -1;
    long bestd = -1;
    if (g_indexed) {
        int b = (int)(idx_hash(name) & 4095UL);
            for (int i = g_lbl_head[b]; i >= 0; i = g_lbl_next[i]) {
            if (a->labels[i].numeric || strcmp(a->labels[i].name, name)) continue;
            long d = labs((long)a->labels[i].item_no - (long)cur_item);
            if (bestd < 0 || d < bestd) { bestd = d; best = i; }
        }
    } else {
        for (int i = 0; i < a->nlabels; i++)
            if (a->labels[i].numeric == 0 && !strcmp(a->labels[i].name, name)) {
                long d = labs((long)a->labels[i].item_no - (long)cur_item);
                if (bestd < 0 || d < bestd) { bestd = d; best = i; }
            }
    } return best;
}

int as_find_numref(AsAsm *a, int num, char dir, long cur_off, int cur_sec) {
    char nm[8]; snprintf(nm, sizeof nm, "%d", num);
    (void)cur_off; (void)cur_sec;
    int best = -1; long best_dist = -1;
    if (g_indexed) {
        int b = (int)(idx_hash(nm) & 4095UL);
        for (int i = g_lbl_head[b]; i >= 0; i = g_lbl_next[i]) {
            AsLabel *l = &a->labels[i];
            if (!l->numeric || strcmp(l->name, nm)) continue;
            long d = (long)l->item_no - (long)a->cur_item;
            if (dir == 'b' ? d <= 0 : d >= 0) {
                long dist = dir == 'b' ? -d : d;
                if (best < 0 || dist < best_dist) { best = i; best_dist = dist; }
            }
        }
        return best;
    }
    for (int i = 0; i < a->nlabels; i++) {
        AsLabel *l = &a->labels[i];
        if (!l->numeric || strcmp(l->name, nm)) continue;
        long d = (long)l->item_no - (long)a->cur_item;
        if (dir == 'b' ? d <= 0 : d >= 0) {
            long dist = dir == 'b' ? -d : d;

            if (best < 0 || dist < best_dist) { best = i; best_dist = dist; }

        }
    }
    return best;
}

static int add_label(AsAsm *a, const char *name, int numeric) {
    if (a->nlabels >= AS_MAX_LABELS) { as_fail(a, "too many labels"); return -1; }
    AsLabel *l = &a->labels[a->nlabels];
    memset(l, 0, sizeof *l); strncpy(l->name, name, sizeof l->name - 1);
    l->numeric = numeric; l->sec_idx = g_cur_sec; l->sym = -1;
    return a->nlabels++;
}

static int add_item(AsAsm *a, AsItemKind kind, const char *text, const char *label) {
    if (a->nitems >= AS_MAX_ITEMS) { as_fail(a, "too many items"); return -1; }
    AsItem *it = &a->items[a->nitems];
    memset(it, 0, sizeof *it); it->kind = kind;
    strncpy(it->text, text, sizeof it->text - 1);
    if (label) strncpy(it->label, label, sizeof it->label - 1);
    it->cur_sec = g_cur_sec; it->size = -1; it->insn_no = -1;
    if (a->secs[g_cur_sec].first_content_item < 0) a->secs[g_cur_sec].first_content_item = a->nitems;
    return a->nitems++;
}

static char *strip_comments(char *line) {
    char *p = line;
    while (*p) {
        if (*p == '#') { *p = 0; break; }
        if (*p == '/' && p[1] == '*') {
            char *e = strstr(p + 2, "*/");
            if (!e) { *p = 0; break; }
            memmove(p, e + 2, strlen(e + 2) + 1);
            continue;
        }
        p++;
    }
    return line;
}

/* split operand list on top-level commas */
static int split_ops(char *s, char ops[][160], int maxops) {
    int n = 0, depth = 0; char *st = s;
    for (char *p = s; *p; p++) {
        if (*p == '(') depth++;
        else if (*p == ')') depth--;
        else if (*p == ',' && depth == 0) {
            *p = 0; if (n < maxops) strncpy(ops[n++], st, 159);
            st = p + 1;
        }
    }
    if (*st && n < maxops) strncpy(ops[n++], st, 159);
    for (int i = 0; i < n; i++) {
        char *t = ops[i];
        while (*t == ' ' || *t == '\t') t++;
        char *e = t + strlen(t);
        while (e > t && (e[-1] == ' ' || e[-1] == '\t')) *--e = 0;
        if (*t) memmove(ops[i], t, strlen(t) + 1);
        else { n--; i--; }
    }
    return n;
}

static int type_code(const char *t) {
    if (!strcmp(t, "@function")) return 2;
    if (!strcmp(t, "@object")) return 1;
    if (!strcmp(t, "@notype")) return 0;
    return 0;
}

static void do_directive(AsAsm *a, char *rest) {
    char *sp = rest; while (*sp == ' ' || *sp == '\t') sp++;
    char *e = sp; while (*e && *e != ' ' && *e != '\t') e++;
    char word[64]; size_t wl = (size_t)(e - sp); if (wl > 63) wl = 63;
    memcpy(word, sp, wl); word[wl] = 0;
    char *arg = e; while (*arg == ' ' || *arg == '\t') arg++;
    { size_t al = strlen(arg); while (al > 0 && (arg[al-1] == ' ' || arg[al-1] == '\t' || arg[al-1] == '\r')) arg[--al] = 0; }
    if (!strcmp(word, ".text") || !strcmp(word, ".data") || !strcmp(word, ".bss")) {
        int idx = as_find_section(a, word, NULL);
        AsSection *s = &a->secs[idx];
        if (!strcmp(word, ".text")) { s->flags = ASF_ALLOC | ASF_EXEC; s->is_code = 1; }
        else { s->flags = ASF_ALLOC | ASF_WRITE; s->is_code = 0; }
        if (!strcmp(word, ".bss")) s->flags |= ASF_NOBITS;
        switch_section(a, idx);
    } else if (!strcmp(word, ".section") || !strcmp(word, ".pushsection")) {
        /* NAME,"FLAGS"[,@type] */
        char name[64]; char *q = strchr(arg, '"');
        int flags = 0, nobits = 0, have_flags = 0;
        if (q && arg[0] == '"') {
            /* quoted name form: "NAME","FLAGS" */
            char *fend = strchr(arg + 1, '"');
            size_t n = fend ? (size_t)(fend - arg - 1) : 0; if (n > 63) n = 63;
            memcpy(name, arg + 1, n); name[n] = 0;
            char *q2 = strchr(fend ? fend + 1 : arg, '"');
            if (q2) { char *f2 = strchr(q2 + 1, '"');
                if (f2) for (char *p = q2 + 1; p < f2; p++) {
                    if (*p == 'a') flags |= ASF_ALLOC;
                    if (*p == 'w') flags |= ASF_WRITE;
                    if (*p == 'x') flags |= ASF_EXEC;
                } }
            if (strstr(arg, "@nobits")) nobits = 1;
            have_flags = 1;
            q = NULL; /* quoted-name form handled */
        } else if (q) { size_t n = (size_t)(q - arg); if (n > 63) n = 63; memcpy(name, arg, n); name[n] = 0;
            while (n && (name[n-1] == ',' || name[n-1] == ' ' || name[n-1] == '\t')) name[--n] = 0; }
        else { strncpy(name, arg, sizeof name - 1); char *end = strpbrk(name, ", \t"); if (end) *end = 0; }
        if (q) {
            char *fend = strchr(q + 1, '"');
            if (fend) for (char *p = q + 1; p < fend; p++) {
                if (*p == 'a') flags |= ASF_ALLOC;
                if (*p == 'w') flags |= ASF_WRITE;
                if (*p == 'x') flags |= ASF_EXEC;
            }
            if (strstr(arg, "@nobits")) nobits = 1;
            have_flags = 1;
        }
        if (!strncmp(name, ".bss", 4)) nobits = 1;
        int created; int idx = as_find_section(a, name, &created);
        AsSection *s = &a->secs[idx];
        if (created && !have_flags) { /* name-based defaults, as GNU as */
            if (!strcmp(name, ".text")) s->flags = ASF_ALLOC | ASF_EXEC;
            else if (!strcmp(name, ".data")) s->flags = ASF_ALLOC | ASF_WRITE;
            else if (!strcmp(name, ".bss")) s->flags = ASF_ALLOC | ASF_WRITE | ASF_NOBITS;
            else if (!strcmp(name, ".rodata")) s->flags = ASF_ALLOC;
        } else if (have_flags) s->flags = flags;
        if (nobits) s->flags |= ASF_NOBITS;
        if (have_flags) s->is_code = (flags & ASF_EXEC) != 0;
        if (created && !have_flags && (s->flags & ASF_EXEC)) s->is_code = 1;
        if (!strcmp(word, ".pushsection") && g_push_n < 64) {
            g_push_stack[g_push_n].seg = g_cur_sec;
            g_push_stack[g_push_n].prev_seg = g_prev_sec;
            g_push_n++;
        }
        switch_section(a, idx);
    } else if (!strcmp(word, ".popsection")) {
        if (g_push_n > 0) {
            g_push_n--;
            g_prev_sec = g_push_stack[g_push_n].prev_seg;
            g_cur_sec = g_push_stack[g_push_n].seg;
        }
    } else if (!strcmp(word, ".previous")) {
        if (g_prev_valid) { int t = g_cur_sec; g_cur_sec = g_prev_sec; g_prev_sec = t; }
    } else if (!strcmp(word, ".globl") || !strcmp(word, ".global")) {
        int si = as_lookup_sym(a, arg); if (si >= 0) a->syms[si].bind = 1;
    } else if (!strcmp(word, ".weak")) {
        int si = as_lookup_sym(a, arg); if (si >= 0) a->syms[si].bind = 2;
    } else if (!strcmp(word, ".type")) {
        char ops[2][160]; int n = split_ops(arg, ops, 2);
        if (n >= 2) { int si = as_lookup_sym(a, ops[0]); if (si >= 0) a->syms[si].type = type_code(ops[1]); }
    } else if (!strcmp(word, ".size") || !strcmp(word, ".set")) {
        /* deferred: resolved in the encode pass once labels have offsets */
        add_item(a, IT_DIRECTIVE, word, arg);
    } else if (!strcmp(word, ".ifnc")) {
        char ops[2][160]; int n = split_ops(arg, ops, 2);
        g_skip_ifnc = (n >= 2 && !strcmp(ops[0], ops[1]));
    } else if (!strcmp(word, ".endif")) {
        g_skip_ifnc = 0;
    }
    /* .align/.balign/.p2align/.byte/.word/.short/.long/.quad/.zero/.skip
     * become items (below, when arg present). Unknown directives: fail. */
    if (!strcmp(word, ".align") || !strcmp(word, ".balign") || !strcmp(word, ".p2align") ||
        !strcmp(word, ".byte") || !strcmp(word, ".word") || !strcmp(word, ".short") ||
        !strcmp(word, ".long") || !strcmp(word, ".quad") || !strcmp(word, ".zero") ||
        !strcmp(word, ".skip")) {
        a->secs[g_cur_sec].used = 1;
        /* pre-create symbols for operand identifiers, in source order
         * (matches GNU as: a data reference creates the symbol first) */
        if (!strcmp(word, ".byte") || !strcmp(word, ".word") || !strcmp(word, ".short") ||
            !strcmp(word, ".long") || !strcmp(word, ".quad")) {
            const char *p = arg;
            while (*p) {
                if ((*p == 'b' || *p == 'f') && p > arg && isdigit((unsigned char)p[-1])) { p++; continue; }
                if ((isalpha((unsigned char)*p) || *p == '_') && *p != '.' &&
                    (p[0] != '%' || p[1] != '%')) {
                    const char *st = p;
                    while (isalnum((unsigned char)*p) || *p == '_' || *p == '.') p++;
                    char nm[128]; size_t nn = (size_t)(p - st); if (nn > 127) nn = 127;
                    memcpy(nm, st, nn); nm[nn] = 0;
                    if (nm[0] != '.' && !isdigit((unsigned char)nm[0]) &&
                        as_reg_num(nm, NULL, NULL) < 0) as_lookup_sym(a, nm);
                } else p++;
            }
        }
        if ((!strcmp(word, ".byte") || !strcmp(word, ".word") || !strcmp(word, ".short") ||
             !strcmp(word, ".long") || !strcmp(word, ".quad")) && strlen(arg) > 1800) {
            /* chunk long data lines (AsItem.label cap): split on
             * top-level commas into <=1800-char items */
            const char *p = arg;
            while (*p) {
                const char *q = p; int depth = 0; size_t len = 0;
                while (*q && (len < 1800 || *q == ',')) {
                    if (*q == '(') depth++;
                    else if (*q == ')') depth--;
                    if (*q == ',' && depth == 0 && len >= 1500) break;
                    q++; len++;
                }
                char chunk[1801]; size_t cl = (size_t)(q - p); if (cl > 1800) cl = 1800;
                memcpy(chunk, p, cl); chunk[cl] = 0;
                add_item(a, IT_DIRECTIVE, word, chunk);
                while (*q == ' ' || *q == '\t') q++;
                if (*q == ',') q++;
                p = q;
            }
        } else
        add_item(a, IT_DIRECTIVE, word, arg);
    }
}

static void handle_statement(AsAsm *a, char *stmt) {
    while (*stmt == ' ' || *stmt == '\t') stmt++;
    if (!*stmt) return;
    if (g_skip_ifnc) {
        if (stmt[0] == '.' && !strncmp(stmt, ".endif", 6)) { g_skip_ifnc = 0; }
        return;
    }
    /* label prefixes */
    while (1) {
        char *c = stmt; while (*c && *c != ':' && *c != ' ' && *c != '\t') c++;
        if (*c != ':') break;
        if (c == stmt) break;
        char name[128]; size_t n = (size_t)(c - stmt);
        if (n >= sizeof name) n = sizeof name - 1;
        memcpy(name, stmt, n); name[n] = 0;
        int numeric = 1; for (size_t i = 0; i < n; i++) if (!isdigit((unsigned char)name[i])) numeric = 0;
        int li = add_label(a, name, numeric);
        if (li >= 0 && !numeric && name[0] != '.') {
            int si = as_lookup_sym(a, name);
            if (si >= 0) { a->labels[li].sym = si; }
        }
        a->secs[g_cur_sec].used = 1;
        int item_idx = add_item(a, IT_LABEL, "", name);
        if (li >= 0 && item_idx >= 0) a->labels[li].item_no = item_idx;
        stmt = c + 1; while (*stmt == ' ' || *stmt == '\t') stmt++;
        if (!*stmt) return;
    }
    if (stmt[0] == '.') { do_directive(a, stmt); return; }
    /* instruction: mnemonic + operand list */
    char *e = stmt; while (*e && *e != ' ' && *e != '\t') e++;
    char mnem[32]; size_t ml = (size_t)(e - stmt); if (ml > 31) ml = 31;
    memcpy(mnem, stmt, ml); mnem[ml] = 0;
    if (a->ninsns >= AS_MAX_ITEMS) { as_fail(a, "too many insns"); return; }
    AsInsn *in = &a->insns[a->ninsns];
    memset(in, 0, sizeof *in); strncpy(in->mnem, mnem, sizeof in->mnem - 1);
    char *rest = e; while (*rest == ' ' || *rest == '\t') rest++;
    /* same-line prefix: "rep stosb", "lock xaddl ..." */
    if (!strcmp(mnem, "rep") || !strcmp(mnem, "repe") || !strcmp(mnem, "repne") ||
        !strcmp(mnem, "lock")) {
        if (!*rest) { /* bare prefix statement: its own insn */
            in->prefix = !strcmp(mnem, "lock") ? 0xF0 : !strcmp(mnem, "repne") ? 0xF2 : 0xF3;
            goto prefix_done;
        }
        in->prefix = !strcmp(mnem, "lock") ? 0xF0 : !strcmp(mnem, "repne") ? 0xF2 : 0xF3;
        char *e2 = rest; while (*e2 && *e2 != ' ' && *e2 != '\t') e2++;
        size_t m2 = (size_t)(e2 - rest); if (m2 > 31) m2 = 31;
        memcpy(mnem, rest, m2); mnem[m2] = 0;
        strncpy(in->mnem, mnem, sizeof in->mnem - 1);
        rest = e2; while (*rest == ' ' || *rest == '\t') rest++;
    }
    if (*rest) in->nops = split_ops(rest, in->ops, 4);
prefix_done:;
    /* pre-create symbols for operand identifiers (creation order drives
     * the global symtab order, matching GNU as) */
    for (int oi = 0; oi < in->nops; oi++) {
        const char *p = in->ops[oi];
        while (*p) {
            /* skip numeric-label suffixes: digit followed by b/f */
            if ((*p == 'b' || *p == 'f') && p > in->ops[oi] && isdigit((unsigned char)p[-1])) { p++; continue; }
            if ((isalpha((unsigned char)*p) || *p == '_') && p[0] != '.' &&
                (p[0] != '%' || p[1] != '%')) {
                const char *st = p;
                while (isalnum((unsigned char)*p) || *p == '_' || *p == '.') p++;
                char nm[128]; size_t nn = (size_t)(p - st); if (nn > 127) nn = 127;
                memcpy(nm, st, nn); nm[nn] = 0;
                if (nm[0] != '.' && !isdigit((unsigned char)nm[0]) &&
                    as_reg_num(nm, NULL, NULL) < 0) as_lookup_sym(a, nm);
            } else p++;
        }
    }
    a->secs[g_cur_sec].used = 1;
    int ii = add_item(a, IT_INSN, mnem, NULL);
    if (ii >= 0) a->items[ii].insn_no = a->ninsns;
    a->ninsns++;
}

int as_parse(AsAsm *a, const char *text, size_t len) {
    /* pre-create .text/.data/.bss in fixed first order */
    int c; as_find_section(a, ".text", &c); as_find_section(a, ".data", &c);
    as_find_section(a, ".bss", &c);
    a->secs[0].flags = ASF_ALLOC | ASF_EXEC; a->secs[0].is_code = 1;
    a->secs[1].flags = ASF_ALLOC | ASF_WRITE;
    a->secs[2].flags = ASF_ALLOC | ASF_WRITE | ASF_NOBITS;
    g_cur_sec = 0; g_prev_sec = 0; g_prev_valid = 0; g_push_n = 0;
    char *buf = as_xrealloc(NULL, len + 2); memcpy(buf, text, len); buf[len] = 0;
    char *line = buf;
    while (line && *line) {
        char *nl = strchr(line, '\n'); if (nl) *nl = 0;
        strip_comments(line);
        /* split on ';' but keep .ifnc ... .endif groups intact */
        char *cur = line;
        while (*cur) {
            char *semi = strchr(cur, ';');
            if (semi) *semi = 0;
            handle_statement(a, cur);
            if (!semi) break;
            cur = semi + 1;
        }
        line = nl ? nl + 1 : NULL;
    }
    free(buf);
    return 0;
}
