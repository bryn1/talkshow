/*
 * c/src/pp_include.c — THE include-search law (blcc/pp_include.py;
 * M8 T4, MC 13792). C11 6.10.2 + gcc 11.4 measured: the operand is
 * macro-EXPANDED before the filename is parsed; <...> rides the
 * -I/-isystem chain, "..." prepends the INCLUDER DIR; an absolute
 * operand searches NO chain (libcpp no_search_path); the join is
 * dir+'/' only when the dir lacks a trailing separator, NEVER
 * normalized (W4-fix: ../, // and mid-path ./ ride RAW); the .d emits
 * file->path EXACTLY ONCE per object at its FIRST OPEN with cache
 * sharing at the ("C") chain head; a file already on the ACTIVE stack
 * re-opens (the include guard is the termination law) and only a
 * SECOND live entry — a true cycle — is loud (R20), as is depth 200.
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"

#define PP_O_RDONLY 0
#define PP_O_DIRECTORY 0x10000          /* x86-64 Linux */
#define PP_SEEK_END 2
#define PP_MAX_INCLUDE_DEPTH 200

extern long sh_open(const char *path, long flags, long mode);
extern long sh_read(long fd, void *buf, long n);
extern long sh_lseek(long fd, long off, long whence);
extern long sh_close(long fd);
extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);

/* ---- io (the §4.1 syscall ABI; era _read decodes utf-8/latin-1 —
 * the C engine carries BYTES, the same face for the corpus, test
 * docstring byte-model law) ---- */

const char *pp_read_file(BlccCtx *c, const char *path, long *len_out,
                         int *found)
{
	long fd, len, rd;
	char *buf;
	*found = 0;
	*len_out = 0;
	fd = sh_open(path, PP_O_RDONLY, 0x1A4);      /* 0444 */
	if (fd < 0)
		return 0;
	len = sh_lseek(fd, 0, PP_SEEK_END);
	if (len < 0) {
		sh_close(fd);
		return 0;
	}
	buf = blcc_arena_alloc(&c->arena, (size_t)len + 1);
	sh_lseek(fd, 0, 0);                  /* SEEK_SET: the END probe
	                                      * left the cursor at EOF */
	rd = sh_read(fd, buf, len);
	sh_close(fd);
	if (rd < 0)                        /* EISDIR etc: NOT a file */
		return 0;
	buf[rd] = '\0';
	*len_out = rd;
	*found = 1;
	return (const char *)buf;
}

/* the era isfile gate: a DIRECTORY must never answer — the
 * O_DIRECTORY probe separates dir from file (a device answers as a
 * file; the disclosed non-port, no corpus input includes one). */
static int is_file(const char *path)
{
	long fd = sh_open(path, PP_O_RDONLY | PP_O_DIRECTORY, 0x1A4);
	if (fd >= 0) {
		sh_close(fd);
		return 0;                    /* opened WITH O_DIRECTORY */
	}
	fd = sh_open(path, PP_O_RDONLY, 0x1A4);
	if (fd < 0)
		return 0;
	sh_close(fd);
	return 1;
}

/* era str.strip() whitespace set (the extra-tokens + operand law). */
static const char *lstrip(const char *s)
{
	char cs[2];
	cs[1] = '\0';
	for (; *s; s++) {
		cs[0] = *s;
		if (!pp_is_ws(cs))
			break;
	}
	return s;
}

static char *stripdup(BlccCtx *c, const char *s)
{
	size_t l;
	const char *a = lstrip(s);
	char *r;
	l = strlen(a);
	while (l > 0) {
		char cs[2];
		cs[0] = a[l - 1];
		cs[1] = '\0';
		if (!pp_is_ws(cs))
			break;
		l--;
	}
	r = blcc_arena_alloc(&c->arena, l + 1);
	{
		size_t i;
		for (i = 0; i < l; i++)
			r[i] = a[i];
		r[l] = '\0';
	}
	return r;
}

/* ---- the object-key law: ("A"|t) ("P"|t) ("C"|t) ("D"|dir|t),
 * tag-prefixed, \x01-joined (never a path separator: raw parts kept) ---- */

static const char *dep_key(Pp *pp, char tag, const char *a,
                           const char *b)
{
	BlccCtx *c = pp->c;
	char head[2];
	const char *t;
	head[0] = tag;
	head[1] = '\0';
	t = pp_scat(c, (const char *)head, "\x01");
	t = pp_scat(c, t, a);
	if (b != 0) {
		t = pp_scat(c, t, "\x01");
		t = pp_scat(c, t, b);
	}
	return t;
}

