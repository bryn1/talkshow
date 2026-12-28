#include <stdio.h>
#include "blcc/asm_int.h"
#include <ctype.h>

/* Expression evaluator: numbers (dec/hex/octal, char literals),
 * labels, `1b`/`1f` numeric labels, `.` (current location), and
 * `+`/`-` chains of those. Reloc semantics: a term naming an
 * undefined/global symbol is a reloc base; a local (.L / defined-in-
 * section) label resolves to its section offset. */

static int is_id0(int c) { return isalpha((unsigned char)c) || c == '_' || c == '.' || c == '$'; }
static int is_id1(int c) { return isalnum((unsigned char)c) || c == '_' || c == '.'; }

static long parse_num(const char **p) {
    const char *s = *p;
    if (s[0] == '\'') { *p = s + 3; return (unsigned char)s[1]; }
    char *end; long long v;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) v = (long)strtoull(s, &end, 16);
    else if (s[0] == '0' && s[1] != '\0') v = strtoll(s, &end, 8);
    else v = (long)strtoull(s, &end, 10);
    *p = end; return (long)v;
}

static int parse_term(AsAsm *a, const char **p, AsExpr *e) {
    const char *s = *p;
    while (*s == ' ' || *s == '\t') s++;
    if (isdigit((unsigned char)*s) && s[1] && (s[1] == 'b' || s[1] == 'f')) {
        /* numeric local label: find nearest definition in direction */
        int num = s[0] - '0'; char dir = s[1];
        const char *best = NULL; long best_off = 0; int found = 0;
        /* We need current position: caller encodes imm via as_eval with
         * context stored in e->imm? Use AsAsm global cursor below. */
        (void)best; (void)best_off; (void)found; (void)num; (void)dir;
        e->bad = 1; *p = s + 2; return 0; /* handled by caller path */
    }
    if (*s == '.' && !is_id1((unsigned char)s[1])) { e->imm += a->dot_off; e->bad = 0; *p = s + 1; return 1; }
    if (isdigit((unsigned char)*s) || *s == '\'') {
        e->imm += parse_num(&s); *p = s; return 1;
    }
    if (is_id0((unsigned char)*s)) {
        const char *st = s;
        while (is_id1((unsigned char)*s)) s++;
        char name[128]; size_t n = (size_t)(s - st);
        if (n >= sizeof name) n = sizeof name - 1;
        memcpy(name, st, n); name[n] = 0;
        /* numeric label definition form "1:" is never an operand term */
        *p = s;
        if (e->is_reloc) { e->bad = 1; return 0; }
        int li = -1;
        if (name[0] == '.') {
            /* .L labels are local and redefinable: nearest definition by item order */
            long bestd = -1;
            for (int i = 0; i < a->nlabels; i++) if (a->labels[i].numeric == 0 && !strcmp(a->labels[i].name, name)) {
                long d = labs((long)a->labels[i].item_no - (long)a->cur_item);

                if (bestd < 0 || d < bestd) { bestd = d; li = i; }
            }
        } else li = as_find_label(a, name, 0);
        if (li >= 0 && a->labels[li].sec_idx >= 0) {
            e->sec = a->labels[li].sec_idx;
            e->offset = a->labels[li].offset;
            e->stamp = a->labels[li].stamp;
            if (a->labels[li].sym >= 0) { e->label_sym = a->labels[li].sym; if (a->syms[a->labels[li].sym].bind > 0) e->global_sym = 1; }
            e->imm += 0;
        } else if (li >= 0 && name[0] == '.') {
            /* local label not yet processed this pass: assume current
             * section, pending offset (sizing forces short form) */
            e->sec = a->dot_sec; e->offset = 0; e->stamp = -1;
        } else {
            int si = as_lookup_sym(a, name); if (si >= 0 && a->syms[si].bind == 0) a->syms[si].bind = 1; /* undefined refs are GLOBAL (unless .weak) */
            if (si < 0) { e->bad = 1; return 0; }
            AsSym *sy = &a->syms[si];
            if (sy->defined && sy->ndx >= 0 && !sy->is_section) {
                /* defined global/local named label: absolute value when
                 * in same section handled by caller via sec; mark sec */
                e->sec = sy->ndx; e->offset = sy->value;
                e->label_sym = si; e->global_sym = sy->bind > 0;
            } else if (sy->defined && sy->ndx < 0) {
                e->is_reloc = 1; e->sym = si;
            } else {
                e->is_reloc = 1; e->sym = si;
            }
        }
        return 1;
    }
    e->bad = 1; return 0;
}

/* Recursive-descent evaluator with C-like precedence. AsExpr carries
 * either an absolute imm, a section+offset, or a reloc base. */
