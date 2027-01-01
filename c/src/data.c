/*
 * reason: the era data.py _collect/_emit_global/bss law is ONE
 * c/src/data.c — the file-scope data home (era data.py _collect VarDecl
 * law, _emit_global + prefix lines, the bucket placement, the anon
 * static door, and the globals table; T6c card 13863). The bucket
 * LINES live here; the fixpoint + splice ride codegen_tu.c.
 * CENSUS: .tmp/T6c-evidence.md.
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/types.h"
#include "blcc/parser.h"
#include "blcc/parser_int.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);

/* the init of a file-scope VarDecl (the node carries it ONLY when one
 * was written: a tentative/extern row has exactly one kid). */
static BlccNode *vinit(BlccNode *vd)
{
	return vd->n_kids >= 2 ? vd->kids[1] : 0;
}

/* ---- the globals table (era self.globals: name -> VarDecl) ----------- */
int df_gl_find(BlccCodegen *g, const char *name)
{
	int i;
	long v;

	if (cg_nc_get(g, name, 0, &v))
		return (int)v;
	for (i = 0; i < g->n_gl; i++) {
		if (strcmp(g->gl_name[i], name) == 0) {
			cg_nc_put(g, name, 0, i);
			return i;
		}
	}
	cg_nc_put(g, name, 0, -1);
	return -1;
}

/* era _collect VarDecl arm: the one-object registration law. */
void df_gl_reg(BlccCodegen *g, BlccNode *d)
{
	BlccCtx *c = g->c;
	int i = df_gl_find(g, d->text);
	int d_ext = (int)(d->imm >> 1) & 1;
	int d_st = (int)(d->imm & 1);

	if (i >= 0) {
		BlccNode *prev = g->gl_node[i];
		int p_ext = (int)(prev->imm >> 1) & 1;
		int p_st = (int)(prev->imm & 1);

		if (d_ext && vinit(d) == 0) {
			return;                    /* §2.8: a re-decl, not a def */
		}
		if (p_ext && vinit(prev) == 0) {
			g->gl_node[i] = d;         /* extern slot takes the def */
			return;
		}
		if (vinit(prev) == 0 && !p_ext) {
			if (vinit(d) != 0) {
				g->gl_node[i] = d; /* tentative + definition = one */
				return;
			}
			if (!d_ext && p_st && d_st) {
				return;        /* internal tentative re-decl */
			}
		}
		cg_err(g, d, "sema", d->text, cg_fmt(c,
		    "redefinition of global '%s'", d->text));
		return;
	}
	if (g->n_gl == g->cap_gl) {
		int nc = g->cap_gl ? g->cap_gl * 2 : 16;
		const char **nn = blcc_arena_alloc(&c->arena,
		    sizeof(char *) * (size_t)nc);
		BlccNode **nd = blcc_arena_alloc(&c->arena,
		    sizeof(BlccNode *) * (size_t)nc);
		int k;

		if (nn == 0 || nd == 0) {
			return;
		}
		for (k = 0; k < g->n_gl; k++) {
			nn[k] = g->gl_name[k];
			nd[k] = g->gl_node[k];
		}
		g->gl_name = nn;
		g->gl_node = nd;
		g->cap_gl = nc;
	}
	g->gl_name[g->n_gl] = d->text;
	g->gl_node[g->n_gl] = d;
	g->n_gl++;
	g->nc_gen++; /* T11-pre37: name memo */
}

/* ---- the §6 const law (era _is_const_obj: the RAW type walk) --------- */
static int is_const_ty(BlccNode *n)
{
	while (n != 0) {
		if (n->kind == BLCC_AST_QUALIFIED) {
			if (n->text != 0 && strcmp(n->text, "const") == 0) {
				return 1;
			}
			n = n->kids[0];
			continue;
		}
		if (n->kind == BLCC_AST_ARRAY_TYPE) {
			n = n->kids[0];
			continue;
		}
		return 0;
	}
	return 0;
}

/* era _section_of: named placement; the standard names keep buckets. */
static const char *section_of(BlccNode *vd)
{
	static const char *std[] = { "bss", "data", ".bss", ".data",
	    ".rodata", "rodata", 0 };
	const char *sec = cg_attr_section(vd);
	int i;

	if (sec == 0) {
		return 0;
	}
	for (i = 0; std[i] != 0; i++) {
		if (strcmp(sec, std[i]) == 0) {
			return 0;
		}
	}
	return sec;
}

