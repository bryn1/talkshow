/*
 * reason: ONE TU driver + prologue + bind-registry seam (era
 * compile()/_emit_func head) — the §3.10 bind helpers ride beside
 * cg_loc_bind, the one bind home; not a second codegen face.
 * c/src/codegen.c — the CODEGEN-TEXT TU driver + function PROLOGUE
 * emitter (DESIGN-v2 §3 CODEGEN-TEXT row, §4.4 blcc_compile_tu;
 * MC 13792 phase 2 / card 13844, T6a). Ports era codegen_core.py
 * compile() (the function-block loop, section placement, the
 * DEAD-STATIC-FUNCTION fixpoint, the weak-decl drain) and _emit_func
 * (prologue/epilogue, the ONE GP ladder with the W-L stack read-back,
 * the §2.7 variadic save area, the W-M hidden pointer, the §4.9 T3g
 * i128 slot bump, the W20d symtype law). Statements ride
 * c/src/codegen_stmt.c; every era line range (ported AND deferred) is
 * censused in .tmp/T6a-evidence.md.
 * §4.9: NO libc includes — the extern-decl idiom as elsewhere; arena
 * grow-copy text vectors; the arena printf rides the M2 stdarg
 * builtins (%s/%ld only — the §4.9(a) ACCEPT-but-AVOID contract face).
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/asm_int.h"
extern int strcmp(const char *a, const char *b);

extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, size_t n);
extern int memcmp(const void *a, const void *b, size_t n);
extern size_t strlen(const char *s);
extern void sh_write(long fd, const void *buf, long n);
extern void sh_exit(long code);

void cg_panic(const char *what)
{
	static const char pre[] = "ICE: codegen T6a: shape not ported: ";

	sh_write(2, pre, (long)(sizeof(pre) - 1));
	sh_write(2, what, (long)strlen(what));
	sh_write(2, "\n", 1);
	sh_exit(2); /* §4.1 halt contract: the ICE tier; never returns */
}

/* T11-pre37: name->table-entry memo (direct-mapped, gen-gated).
 * The gl/sig/static finders scan TU-wide tables per IDENT; the
 * 704 KB-line expressions repeat the same few names, so a
 * 512-slot direct map turns those scans into O(1) hits. */
static unsigned long nc_hash(const char *s)
{
	unsigned long h = 1469598103934665603UL;

	while (*s != 0) {
		h ^= (unsigned char)*s++;
		h *= 1099511628211UL;
	}
	return h;
}

int cg_nc_get(BlccCodegen *g, const char *name, int kind, long *out)
{
	struct BlccNameCache *e;

	if (name == 0)
		return 0;
	e = &g->nc[nc_hash(name) & 511UL];
	if (e->gen == g->nc_gen && e->kind == kind && e->name != 0
	    && strcmp(e->name, name) == 0) {
		*out = e->val;
		return 1;
	}
	return 0;
}

void cg_nc_put(BlccCodegen *g, const char *name, int kind, long val)
{
	struct BlccNameCache *e;

	if (name == 0)
		return;
	e = &g->nc[nc_hash(name) & 511UL];
	e->name = name;
	e->kind = kind;
	e->val = val;
	e->gen = g->nc_gen;
}

/* ---- arena vectors of arena strings (era out / fn.lines lists) ----- */

void cg_vec_add(BlccCtx *c, char ***vec, int *n, int *cap, const char *s)
{
	if (*n == *cap) {
		int nc = *cap ? *cap * 2 : 16;
		char **nv = blcc_arena_alloc(&c->arena,
		    sizeof(char *) * (size_t)nc);
		int i;

		if (nv == 0) {
			return;
		}
		for (i = 0; i < *n; i++) {
			nv[i] = (*vec)[i];
		}
		*vec = nv;
		*cap = nc;
	}
	(*vec)[(*n)++] = (char *)s;
}

/* decimal -> tmp (sign + digits, reversed); returns length.
 * The %d/%ld/%lld trio are one law: decimal of the promoted value
 * (era oracle .format(..., int) — no width/hex forms ride cg_fmt). */
