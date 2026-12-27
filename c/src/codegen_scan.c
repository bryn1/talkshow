/*
 * c/src/codegen_scan.c — the emitted-text scanners (T6a split, card
 * 13844): era _emitted_rbp_highwater (the frame highwater over emitted
 * bytes) + the fixpoint/drain word laws (word_in whole-word scan,
 * strip_quotes, weak_ref_in, join_lines). CENSUS: .tmp/T6a-evidence.md.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, size_t n);
extern size_t strlen(const char *s);
extern void sh_write(long fd, const void *buf, long n);
extern void sh_exit(long code);

/* ---- the emitted-text scanners (era _emitted_rbp_highwater + the
 * fixpoint/drain word laws) ------------------------------------------ */

static int is_wordc(char x)
{
	return (x >= 'a' && x <= 'z') || (x >= 'A' && x <= 'Z')
	    || (x >= '0' && x <= '9') || x == '_';
}

/* era: re.compile(r"\b" + re.escape(name) + r"\b") */
int word_in(const char *text, const char *name)
{
	size_t ln = strlen(name);
	const char *p = text;

	while (*p != '\0') {
		if (p[0] == name[0]) {
			size_t i = 0;

			while (i < ln && p[i] == name[i]) {
				i++;
			}
			if (i == ln) {
				char before = p > text ? p[-1] : ' ';
				char after = p[ln];

				if (!is_wordc(before) && !is_wordc(after)) {
					return 1;
				}
				p += ln;
				continue;
			}
		}
		p++;
	}
	return 0;
}

/* era _emitted_rbp_highwater over the FINAL emitted lines: the signed
 * `(-?\d+([+-]\d+)*)\(%rbp\)` displacement terms (the era regex also
 * admits 0x spellings; the emitters here only ever mint decimal, so
 * the decimal walk answers every reachable byte). */
long rbp_highwater(char **lines, int n)
{
	long high = 0;
	int li;

	for (li = 0; li < n; li++) {
		const char *line = lines[li];
		const char *p = line;

		while (*p != '\0') {
			if (p[0] == '(' && p[1] == '%' && p[2] == 'r'
			    && p[3] == 'b' && p[4] == 'p' && p[5] == ')') {
				/* walk the expression left over [0-9+-] */
				const char *e = p;
				long terms[8];
				int sgn[8];
				int nt = 0;
				int lead_neg = 0;
				const char *q;

				while (e > line && ((e[-1] >= '0' && e[-1] <= '9')
				        || e[-1] == '+' || e[-1] == '-')) {
					e--;
				}
				q = e;
				if (q < p && q[0] == '-') {
					lead_neg = 1;
					q++;
				}
				while (q < p && nt < 8) {
					long v = 0;
					int s = 1;

					if (*q == '+') {
						q++;
					} else if (*q == '-') {
						s = -1;
						q++;
					}
					while (q < p && *q >= '0' && *q <= '9') {
						v = v * 10 + (*q - '0');
						q++;
					}
					terms[nt] = v;
					sgn[nt] = s;
					nt++;
				}
				{
					long value = 0;
					int k;

					for (k = 0; k < nt; k++) {
						value += (long)sgn[k] * terms[k];
					}
					if (value < 0) {
						high = -value > high ? -value : high;
					}
					if (lead_neg || value < 0) {
						for (k = 0; k < nt; k++) {
							if (sgn[k] < 0
							    && terms[k] > high) {
								high = terms[k];
							}
						}
					}
				}
				p += 6;
				continue;
			}
			p++;
		}
	}
	return high;
}

/* era weak drain: re.sub(r'"[^"]*"', '""', text) then the bind-word
 * law (?<![\w.$])name(?![\w$]). */
char *strip_quotes(BlccCodegen *g, char **lines, int n)
{
	long total = 1;
	char *out, *q;
	int i;

	for (i = 0; i < n; i++) {
		total += (long)strlen(lines[i]) + 1;
	}
	out = blcc_arena_alloc(&g->c->arena, (size_t)total);
	if (out == 0) {
		return 0;
	}
	q = out;
	for (i = 0; i < n; i++) {
		const char *p = lines[i];

		while (*p != '\0') {
			if (*p == '"') {
				*q++ = '"';
				*q++ = '"';
				p++;
				while (*p != '\0' && *p != '"') {
					p++;
				}
				if (*p == '"') {
					p++;
				}
				continue;
			}
			*q++ = *p;
			p++;
		}
		*q++ = '\n';
	}
	*q = '\0';
	return out;
}

int weak_ref_in(const char *text, const char *name)
{
	size_t ln = strlen(name);
	const char *p = text;

	while (*p != '\0') {
		if (p[0] == name[0]) {
			size_t i = 0;

			while (i < ln && p[i] == name[i]) {
				i++;
			}
			if (i == ln) {
				char before = p > text ? p[-1] : ' ';
				char after = p[ln];
				int bbad = is_wordc(before) || before == '.'
				    || before == '$';
				int abad = is_wordc(after) || after == '$';

				if (!bbad && !abad) {
					return 1;
				}
				p += ln;
				continue;
			}
		}
		p++;
	}
	return 0;
}