/* era _aligned_of: convention floor 8, i128 16, aligned(N) max, the
 * TYPE rail via the ONE alignof answer. NAME rail: census DEFERRED. */
static long aligned_of(BlccCodegen *g, BlccNode *vd)
{
	long al = 8;
	long at;
	const BlccTy *ty = cg_conv_ty(g, vd->kids[0]);

	if (g->fail) {
		return 8;
	}
	if (blcc_ty_is_i128(df_untype(ty))) {
		al = 16;
	}
	at = cg_attr_aligned(vd);
	if (at > al) {
		al = at;
	}
	if (df_untype(ty) != 0 && df_untype(ty)->kind == BLCC_TY_STRUCT) {
		long ta = blcc_ty_struct_align(&g->tm, df_untype(ty),
		    df_untype(ty));

		if (ta > al) {
			al = ta;
		}
	}
	return al;
}

/* ---- the byte-stream writer (era _emit_global's body lines) ---------- */
static const char *bytes_line(BlccCodegen *g, long *acc, int na)
{
	BlccCtx *c = g->c;
	const char *s = "    .byte ";
	int k;

	for (k = 0; k < na; k++) {
		s = cg_fmt(c, "%s%s%ld", s, k > 0 ? "," : "", acc[k]);
	}
	return s;
}

/* ---- the byte-stream writer (era _emit_global's body lines) ---------- */
static void stream_lines(BlccCodegen *g, BlccBVec *items, char ***lines,
                         int *n, int *cap)
{
	BlccCtx *c = g->c;
	long acc[1024];
	int na = 0;
	int i;

	for (i = 0; i < items->n; i++) {
		if (items->e[i].kind == 0 && na < 1024) {
			acc[na++] = items->e[i].v;
			continue;
		}
		if (items->e[i].kind == 0) {
			continue; /* >1024-run rows are census territory */
		}
		if (na > 0) {
			cg_vec_add(c, lines, n, cap, bytes_line(g, acc, na));
			na = 0;
		}
		if (items->e[i].kind == 1) {
			cg_vec_add(c, lines, n, cap, cg_fmt(c, "    .quad %s",
			    items->e[i].lab));
		} else {
			cg_vec_add(c, lines, n, cap, cg_fmt(c, "    .zero %ld",
			    items->e[i].v));
		}
	}
	if (na > 0) {
		cg_vec_add(c, lines, n, cap, bytes_line(g, acc, na));
	}
}

/* era _bytelen == all-zero test over a stream (b:0, z:any, never q). */
static int all_zero_stream(BlccBVec *items)
{
	int i;

	for (i = 0; i < items->n; i++) {
		if (items->e[i].kind == 1
		    || (items->e[i].kind == 0 && items->e[i].v != 0)) {
			return 0;
		}
	}
	return 1;
}

/* ---- the anon static door (era _anon_static/_emit_anon) -------------- */
const char *df_anon(BlccCodegen *g, BlccNode *lit)
{
	BlccCtx *c = g->c;
	int i;

	for (i = 0; i < g->n_an; i++) {
		if (g->an_lit[i]->file == lit->file
		    && g->an_lit[i]->line == lit->line
		    && g->an_lit[i]->col == lit->col) {
			return g->an_lab[i];
		}
	}
	if (g->n_an == g->cap_an) {
		int nc = g->cap_an ? g->cap_an * 2 : 8;
		BlccNode **nl = blcc_arena_alloc(&c->arena,
		    sizeof(BlccNode *) * (size_t)nc);
		char **ns = blcc_arena_alloc(&c->arena,
		    sizeof(char *) * (size_t)nc);

		if (nl == 0 || ns == 0) {
			return 0;
		}
		for (i = 0; i < g->n_an; i++) {
			nl[i] = g->an_lit[i];
			ns[i] = g->an_lab[i];
		}
		g->an_lit = nl;
		g->an_lab = ns;
		g->cap_an = nc;
	}
	g->an_lit[g->n_an] = lit;
	g->an_lab[g->n_an] = cg_fmt(c, "_blcc_clit_%ld", (long)g->n_an);
	g->n_an++;
	return g->an_lab[g->n_an - 1];
}

