#include <string.h>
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

extern int snprintf(char *s, size_t n, const char *fmt, ...);

extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, size_t n);
extern size_t strlen(const char *s);
extern void *memcpy(void *d, const void *s, size_t n);
extern void sh_write(long fd, const void *buf, long n);
extern void sh_exit(long code);
extern BlccSym *blcc_define(BlccParser *p, const char *name, int kind,
    BlccNode *ty, BlccNode *fty, long val, const Tok *pos);
extern void blcc_tag_store(BlccParser *p, const char *ident, BlccNode **m,
    int m_n);

extern void cg_reg_struct(BlccCodegen *g, BlccNode *sdn, int at_file);

/* Seed the fold shell from every STRUCT_DECL inside a function body
 * (era compile() shares the parser's struct_tags over the whole TU).
 * Pending STRUCT_DECLs minted inside a block ride INSIDE that block, so
 * the top-level walk below never sees them — without this, an anon
 * struct in a function-scope sizeof (the __param perm chain) misses
 * the fold and a static initializer goes §4-LOUD.
 * Also pre-register defined body STRUCT_DECLs into the layout map
 * (era: struct_tags is parse-time, layout is order-free): dead-code
 * analysis evaluates an `if` condition (sizeof of an anon struct
 * minted in the condition) BEFORE the statement walk reaches the
 * STRUCT_DECL inserted before it, so tm lookup must already hold it. */
static int cg_seed_body_tags(BlccNode *n, void *ud)
{
	BlccCodegen *g = (BlccCodegen *)ud;

	if (n->kind == BLCC_AST_STRUCT_DECL && (n->imm & 1) != 0) {
		blcc_tag_store(g->fp, n->text, n->kids, (int)n->n_kids);
		cg_reg_struct(g, n, 0);
	}
	return 0;
}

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
	g->ty_cache = 0; /* T11-pre37: per-function type memo */
	g->ty_cap = 0;
	g->df_grp++;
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

/* era _g_addr (blcc/inliner/_g_addr.py) + call edges in ONE walk:
 * `taken[i]` = def i's name appears as an Ident VALUE (not a direct
 * CALL callee) anywhere under n; `edge[j*n_def+i]` = body j calls i.
 * Name resolution is a linear def-name lookup per IDENT/CALL — the
 * callee/value sets are small vs the AST. Over-keep vs the oracle's
 * per-body shadow subtraction (a local decl shadowing the global
 * name); rare and only costs the number-shift face in those TUs. */
