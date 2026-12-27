/*
 * c/src/asm_subst_scan.c — template substitution (M8 T7b, MC 13792
 * phase 2 / card 13866; era blcc/asmsub.py _asm_sub ported): %%, %=
 * (ONE id per statement), %N, %[name], %b/%w/%q/%h/%k, %c/%P/%s,
 * %l<label> through cg_label_ref; the _scan scope law (empty
 * constraint list prints raw).
 */

#include "blcc/codegen.h"
#include "blcc/codegen_int.h"
#include "blcc/asm_int.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

char *asm_subst(BlccCodegen *g, const char *tmpl, AsmOp *ops, int nops,
    BlccNode *stmt)
{
	int n_ins = (int)(stmt->imm >> 16 & 0xff);
	int n_clo = (int)(stmt->imm >> 24 & 0xff);
	int n_lab = (int)(stmt->len);
	const char *kids_lab = 0;
	int n_out = (int)(stmt->imm >> 8 & 0xff);
	int scan = nops > 0 || n_clo > 0 || n_lab > 0;
	char *out;
	size_t cap = 256, len = 0;
	int i, j, pct_id = -1;
	(void)kids_lab;

	out = blcc_arena_alloc(&g->c->arena, cap);
	if (out == 0) {
		return 0;
	}
	out[0] = '\0';
	#define EMIT(s) do { size_t _l = strlen(s); \
	    while (len + _l + 1 > cap) { char *_nb; cap *= 2; \
		_nb = blcc_arena_alloc(&g->c->arena, cap); \
		if (_nb == 0) return 0; memcpy(_nb, out, len + 1); out = _nb; } \
	    memcpy(out + len, s, _l + 1); len += _l; } while (0)
	for (i = 0; tmpl[i] != '\0'; i++) {
		char nx = tmpl[i + 1];
		const char *mod = 0;
		int ref_num = -1;
		const char *ref_name = 0;
		AsmOp *o = 0;
		char tmp[64];

		if (tmpl[i] != '%') {
			char ch[2];

			ch[0] = tmpl[i];
			ch[1] = '\0';
			EMIT(ch);
			continue;
		}
		if (nx == '%') {
			EMIT(scan ? "%" : "%%");
			i++;
			continue;
		}
		if (nx == '=') {
			if (pct_id < 0) {
				g->label_n++;
				pct_id = (int)g->label_n;
			}
			snprintf(tmp, sizeof(tmp), ".LL%d", pct_id);
			EMIT(tmp);
			i++;
			continue;
		}
		j = i + 1;
		if (nx == 'b' || nx == 'w' || nx == 'q' || nx == 'h'
		    || nx == 'k' || nx == 'c' || nx == 'n' || nx == 'l'
		    || nx == 'P' || nx == 's') {
			mod = asm_fmt(g, "%c", nx);
			j++;
		}
		if (tmpl[j] == '[') {
			const char *end = strchr(tmpl + j, ']');

			if (end == 0) {
				asm_bad(g, stmt, "%[",
				    "unterminated '[name]' operand reference");
				return 0;
			}
			ref_name = asm_fmt(g, "%.*s", (int)(end - tmpl - j - 1),
			    tmpl + j + 1);
			j = (int)(end - tmpl) + 1;
		} else if (tmpl[j] >= '0' && tmpl[j] <= '9') {
			ref_num = 0;
			while (tmpl[j] >= '0' && tmpl[j] <= '9') {
				ref_num = ref_num * 10 + (tmpl[j] - '0');
				j++;
			}
		} else if (!scan) {
			char ch[3];

			ch[0] = '%';
			ch[1] = nx;
			ch[2] = '\0';
			EMIT(ch);
			i++;
			continue;
		} else {
			char fb[8];

			snprintf(fb, sizeof(fb), "%%%s%c", mod != 0 ? mod : "",
			    tmpl[j]);
			asm_bad(g, stmt, fb,
			    asm_fmt(g, "template escape '%s' is not in the "
			    "§3.5 modifier table (L3: unknown modifier "
			    "LOUD names it)", fb));
			return 0;
		}
		if (mod != 0 && strcmp(mod, "l") == 0) {
			const char *lab;

			if (ref_num >= 0) {
				int li = ref_num - nops;

				if (li < 0 || li >= n_lab) {
					asm_bad(g, stmt, "%l",
				    asm_fmt(g, "%%l%d references no label — "
				    "labels number AFTER the %d operands "
				    "(§3 L5)", ref_num, nops));
					return 0;
				}
				lab = stmt->kids[n_out + n_ins + n_clo + li]->text;
			} else {
				int k;

				lab = 0;
				for (k = 0; k < n_lab; k++) {
					if (strcmp(stmt->kids[n_out + n_ins
					    + n_clo + k]->text, ref_name) == 0) {
						lab = ref_name;
						break;
					}
				}
				if (lab == 0) {
					asm_bad(g, stmt, "%l",
					    "%l names no label");
					return 0;
				}
			}
			{
				const char *r = cg_label_ref(g, stmt, lab);

				if (r == 0) {
					return 0;
				}
				EMIT(r);
			}
			i = j - 1;
			continue;
		}
		if (ref_num >= 0) {
			if (ref_num >= nops) {
				asm_bad(g, stmt, "%0",
				    "% numbers past the operand list");
				return 0;
			}
			o = &ops[ref_num];
		} else {
			int k;

			for (k = 0; k < nops; k++) {
				if (ops[k].node->text != 0
				    && strcmp(ops[k].node->text, ref_name) == 0) {
					o = &ops[k];
					break;
				}
			}
			if (o == 0) {
				asm_bad(g, stmt, ref_name,
				    "template names an undeclared operand");
				return 0;
			}
		}
		if (o->form == 1) { /* mem */
			if (mod != 0 && strcmp(mod, "P") == 0) {
				if (o->mem != 0) {
					EMIT(o->mem);
				} else if (o->ci.cls == 'p') {
					snprintf(tmp, sizeof(tmp), "%%%s", o->reg);
					EMIT(tmp);
				} else {
					snprintf(tmp, sizeof(tmp), "(%%%s)", o->reg);
					EMIT(tmp);
				}
			} else if (mod != 0) {
				asm_bad(g, stmt, "%0",
				    "size/const modifier on a memory operand");
				return 0;
			} else if (o->mem != 0) {
				EMIT(o->mem);
			} else if (o->ci.cls == 'p') {
				snprintf(tmp, sizeof(tmp), "%%%s", o->reg);
				EMIT(tmp);
			} else {
				snprintf(tmp, sizeof(tmp), "(%%%s)", o->reg);
				EMIT(tmp);
			}
			i = j - 1;
			continue;
		}
		if (o->form == 2) { /* imm */
			if (mod != 0 && (strcmp(mod, "b") == 0
			    || strcmp(mod, "w") == 0 || strcmp(mod, "q") == 0
			    || strcmp(mod, "h") == 0 || strcmp(mod, "k") == 0)) {
				asm_bad(g, stmt, "%0",
				    "register size modifier on an immediate");
				return 0;
			}
			if (mod != 0 && strcmp(mod, "l") == 0) {
				asm_bad(g, stmt, "%l", "%l on an immediate");
				return 0;
			}
			if (o->is_sym) {
				char pb[32];

				if (mod != 0 && strcmp(mod, "s") == 0) {
					/* gcc law: %s on imm prints empty */
				} else if (mod != 0 && (strcmp(mod, "c") == 0
				    || strcmp(mod, "P") == 0)) {
					EMIT(asm_fmt(g, "%s%s", o->sym_name,
					    plus_off(pb, sizeof(pb), o->sym_off)));
				} else {
					EMIT(asm_fmt(g, "$%s%s", o->sym_name,
					    plus_off(pb, sizeof(pb), o->sym_off)));
				}
			} else {
				if (mod != 0 && strcmp(mod, "s") == 0) {
					asm_bad(g, stmt, "%s",
					    "%s needs a SYMBOL operand");
					return 0;
				}
				if (mod != 0 && (strcmp(mod, "c") == 0
				    || strcmp(mod, "P") == 0)) {
					snprintf(tmp, sizeof(tmp), "%ld", o->imm);
					EMIT(tmp);
				} else {
					snprintf(tmp, sizeof(tmp), "$%ld", o->imm);
					EMIT(tmp);
				}
			}
			i = j - 1;
			continue;
		}
		/* reg */
		if (mod != 0 && strcmp(mod, "P") == 0) {
			const char *r = asm_reg_name(g, o->reg, 8, 0, stmt);

			if (r == 0) {
				return 0;
			}
			EMIT(r);
		} else if (mod != 0 && (strcmp(mod, "c") == 0
		    || strcmp(mod, "s") == 0 || strcmp(mod, "l") == 0)) {
			asm_bad(g, stmt, "%0",
			    "'%c/%s/%l' needs a constant/symbol/label operand");
			return 0;
		} else {
			long w = o->node->kids[0] != 0
			    ? cg_size(g, cg_expr_ty(g, o->node->kids[0]), stmt)
			    : 8;
			const char *r = asm_reg_name(g, o->reg, w, mod, stmt);

			if (r == 0) {
				return 0;
			}
			EMIT(r);
		}
		i = j - 1;
	}
	return out;
	#undef EMIT
}

