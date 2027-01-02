/*
 * c/src/expr_arith_light.c — the light TYPE LAW: mint faces + promotion/usual-arith-conversions + the decay/target/field helpers (parser_core.py slice, the mirror the §5 struct checks and the fold ride) (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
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
BlccNode *ep_mint_bty(BlccParser *p, const BlccNode *at,
                          const char *nm);
BlccNode *ep_arith_ty_light(BlccParser *p, const BlccNode *node,
                                BlccNode *left, BlccNode *right);
BlccNode *ep_fn_decay_light(BlccParser *p, const BlccNode *node,
                                BlccNode *ty);
BlccNode *ep_call_target_ret(BlccParser *p, BlccNode *ty);
BlccNode *ep_walk_field_type(BlccParser *p, const char *tag,
                                 const char *field);
BlccSym *blcc_lookup(BlccParser *p, const char *name);
BlccNode **blcc_tag_members(BlccParser *p, const char *ident, int *n);
BlccNode *blcc_unqual(BlccNode *ty);
BlccNode *blcc_expr_type_light(BlccParser *p, const BlccNode *n);
int blcc_is_unsigned_name(const char *nm);
int blcc_type_rank(const char *nm);
int blcc_fold_truthy128(BlccParser *p, const BlccNode *n,
                        __uint128_t *bits, int *sgn);

extern int strcmp(const char *a, const char *b);

BlccNode *ep_mint_bty(BlccParser *p, const BlccNode *at,
                          const char *nm)
{
	BlccNode *t = blcc_ast_new(p->c, BLCC_AST_BUILTIN_TYPE, at->file,
	    at->line, at->col);

	if (t != 0) {
		t->text = nm;
	}
	return t;
}

BlccNode *ep_mint_ptr(BlccParser *p, const BlccNode *at, BlccNode *inner)
{
	BlccNode *t = blcc_ast_new(p->c, BLCC_AST_PTR_TYPE, at->file,
	    at->line, at->col);

	if (t != 0) {
		blcc_ast_add(p->c, t, inner);
	}
	return t;
}

/* _promote_light: §2.2 integer promotion (the narrow scalars name int
 * on LP64); non-narrow and unnamed shapes ride through UNCHANGED. */
BlccNode *blcc_promote_light(BlccParser *p, BlccNode *ty)
{
	static const char *const NARROW[6] = {
		"char", "signed char", "unsigned char", "short",
		"unsigned short", "_Bool"
	};
	int i;

	if (ty != 0 && ty->kind == BLCC_AST_BUILTIN_TYPE && ty->text != 0) {
		for (i = 0; i < 6; i++) {
			if (strcmp(NARROW[i], ty->text) == 0) {
				return ep_mint_bty(p, ty, "int");
			}
		}
	}
	return ty;
}

/* _light_type_view (parser_core.py:1507): the fold-side walk — an
 * untouched node answers the SAME object (zero churn); a wrapper
 * rebuilds ONLY when its inner resolved; an unresolvable inner
 * answers None. The FAM marker survives the ArrayType rebuild. The
 * TYPE_OF form is UNREACHED (§4.9): it answers None, disclosed. */
