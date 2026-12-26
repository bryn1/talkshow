/*
 * c/src/pp_dump.c — the predefines DUMP face (blcc_pp_dump_defs:
 * hex one-for-one vs the era builtins(), the ppdefs differential byte
 * check; M8 T4, MC 13792; split byte-faithful from preprocessor.c by
 * the MC 13792 phase-2 hygiene sweep / card 13840, DESIGN-v2 §3).
 * Harness face, not a compiler stage: it renders the macro table the
 * predefines build (pp_predefines.c) and the readers (pp_define.c)
 * produced.
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"
extern long sh_write(long fd, const void *buf, long n);
extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);

/* ---- the ppdefs dump face (test (b): one-for-one vs builtins) ---- */

static const char *kind_face(int k)
{
	static const char *F[] = { "S", "L", "F", "B", "C", "T", "M",
		"A", "P" };
	return F[k];
}

static void put_hex(char *dst, const char *s, long *p)
{
	static const char *D = "0123456789abcdef";
	size_t i, l = strlen(s);
	for (i = 0; i < l; i++) {
		unsigned char b = (unsigned char)s[i];
		dst[*p] = D[b >> 4];
		dst[*p + 1] = D[b & 15];
		*p += 2;
	}
}

int blcc_pp_dump_defs(BlccCtx *c, const char *std)
{
	static BlccPpOpts o;
	Pp pp;
	PpMacro **arr;
	long count = 0, b, i, j;
	o.std = std;
	pp.c = c;
	pp.opts = &o;
	pp.out.v = 0;
	pp.out.n = 0;
	pp.out.cap = 0;
	pp.stack.v = 0;
	pp.stack.n = 0;
	pp.stack.cap = 0;
	pp.dep_keys.v = 0;
	pp.dep_keys.n = 0;
	pp.dep_keys.cap = 0;
	pp.deps.v = 0;
	pp.deps.n = 0;
	pp.deps.cap = 0;
	pp.counter = 0;
	pp.budget = 0;
	pp.main_file = "(pp)";
	pp.cur_file = "(pp)";
	pp.base_v = 0;
	pp.n_base = 0;
	pp.cap_base = 0;
	pp.cond_v = 0;
	pp.n_cond = 0;
	pp.cap_cond = 0;
	pp.co_v = 0;
	pp.n_co = 0;
	pp.cap_co = 0;
	pp.rc = 0;
	pp_defs_init(c, &pp.defs);
	pp_builtins(&pp, (std && *std) ? std : "gnu17");
	if (pp.rc)
		return 2;
	for (b = 0; b < pp.defs.nb; b++) {
		PpMacro *m = pp.defs.bucket[b];
		while (m != 0) {
			count++;
			m = m->next;
		}
	}
	arr = blcc_arena_alloc(&c->arena, (size_t)count * sizeof(PpMacro *));
	{
		long k = 0;
		for (b = 0; b < pp.defs.nb; b++) {
			PpMacro *m = pp.defs.bucket[b];
			while (m) {
				arr[k++] = m;
				m = m->next;
			}
		}
	}
	for (i = 1; i < count; i++) {       /* insertion sort by name */
		PpMacro *m = arr[i];
		j = i - 1;
		while (j >= 0 && strcmp(arr[j]->name, m->name) > 0) {
			arr[j + 1] = arr[j];
			j--;
		}
		arr[j + 1] = m;
	}
	for (i = 0; i < count; i++) {
		PpMacro *m = arr[i];
		size_t capl = 4;
		long p = 0;
		char *line;
		for (j = 0; j < m->n_params; j++)
			capl += strlen(m->params[j]) * 2;
		for (j = 0; j < m->n_body; j++)
			capl += strlen(m->body[j]) * 2;
		capl += strlen(m->name) * 2 + 64;
		line = blcc_arena_alloc(&c->arena, capl);
		put_hex(line, m->name, &p);
		line[p++] = ' ';
		{
			const char *kf = kind_face(m->kind);
			line[p++] = kf[0];
		}
		line[p++] = ' ';
		if (m->params == 0) {
			line[p++] = 'N';
		} else {
			long q;
			for (q = 0; q < m->n_params; q++) {
				if (q > 0) {
					line[p++] = '0';
					line[p++] = '1';
				}
				put_hex(line, m->params[q], &p);
			}
		}
		line[p++] = ' ';
		for (j = 0; j < m->n_body; j++) {
			if (j > 0) {
				line[p++] = '0';
				line[p++] = '1';
			}
			put_hex(line, m->body[j], &p);
		}
		line[p++] = '\n';
		line[p] = '\0';
		sh_write(1, line, p);
	}
	return 0;
}