static void skip_ws(const char **p) { while (**p == ' ' || **p == '\t') (*p)++; }
static int match_op(const char **p, const char *op) {
    skip_ws(p);
    size_t n = strlen(op);
    if (!strncmp(*p, op, n)) { *p += n; return 1; }
    return 0;
}
static void expr_reset(AsExpr *e) { memset(e, 0, sizeof *e); e->sym = -1; e->sec = -1; e->label_sym = -1; e->global_sym = 0; }
static int expr_is_abs(const AsExpr *e) { return !e->is_reloc && e->sec < 0; }
static long expr_abs_val(const AsExpr *e) { return e->imm; }
static int expr_merge(AsExpr *dst, const AsExpr *src, int sign) {
    if (src->is_reloc) {
        if (dst->is_reloc) { dst->bad = 1; return -1; }
        dst->is_reloc = 1; dst->sym = src->sym; dst->imm += sign * src->imm;
    } else if (src->sec >= 0) {
        if (dst->sec >= 0 && dst->sec == src->sec) {
            /* same-section difference collapses to an absolute value */
            dst->imm += dst->offset + sign * src->offset;
            dst->sec = -1; dst->offset = 0;
        } else if (dst->sec < 0) {
            dst->sec = src->sec; dst->stamp = src->stamp; dst->global_sym = src->global_sym; dst->label_sym = src->label_sym;
            dst->offset += sign * src->offset;
        } else {
            dst->imm += sign * src->offset; /* different sections: keep base, add signed offset */
        }
    } else {
        dst->imm += sign * src->imm;
    }
    return 0;
}
static int parse_primary(AsAsm *a, const char **p, AsExpr *e);
static int parse_expr_rec(AsAsm *a, const char **p, AsExpr *e);
static int parse_primary(AsAsm *a, const char **p, AsExpr *e) {
    skip_ws(p);
    expr_reset(e);
    if (**p == '(') {
        (*p)++;
        if (parse_expr_rec(a, p, e) < 0) return -1;
        skip_ws(p);
        if (**p == ')') (*p)++;
        return 1;
    }
    if (isdigit((unsigned char)**p)) {
        const char *q = *p; long num = 0;
        while (isdigit((unsigned char)*q)) { num = num * 10 + (*q - '0'); q++; }
        if ((*q == 'b' || *q == 'f') && num >= 0 && num < 10000) {
            int li = as_find_numref(a, (int)num, *q, a->dot_off, a->dot_sec);
            if (li < 0) { e->bad = 1; return -1; }
            e->sec = a->labels[li].sec_idx; e->offset = a->labels[li].offset; e->stamp = a->labels[li].stamp;
            *p = q + 1; return 1;
        }
    }
    return parse_term(a, p, e);
}
static int parse_unary(AsAsm *a, const char **p, AsExpr *e) {
    skip_ws(p);
    if (match_op(p, "-")) { if (parse_unary(a, p, e) < 0) return -1; if (!expr_is_abs(e)) return -1; e->imm = -e->imm; return 0; }
    if (match_op(p, "+")) return parse_unary(a, p, e);
    if (match_op(p, "~")) { if (parse_unary(a, p, e) < 0 || !expr_is_abs(e)) return -1; e->imm = ~e->imm; return 0; }
    if (match_op(p, "!")) { if (parse_unary(a, p, e) < 0 || !expr_is_abs(e)) return -1; e->imm = !e->imm; return 0; }
    return parse_primary(a, p, e) ? 0 : -1;
}
static int parse_mul(AsAsm *a, const char **p, AsExpr *e) {
    if (parse_unary(a, p, e) < 0) return -1;
    while (1) {
        const char *save = *p;
        if (match_op(p, "*") || match_op(p, "/") || match_op(p, "%")) {
            char op = (*save == ' ' || *save == '\t') ? *save : 0;
            /* re-scan to find the operator char */
            const char *q = save; while (*q == ' ' || *q == '\t') q++; op = *q;
            AsExpr r; if (parse_unary(a, p, &r) < 0 || !expr_is_abs(e) || !expr_is_abs(&r)) return -1;
            if (op == '*') e->imm *= r.imm; else if (r.imm) { if (op == '/') e->imm /= r.imm; else e->imm %= r.imm; }
        } else break;
    }
    return 0;
}
static int parse_add(AsAsm *a, const char **p, AsExpr *e) {
    if (parse_mul(a, p, e) < 0) return -1;
    while (1) {
        if (match_op(p, "+")) { AsExpr r; if (parse_mul(a, p, &r) < 0 || expr_merge(e, &r, 1) < 0) return -1; }
        else if (match_op(p, "-")) { AsExpr r; if (parse_mul(a, p, &r) < 0 || expr_merge(e, &r, -1) < 0) return -1; }
        else break;
    }
    return 0;
}
static int parse_shift(AsAsm *a, const char **p, AsExpr *e) {
    if (parse_add(a, p, e) < 0) return -1;
    while (1) {
        if (match_op(p, "<<")) { AsExpr r; if (parse_add(a, p, &r) < 0 || !expr_is_abs(e) || !expr_is_abs(&r)) return -1; e->imm <<= r.imm; }
        else if (match_op(p, ">>")) { AsExpr r; if (parse_add(a, p, &r) < 0 || !expr_is_abs(e) || !expr_is_abs(&r)) return -1; e->imm >>= r.imm; }
        else break;
    }
    return 0;
}
static int parse_rel(AsAsm *a, const char **p, AsExpr *e) {
    if (parse_shift(a, p, e) < 0) return -1;
    while (1) {
        if (match_op(p, "<=")) { AsExpr r; if (parse_shift(a, p, &r) < 0 || !expr_is_abs(e) || !expr_is_abs(&r)) return -1; e->imm = (e->imm <= r.imm) ? -1 : 0; }
        else if (match_op(p, ">=")) { AsExpr r; if (parse_shift(a, p, &r) < 0 || !expr_is_abs(e) || !expr_is_abs(&r)) return -1; e->imm = (e->imm >= r.imm) ? -1 : 0; }
        else if (match_op(p, "<")) { AsExpr r; if (parse_shift(a, p, &r) < 0 || !expr_is_abs(e) || !expr_is_abs(&r)) return -1; e->imm = (e->imm < r.imm) ? -1 : 0; }
        else if (match_op(p, ">")) { AsExpr r; if (parse_shift(a, p, &r) < 0 || !expr_is_abs(e) || !expr_is_abs(&r)) return -1; e->imm = (e->imm > r.imm) ? -1 : 0; }
        else break;
    }
    return 0;
}
static int parse_eq(AsAsm *a, const char **p, AsExpr *e) {
    if (parse_rel(a, p, e) < 0) return -1;
    while (1) {
        if (match_op(p, "==")) { AsExpr r; if (parse_rel(a, p, &r) < 0 || !expr_is_abs(e) || !expr_is_abs(&r)) return -1; e->imm = (e->imm == r.imm) ? -1 : 0; }
        else if (match_op(p, "!=")) { AsExpr r; if (parse_rel(a, p, &r) < 0 || !expr_is_abs(e) || !expr_is_abs(&r)) return -1; e->imm = (e->imm != r.imm) ? -1 : 0; }
        else break;
    }
    return 0;
}
static int parse_band(AsAsm *a, const char **p, AsExpr *e) {
    if (parse_eq(a, p, e) < 0) return -1;
    while (1) { skip_ws(p); if (**p == '&' && (*p)[1] != '&') { (*p)++; AsExpr r; if (parse_eq(a, p, &r) < 0 || !expr_is_abs(e) || !expr_is_abs(&r)) return -1; e->imm &= r.imm; } else break; }
    return 0;
}
static int parse_xor(AsAsm *a, const char **p, AsExpr *e) {
    if (parse_band(a, p, e) < 0) return -1;
    while (match_op(p, "^")) { AsExpr r; if (parse_band(a, p, &r) < 0 || !expr_is_abs(e) || !expr_is_abs(&r)) return -1; e->imm ^= r.imm; }
    return 0;
}
static int parse_bor(AsAsm *a, const char **p, AsExpr *e) {
    if (parse_xor(a, p, e) < 0) return -1;
    while (1) { skip_ws(p); if (**p == '|' && (*p)[1] != '|') { (*p)++; AsExpr r; if (parse_xor(a, p, &r) < 0 || !expr_is_abs(e) || !expr_is_abs(&r)) return -1; e->imm |= r.imm; } else break; }
    return 0;
}
static int parse_and(AsAsm *a, const char **p, AsExpr *e) {
    if (parse_bor(a, p, e) < 0) return -1;
    while (match_op(p, "&&")) { AsExpr r; if (parse_bor(a, p, &r) < 0 || !expr_is_abs(e) || !expr_is_abs(&r)) return -1; e->imm = (e->imm && r.imm); }
    return 0;
}
static int parse_or(AsAsm *a, const char **p, AsExpr *e) {
    if (parse_and(a, p, e) < 0) return -1;
    while (match_op(p, "||")) { AsExpr r; if (parse_and(a, p, &r) < 0 || !expr_is_abs(e) || !expr_is_abs(&r)) return -1; e->imm = (e->imm || r.imm); }
    return 0;
}
static int parse_expr_rec(AsAsm *a, const char **p, AsExpr *e) {
    return parse_or(a, p, e);
}
int as_eval_expr_end(AsAsm *a, const char *s, AsExpr *e, const char **end) {
    const char *p = s;
    if (parse_expr_rec(a, &p, e) < 0) return -1;
    if (end) *end = p;
    return 0;
}

int as_eval_expr(AsAsm *a, const char *s, AsExpr *e) {
    return as_eval_expr_end(a, s, e, NULL);
}

long as_eval_num(AsAsm *a, const char *s) {
    AsExpr e; if (as_eval_expr(a, s, &e) || e.is_reloc || e.sec >= 0) return 0;
    return e.imm;
}

void *as_xrealloc(void *p, size_t n) {
    void *q = realloc(p, n); if (!q) exit(2); return q;
}
void as_fail(AsAsm *a, const char *msg) {
    snprintf(a->err, sizeof a->err, "asm: %s", msg);
}