/* era _emit_anon: size an unsized literal array from its initializer
 * (the shipped completion law), align 8, label, byte stream. */
static void anon_lines(BlccCodegen *g, BlccNode *lit, char ***lines,
                       int *n, int *cap, const char *lab)
{
	BlccNode *tn = lit->kids[0];
	BlccNode *in = lit->kids[1];
	const BlccTy *ty;

	while (tn != 0 && tn->kind == BLCC_AST_QUALIFIED) {
		tn = tn->kids[0];
	}
	if (tn != 0 && tn->kind == BLCC_AST_ARRAY_TYPE && tn->kids[1] == 0
	    && in != 0) {
		long len = 0;

		if (in->kind == BLCC_AST_STR_LIT) {
			len = (long)in->len + 1;
		} else if (in->kind == BLCC_AST_INIT_LIST) {
			len = in->n_kids;
		}
		if (len > 0) {
			BlccNode *sz = blcc_ast_new(g->c, BLCC_AST_INT_LIT,
			    tn->file, tn->line, tn->col);

			if (sz != 0) {
				sz->imm = (__int128_t)len;
				tn->kids[1] = sz;
			}
		}
	}
	ty = cg_conv_ty(g, lit->kids[0]);
	if (g->fail) {
		return;
	}
	cg_vec_add(g->c, lines, n, cap, "    .align 8");
	cg_vec_add(g->c, lines, n, cap, cg_fmt(g->c, "%s:", lab));
	{
		BlccBVec items;

		items.e = 0; items.n = items.cap = 0;
		df_bytes(g, ty, in, lit, &items);
		if (!g->fail) {
			stream_lines(g, &items, lines, n, cap);
		}
	}
}

/* the joined anon text the fixpoint tail carries (era _clit_text). */
char *df_anon_text(BlccCodegen *g)
{
	char **lines = 0;
	int n = 0, cap = 0;
	int i;

	for (i = 0; i < g->n_an && !g->fail; i++) {
		anon_lines(g, g->an_lit[i], &lines, &n, &cap, g->an_lab[i]);
		if (df_err_flush(g)) {
			return 0;
		}
	}
	if (g->fail) {
		return 0;
	}
	return join_lines(g, lines, n, 0);
}

/* ---- the datablock assembly (era compile()'s globals walk) ----------- */
static void emit_global(BlccCodegen *g, BlccNode *vd, BlccDataBlock *db)
{
	BlccCtx *c = g->c;
	BlccBVec items;
	const BlccTy *ty;
	long total;
	long al;
	const char *sec;
	int is_const;

	items.e = 0; items.n = items.cap = 0;
	ty = cg_conv_ty(g, vd->kids[0]);
	if (g->fail) {
		return;
	}
	df_bytes(g, ty, vinit(vd), vd, &items);
	if (g->fail) {
		return;
	}
	total = df_bytelen(&items);
	/* Function-scope static locals (imm bit 2, cg_init_local): the
	 * oracle's _is_const_obj reads only type-level const, which the
	 * parser drops for function-scope declarations — a `static const`
	 * local lands in .data, never .rodata (measured t.c). */
	is_const = (vd->imm & (1L << 2)) ? 0 : is_const_ty(vd->kids[0]);
	al = aligned_of(g, vd);
	if (g->fail) {
		return;
	}
	sec = section_of(vd);
	db->name = vd->text;
	db->vd = vd;
	db->lines = 0; db->n = db->cap = 0;
	if (!is_const && all_zero_stream(&items)) {
		cg_vec_add(c, &db->lines, &db->n, &db->cap,
		    cg_fmt(c, "    .align %ld", al));
		cg_vec_add(c, &db->lines, &db->n, &db->cap,
		    cg_fmt(c, "%s:", vd->text));
		cg_vec_add(c, &db->lines, &db->n, &db->cap, cg_fmt(c,
		    "    .zero %ld", total != 0 ? total : 1));
		db->bucket = sec != 0 ? 3 : 2;
		db->sec = sec;
		db->flags = "aw";
		return;
	}
	cg_vec_add(c, &db->lines, &db->n, &db->cap,
	    cg_fmt(c, "    .align %ld", al));
	cg_vec_add(c, &db->lines, &db->n, &db->cap,
	    cg_fmt(c, "%s:", vd->text));
	stream_lines(g, &items, &db->lines, &db->n, &db->cap);
	if (sec != 0) {
		db->bucket = 3;
		db->sec = sec;
		db->flags = is_const ? "a" : "aw";
		return;
	}
	db->bucket = is_const ? 0 : 1;
}

