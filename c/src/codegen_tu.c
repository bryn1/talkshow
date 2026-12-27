/*
 * LINES reason (T6b): era compile() is ONE seam — collect, the emit
 * loop, section placement and the dead-static fixpoint share the
 * block/fnblocks state; splitting them duplicates the mechanism beside
 * the one the era bytes pin (fleet law: replace, do not add beside).
 * c/src/codegen_tu.c — the TU face (era compile(), T6a split, card
 * 13844): collect, the compile loop with the §2.8 gnu89 inline
 * postures, section placement, the DEAD-STATIC-FUNCTION fixpoint
 * (compile-order labels, revival rounds), splice + tail buckets. The
 * scanners ride codegen_scan.c; primitives ride codegen.c.
 * CENSUS: .tmp/T6a-evidence.md + .tmp/T6b-evidence.md.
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

/* ---- the TU face (era compile()) ------------------------------------ */


/* One collected fn slot, arena-vector-grown (era fnblocks append).
 * All fields start EMPTY: lines==0 marks a DEAD-STATIC candidate that
 * was never compiled (T6a: era's label counter is COMPILE order — the
 * dead-flag-upgrade and dead-static bytes prove the candidates are
 * compiled only when the fixpoint revives them). */
static BlccFnBlock *cg_blk_new(BlccCodegen *g, const char *name,
    BlccNode *fd)
{
	BlccCtx *c = g->c;
	BlccFnBlock *slot;
	int k;

	if (g->n_blk == g->cap_blk) {
		int nc = g->cap_blk ? g->cap_blk * 2 : 16;
		BlccFnBlock *nv = blcc_arena_alloc(&c->arena,
		    sizeof(BlccFnBlock) * (size_t)nc);

		if (nv == 0) {
			return 0;
		}
		for (k = 0; k < g->n_blk; k++) {
			nv[k] = g->blk[k];
		}
		g->blk = nv;
		g->cap_blk = nc;
	}
	slot = &g->blk[g->n_blk];
	g->n_blk++;
	slot->name = name;
	slot->fd = fd;
	slot->keep = 0;
	slot->lines = 0;
	slot->n = 0;
	slot->cap = 0;
	slot->text = 0;
	return slot;
}

/* Compile one function's lines: prologue, epilogue, and the section
 * placement wrap (flags at FIRST mention, plain re-select, the .text
 * return). Shared by the root-pass loop and the revival round. */
static int cg_compile_block(BlccCodegen *g, BlccNode *fd,
    BlccFnBlock *slot, char **dn, char **ds, int n_dn)
{
	BlccCtx *c = g->c;
	char **bl = 0;
	int bn = 0, bc = 0;
	const char *fsec = 0;
	int j, k;

	g->fd = fd;
	cg_emit_prologue(g);
	if (g->fail) {
		return 0;
	}
	cg_finish_func(g, &bl, &bn, &bc);
	fsec = cg_attr_section(fd);
	if (fsec == 0) {
		for (j = 0; j < n_dn; j++) {
			if (strcmp(dn[j], fd->text) == 0) {
				fsec = (const char *)ds[j];
				break;
			}
		}
	}
	if (fsec != 0) {
		char **pre = 0;
		int pn = 0, pc = 0;

		if (sec_seen_p(g, fsec)) {
			cg_vec_add(c, &pre, &pn, &pc,
			    cg_fmt(c, "    .section %s", fsec));
		} else {
			cg_vec_add(c, &pre, &pn, &pc, cg_fmt(c,
			    "    .section %s,\"ax\",@progbits", fsec));
			cg_vec_add(c, &g->sec_seen, &g->n_sec,
			    &g->cap_sec, fsec);
		}
		for (k = 0; k < bn; k++) {
			cg_vec_add(c, &pre, &pn, &pc, bl[k]);
		}
		cg_vec_add(c, &pre, &pn, &pc, "    .text");
		bl = pre;
		bn = pn;
		bc = pc;
	}
	slot->lines = bl;
	slot->n = bn;
	slot->cap = bc;
	return 1;
}