static int dep_key_has(Pp *pp, const char *key)
{
	long i;
	for (i = 0; i < pp->dep_keys.n; i++)
		if (strcmp(pp->dep_keys.v[i], key) == 0)
			return 1;
	return 0;
}

/* join (libcpp append_file_to_dir). */
static const char *join_dir(BlccCtx *c, const char *dirp,
                            const char *target)
{
	size_t l = strlen(dirp);
	if (l == 0 || dirp[l - 1] == '/')
		return pp_scat(c, dirp, target);
	return pp_scat(c, pp_scat(c, dirp, "/"), target);
}

/* ---- #include: the parse, the search, the object law ---- */

int pp_include(Pp *pp, const char *label, long ln, const char *operand,
               const char *base_dir, int preinclude)
{
	BlccCtx *c = pp->c;
	const char *target;
	const char *shown;
	char angle = 0;
	long i, l = (long)strlen(operand);
	const char **cand;
	char *cand_sys;
	long ncand = 0, cap;
	long hit_at = -1;
	const char *full;
	const char *key_start = 0, *key_chain = 0;
	int emit;

	if (l == 0) {
		pp_err(pp, label, ln, "#include",
		    "#include expects \"FILENAME\" or <FILENAME>");
		return 2;
	}
	shown = pp_scat(c, "#include ", operand);
	if (operand[0] == '<') {
		long gt = -1;
		for (i = 0; i < l; i++)
			if (operand[i] == '>') {
				gt = i;
				break;
			}
		if (gt < 0) {
			pp_err(pp, label, ln, shown, "malformed #include");
			return 2;
		}
		target = blcc_arena_strdup(&c->arena, operand + 1,
		    (size_t)(gt - 1));
		angle = 1;
		if (*stripdup(c, operand + gt + 1) != '\0')
			pp_warn(pp, label, ln,
			    "extra tokens at end of #include directive");
	} else if (operand[0] == '"') {
		long q2 = -1;
		for (i = 1; i < l; i++)
			if (operand[i] == '"') {
				q2 = i;
				break;
			}
		if (q2 < 0) {
			pp_err(pp, label, ln, shown,
			    "malformed #include: expected \"quoted.h\"");
			return 2;
		}
		target = blcc_arena_strdup(&c->arena, operand + 1,
		    (size_t)(q2 - 1));
		if (*stripdup(c, operand + q2 + 1) != '\0')
			pp_warn(pp, label, ln,
			    "extra tokens at end of #include directive");
	} else {
		pp_err(pp, label, ln, shown,
		    "#include expects \"FILENAME\" or <FILENAME>");
		return 2;
	}
	if (target[0] == '\0') {
		pp_err(pp, label, ln, shown, "empty #include path");
		return 2;
	}
	cap = 1 + pp->opts->n_inc + pp->opts->n_isystem;
	cand = blcc_arena_alloc(&c->arena,
	    (size_t)cap * sizeof(const char *));
	cand_sys = blcc_arena_alloc(&c->arena, (size_t)cap);
	if (target[0] == '/') {
		/* absolute: NO chain, key ("A", target) (libcpp
		 * no_search_path) */
		cand[ncand] = target;
		cand_sys[ncand] = 0;
		ncand++;
		key_chain = dep_key(pp, 'A', target, 0);
	} else {
		long k;
		if (preinclude) {
			cand[ncand] = target;
			cand_sys[ncand] = 0;
			ncand++;
			key_start = dep_key(pp, 'P', target, 0);
		} else if (angle) {
			key_start = dep_key(pp, 'C', target, 0);
		} else {
			cand[ncand] = join_dir(c, base_dir, target);
			cand_sys[ncand] = 0;
			ncand++;
			key_start = dep_key(pp, 'D', base_dir, target);
		}
		for (k = 0; k < pp->opts->n_inc; k++) {
			cand[ncand] = join_dir(c, pp->opts->inc[k],
			    target);
			cand_sys[ncand] = 0;
			ncand++;
		}
		for (k = 0; k < pp->opts->n_isystem; k++) {
			cand[ncand] = join_dir(c, pp->opts->isystem[k],
			    target);
			cand_sys[ncand] = 1;
			ncand++;
		}
		if (!(angle || preinclude))
			key_chain = dep_key(pp, 'C', target, 0);
		else if (preinclude)
			key_chain = dep_key(pp, 'C', target, 0);
	}
	for (i = 0; i < ncand; i++)
		if (is_file(cand[i])) {
			hit_at = i;
			break;
		}
	if (hit_at < 0) {
		pp_err(pp, label, ln, shown, "no such file or directory");
		return 2;
	}
	full = cand[hit_at];
	{ /* the cycle + depth law over the ACTIVE stack (era counts the
	   * abspath; corpus paths are absolute — raw-path identity is
	   * the disclosed reading, test docstring) */
		long cnt = 0;
		for (i = 0; i < pp->stack.n; i++)
			if (strcmp(pp->stack.v[i], full) == 0)
				cnt++;
		if (cnt >= 2) {
			const char *m = pp_scat(c,
			    "include cycle detected for '",
			    pp_scat(c, full, "'"));
			pp_err(pp, label, ln, shown, m);
			return 2;
		}
		if (pp->stack.n >= PP_MAX_INCLUDE_DEPTH) {
			const char *d = pp_ltoa(c, PP_MAX_INCLUDE_DEPTH);
			const char *m = pp_scat(c,
			    "#include nested depth ", d);
			m = pp_scat(c, m,
			    " exceeds maximum of ");
			m = pp_scat(c, m, d);
			m = pp_scat(c, m, " (use -fmax-include-depth="
			    "DEPTH to increase the maximum)");
			pp_err(pp, label, ln, shown, m);
			return 2;
		}
	}
	/* THE depfile object law (gcc-11 libcpp files.c, measured): one
	 * object per (fname, start_dir), sharing at the chain head,
	 * emitted ONCE at the first open. */
	if (key_start == 0 || key_chain == 0) {
		const char *obj = key_start != 0 ? key_start : key_chain;
		int has = dep_key_has(pp, obj);
		emit = !has;
		if (!has)
			pp_tv_push(c, &pp->dep_keys, obj);
	} else if (dep_key_has(pp, key_start)) {
		emit = 0;                      /* cache hit at start dir */
	} else if (hit_at == 0) {
		emit = 1;                      /* fresh AT the start: own-
		                  * dir hits never share the chain (I1) */
		pp_tv_push(c, &pp->dep_keys, key_start);
	} else if (dep_key_has(pp, key_chain)) {
		emit = 0;                      /* shared via chain head */
		pp_tv_push(c, &pp->dep_keys, key_start); /* gcc caches */
	} else {
		emit = 1;                      /* fresh via the chain */
		pp_tv_push(c, &pp->dep_keys, key_start);
		pp_tv_push(c, &pp->dep_keys, key_chain);
	}
	if (emit) {
		long ncap = pp->deps.cap ? pp->deps.cap * 2 : 8;
		BlccPpDep *d = blcc_arena_alloc(&c->arena,
		    (size_t)ncap * sizeof(BlccPpDep));
		long k;
		for (k = 0; k < pp->deps.n; k++) {
			d[k].path = pp->deps.v[k].path;
			d[k].is_system = pp->deps.v[k].is_system;
		}
		d[pp->deps.n].path = pp_spell(c, full);
		d[pp->deps.n].is_system = cand_sys[hit_at];
		pp->deps.v = d;
		pp->deps.n++;
		pp->deps.cap = ncap;
	}
	{
		long len;
		int found;
		const char *content = pp_read_file(c, full, &len, &found);
		const char *dir;
		long fl = (long)strlen(full), j;
		if (!found) {                /* raced away: LOUD like a
		                  * search miss, never silent */
			pp_err(pp, label, ln, shown,
			    "no such file or directory");
			return 2;
		}
		dir = "";
		for (j = fl; j > 0; j--)
			if (full[j - 1] == '/') {
				dir = blcc_arena_strdup(&c->arena, full,
				    (size_t)j);
				break;
			}
		return pp_process_file(pp, full, content, dir);
	}
}

int pp_include_line(Pp *pp, const char *label, long ln, PpTokVec *toks,
                    long i0, const char *base_dir)
{
	char *raw = pp_text_of(pp->c, toks->v, i0, toks->n);
	const char *operand = stripdup(pp->c, raw);
	if (operand[0] != '"' && operand[0] != '<') {
		/* the operand is macro-EXPANDED before the filename is
		 * parsed (MC 12438: define_trace.h's TRACE_INCLUDE);
		 * garbage after expansion stays LOUD below */
		PpTokVec exp;
		exp.v = 0;
		exp.n = 0;
		exp.cap = 0;
		if (pp_expand(pp, toks, i0, label, ln, 0, 0, 0, 0, 0,
		    &exp))
			return 2;
		raw = pp_text_of(pp->c, exp.v, 0, exp.n);
		operand = stripdup(pp->c, raw);
	}
	return pp_include(pp, label, ln, operand, base_dir, 0);
}