static int cg_dec(char *tmp, long long v)
{
	int len = 0, l, r2;

	if (v < 0) {
		tmp[len++] = '-';
		v = -v;
	}
	l = len;
	do {
		tmp[len++] = (char)('0' + (int)(v % 10));
		v /= 10;
	} while (v != 0);
	r2 = len - 1;
	while (l < r2) {
		char x = tmp[l];

		tmp[l] = tmp[r2];
		tmp[r2] = x;
		l++;
		r2--;
	}
	tmp[len] = '\0';
	return len;
}

/* the arena printf: %s, %d, %ld, %lld and %% only; a stray spec
 * HALTS LOUD (refuse-don't-guess). Arguments are collected once into
 * a slot table (the M2 builtins consume the va-list in one pass). */
#define CG_FMT_SLOTS 12

char *cg_fmt(BlccCtx *c, const char *fmt, ...)
{
	__builtin_va_list ap;
	const char *p;
	char *out, *q;
	long w = 0;
	int ns = 0;
	char *sp[CG_FMT_SLOTS];
	int sl[CG_FMT_SLOTS];
	char num[CG_FMT_SLOTS][24];

	__builtin_va_start(ap, fmt);
	for (p = fmt; *p != '\0'; p++) {
		if (*p != '%') {
			w++;
			continue;
		}
		if (p[1] == '%') {
			w++; /* %%: one literal percent byte */
			p++;
			continue;
		}
		if (p[1] == 's') {
			const char *s = __builtin_va_arg(ap, const char *);

			sp[ns] = (char *)s;
			sl[ns] = (int)strlen(s);
			w += sl[ns];
			ns++;
			p++;
			continue;
		}
		if (p[1] == 'd' || (p[1] == 'l' && (p[2] == 'd'
		    || (p[2] == 'l' && p[3] == 'd')))) {
			long long v;
			int len, adv;

			if (p[1] == 'd') {
				v = __builtin_va_arg(ap, int);
				adv = 1;
			} else if (p[2] == 'd') {
				v = __builtin_va_arg(ap, long);
				adv = 2;
			} else {
				v = __builtin_va_arg(ap, long long);
				adv = 3;
			}
			len = cg_dec(num[ns], v);
			sp[ns] = num[ns];
			sl[ns] = len;
			w += len;
			ns++;
			p += adv;
			continue;
		}
		cg_panic("cg_fmt spec");
	}
	__builtin_va_end(ap);
	out = blcc_arena_alloc(&c->arena, (size_t)w + 1);
	if (out == 0) {
		return 0;
	}
	q = out;
	{
		int i;

		for (p = fmt, i = 0; *p != '\0'; p++) {
			if (*p != '%') {
				*q++ = *p;
				continue;
			}
			if (p[1] == '%') {
				*q++ = '%';
				p++;
				continue;
			}
			{
				const char *r = sp[i];
				int L = sl[i];

				while (L > 0) {
					*q++ = *r;
					r++;
					L--;
				}
			}
			i++;
			p += (p[1] == 's') ? 1 : (p[1] == 'l' && p[2] == 'l')
			    ? 3 : (p[1] == 'd') ? 1 : 2;
			continue;
		}
	}
	*q = '\0';
	return out;
}

/* ---- shared primitives (declared in codegen.h) ---------------------- */

void cg_err(BlccCodegen *g, BlccNode *at, const char *phase,
            const char *found, const char *msg)
{
	if (at == 0) {
		at = g->fd != 0 ? g->fd->kids[0] : 0;
	}
	if (msg == 0) {
		msg = "(no message)";
	}
	blcc_diag(g->c, phase, g->path, at != 0 ? at->line : 0,
	    at != 0 ? at->col : 0, found, "%s", msg);
	g->fail = 1;
}

void cg_ice(BlccCodegen *g, const char *what)
{
	(void)g;
	cg_panic(what);
}

const char *cg_label(BlccCodegen *g, const char *what)
{
	g->label_n++;
	return cg_fmt(g->c, ".L%s_%ld", what, (long)g->label_n);
}

void cg_e(BlccCodegen *g, const char *s)
{
	cg_vec_add(g->c, &g->body, &g->n_body, &g->cap_body,
	    cg_fmt(g->c, "    %s", s));
}

void cg_line(BlccCodegen *g, const char *s)
{
	cg_vec_add(g->c, &g->body, &g->n_body, &g->cap_body, s);
}

