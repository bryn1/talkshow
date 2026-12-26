/*
 * c/src/expr_postfix.c — postfix: calls, subscripts, selects, ++/-- (expr_parser.py:366-623) + the call/argument surfaces (628-653) + the row node vector (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/blcc.h"
#include "blcc/token.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/parser_int.h"


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
BlccNode *ep_node_tok(BlccExpr *e, int kind, const Tok *t);
int ep_callable_ty(BlccExpr *e, BlccNode *node);
int ep_twin_measured(BlccNode *ty);
int ep_check_lvalue(BlccExpr *e, BlccNode *node, const Tok *tok,
                       const char *context);
BlccNode *ep_parse_comma_w(BlccExpr *e);
BlccNode *blcc_expr_assign(BlccExpr *e);
int ep_parse_type_args(BlccExpr *e, const Tok *open, NodeVec *out);
BlccNode *ep_fold_offsetof(BlccExpr *e, const Tok *t,
                               const char *name);
BlccNode *ep_fold_gnu_builtin(BlccExpr *e, const Tok *t,
                                  const char *name, const NodeVec *args);
Tok *blcc_ts_expect_punct(BlccExpr *e, const char *phase, const char *text);
Tok *blcc_ts_expect_id(BlccExpr *e, const char *phase);
Tok *blcc_ts_peek(BlccTS *s, int k);
Tok *blcc_ts_next(BlccTS *s);
int blcc_ts_accept_punct(BlccTS *s, const char *text);

extern int strcmp(const char *a, const char *b);

int ep_vec_push(BlccExpr *e, NodeVec *a, BlccNode *nd)
{
	if (a->n == a->cap) {
		int nc = a->cap ? a->cap * 2 : 8, i;
		BlccNode **nv = blcc_arena_alloc(&e->c->arena,
		    (size_t)nc * sizeof(nv[0]));

		if (nv == 0) {
			return 0;                       /* §4.1 ICE halted */
		}
		for (i = 0; i < a->n; i++) {
			nv[i] = a->v[i];
		}
		a->v = nv;
		a->cap = nc;
	}
	a->v[a->n++] = nd;
	return 1;
}

/* ---- call/argument surfaces (628-653, 703-727) -------------------------- */

static int parse_call_args(BlccExpr *e, NodeVec *out)
{
	Tok *t;

	if (blcc_ts_expect_punct(e, "parse", "(") == 0) {
		return 0;
	}
	if (blcc_ts_accept_punct(&e->s, ")")) {
		return 1;
	}
	for (;;) {
		BlccNode *arg;

		t = blcc_ts_peek(&e->s, 0);
		if (t->kind == BLCC_TOK_PUNCT
		    && strcmp(t->text, "...") == 0) {
			LOUDN("sema", t, "...",
			      "'variadic' calls are not in the subset (§5)");
		}
		arg = blcc_expr_assign(e);
		if (arg == 0 || ep_vec_push(e, out, arg) == 0) {
			return 0;
		}
		if (!blcc_ts_accept_punct(&e->s, ",")) {
			break;
		}
	}
	return blcc_ts_expect_punct(e, "parse", ")") != 0;
}

/* ---- postfix: calls, subscripts, selects, ++/-- (366-623) --------------- */