void df_blocks_emit(BlccCodegen *g)
{
	BlccCtx *c = g->c;
	int i;

	for (i = 0; i < g->n_gl; i++) {
		BlccNode *vd = g->gl_node[i];
		BlccDataBlock *db;

		if (((vd->imm >> 1) & 1) && vinit(vd) == 0) {
			continue;            /* §2.8: a re-decl is not an emission */
		}
		if (g->n_db == g->cap_db) {
			int nc = g->cap_db ? g->cap_db * 2 : 16;
			BlccDataBlock *nd = blcc_arena_alloc(&c->arena,
			    sizeof(BlccDataBlock) * (size_t)nc);
			int k;

			if (nd == 0) {
				return;
			}
			for (k = 0; k < g->n_db; k++) {
				nd[k] = g->db[k];
			}
			g->db = nd;
			g->cap_db = nc;
		}
		db = &g->db[g->n_db];
		g->n_db++;
		db->keep = 0;            /* era candidate posture (arena fresh
		                          * rows are NOT zeroed) */
		db->text = 0;
		emit_global(g, vd, db);
		if (df_err_flush(g) || g->fail) {
			return;
		}
		/* era prefix law: .type rides first, then .weak/.globl
		 * PREPENDS it — final order globl, type, align, label. */
		cg_vec_add(c, &db->lines, &db->n, &db->cap,
		    cg_fmt(c, "    .type %s,@object", vd->text));
		{
			char **src = db->lines;
			int k;
			char **nb = blcc_arena_alloc(&c->arena, sizeof(char *)
			    * (size_t)(db->n + 1));

			if (nb == 0) {
				return;
			}
			nb[0] = src[db->n - 1];
			for (k = 0; k < db->n - 1; k++) {
				nb[k + 1] = src[k];
			}
			db->lines = nb;
		}
		if (!(vd->imm & 1)) {
			cg_vec_add(c, &db->lines, &db->n, &db->cap,
			    cg_fmt(c, "    .%s %s",
			        cg_attr_has(vd, "weak") ? "weak" : "globl",
			        vd->text));
			{
				char **src = db->lines;
				int k;
				char **nb = blcc_arena_alloc(&c->arena, sizeof(char *)
				    * (size_t)(db->n + 1));

				if (nb == 0) {
					return;
				}
				nb[0] = src[db->n - 1];
				for (k = 0; k < db->n - 1; k++) {
					nb[k + 1] = src[k];
				}
				db->lines = nb;
			}
		}
	}
	/* era static_objs walk: function-scope statics ride the SAME
	 * _emit_global law, LOCAL binding — .type only, never .globl. */
	for (i = 0; i < g->n_sto; i++) {
		BlccNode *vd = g->st_obj[i];
		BlccDataBlock *db;

		if (g->n_db == g->cap_db) {
			int nc = g->cap_db ? g->cap_db * 2 : 16;
			BlccDataBlock *nd = blcc_arena_alloc(&c->arena,
			    sizeof(BlccDataBlock) * (size_t)nc);
			int k;

			if (nd == 0) {
				return;
			}
			for (k = 0; k < g->n_db; k++) {
				nd[k] = g->db[k];
			}
			g->db = nd;
			g->cap_db = nc;
		}
		db = &g->db[g->n_db];
		g->n_db++;
		db->keep = 0;
		db->text = 0;
		g->df_self = vd->text;   /* era _fold_static anchor */
		emit_global(g, vd, db);
		g->df_self = 0;
		if (df_err_flush(g) || g->fail) {
			return;
		}
		cg_vec_add(c, &db->lines, &db->n, &db->cap,
		    cg_fmt(c, "    .type %s,@object", vd->text));
		{
			char **src = db->lines;
			int k;
			char **nb = blcc_arena_alloc(&c->arena,
			    sizeof(char *) * (size_t)(db->n + 1));

			if (nb == 0) {
				return;
			}
			nb[0] = src[db->n - 1];
			for (k = 0; k < db->n - 1; k++) {
				nb[k + 1] = src[k];
			}
			db->lines = nb;
		}
	}
}
