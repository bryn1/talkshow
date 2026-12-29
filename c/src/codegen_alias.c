/*
 * c/src/codegen_alias.c — §6 function-alias emission (MC 13792,
 * T11-pre15): the .set ledger, split out of codegen_tu.c (one
 * concern per file; the TU face keeps collect + splice). The oracle
 * law (blcc/codegen/codegen_core.py, aliases loop): the alias
 * symbol is a .set — never a second body. Linkage letters follow
 * EACH symbol's own declaration (static = local, weak = .weak,
 * else .globl); the target must be DEFINED in this TU and the
 * alias name must not also be a definition (gcc rc1 twins).
 */
#include "blcc/blcc.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/types.h"
#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);

/* Emit the collected function aliases into g->out (after the
 * function blocks, before the TOP_ASM verbatim blocks). Returns
 * 0 on a gcc-twin sema error, 1 on success. */
int cg_emit_fn_aliases(BlccCodegen *g, char **an_name, char **an_tgt,
    BlccNode **an_node, int n_an, char **defname, int n_def)
{
	int i, k;

	for (i = 0; i < n_an; i++) {
		BlccNode *an = an_node[i];
		int defined = 0;

		for (k = 0; k < n_def; k++) {
			if (strcmp(defname[k], an_tgt[i]) == 0) {
				defined = 1;
			}
			if (strcmp(defname[k], an_name[i]) == 0) {
				cg_err(g, an, "sema", an_name[i],
				    cg_fmt(g->c, "'%s' cannot be both a "
				        "definition and an 'alias'",
				        an_name[i]));
				return 0;
			}
		}
		if (!defined) {
			cg_err(g, an, "sema", an_name[i],
			    cg_fmt(g->c, "alias target '%s' declared but "
			        "not defined in this TU (§6 twin of "
			        "the gcc error)", an_tgt[i]));
			return 0;
		}
		if (!(an->imm & 1)) {
			cg_vec_add(g->c, &g->out, &g->n_out, &g->cap_out,
			    cg_attr_has(an, "weak")
			        ? cg_fmt(g->c, "    .weak %s", an_name[i])
			        : cg_fmt(g->c, "    .globl %s", an_name[i]));
		}
		cg_vec_add(g->c, &g->out, &g->n_out, &g->cap_out,
		    cg_fmt(g->c, "    .set %s,%s", an_name[i], an_tgt[i]));
	}
	return 1;
}