/* era _inl_discard's SOURCE view: does the TU name `name` as the
 * IDENT callee of ANY Call (inlining universe = the parsed source, so
 * a static called from another static is "called"). */
static int calls_scan(BlccNode *n, const char *name)
{
	long i;

	if (n == 0) {
		return 0;
	}
	if (n->kind == BLCC_AST_CALL && n->n_kids > 0
	    && n->kids[0]->kind == BLCC_AST_IDENT
	    && n->kids[0]->text != 0
	    && strcmp(n->kids[0]->text, name) == 0) {
		return 1;
	}
	for (i = 0; i < n->n_kids; i++) {
		if (calls_scan(n->kids[i], name)) {
			return 1;
		}
	}
	return 0;
}

static int tu_calls_name(BlccNode *tu, const char *name)
{
	long i;

	for (i = 0; i < tu->n_kids; i++) {
		if (calls_scan(tu->kids[i], name)) {
			return 1;
		}
	}
	return 0;
}

char *blcc_compile_tu(BlccCtx *c, const char *path, BlccNode *tu)
{
	static BlccCodegen gs;
	BlccCodegen *g = &gs;
	BlccNode **defs;
	int n_def = 0, i, j;
	char **defname;
	char **dsec_n, **dsec_s;
	int n_dsec = 0;
	int n_out0;

	g->c = c;
	g->path = path;
	g->tm.c = c;
	g->tm.defs = 0;
	g->tm.guard = 0;
	g->fail = 0;
	g->label_n = 0;
	g->n_out = g->cap_out = 0;
	g->out = 0;
	g->n_blk = g->cap_blk = 0;
	g->blk = 0;
	g->n_sec = g->cap_sec = 0;
	g->sec_seen = 0;
	g->n_sd = g->cap_sd = 0;
	g->sd = 0;
	g->n_wk = g->cap_wk = 0;
	g->wk_decl = 0;
	g->n_wdk = g->cap_wdk = 0;
	g->wk_def = 0;
	g->body = 0;
	g->n_body = g->cap_body = 0;
	g->loc = 0;
	g->n_loc = g->cap_loc = 0;
	g->lbl_used = 0;
	g->n_lu = g->cap_lu = 0;
	g->sig_fd = 0;
	g->sig_name = 0;
	g->n_sig = g->cap_sig = 0;
	g->fr_name = 0;
	g->fr_cnt = 0;
	g->n_fr = 0;
	g->lm_name = 0;
	g->lm_asm = 0;
	g->lm_depth = 0;
	g->n_lm = g->cap_lm = 0;
	g->ldef_sc = 0;
	g->ldef_nm = 0;
	g->ldef_k = 0;
	g->n_ld = 0;
	g->ldp_name = 0;
	g->ldp_depth = 0;
	g->n_ldp = 0;
	g->cl_node = 0;
	g->cl_lbl = 0;
	g->n_cl = 0;
	g->mk = 0;
	g->n_mk = 0;
	defs = blcc_arena_alloc(&c->arena,
	    sizeof(BlccNode *) * (size_t)tu->n_kids);
	defname = blcc_arena_alloc(&c->arena,
	    sizeof(char *) * (size_t)tu->n_kids);
	dsec_n = blcc_arena_alloc(&c->arena,
	    sizeof(char *) * (size_t)tu->n_kids);
	dsec_s = blcc_arena_alloc(&c->arena,
	    sizeof(char *) * (size_t)tu->n_kids);
	(void)n_out0;
	if (defs == 0 || defname == 0 || dsec_n == 0 || dsec_s == 0) {
		return 0;
	}

	/* era _collect: funcs (declaration order), dsec (the CL-4 proto
	 * section merge), the weak-decl drain list, the struct registry;
	 * every other file-scope shape is T6c/T6b-censused ICE. */
	for (i = 0; i < (int)tu->n_kids; i++) {
		BlccNode *d = tu->kids[i];

		if (d->kind == BLCC_AST_FUNC_DECL) {
			if (cg_attr_has(d, "alias")) {
				cg_ice(g, "function alias (T6b)");
			}
			if (cg_attr_has(d, "weak")) {
				cg_vec_add(c, &g->wk_decl, &g->n_wk,
				    &g->cap_wk, d->text);
			}
			/* era _collect 207: the sigs table registers
			 * EVERY file-scope FuncDecl (prototypes and
			 * definitions), last registration wins. */
			cg_sig_add(g, d);
			if (d->imm & (1L << 4)) {
				for (j = 0; j < n_def; j++) {
					if (strcmp(defname[j], d->text) == 0) {
						break;
					}
				}
				if (j < n_def) {
					cg_err(g, d, "sema", d->text,
					    cg_fmt(c,
					        "redefinition of function '%s'",
					        d->text));
					return 0;
				}
				defs[n_def] = d;
				defname[n_def] = (char *)d->text;
				n_def++;
			} else {
				const char *s = cg_attr_section(d);

				if (s != 0) {
					for (j = 0; j < n_dsec; j++) {
						if (strcmp(dsec_n[j],
						    d->text) == 0) {
							break;
						}
					}
					if (j == n_dsec) {
						dsec_n[n_dsec] = (char *)d->text;
						dsec_s[n_dsec] = (char *)s;
						n_dsec++;
					} else {
						dsec_s[j] = (char *)s;
					}
				}
			}
			continue;
		}
		if (d->kind == BLCC_AST_VAR_DECL) {
			BlccNode *tn = d->kids[0];

			while (tn != 0 && tn->kind == BLCC_AST_QUALIFIED) {
				tn = tn->kids[0];
			}
			if (tn != 0 && tn->kind == BLCC_AST_FUNC_TYPE) {
				continue; /* era M6d: never an object */
			}
			cg_ice(g, "file-scope object (T6c)");
		}
		if (d->kind == BLCC_AST_STRUCT_DECL) {
			cg_reg_struct(g, d, 1);
			if (g->fail) {
				return 0;
			}
			continue;
		}
		if (d->kind == BLCC_AST_ENUM_DECL
		    || d->kind == BLCC_AST_TYPEDEF_DECL) {
			continue;
		}
		cg_ice(g, "file-scope decl");
	}

	cg_vec_add(c, &g->out, &g->n_out, &g->cap_out, "    .text");

	/* era compile loop: emit, drop extern-inline (body STILL compiled
	 * — every gate above fired), section placement. static-inline is
	 * the era defer-set member: NO call site exists in the T6a
	 * universe (calls are T7), so its standalone copy was never
	 * emitted by the shipped inliner either — the census names it. */
	for (i = 0; i < n_def; i++) {
		BlccNode *fd = defs[i];
		int ik = (int)((fd->imm >> 2) & 3);
		BlccFnBlock *slot;

		if (ik == 2) {
			continue; /* static-inline defer-set (census) */
		}
		if (ik == 3) {
			BlccFnBlock scratch;

			/* gnu89 extern-inline: the body compiles (every
			 * gate above fires) and the symbol is DROPPED */
			if (!cg_compile_block(g, fd, &scratch, dsec_n,
			    dsec_s, n_dsec)) {
				return 0;
			}
			continue;
		}
		if ((fd->imm & 1) && !cg_attr_has(fd, "weak")
		    && !cg_attr_has(fd, "used") && !cg_attr_has(fd, "alias")
		    && !cg_attr_has(fd, "constructor")
		    && !cg_attr_has(fd, "destructor")) {
			/* era _inl_discard door: a TU-STATIC function
			 * the SOURCE never names as a Call callee never
			 * compiles at all (the inliner drops it whole —
			 * no bytes, no minted labels, no epilogue). A
			 * source-referenced one (even only from another
			 * static, even only from ITS OWN body) compiles
			 * HERE, in declaration order. */
			if (tu_calls_name(tu, fd->text)) {
				slot = cg_blk_new(g, fd->text, fd);
				if (slot == 0) {
					return 0;
				}
				if (!cg_compile_block(g, fd, slot, dsec_n,
				    dsec_s, n_dsec)) {
					return 0;
				}
				continue;
			}
			/* DEAD-STATIC candidate: no compile, no label
			 * numbers — revival happens in the fixpoint */
			if (cg_blk_new(g, fd->text, fd) == 0) {
				return 0;
			}
			continue;
		}
		slot = cg_blk_new(g, fd->text, fd);
		if (slot == 0) {
			return 0;
		}
		if (!cg_compile_block(g, fd, slot, dsec_n, dsec_s,
		    n_dsec)) {
			return 0;
		}
	}

	/* the data tail (T6c will fill the buckets; the heads are law) */
	cg_vec_add(c, &g->out, &g->n_out, &g->cap_out,
	    "    .section .rodata");
	cg_vec_add(c, &g->out, &g->n_out, &g->cap_out, "    .data");
	cg_vec_add(c, &g->out, &g->n_out, &g->cap_out, "    .bss");

	/* era _live_blocks: the DEAD-STATIC-FUNCTION fixpoint. Roots:
	 * non-static, weak/used/alias/constructor/destructor, asm-bound
	 * (no asm on this slice). A candidate revives when its WHOLE-WORD
	 * name appears in a LIVE text (the data tail + kept blocks);
	 * revival COMPILES the candidate then (era compile-order labels);
	 * a candidate's own text never answers for it; fixpoint rounds so
	 * 2-deep chains revive too. */
	{
		char *tailtext = join_lines(g, g->out, g->n_out, 0);
		char **texts;
		int n_texts = 0;
		int r;

		texts = blcc_arena_alloc(&c->arena,
		    sizeof(char *) * (size_t)(g->n_blk * 2 + 2));
		texts[n_texts++] = tailtext;
		for (i = 0; i < g->n_blk; i++) {
			BlccNode *fd = g->blk[i].fd;

			if (g->blk[i].lines != 0) {
				g->blk[i].text = join_lines(g,
				    g->blk[i].lines, g->blk[i].n, 0);
			}
			if (!(fd->imm & 1) || cg_attr_has(fd, "weak")
			    || cg_attr_has(fd, "used")
			    || cg_attr_has(fd, "alias")
			    || cg_attr_has(fd, "constructor")
			    || cg_attr_has(fd, "destructor")) {
				g->blk[i].keep = 1;
				texts[n_texts++] = g->blk[i].text;
			}
		}
		for (;;) {
			int revived = 0;

			for (r = 0; r < g->n_blk; r++) {
				int k;

				if (g->blk[r].keep) {
					continue;
				}
				for (k = 0; k < n_texts; k++) {
					if (word_in(texts[k],
					    g->blk[r].name)) {
						break;
					}
				}
				if (k == n_texts) {
					continue;
				}
				if (g->blk[r].lines == 0) {
					if (!cg_compile_block(g,
					    g->blk[r].fd, &g->blk[r],
					    dsec_n, dsec_s, n_dsec)) {
						return 0;
					}
					g->blk[r].text = join_lines(g,
					    g->blk[r].lines,
					    g->blk[r].n, 0);
				}
				g->blk[r].keep = 1;
				texts[n_texts++] = g->blk[r].text;
				revived++;
			}
			if (!revived) {
				break;
			}
		}
	}

	cg_flag_upgrade(g);


	/* splice survivors at out[1:] (declaration order) */
	n_out0 = g->n_out; /* keep tail: rebuild as .text + body + tail */
	{
		char **body = 0;
		int bn = 0, bc = 0;
		char **fin = 0;
		int fn2 = 0, fc = 0;

		for (i = 0; i < g->n_blk; i++) {
			int k;

			if (!g->blk[i].keep) {
				continue;
			}
			for (k = 0; k < g->blk[i].n; k++) {
				cg_vec_add(c, &body, &bn, &bc,
				    g->blk[i].lines[k]);
			}
		}
		cg_vec_add(c, &fin, &fn2, &fc, "    .text");
		for (i = 0; i < bn; i++) {
			cg_vec_add(c, &fin, &fn2, &fc, body[i]);
		}
		for (i = 1; i < n_out0; i++) { /* skip the old leading .text */
			cg_vec_add(c, &fin, &fn2, &fc, g->out[i]);
		}
		g->out = fin;
		g->n_out = fn2;
		g->cap_out = fc;
	}

	cg_weak_drain(g, defname, n_def);

	return join_lines(g, g->out, g->n_out, 1);
}