BlccNode *blcc_light_type_view(BlccParser *p, BlccNode *ty)
{
	BlccNode *inner;

	if (ty == 0) {
		return 0;
	}
	if (ty->kind == BLCC_AST_TYPE_OF && ty->n_kids > 0) {
		/* T11-pre gap 1: materialize through the light mirror; a
		 * cast-site TYPE_OF carries its parse-time resolution. */
		BlccNode *m = blcc_tyof_resolved(ty);

		if (m == 0) {
			m = blcc_expr_type_light(p, ty->kids[0]);
		}

		if ((ty->imm & 1) != 0 && m != 0) {
			/* T11-pre29: __auto_type value conversion. */
			m = blcc_unqual(m);
			if (m->kind == BLCC_AST_ARRAY_TYPE) {
				return ep_mint_ptr(p, ty,
				    blcc_unqual(m->kids[0]));
			}
		}
		return m;
	}
	if (ty->kind == BLCC_AST_QUALIFIED) {
		return blcc_light_type_view(p, ty->kids[0]);
	}
	if (ty->kind == BLCC_AST_PTR_TYPE) {
		inner = blcc_light_type_view(p, ty->kids[0]);
		if (inner == 0) {
			return 0;
		}
		if (inner == ty->kids[0]) {
			return ty;
		}
		return ep_mint_ptr(p, ty, inner);
	}
	if (ty->kind == BLCC_AST_ARRAY_TYPE) {
		inner = blcc_light_type_view(p, ty->kids[0]);
		{
			BlccNode *t;

			if (inner == 0) {
				return 0;
			}
			if (inner == ty->kids[0]) {
				return ty;
			}
			t = blcc_ast_new(p->c, BLCC_AST_ARRAY_TYPE,
			    ty->file, ty->line, ty->col);
			if (t == 0) {
				return 0;
			}
			t->imm = ty->imm;         /* FAM marker rides */
			blcc_ast_add(p->c, t, inner);
			blcc_ast_add(p->c, t, ty->n_kids > 1
			    ? ty->kids[1] : 0);
			return t;
		}
	}
	return ty;
}

/* _uac_name_light (parser_core.py:1647, ONE text two hosts — the
 * mirror's arith arm and the fold's comparison carrier). */
int blcc_uac_name_light(const char *ln, const char *rn, const char **out)
{
	int lr, rr, lu, ru;

	if (ln == 0 || rn == 0) {
		return 0;
	}
	lr = blcc_type_rank(ln);
	rr = blcc_type_rank(rn);
	if (lr < 0 || rr < 0) {
		return 0;
	}
	if (strcmp(ln, rn) == 0) {
		*out = ln;
		return 1;
	}
	lu = blcc_is_unsigned_name(ln);
	ru = blcc_is_unsigned_name(rn);
	if (lu == ru) {
		*out = lr >= rr ? ln : rn;
		return 1;
	}
	if (lu) {
		*out = lr >= rr ? ln : rn;
	} else {
		*out = rr >= lr ? rn : ln;
	}
	return 1;
}

/* _arith_ty_light (parser_core.py:1606): comparisons/logicals answer
 * int; a shift takes its promoted LEFT alone; the arithmetic and
 * bitwise seven take the §2.2 UAC over promoted operands. fp/void/
 * untypeable: None, never a lie. */
BlccNode *ep_arith_ty_light(BlccParser *p, const BlccNode *node,
                                BlccNode *left, BlccNode *right)
{
	static const char *const SEVEN[7] = { "+", "-", "*", "/", "%",
	                                      "&", "|" };
	int i;
	BlccNode *lt, *rt;
	const char *nm = 0;

	if (node->text != 0 && (strcmp(node->text, "==") == 0
	    || strcmp(node->text, "!=") == 0
	    || strcmp(node->text, "<") == 0
	    || strcmp(node->text, "<=") == 0
	    || strcmp(node->text, ">") == 0
	    || strcmp(node->text, ">=") == 0
	    || strcmp(node->text, "&&") == 0
	    || strcmp(node->text, "||") == 0)) {
		return ep_mint_bty(p, node, "int");
	}
	if (node->text == 0) {
		return 0;
	}
	if (strcmp(node->text, "<<") == 0 || strcmp(node->text, ">>") == 0) {
		if (left == 0 || left->kind != BLCC_AST_BUILTIN_TYPE
		    || left->text == 0) {
			return 0;
		}
		lt = blcc_promote_light(p, left);
		if (lt->text == 0 || blcc_type_rank(lt->text) < 0) {
			return 0;
		}
		return lt;
	}
	{
		int known = strcmp(node->text, "^") == 0;

		for (i = 0; i < 7; i++) {
			if (strcmp(SEVEN[i], node->text) == 0) {
				known = 1;
			}
		}
		if (!known) {
			return 0;
		}
	}
	if (left == 0 || right == 0
	    || left->kind != BLCC_AST_BUILTIN_TYPE
	    || right->kind != BLCC_AST_BUILTIN_TYPE) {
		return 0;
	}
	lt = blcc_promote_light(p, left);
	rt = blcc_promote_light(p, right);
	if (lt->text == 0 || rt->text == 0
	    || blcc_type_rank(lt->text) < 0
	    || blcc_type_rank(rt->text) < 0) {
		return 0;
	}
	if (blcc_uac_name_light(lt->text, rt->text, &nm) == 0) {
		return 0;
	}
	return ep_mint_bty(p, node, nm);
}