/* join a line vector with '\n' (era "\n".join) */
char *join_lines(BlccCodegen *g, char **lines, int n, int trail)
{
	long w = trail ? 1 : 0;
	char *out, *q;
	int i;

	for (i = 0; i < n; i++) {
		w += (long)strlen(lines[i]) + 1;
	}
	out = blcc_arena_alloc(&g->c->arena, (size_t)w + 1);
	if (out == 0) {
		return 0;
	}
	q = out;
	for (i = 0; i < n; i++) {
		const char *p = lines[i];

		if (i != 0) {
			*q++ = '\n';
		}
		while (*p != '\0') {
			*q++ = *p;
			p++;
		}
	}
	if (trail && n != 0) {
		*q++ = '\n';
	}
	*q = '\0';
	return out;
}

/* Assembly-time flag upgrade (era io_delay law): a survivor's bare
 * `.section X` gains the flags iff X was never FLAGGED by an emitted
 * block before it (moved out of the TU face for the size law). */
void cg_flag_upgrade(BlccCodegen *g, char ***pdone, int *pnd, int *pdc)
{
	BlccCtx *c = g->c;
	int i;

	/* assembly-time flag upgrade (era io_delay law): a survivor's
	 * bare `.section X` gains the flags iff X was never FLAGGED by
	 * an emitted block before it. The FLAGGED-name set is handed to
	 * the caller (T6c: the custom-section DATA blocks consult the
	 * SAME set — one _asm_done mechanism, both kinds). */
	{
		char **done = pdone != 0 ? *pdone : 0;
		int nd = pnd != 0 ? *pnd : 0;
		int dc = pdc != 0 ? *pdc : 0;

		for (i = 0; i < g->n_blk; i++) {
			char *l0;
			const char *d;
			int comma = 0, k, seen = 0;

			if (!g->blk[i].keep || g->blk[i].n == 0) {
				continue;
			}
			l0 = g->blk[i].lines[0];
			if (l0 == 0 || l0[0] != ' ' || l0[1] != ' '
			    || l0[2] != ' ' || l0[3] != ' '
			    || strncmp(l0 + 4, ".section ", 9) != 0) {
				continue;
			}
			d = l0 + 4 + 9;
			for (k = 0; d[k] != '\0'; k++) {
				if (d[k] == ',') {
					comma = 1;
				}
			}
			if (comma) {
				char nm[128];
				int m = 0;

				while (d[m] != ',' && d[m] != '\0' && m < 127) {
					nm[m] = d[m];
					m++;
				}
				nm[m] = '\0';
				for (k = 0; k < nd; k++) {
					if (strcmp(done[k], nm) == 0) {
						seen = 1;
					}
				}
				if (!seen) {
					cg_vec_add(c, &done, &nd, &dc,
					    blcc_arena_strdup(&c->arena,
					        nm, (size_t)m));
				}
				continue;
			}
			for (k = 0; k < nd; k++) {
				if (strcmp(done[k], d) == 0) {
					seen = 1;
				}
			}
			if (seen) {
				continue;
			}
			g->blk[i].lines[0] = cg_fmt(c,
			    "    .section %s,\"ax\",@progbits", d);
			cg_vec_add(c, &done, &nd, &dc, d);
		}
		if (pdone != 0) {
			*pdone = done;
			*pnd = nd;
			*pdc = dc;
		}
	}
}

/* The era weak-decl drain (W-LINK-1 reference side): an extern weak
 * declaration earns its `.weak name` emission only when no definition
 * exists for it and the LIVE text (quote regions stripped) names it. */
void cg_weak_drain(BlccCodegen *g, char **defname, int n_def)
{
	BlccCtx *c = g->c;
	int i;

	/* era weak-decl drain (W-LINK-1 reference side) */
	for (i = 0; i < g->n_wk; i++) {
		int k, dup = 0, defined = 0;
		char *txt;

		for (k = 0; k < i; k++) {
			if (strcmp(g->wk_decl[k], g->wk_decl[i]) == 0) {
				dup = 1;
			}
		}
		for (k = 0; k < n_def; k++) {
			if (strcmp(defname[k], g->wk_decl[i]) == 0) {
				defined = 1;
			}
		}
		if (dup || defined) {
			continue;
		}
		txt = strip_quotes(g, g->out, g->n_out);
		if (weak_ref_in(txt, g->wk_decl[i])) {
			cg_vec_add(c, &g->out, &g->n_out, &g->cap_out,
			    cg_fmt(c, "    .weak %s", g->wk_decl[i]));
		}
	}
}