const BlccTy *cg_decay(BlccCodegen *g, const BlccTy *ty)
{
	return ty == 0 ? 0 : blcc_ty_decay(g->c, ty);
}

/* T11-pre: expression string literals (era _str_label): dedup by
 * bytes, .LC<n> labels in first-mention order. */
const char *cg_str_label(BlccCodegen *g, const char *val, long len)
{
	int i;

	for (i = 0; i < g->n_str; i++) {
		if (g->str_len[i] == len
		    && memcmp(g->str_val[i], val, (size_t)len) == 0) {
			return g->str_lab[i];
		}
	}
	if (g->n_str == g->cap_str) {
		int nc = g->cap_str ? g->cap_str * 2 : 16;
		const char **nl = blcc_arena_alloc(&g->c->arena,
		    sizeof(char *) * (size_t)nc);
		const char **nv = blcc_arena_alloc(&g->c->arena,
		    sizeof(char *) * (size_t)nc);
		long *nn = blcc_arena_alloc(&g->c->arena,
		    sizeof(long) * (size_t)nc);
		int k;

		if (nl == 0 || nv == 0 || nn == 0) {
			return 0;
		}
		for (k = 0; k < g->n_str; k++) {
			nl[k] = g->str_lab[k];
			nv[k] = g->str_val[k];
			nn[k] = g->str_len[k];
		}
		g->str_lab = nl;
		g->str_val = nv;
		g->str_len = nn;
		g->cap_str = nc;
	}
	g->str_lab[g->n_str] = cg_fmt(g->c, ".LC%ld", (long)g->n_str);
	g->str_val[g->n_str] = val;
	g->str_len[g->n_str] = len;
	g->n_str++;
	return g->str_lab[g->n_str - 1];
}

int cg_ty_is_fp(const BlccTy *ty)
{
	return ty->kind == BLCC_TY_BUILTIN
	    && (ty->bid == BLCC_B_FLOAT || ty->bid == BLCC_B_DOUBLE);
}

long cg_size(BlccCodegen *g, const BlccTy *ty, BlccNode *at)
{
	if (ty == 0) {
		return -1;
	}
	long sz = blcc_ty_size(&g->tm, ty, ty);

	(void)at;
	if (sz < 0) {
		g->fail = 1; /* the §2.13 guard already emitted its line */
	}
	return sz;
}

long cg_slot(BlccCodegen *g, const BlccTy *ty, BlccNode *at)
{
	long sz = cg_size(g, ty, at);
	long sz8;

	if (sz < 0) {
		return -8; /* fail latched; the offset is never emitted */
	}
	sz8 = sz > 8 ? (sz + 7) & ~7L : 8;
	if (blcc_ty_is_i128(blcc_ty_decay(g->c, ty)) && g->frame % 16) {
		/* era _slot W-B (al.c measured): a 16-byte object's frame
		 * slot is 16-byte ALIGNED — bump to a 16 boundary first. */
		g->frame += 8;
	}
	g->frame += sz8;
	return -g->frame;
}


void cg_loc_bind(BlccCodegen *g, const char *name, long off,
                 const BlccTy *ty, const BlccNode *aty)
{
	if (name == 0) {
		return;
	}
	if (g->n_loc == g->cap_loc) {
		int nc = g->cap_loc ? g->cap_loc * 2 : 16;
		BlccLoc *nv = blcc_arena_alloc(&g->c->arena,
		    sizeof(BlccLoc) * (size_t)nc);
		int i;

		if (nv == 0) {
			return;
		}
		for (i = 0; i < g->n_loc; i++) {
			nv[i] = g->loc[i];
		}
		g->loc = nv;
		g->cap_loc = nc;
	}
	g->loc[g->n_loc].name = name;
	g->loc[g->n_loc].off = off;
	g->loc[g->n_loc].ty = ty;
	g->loc[g->n_loc].aty = aty;
	g->loc[g->n_loc].reg = 0;
	g->loc[g->n_loc].tyof_lazy = 0;
	g->n_loc++;
}

static int cg_bind_stable(const char *reg)
{
	return strcmp(reg, "rbx") == 0 || strcmp(reg, "r12") == 0
	    || strcmp(reg, "r13") == 0 || strcmp(reg, "r14") == 0
	    || strcmp(reg, "r15") == 0 || strcmp(reg, "rsp") == 0
	    || strcmp(reg, "rbp") == 0;
}