BlccNode *ep_postfix_from(BlccExpr *e, BlccNode *node)
{
	const BlccExprHooks *h = e->h;

	for (;;) {
		Tok *t = blcc_ts_peek(&e->s, 0);
		NodeVec args;
		int i;

		args.v = 0;
		args.n = args.cap = 0;
		if (t->kind != BLCC_TOK_PUNCT) {
			return node;
		}
		if (strcmp(t->text, "(") == 0) {
			BlccNode *callee = node;

			if (node->kind == BLCC_AST_IDENT
			    && strcmp(node->text, "__builtin_va_arg") == 0) {
				BlccNode *a0, *a1;
				Tok *d;

				if (blcc_ts_expect_punct(e, "parse", "(") == 0) {
					return 0;
				}
				a0 = blcc_expr_assign(e);
				if (a0 == 0
				    || blcc_ts_expect_punct(e, "parse", ",") == 0) {
					return 0;
				}
				d = blcc_ts_peek(&e->s, 0);
				if (!(d->kind == BLCC_TOK_KW
				      || (d->kind == BLCC_TOK_ID
				          && h->is_typename(h->ud, d->text)))) {
					/* §2.7: the kernel's u64/spinlock_t/
					 * wait_queue_entry_t crowd is a
					 * typedef-name (the id+is_typename
					 * arm); a variable stays LOUD. */
					LOUDN("sema", t, d->text,
						"'__builtin_va_arg' takes (expression, TYPE) (§2.7)");
				}
				a1 = h->parse_type(h->ud);
				if (a1 == 0
				    || blcc_ts_expect_punct(e, "parse", ")") == 0) {
					return 0;
				}
				node = ep_node_tok(e, BLCC_AST_CALL, t);
				blcc_ast_add(e->c, node, callee);
				blcc_ast_add(e->c, node, a0);
				blcc_ast_add(e->c, node, a1);
				continue;
			}
			if (node->kind == BLCC_AST_IDENT && strcmp(node->text,
			        "__builtin_types_compatible_p") == 0) {
				if (ep_parse_type_args(e, t, &args) == 0) {
					return 0;
				}
				node = ep_node_tok(e, BLCC_AST_CALL, t);
				blcc_ast_add(e->c, node, callee);
				for (i = 0; i < args.n; i++) {
					blcc_ast_add(e->c, node, args.v[i]);
				}
				continue;
			}
			if (node->kind == BLCC_AST_IDENT && strcmp(node->text,
			        "__builtin_constant_p") == 0) {
				int old_cf = e->choose_folded, saw;
				int known;
				long throwaway;

				/* M4 W-AK window: save/reset/restore incl. the
				 * failure path (era `finally` runs on raise). */
				e->choose_folded = 0;
				if (parse_call_args(e, &args) == 0) {
					e->choose_folded = old_cf;
					return 0;
				}
				saw = e->choose_folded;
				e->choose_folded = old_cf || saw;
				if (args.n != 1) {
					LOUDN("sema", t, "__builtin_constant_p",
						"'__builtin_constant_p' takes exactly 1 argument (§2.11)");
				}
				known = args.v[0]->kind == BLCC_AST_STR_LIT
				    || (h->fold_truthy != 0
				        && h->fold_truthy(h->ud, args.v[0],
				                          &throwaway));
				if (!known && saw) {
					/* §2.11×§2.6: the answer HANGS on a
					 * choose arm we could not type —
					 * DEFER, answering neither 0 nor 1. */
					node = ep_node_tok(e, BLCC_AST_BCP_DEFERRED, t);
					blcc_ast_add(e->c, node, args.v[0]);
					continue;
				}
				node = ep_node_tok(e, BLCC_AST_INT_LIT, t);
				node->imm = known;
				node->text = "int";
				continue;
			}
			if (node->kind == BLCC_AST_IDENT && strcmp(node->text,
			        "__builtin_offsetof") == 0) {
				node = ep_fold_offsetof(e, t, node->text);
				if (node == 0) {
					return 0;
				}
				continue;
			}
			if (node->kind == BLCC_AST_IDENT && strcmp(node->text,
			        "__builtin_extract_return_addr") == 0) {
				if (parse_call_args(e, &args) == 0) {
					return 0;
				}
				if (args.n != 1) {
					LOUDN("sema", t, "__builtin_extract_return_addr",
						"'__builtin_extract_return_addr' takes exactly 1 argument (§1 row 19)");
				}
				node = args.v[0];                   /* no-op (x86) */
				continue;
			}
			if (node->kind == BLCC_AST_IDENT && strcmp(node->text,
			        "__builtin_object_size") == 0) {
				long cv, v;

				if (parse_call_args(e, &args) == 0) {
					return 0;
				}
				if (args.n != 2) {
					LOUDN("sema", t, "__builtin_object_size",
						"'__builtin_object_size' takes 2 arguments (§1 row 19)");
				}
				if (h->fold_truthy == 0
				    || !h->fold_truthy(h->ud, args.v[1], &cv)
				    || cv < 0 || cv > 3) {
					LOUDN("sema", args.v[1], node->text,
						"'__builtin_object_size' needs a constant 0..3 type argument (§1 row 19)");
				}
				v = h->objsize != 0 ? h->objsize(h->ud, args.v[0]) : -1;
				node = ep_node_tok(e, BLCC_AST_INT_LIT, t);
				node->imm = v;
				node->text = "unsigned long";
				continue;
			}
			if (node->kind == BLCC_AST_IDENT
			    && (strcmp(node->text, "__builtin_add_overflow") == 0
			        || strcmp(node->text,
			              "__builtin_sub_overflow") == 0
			        || strcmp(node->text,
			              "__builtin_mul_overflow") == 0)) {
				/* §1 row 16 (M4 W1): the family is ONE shape
				 * (§4.9: the spelling add|sub|mul); the era
				 * OVERFLOW_NAMES tuple is EXACT. */
				const char *nm = node->text;
				BlccNode *nd;

				if (parse_call_args(e, &args) == 0) {
					return 0;
				}
				if (args.n != 3) {
					LOUDN("sema", t, nm,
						"'%s' takes exactly 3 arguments (§1 row 16)",
						nm);
				}
				nd = ep_node_tok(e, BLCC_AST_OVERFLOW, t);
				nd->text = blcc_arena_strdup(&e->c->arena,
				    nm + 10, 3);
				blcc_ast_add(e->c, nd, args.v[0]);
				blcc_ast_add(e->c, nd, args.v[1]);
				blcc_ast_add(e->c, nd, args.v[2]);
				node = nd;
				continue;
			}
			if (node->kind == BLCC_AST_IDENT
			    && (strcmp(node->text, "__builtin_expect") == 0
			        || strcmp(node->text,
			              "__builtin_choose_expr") == 0)) {
				int old_cf = e->choose_folded;
				int old_len = e->lenient_calls;
				const char *nm = node->text;
				BlccNode *folded;

				/* M4 W-AK windows (era `finally` on ALL paths):
				 * the choose_folded probe AND the lenient
				 * call window — a DISCARDED choose arm's
				 * unknown callable is never reached. */
				e->choose_folded = 0;
				e->lenient_calls = 1;
				if (parse_call_args(e, &args) == 0) {
					e->lenient_calls = old_len;
					e->choose_folded = old_cf;
					return 0;
				}
				e->lenient_calls = old_len;
				folded = ep_fold_gnu_builtin(e, t, nm, &args);
				if (folded == 0) {
					e->choose_folded = old_cf;
					return 0;
				}
				node = folded;
				continue;
			}
			if (parse_call_args(e, &args) == 0) {
				return 0;
			}
			if (node->kind != BLCC_AST_IDENT) {
				/* M4 W17b {§8-DOOR} (core.c:1562): the
				 * mirror-typed function designator rides
				 * _callable_ty — the gate, not the message,
				 * is the fix. */
				if (!e->lenient_calls && !ep_callable_ty(e, node)) {
					if (ep_twin_measured(h->expr_type(h->ud, node))) {
						LOUDN("sema", t,
							"call",
							"called object is not a 'function' or a 'function pointer' (§8 — gcc rc1 twin)");
					}
					LOUDN("sema", t, "call",
						"called object is not a 'function' or a 'function pointer' (§8 — blcc-only: the light mirror cannot prove this target callable; measured rc1 twins ride the concrete scalar/struct/union/array class only)");
				}
			} else if (!h->callable_known(h->ud, node->text)) {
				if (e->lenient_calls) {
					/* inside a folded choose/bcp arm: the
					 * discarded arm's call is never reached
					 * (the W17b gate stays for real calls). */
					node = ep_node_tok(e, BLCC_AST_CALL, t);
					blcc_ast_add(e->c, node, callee);
					for (i = 0; i < args.n; i++) {
						blcc_ast_add(e->c, node, args.v[i]);
					}
					continue;
				}
				if (h->expr_type(h->ud, node) == 0) {
					LOUDN("sema", t, node->text,
						"no declaration for callable '%s' — not a declared function or §6 builtin",
						node->text);
				}
				if (!ep_callable_ty(e, node)) {
					if (ep_twin_measured(h->expr_type(h->ud, node))) {
						LOUDN("sema", t, node->text,
							"called object '%s' is not a 'function' or a 'function pointer' (§8 — gcc rc1 twin)",
							node->text);
					}
					LOUDN("sema", t, node->text,
						"called object '%s' is not a 'function' or a 'function pointer' (§8 — blcc-only: the declared type is not in the measured rc1-twin class; no oracle claim)",
						node->text);
				}
			}
			node = ep_node_tok(e, BLCC_AST_CALL, t);
			blcc_ast_add(e->c, node, callee);
			for (i = 0; i < args.n; i++) {
				blcc_ast_add(e->c, node, args.v[i]);
			}
			continue;
		}
		if (strcmp(t->text, "[") == 0) {
			BlccNode *index, *nd;

			blcc_ts_next(&e->s);
			index = ep_parse_comma_w(e);             /* the W-G arm:
			 * a[0,1] is the comma's value 1 (gcc rc0,
			 * spinlock.h:117 class) */
			if (index == 0
			    || blcc_ts_expect_punct(e, "parse", "]") == 0) {
				return 0;
			}
			nd = ep_node_tok(e, BLCC_AST_INDEX, t);
			blcc_ast_add(e->c, nd, node);
			blcc_ast_add(e->c, nd, index);
			node = nd;
			continue;
		}
		if (strcmp(t->text, ".") == 0 || strcmp(t->text, "->") == 0) {
			Tok *member = blcc_ts_next(&e->s), *id;
			BlccNode *nd;

			id = blcc_ts_expect_id(e, "parse");
			if (id == 0) {
				return 0;
			}
			(void)member;
			nd = ep_node_tok(e, BLCC_AST_SELECT, t);
			nd->text = id->text;
			nd->imm = t->text[1] == '>' ? 1 : 0;  /* arrow */
			blcc_ast_add(e->c, nd, node);
			node = nd;
			continue;
		}
		if (strcmp(t->text, "++") == 0 || strcmp(t->text, "--") == 0) {
			BlccNode *nd;

			blcc_ts_next(&e->s);
			if (ep_check_lvalue(e, node, t,
			        t->text[0] == '+' ? "'++'" : "'--'") != 0) {
				return 0;
			}
			nd = ep_node_tok(e, BLCC_AST_INCDEC, t);
			nd->text = t->text;
			nd->imm = 0;                          /* postfix */
			blcc_ast_add(e->c, nd, node);
			node = nd;
			continue;
		}
		return node;
	}
}