static void defs_scan(BlccNode *n, BlccNode **defs, int n_def,
    int src, int *edge, int *taken)
{
	long i;

	if (n == 0) {
		return;
	}
	/* T11-pre70: type/declarator subtrees carry no value uses —
	 * struct field names (u16 gs, fs) and param/declarator Idents
	 * must not mark a same-named function address-taken. VAR_DECL
	 * kids[0] is the type, kids[1] the init (the only value face). */
	if (n->kind == BLCC_AST_VAR_DECL) {
		if (n->n_kids > 1) {
			defs_scan(n->kids[1], defs, n_def, src, edge, taken);
		}
		return;
	}
	if (n->kind == BLCC_AST_STRUCT_DECL
	    || n->kind == BLCC_AST_ENUM_DECL
	    || n->kind == BLCC_AST_TYPEDEF_DECL) {
		return;
	}
	if (n->kind == BLCC_AST_CALL && n->n_kids > 0
	    && n->kids[0]->kind == BLCC_AST_IDENT && n->kids[0]->text != 0) {
		for (i = 0; i < n_def; i++) {
			if (strcmp(defs[i]->text, n->kids[0]->text) == 0) {
				if (src >= 0 && (int)i != src) {
					edge[src * n_def + i] = 1;
				}
				break;
			}
		}
		/* callee position: not a value use; scan args only */
		for (i = 1; i < n->n_kids; i++) {
			defs_scan(n->kids[i], defs, n_def, src, edge, taken);
		}
		return;
	}
	if (n->kind == BLCC_AST_IDENT && n->text != 0) {
		for (i = 0; i < n_def; i++) {
			if (strcmp(defs[i]->text, n->text) == 0) {
				taken[i] = 1;
				break;
			}
		}
	}
	for (i = 0; i < n->n_kids; i++) {
		defs_scan(n->kids[i], defs, n_def, src, edge, taken);
	}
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

/* Live-closure discard (Python _inl_discard K1a/K1b): a file-scope
 * static definition (any spelling, extern-inline excluded) that the
 * call-graph closure from the always-emitted roots never reaches
 * emits NO standalone copy — skipping it here keeps its static-local
 * `name.N` numbers (static_n, minted at _stmt_vardecl) from shifting
 * the survivors, exactly as the oracle's pre-emission discard does.
 * Roots: non-static defs, used/alias-marked defs, address-taken defs,
 * and names mentioned in a file-scope asm block. Over-keep on the
 * asm-string face (Python scans only call/jmp operands in body
 * templates); under-keep is the only sha risk and it is bounded. */
/* Iterative live-closure bitmap over defs[] (1 = emitted). Roots:
 * non-static defs, used/alias-marked defs, address-taken defs (one
 * TU scan per name, cached in `taken`), and names mentioned in a
 * file-scope asm block. Edge matrix built once: edge[j][i] = j's body
 * calls i. */
static int *defs_live(BlccCodegen *g, BlccNode *tu, BlccNode **defs,
    int n_def)
{
	int *live = blcc_arena_alloc(&g->c->arena,
	    sizeof(int) * (size_t)(n_def > 0 ? n_def : 1));
	int *taken = blcc_arena_alloc(&g->c->arena,
	    sizeof(int) * (size_t)(n_def > 0 ? n_def : 1));
	int *edge = blcc_arena_alloc(&g->c->arena,
	    sizeof(int) * (size_t)(n_def > 0 ? n_def * n_def : 1));
	int changed, i, j;

	if (live == 0 || taken == 0 || edge == 0) {
		return 0;
	}
	for (i = 0; i < n_def; i++) {
		taken[i] = 0;
		live[i] = !(defs[i]->imm & 1) || cg_attr_has(defs[i], "used")
		    || cg_attr_has(defs[i], "alias");
	}
	for (i = 0; i < n_def * n_def; i++) {
		edge[i] = 0;
	}
	/* one walk per body (edges + taken from value mentions), then
	 * one walk over the TU top level for global-init value mentions */
	for (j = 0; j < n_def; j++) {
		if (defs[j]->n_kids > 0) {
			defs_scan(defs[j]->kids[defs[j]->n_kids - 1], defs,
			    n_def, j, edge, taken);
		}
	}
	for (j = 0; j < tu->n_kids; j++) {
		if (tu->kids[j]->kind != BLCC_AST_FUNC_DECL) {
			defs_scan(tu->kids[j], defs, n_def, -1, edge, taken);
		}
	}
	for (i = 0; i < n_def; i++) {
		if (taken[i]) {
			live[i] = 1;
			/* T11-pre70: address-taken mark (imm bit 21) — the
			 * oracle excludes taken defs from _inl_map, so the
			 * defer-skip and the call splice must not fire. */
			defs[i]->imm |= (1L << 21);
		}
		for (j = 0; j < tu->n_kids; j++) {
			if (tu->kids[j]->kind == BLCC_AST_TOP_ASM
			    && tu->kids[j]->text != 0
			    && strstr(tu->kids[j]->text, defs[i]->text) != 0) {
				live[i] = 1;
			}
		}
	}
	do {
		changed = 0;
		for (i = 0; i < n_def; i++) {
			if (live[i]) {
				continue;
			}
			for (j = 0; j < n_def; j++) {
				if (live[j] && edge[j * n_def + i]) {
					live[i] = 1;
					changed = 1;
					break;
				}
			}
		}
	} while (changed);
	return live;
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

/* 1 = `name` is called, and every call site sits inside a _Generic
 * arm (era _inl_sites never descends Generic assocs, so such a
 * callee is never spliced and its standalone copy is emitted). */
static int generic_only_scan(BlccNode *n, const char *name, int in_generic,
    int *found, int *outside)
{
	long i;

	if (n == 0) {
		return;
	}
	if (n->kind == BLCC_AST_CALL && n->n_kids > 0
	    && n->kids[0]->kind == BLCC_AST_IDENT
	    && n->kids[0]->text != 0
	    && strcmp(n->kids[0]->text, name) == 0) {
		*found = 1;
		if (!in_generic) {
			*outside = 1;
		}
	}
	if (n->kind == BLCC_AST_GENERIC) {
		in_generic = 1;
	}
	for (i = 0; i < n->n_kids; i++) {
		generic_only_scan(n->kids[i], name, in_generic, found, outside);
	}
}

static int generic_only_call(BlccNode *tu, const char *name)
{
	int found = 0, outside = 0, i;

	for (i = 0; i < tu->n_kids; i++) {
		generic_only_scan(tu->kids[i], name, 0, &found, &outside);
	}
	return found && !outside;
}

char *blcc_compile_tu(BlccCtx *c, const char *path, BlccNode *tu)
{
	static BlccCodegen gs;
	BlccCodegen *g = &gs;
	BlccNode **defs;
	int n_def = 0, i, j;
	char **defname;
	char **an_name, **an_tgt;
	BlccNode **an_node;
	int n_an_alias = 0;
	char **dsec_n, **dsec_s;
	int n_dsec = 0;
	int n_out0;

	g->c = c;
	g->path = path;
	g->tm.c = c;
	g->tm.defs = 0;
	g->tm.guard = 0;
	{
		/* §2.7: the va tag is PREDEFINED (era codegen.structs seeds
		 * predef.VA_MEMBERS; the kernel .i streams carry only
		 * `typedef __builtin_va_list va_list;`). The parser seed
		 * (parser.c) reaches only the parser tag table, never this
		 * layout map, so any va_list use LOUDed "undefined struct"
		 * here. Seed the map directly; a TU defining the tag itself
		 * still registers through cg_reg_struct (sd node absent). */
		BlccTyMember va_ms[4];
		const char *va_nm[4] = { "gp_offset", "fp_offset",
		    "overflow_arg_area", "reg_save_area" };
		int va_i;

		for (va_i = 0; va_i < 4; va_i++) {
			BlccTy *vt = 0;

			if (va_i < 2) {
				vt = blcc_ty_builtin(c,
				    blcc_ty_builtin_id("unsigned int"),
				    path, 0, 0);
			} else {
				BlccTy *vd = blcc_ty_builtin(c,
				    blcc_ty_builtin_id("void"), path, 0, 0);

				vt = vd != 0 ? blcc_ty_ptr(c, vd, path, 0, 0) : 0;
			}
			va_ms[va_i].name = va_nm[va_i];
			va_ms[va_i].ty = vt;
			va_ms[va_i].width = -1;
		}
		if (va_ms[0].ty != 0 && va_ms[1].ty != 0
		    && va_ms[2].ty != 0 && va_ms[3].ty != 0) {
			blcc_tm_def(&g->tm, "__va_list_tag", 0, va_ms, 4);
		}
	}
	g->fail = 0;
	g->label_n = 0;
	g->static_n = 0;           /* era _static_n: per-TU counter */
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
	g->ldef_asm = 0;
	g->n_ld = 0;
	g->n_se = 0;
	g->se_skip = 0;
	g->ldp_name = 0;
	g->ldp_depth = 0;
	g->n_ldp = 0;
	g->cl_node = 0;
	g->cl_lbl = 0;
	g->n_cl = 0;
	g->mk = 0;
	g->n_mk = 0;
	g->n_gl = g->cap_gl = 0;
	g->gl_name = 0;
	g->gl_node = 0;
	g->n_db = g->cap_db = 0;
	g->db = 0;
	g->n_an = g->cap_an = 0;
	g->an_lit = 0;
	g->an_lab = 0;
	g->d_err = 0;
	{
		static BlccParser sh;   /* era self.enums shell: the fold
		                         * kernel + the enum scope, empty
		                         * const-prop (era _fold_ice) */

		blcc_parser_init(&sh, c, 0, 0, path);
		g->fp = &sh;
	}
	defs = blcc_arena_alloc(&c->arena,
	    sizeof(BlccNode *) * (size_t)tu->n_kids);
	defname = blcc_arena_alloc(&c->arena,
	    sizeof(char *) * (size_t)tu->n_kids);
	/* function aliases (§6 .set ledger): name/target/node per
	 * body-less alias decl, in declaration order. */
	an_name = blcc_arena_alloc(&c->arena,
	    sizeof(char *) * (size_t)tu->n_kids);
	an_tgt = blcc_arena_alloc(&c->arena,
	    sizeof(char *) * (size_t)tu->n_kids);
	an_node = blcc_arena_alloc(&c->arena,
	    sizeof(BlccNode *) * (size_t)tu->n_kids);
	dsec_n = blcc_arena_alloc(&c->arena,
	    sizeof(char *) * (size_t)tu->n_kids);
	dsec_s = blcc_arena_alloc(&c->arena,
	    sizeof(char *) * (size_t)tu->n_kids);
	(void)n_out0;
	if (defs == 0 || defname == 0 || dsec_n == 0 || dsec_s == 0
	    || an_name == 0 || an_tgt == 0 || an_node == 0) {
		return 0;
	}

	/* era _collect: funcs (declaration order), dsec (the CL-4 proto
	 * section merge), the weak-decl drain list, the struct registry;
	 * every other file-scope shape is T6c/T6b-censused ICE. */
	for (i = 0; i < (int)tu->n_kids; i++) {
		BlccNode *d = tu->kids[i];

		if (d->kind == BLCC_AST_FUNC_DECL) {
			/* §6 function alias: a body-less decl riding the
			 * .set ledger (era _collect); the sig still
			 * registers below, the body never does. */
			if (cg_attr_has(d, "alias")) {
				const char *tgt = cg_attr_str(d, "alias"); 
				int k;

				if (tgt == 0) {
					cg_ice(g, "function alias (T6b)");
				}
				for (k = 0; k < n_an_alias; k++) {
					if (strcmp(an_name[k],
						    (char *)d->text) == 0) {
						cg_err(g, d, "sema", d->text,
						    cg_fmt(c,
						        "duplicate 'alias' "
						        "for '%s'",
						        d->text));
						return 0;
					}
				}
				an_name[n_an_alias] = (char *)d->text;
				an_tgt[n_an_alias] = (char *)tgt;
				an_node[n_an_alias] = d;
				n_an_alias++;
			}
			if (cg_attr_has(d, "weak")) {
				cg_vec_add(c, &g->wk_decl, &g->n_wk,
				    &g->cap_wk, d->text);
			}
			/* era _collect 207: the sigs table registers
			 * EVERY file-scope FuncDecl (prototypes and
			 * definitions), last registration wins. */
			cg_sig_add(g, d);
			/* T11-pre25: seed the fold shell (era compile()
			 * shares the parser's scopes) with the return
			 * type, so sizeof(f()) folds. */
			if (d->n_kids > 0) {
				blcc_define(g->fp, d->text, BLCC_SYM_FN,
				    d->kids[0], 0, 0, 0);
			}
			(void)blcc_ast_walk(d, cg_seed_body_tags, g);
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

			if (cg_attr_has(d, "asm_bind")) {
				/* T11-pre16: record the REG fact
				 * (never an object). */
				cg_global_bind_reg(g, d);
				continue;
			}

			while (tn != 0 && tn->kind == BLCC_AST_QUALIFIED) {
				tn = tn->kids[0];
			}
			if (tn != 0 && tn->kind == BLCC_AST_FUNC_TYPE) {
				continue; /* era M6d: never an object */
			}
			df_gl_reg(g, d);
			if (g->fail) {
				return 0;
			}
			/* T11-pre25: seed the fold shell with the
			 * global's declared type, so sizeof(name)
			 * and sizeof(name[i]) fold (era shares the
			 * parser scope). */
			if (d->n_kids > 0) {
				blcc_define(g->fp, d->text, BLCC_SYM_VAR,
				    d->kids[0], 0, 0, 0);
			}
			continue;
		}
		if (d->kind == BLCC_AST_STRUCT_DECL) {
			/* T11-pre25: seed the fold shell's tag
			 * registry from the member wrappers the
			 * STRUCT_DECL already carries, so
			 * sizeof(struct/union T) folds (era
			 * _fold_ice reads the parser's
			 * struct_tags). */
			if ((d->imm & 1) != 0) {
				blcc_tag_store(g->fp, d->text, d->kids,
				    (int)d->n_kids);
			}
			cg_reg_struct(g, d, 1);
			if (g->fail) {
				return 0;
			}
			continue;
		}
		if (d->kind == BLCC_AST_ENUM_DECL) {
			/* era _collect: the enum constants ride the fold
			 * shell (the kernel and _const's Ident arm share
			 * the ONE scope). */
			for (j = 0; j < (int)d->n_kids; j++) {
				BlccNode *kv = d->kids[j];

				blcc_define(g->fp, kv->text, BLCC_SYM_ENUM,
				    0, 0, (long)kv->imm, 0);
			}
			continue;
		}
		if (d->kind == BLCC_AST_TYPEDEF_DECL) {
			continue;
		}
		if (d->kind == BLCC_AST_TOP_ASM) {
			continue; /* T11-pre: emitted verbatim after the
			 * function blocks (era W-N) */
		}
		cg_ice(g, "file-scope decl");
	}

	cg_vec_add(c, &g->out, &g->n_out, &g->cap_out, "    .text");

	/* era compile loop: emit, drop extern-inline (body STILL compiled
	 * — every gate above fired), section placement. static-inline is
	 * the era defer-set member: NO call site exists in the T6a
	 * universe (calls are T7), so its standalone copy was never
	 * emitted by the shipped inliner either — the census names it. */
	{
		int *live = defs_live(g, tu, defs, n_def);

		if (live == 0) {
			return 0;
		}
		for (i = 0; i < n_def; i++) {
			if ((defs[i]->imm & 1) && !live[i]
			    && (int)((defs[i]->imm >> 2) & 3) != 3) {
				/* K1a/K1b dead static: no standalone copy
				 * (the oracle discards pre-emission). */
				defs[i]->imm |= (1L << 20); /* dead-mark */
			}
		}
	}
	for (i = 0; i < n_def; i++) {
		BlccNode *fd = defs[i];
		int ik = (int)((fd->imm >> 2) & 3);
		BlccFnBlock *slot;

		if ((fd->imm & (1L << 20)) != 0) {
			continue; /* K1a/K1b dead static (marked above) */
		}
		if (ik == 2 && !(fd->imm & (1L << 21))
		    && ((cg_inl_splicable(g, fd)
		    && !generic_only_call(tu, fd->text))
		    || !tu_calls_name(tu, fd->text))) {
			continue; /* static-inline defer-set: spliced at
			 * every site, or no call site ever names it
			 * (era _inl_defer). A non-splicable static-inline
			 * WITH a call site falls through and emits
			 * standalone, so the call law resolves
			 * (era _inl_map miss). */
		}
		if (ik == 2 && (fd->imm & 1)
		    && !cg_attr_has(fd, "weak")
		    && !cg_attr_has(fd, "used") && !cg_attr_has(fd, "alias")
		    && !cg_attr_has(fd, "constructor")
		    && !cg_attr_has(fd, "destructor")) {
			/* Non-splicable static-inline with a call site:
			 * compile NOW, in declaration order, keep=0 —
			 * the _live_blocks fixpoint below decides
			 * liveness (era: all fnblocks compile in
			 * funcs order, then _live_blocks drops). */
			if (cg_blk_new(g, fd->text, fd) == 0) {
				return 0;
			}
			if (!cg_compile_block(g, fd, &g->blk[g->n_blk - 1],
			    dsec_n, dsec_s, n_dsec)) {
				return 0;
			}
			continue;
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
			/* TU-STATIC function: compile NOW, in
			 * declaration order, keep=0 — the
			 * _live_blocks fixpoint below decides
			 * liveness (era: all fnblocks compile in
			 * funcs order, then _live_blocks drops;
			 * label/.LC mint order is compile order). */
			if (cg_blk_new(g, fd->text, fd) == 0) {
				return 0;
			}
			if (!cg_compile_block(g, fd, &g->blk[g->n_blk - 1],
			    dsec_n, dsec_s, n_dsec)) {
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

	/* §6 function aliases (era _collect -> compile tail): the .set
	 * ledger, split into codegen_alias.c. */
	if (!cg_emit_fn_aliases(g, an_name, an_tgt, an_node, n_an_alias,
	    defname, n_def)) {
		return 0;
	}

	/* T11-pre: file-scope asm blocks — VERBATIM inside #APP/#NO_APP,
	 * declaration order, after the function blocks (era W-N). */
	for (i = 0; i < (int)tu->n_kids; i++) {
		BlccNode *d = tu->kids[i];
		const char *p;

		if (d->kind != BLCC_AST_TOP_ASM) {
			continue;
		}
		cg_vec_add(c, &g->out, &g->n_out, &g->cap_out, "#APP");
		p = d->text != 0 ? d->text : "";
		for (;;) {
			const char *e = p;
			char buf[1024];
			int bi = 0;

			while (*e != '\0' && *e != '\n') {
				e++;
			}
			while (p < e && (*p == ' ' || *p == '\t')) {
				p++;
			}
			buf[bi++] = '\t';
			while (p < e && bi < 1022) {
				buf[bi++] = *p++;
			}
			buf[bi] = '\0';
			/* cg_vec_add stores the pointer as-is: a stack
			 * buf would dangle past this iteration. */
			{
				char *keep = blcc_arena_alloc(&c->arena,
				    (size_t)bi + 1);

				if (keep == 0) {
					return 0;
				}
				memcpy(keep, buf, (size_t)bi + 1);
				cg_vec_add(c, &g->out, &g->n_out,
				    &g->cap_out, keep);
			}
			if (*e != '\n') {
				break;
			}
			p = e + 1;
		}
		cg_vec_add(c, &g->out, &g->n_out, &g->cap_out, "#NO_APP");
	}

	/* the data tail (T6c): the datablocks + anon statics are built
	 * BEFORE the fixpoint (era order — a LOUD initializer aborts the
	 * compile exactly where the era oracle raises), and only the
	 * rodata head is in the tail TEXT the word scan reads. */
	df_blocks_emit(g);
	if (g->fail) {
		return 0;
	}
	cg_vec_add(c, &g->out, &g->n_out, &g->cap_out,
	    "    .section .rodata");
	{
		char *at = df_anon_text(g);

		if (g->fail) {
			return 0;
		}
		g->anon_text = at != 0 ? at : (char *)"";
	}

	/* era _live_blocks: the DEAD-STATIC-FUNCTION fixpoint. Roots:
	 * non-static, weak/used/alias/constructor/destructor, asm-bound
	 * (no asm on this slice). A candidate revives when its WHOLE-WORD
	 * name appears in a LIVE text (the data tail + kept blocks);
	 * revival COMPILES the candidate then (era compile-order labels);
	 * a candidate's own text never answers for it; fixpoint rounds so
	 * 2-deep chains revive too. */
	{
		char *tailtext = join_lines(g, g->out, g->n_out, 0);
		/* One entry per block/data block plus the tail: a fixed
		 * [512] overflowed on wide TUs (pci_quirks), smashing
		 * the stack canary. */
		char **texts = blcc_arena_alloc(&c->arena,
		    sizeof(char *) * (size_t)(g->n_blk + g->n_db + 1));
		int n_texts = 0;
		int r;

		if (texts == 0) {
			return 0;
		}

		/* era: tailtext = the fixpoint-time text + the anon-literal
		 * text (the .quad _blcc_clit_N proof the scan must see). */
		tailtext = cg_fmt(c, "%s\n%s", tailtext, g->anon_text);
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
		for (i = 0; i < g->n_db; i++) {
			g->db[i].text = join_lines(g, g->db[i].lines,
			    g->db[i].n, 0);
			if (!(g->db[i].vd->imm & 1)
			    || cg_attr_has(g->db[i].vd, "weak")
			    || cg_attr_has(g->db[i].vd, "used")
			    || cg_attr_has(g->db[i].vd, "alias")) {
				g->db[i].keep = 1;
				texts[n_texts++] = g->db[i].text;
			}
		}
		for (;;) {
			int revived = 0;

			for (r = 0; r < g->n_blk + g->n_db; r++) {
				int k;
				int is_fn = r < g->n_blk;
				const char *nm = is_fn
				    ? g->blk[r].name : g->db[r - g->n_blk].name;
				int *keep = is_fn ? &g->blk[r].keep
				    : &g->db[r - g->n_blk].keep;
				char **txt = is_fn ? &g->blk[r].text
				    : &g->db[r - g->n_blk].text;

				if (*keep) {
					continue;
				}
				for (k = 0; k < n_texts; k++) {
					if (word_in(texts[k], nm)) {
						break;
					}
				}
				if (k == n_texts) {
					continue;
				}
				if (is_fn && g->blk[r].lines == 0) {
					if (!cg_compile_block(g,
					    g->blk[r].fd, &g->blk[r],
					    dsec_n, dsec_s, n_dsec)) {
						return 0;
					}
					*txt = join_lines(g,
					    g->blk[r].lines,
					    g->blk[r].n, 0);
				}
				*keep = 1;
				texts[n_texts++] = *txt;
				revived++;
			}
			if (!revived) {
				break;
			}
		}
	}

	{
		char **sec_done = 0;
		int n_sec_done = 0, sec_done_cap = 0;

		cg_flag_upgrade(g, &sec_done, &n_sec_done, &sec_done_cap);


	/* era tail law: the string pool first (era _str_order, right
	 * after the function blocks), then rodata keeps, ".data", data
	 * keeps, the anon literals, custom sections (flags at FIRST
	 * mention against the SAME _asm_done the function upgrade
	 * produced), ".bss", bss keeps — then the kept function
	 * bodies splice at out[1:]. */
	{
		int si;

		cg_vec_add(c, &g->out, &g->n_out, &g->cap_out,
		    "    .section .rodata");
		for (si = 0; si < g->n_str; si++) {
			char *bytes = cg_fmt(c, "%s:", g->str_lab[si]);
			long bi;

			cg_vec_add(c, &g->out, &g->n_out, &g->cap_out, bytes);
			bytes = blcc_arena_alloc(&c->arena,
			    (size_t)g->str_len[si] * 5 + 8);
			if (bytes != 0) {
				char *q = bytes;

				for (bi = 0; bi < g->str_len[si]; bi++) {
					int w = snprintf(q, 6, "%d,",
					    (unsigned char)g->str_val[si][bi]);

					q += w;
				}
				/* Oracle joins with "," then appends ",0"; an
				 * empty literal therefore emits ".byte ,0" —
				 * gas reads the empty field as a second zero
				 * byte, shifting every later .rodata offset. */
				if (g->str_len[si] == 0)
					*q++ = ',';
				*q++ = '0';
				*q = '\0';
				cg_vec_add(c, &g->out, &g->n_out, &g->cap_out,
				    cg_fmt(c, "    .byte %s", bytes));
			}
		}
	}
	for (i = 0; i < g->n_db; i++) {
		if (g->db[i].keep && g->db[i].bucket == 0) {
			for (j = 0; j < g->db[i].n; j++) {
				cg_vec_add(c, &g->out, &g->n_out,
				    &g->cap_out, g->db[i].lines[j]);
			}
		}
	}
	cg_vec_add(c, &g->out, &g->n_out, &g->cap_out, "    .data");
	for (i = 0; i < g->n_db; i++) {
		if (g->db[i].keep && g->db[i].bucket == 1) {
			for (j = 0; j < g->db[i].n; j++) {
				cg_vec_add(c, &g->out, &g->n_out,
				    &g->cap_out, g->db[i].lines[j]);
			}
		}
	}
	for (i = 0; i < g->n_an; i++) {
		/* the anon block is re-derived from the stored literal
		 * (era _emit_anon at splice time): cheap carrier — the
		 * text was computed pre-fixpoint; rebuild lines here. */
		(void)i;
	}
	{
		/* anons ride the joined text as individual lines */
		char *t = g->anon_text;

		if (t != 0 && t[0] != '\0') {
			char **lines = 0;
			int ln = 0, lc = 0;
			int k = 0;
			char *seg;

			/* split on \n (join_lines(,0) law) */
			{
				char *p2 = t;
				long total = 1;

				(void)k;
				while (*p2 != '\0') {
					if (*p2 == '\n') {
						total++;
					}
					p2++;
				}
				(void)total;
			}
			seg = t;
			for (;;) {
				char *nl = 0;
				char *q = seg;
				char *cut;

				while (*q != '\0') {
					if (*q == '\n') {
						nl = q;
						break;
					}
					q++;
				}
				if (nl == 0) {
					cg_vec_add(c, &lines, &ln, &lc,
					    cg_fmt(c, "%s", seg));
					break;
				}
				*nl = '\0';
				cut = cg_fmt(c, "%s", seg);
				*nl = '\n';
				seg = nl + 1;
				cg_vec_add(c, &lines, &ln, &lc, cut);
			}
			for (k = 0; k < ln; k++) {
				cg_vec_add(c, &g->out, &g->n_out,
				    &g->cap_out, lines[k]);
			}
		}
	/* the string pool rides above (era _str_order). */
	}
	for (i = 0; i < g->n_db; i++) {
		int k, seen = 0;

		if (!g->db[i].keep || g->db[i].bucket != 3) {
			continue;
		}
		for (k = 0; k < n_sec_done; k++) {
			if (strcmp(sec_done[k], g->db[i].sec) == 0) {
				seen = 1;
			}
		}
		cg_vec_add(c, &g->out, &g->n_out, &g->cap_out, seen
		    ? cg_fmt(c, "    .section %s", g->db[i].sec)
		    : cg_fmt(c, "    .section %s,\"%s\"", g->db[i].sec,
		        g->db[i].flags));
		if (!seen) {
			cg_vec_add(c, &sec_done, &n_sec_done,
			    &sec_done_cap, (char *)g->db[i].sec);
		}
		for (j = 0; j < g->db[i].n; j++) {
			cg_vec_add(c, &g->out, &g->n_out,
			    &g->cap_out, g->db[i].lines[j]);
		}
	}
	cg_vec_add(c, &g->out, &g->n_out, &g->cap_out, "    .bss");
	for (i = 0; i < g->n_db; i++) {
		if (g->db[i].keep && g->db[i].bucket == 2) {
			for (j = 0; j < g->db[i].n; j++) {
				cg_vec_add(c, &g->out, &g->n_out,
				    &g->cap_out, g->db[i].lines[j]);
			}
		}
	}

	n_out0 = g->n_out;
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

	}

	cg_weak_drain(g, defname, n_def);

	return join_lines(g, g->out, g->n_out, 1);
}