/* _fn_decay_light (parser_core.py:1135): the arith VALUE view — an
 * operand already typed rides UNCHANGED; a None Ident naming a known
 * fn takes its declarator FuncType; a raw FuncType mints its
 * Ptr(FuncType) (C 6.7.6.3p7). */
BlccNode *ep_fn_decay_light(BlccParser *p, const BlccNode *node,
                                BlccNode *ty)
{
	if (ty == 0 && node != 0 && node->kind == BLCC_AST_IDENT) {
		BlccSym *sym = blcc_lookup(p, node->text);

		if (sym != 0 && sym->kind == BLCC_SYM_FN
		    && sym->fty != 0
		    && sym->fty->kind == BLCC_AST_FUNC_TYPE) {
			ty = sym->fty;
		}
	}
	if (ty != 0 && ty->kind == BLCC_AST_FUNC_TYPE) {
		return ep_mint_ptr(p, ty, ty);
	}
	return ty;
}

/* ep_call_target_ret (blcc/types/ep_call_target_ret.py — ONE home): the
 * callee DECAYS (array/func → Ptr), and Ptr(Func) answers the target's
 * return. Every other shape answers None — each caller keeps its own
 * refusal sentence. */
BlccNode *ep_call_target_ret(BlccParser *p, BlccNode *ty)
{
	if (ty != 0 && (ty->kind == BLCC_AST_ARRAY_TYPE
	    || ty->kind == BLCC_AST_FUNC_TYPE)) {
		ty = ep_mint_ptr(p, ty, ty);
	}
	if (ty != 0 && ty->kind == BLCC_AST_PTR_TYPE
	    && ty->kids[0] != 0
	    && ty->kids[0]->kind == BLCC_AST_FUNC_TYPE) {
		return ty->kids[0]->kids[0];
	}
	return 0;
}

/* the walk_fields twin (blcc/types/walk_fields.py): flat (name, type)
 * with anonymous nested members PROMOTED; named bitfields carry their
 * UNIT type; an anonymous bitfield contributes NO name. */
BlccNode *ep_walk_field_type(BlccParser *p, const char *tag,
                                 const char *field)
{
	int n;
	BlccNode **ms = blcc_tag_members(p, tag, &n);
	int i;

	if (ms == 0 || n == -1) {
		return 0;
	}
	for (i = 0; i < n; i++) {
		BlccNode *m = ms[i];

		if (m->text != 0) {
			if (strcmp(m->text, field) == 0) {
				return m->kids[0];
			}
			continue;
		}
		if (m->imm > 0) {
			continue;      /* anonymous bitfield: no name */
		}
		if (m->kids[0] != 0 && m->kids[0]->kind == BLCC_AST_STRUCT_TYPE) {
			BlccNode *got = ep_walk_field_type(p,
			    m->kids[0]->text, field);

			if (got != 0) {
				return got;
			}
		}
	}
	return 0;
}

int ep_light_null_ptr_const(BlccParser *p, const BlccNode *node)
{
	__uint128_t bits;
	int sgn;

	return blcc_fold_truthy128(p, node, &bits, &sgn) != 0 && bits == 0;
}

const char *ep_light_ptr_key(BlccParser *p, BlccNode *ty)
{
	(void)p;
	ty = blcc_unqual(ty);
	if (ty == 0) {
		return 0;
	}
	if (ty->kind == BLCC_AST_BUILTIN_TYPE) {
		return ty->text;
	}
	if (ty->kind == BLCC_AST_STRUCT_TYPE) {
		return ty->text;
	}
	return 0;
}
