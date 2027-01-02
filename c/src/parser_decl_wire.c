/*
 * c/src/parser_decl_wire.c — the hook wiring face: blcc_parser_wire + the era-parser hook closures + the block doors (the statement walker's seam; S lines ride it) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/parser.h"
#include "blcc/parser_int.h"

/* row token faces (macro text copied verbatim from parser_stmt.c). */
#define AT_TS(s, txt) blcc_ts_at_punct(&(s)->s, txt)
#define NEXT() blcc_ts_next(&p->s)
#define PEEK() blcc_ts_peek(&p->s, 0)
#define PEEKK(k) blcc_ts_peek(&p->s, k)
#define PEEK1() blcc_ts_peek(&p->s, 1)
#define AT_P(txt) blcc_ts_at_punct(&p->s, txt)
#define ACC_P(txt) blcc_ts_accept_punct(&p->s, txt)
#define IS_KW(t, s) ((t)->kind == BLCC_TOK_KW && strcmp((t)->text, s) == 0)
#define AT_KW(s) IS_KW(PEEK(), s)


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
BlccNode *blcc_expr_type_light(BlccParser *p, const BlccNode *node);
int blcc_is_typename(BlccParser *p, const char *name);
int blcc_callable_known(BlccParser *p, const char *name);
int blcc_scope_push(BlccParser *p);
void blcc_scope_pop(BlccParser *p);
int blcc_vol_final_host(void *ud, const BlccNode *n);
BlccNode *blcc_stmt_expr_host(void *ud, const Tok *open);
int blcc_fold_truthy(BlccParser *p, const BlccNode *n, long *out);
BlccNode *blcc_resolve_offsetof(void *ud, BlccNode *ty,
                                const BlccOffItem *items, int n_items,
                                const Tok *at);
long blcc_resolve_objsize(void *ud, BlccNode *e);
void pd_sync_push(BlccParser *p);
void pd_sync_pull(BlccParser *p);
BlccNode *pd_parse_type_cast(BlccParser *p);
BlccNode *pd_parse_initializer(BlccParser *p);
BlccNode *pd_norm_init_c(BlccParser *p, BlccNode *ty_in,
                             BlccNode *init_in, const Tok *at, int lit);
void blcc_parser_wire(BlccParser *p);

extern void *memset(void *d, int c, size_t n);

/* the hooks face (no-sink posture identical to the cast TYPE face). */
static BlccNode *hook_parse_type(void *ud)
{
	BlccParser *p = (BlccParser *)ud;
	BlccNode *n;

	pd_sync_pull(p);                    /* ride the expression cursor */
	n = pd_parse_type_cast(p);
	pd_sync_push(p);
	return n;
}

static BlccNode *hook_parse_type_cast(void *ud)
{
	BlccParser *p = (BlccParser *)ud;
	BlccNode *n;
	int old = p->keep_typeof;

	p->keep_typeof = 1;
	pd_sync_pull(p);                    /* ride the expression cursor */
	n = pd_parse_type_cast(p);
	pd_sync_push(p);
	p->keep_typeof = old;
	return n;
}

/* the LIT door: the ExprParser compound-literal injection. */
static BlccNode *norm_init_lit_hook(void *ud, BlccNode *ty, BlccNode *init,
                                    const Tok *at)
{
	return pd_norm_init_c((BlccParser *)ud, ty, init, at, 1);
}

/* ---- block doors (the statement walker's seam; S lines ride it) --------- */

int blcc_block_push(BlccParser *p)
{
	if (!blcc_scope_push(p)) {
		return 0;
	}
	if (p->n_tag_scopes >= 24) {
		return 0;
	}
	memset(&p->tag_scopes[p->n_tag_scopes], 0, sizeof(BlccScope));
	p->n_tag_scopes++;
	return 1;
}

void blcc_block_pop(BlccParser *p)
{
	p->n_tag_scopes--;
	blcc_scope_pop(p);
}

/* ---- the hook wiring ----------------------------------------------------- */

static int hook_is_typename(void *ud, const char *name)
{
	return blcc_is_typename((BlccParser *)ud, name);
}

static int hook_callable_known(void *ud, const char *name)
{
	return blcc_callable_known((BlccParser *)ud, name);
}

static BlccNode *hook_expr_type(void *ud, const BlccNode *e)
{
	/* T5e: the FULL light mirror (the era parser_core.expr_type port,
	 * c/src/expr_parser.c) replaces the T5c "no view" trim — the
	 * fold's carrier traffic (cast targets, cond typing, the
	 * __builtin_types_compatible_p arms) rides it; every shape it
	 * cannot type still answers the era None (the §2.12 safe
	 * direction UNMOVED; the rewrite gates re-run BY NAME). */
	return blcc_expr_type_light((BlccParser *)ud, e);
}

static int hook_fold_truthy(void *ud, const BlccNode *n, long *out)
{
	return blcc_fold_truthy((BlccParser *)ud, n, out);
}

static BlccNode *hook_parse_init(void *ud)
{
	BlccParser *p = (BlccParser *)ud;
	BlccNode *n;

	pd_sync_pull(p);
	n = pd_parse_initializer(p);
	pd_sync_push(p);
	return n;
}

void blcc_parser_wire(BlccParser *p)
{
	p->hooks.ud = p;
	p->hooks.is_typename = hook_is_typename;
	p->hooks.parse_type = hook_parse_type;
	p->hooks.parse_type_cast = hook_parse_type_cast;
	p->hooks.callable_known = hook_callable_known;
	p->hooks.expr_type = hook_expr_type;
	p->hooks.parse_stmt_expr = blcc_stmt_expr_host;
	p->hooks.fold_truthy = hook_fold_truthy;
	p->hooks.fold_offset = blcc_resolve_offsetof;   /* §2.13: the era
	                                 * resolver, parser_core.py port */
	p->hooks.parse_init = hook_parse_init;
	p->hooks.norm_init = norm_init_lit_hook;
	p->hooks.objsize = blcc_resolve_objsize;   /* §2.17g W21g law */
	p->hooks.volatile_final = blcc_vol_final_host;
}