const char *cg_global_bind(BlccCodegen *g, const char *name, int *stable)
{
	int i;

	*stable = 0;
	if (name == 0) {
		return 0;
	}
	for (i = g->n_gb - 1; i >= 0; i--) {
		if (g->gb_name[i] != 0 && strcmp(g->gb_name[i], name) == 0) {
			*stable = cg_bind_stable(g->gb_reg[i]);
			return g->gb_reg[i];
		}
	}
	return 0;
}

void cg_global_bind_reg(BlccCodegen *g, BlccNode *d)
{
	const char *raw = cg_attr_str(d, "asm_bind");
	char phys[16];

	if (raw == 0) {
		return;
	}
	if (raw[0] == '"') { /* STR token text is quoted */
		raw++;
		{
			char *end = strchr(raw, '"');

			if (end != 0) {
				*end = 0;
			}
		}
	}
	if (!asm_norm_clobber(g, d, raw, phys, sizeof phys)) {
		return;
	}
	if (!cg_bind_stable(phys)) {
		cg_err(g, d, "asm", raw,
		    "file-scope register-asm variable bound to a "
		    "SCRATCH-class register: a PERSISTENT C value "
		    "cannot live in a call-clobbered register "
		    "(§3.10 file-scope law)");
		return;
	}
	if (g->n_gb == g->cap_gb) {
		int nc = g->cap_gb ? g->cap_gb * 2 : 8;
		const char **nn = blcc_arena_alloc(&g->c->arena,
		    sizeof(char *) * (size_t)nc);
		const char **nr = blcc_arena_alloc(&g->c->arena,
		    sizeof(char *) * (size_t)nc);
		BlccNode **nt = blcc_arena_alloc(&g->c->arena,
		    sizeof(BlccNode *) * (size_t)nc);
		int i;

		if (nn == 0 || nr == 0 || nt == 0) {
			return;
		}
		for (i = 0; i < g->n_gb; i++) {
			nn[i] = g->gb_name[i];
			nr[i] = g->gb_reg[i];
			nt[i] = g->gb_ty[i];
		}
		g->gb_name = nn;
		g->gb_reg = nr;
		g->gb_ty = nt;
		g->cap_gb = nc;
	}
	g->gb_name[g->n_gb] = d->text;
	g->gb_reg[g->n_gb] = cg_fmt(g->c, "%s", phys);
	g->gb_ty[g->n_gb] = d->n_kids > 0 ? d->kids[0] : 0;
	g->n_gb++;
}

/* The decl type node of a file-scope register-asm bind, or 0. */
BlccNode *cg_global_bind_ty(BlccCodegen *g, const char *name)
{
	int i;

	if (name == 0) {
		return 0;
	}
	for (i = g->n_gb - 1; i >= 0; i--) {
		if (g->gb_name[i] != 0 && strcmp(g->gb_name[i], name) == 0) {
			return g->gb_ty[i];
		}
	}
	return 0;
}

/* ---- the T-slot stack + the immediate emitter (era _t/_unt/_imm,
 * codegen_core.py 657-685; T6b — the call staging rides the slot
 * stack, the era fn.temp_top law) ------------------------------------ */

const char *cg_t(BlccCodegen *g)
{
	g->temp_top++;
	if (g->temp_top > g->temp_high) {
		g->temp_high = g->temp_top;
	}
	return cg_fmt(g->c, "%ld(%%rsp)", 8 * g->temp_top);
}

void cg_unt(BlccCodegen *g, long k)
{
	g->temp_top -= k;
}

void cg_imm(BlccCodegen *g, long v)
{
	if (v >= -2147483648L && v < 2147483648L) {
		cg_e(g, cg_fmt(g->c, "movq $%ld, %%rax", v));
	} else {
		cg_e(g, cg_fmt(g->c, "movabsq $%ld, %%rax", v));
	}
}

int sec_seen_p(BlccCodegen *g, const char *s)
{
	int i;

	for (i = 0; i < g->n_sec; i++) {
		if (strcmp(g->sec_seen[i], s) == 0) {
			return 1;
		}
	}
	return 0;
}
