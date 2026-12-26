/*
 * c/src/test_stmt.c — the harness's STMT face: the `stmt`
 * differential mode (T5d + T5e arms; HY3 split of c/src/test_main.c, MC 13792 phase 2 / card 13843).
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "blcc/blcc.h"
#include "blcc/token.h"
#include "blcc/ast.h"
#include "blcc/preprocessor.h"
#include "blcc/types.h"
#include "blcc/parser.h"
#include "blcc/harness_int.h"

/* ---- mode_stmt: the STATEMENT-face differential harness (T5d) ---------
 * The mode_decl session face UNCHANGED (one BlccParser across the whole
 * script, fresh token streams per row) with the two new row kinds: `T`
 * loops parse_block_item to eof (the era statement walk), `U` runs
 * parse_translation_unit once (the externals face). Own stderr temp so
 * the modes never race each other. */
void mode_stmt(void)
{
	static long slab[1 << 20];
	static BlccCtx sc;
	static BlccParser sp;
	char line[4096];
	char ebuf[4096];
	char epath[] = "/tmp/.blcc_stmt_err.tmp";
	int saved_err = dup(2);
	int depth = 0;
	int inited = 0;
	FILE *rd;

	freopen(epath, "w", stderr);

	while (fgets(line, sizeof(line), stdin)) {
		char *id, *src, *sp2;
		char *toks_txt;
		BlccSrc s;
		Tok *toks = 0;
		int n = 0, i;
		size_t l;

		i = 0;
		while (line[i] != '\0' && line[i] != '\n') {
			i++;
		}
		line[i] = '\0';
		if (line[0] == '\0' || line[0] == '#') {
			continue;
		}
		if (!inited) {
			blcc_ctx_init(&sc, slab, sizeof(slab));
			blcc_parser_init(&sp, &sc, 0, 0, "e.c");
			inited = 1;
		}
		if (line[0] == 'S' && line[1] == ' ') {
			if (line[2] == '+') {
				blcc_block_push(&sp);
				depth++;
			} else {
				blcc_block_pop(&sp);
				depth--;
			}
			continue;
		}
		if (line[0] != 'D' && line[0] != 'E' && line[0] != 'T'
		    && line[0] != 'U' && line[0] != 'F' && line[0] != 'M') {
			continue;
		}
		id = line + 2;
		sp2 = id;
		while (*sp2 != '\0' && *sp2 != ' ') {
			sp2++;
		}
		src = "";
		if (*sp2 != '\0') {
			*sp2++ = '\0';
			src = sp2;
		}
		printf("%c %s\n", line[0], id);
		l = strlen(src);
		toks_txt = blcc_arena_alloc(&sc.arena, l + 1);
		if (toks_txt == 0) {
			printf("RC 2\n");
			continue;
		}
		memcpy(toks_txt, src, l);
		toks_txt[l] = '\0';
		s.text = toks_txt;
		s.len = l;
		s.path = "e.c";
		if (blcc_lex(&sc, &s, &toks, &n) != 0) {
			printf("RC 2\n");   /* the lex §8 line is out */
			continue;
		}
		sp.s.toks = toks;
		sp.s.n = n;
		sp.s.i = 0;
		sp.expr.s.toks = toks;
		sp.expr.s.n = n;
		sp.expr.s.i = 0;
		if (line[0] == 'D' || line[0] == 'T') {
			int rc_line = 0;

			for (;;) {
				BlccNode **arr = 0;
				int na = 0;
				int rc, j;
				int before = sp.s.i;

				if (blcc_ts_peek(&sp.s, 0)->kind
				    == BLCC_TOK_EOF) {
					break;
				}
				rc = line[0] == 'D'
				    ? blcc_parse_decl(&sp, depth == 0, &arr,
				    &na)
				    : blcc_parse_block_item(&sp, &arr, &na);
				if (rc != 0) {
					printf("RC 2\n");
					rc_line = 1;
					break;
				}
				for (j = 0; j < na; j++) {
					ser_node(arr[j]);
				}
				if (sp.s.i == before) {
					printf("RC 2\n");   /* safety net */
					rc_line = 1;
					break;
				}
			}
			if (!rc_line) {
				printf("RC 0\n");
			}
			continue;
		}
		if (line[0] == 'U') {
			BlccNode *tu = 0;

			if (blcc_parse_tu(&sp, &tu) != 0) {
				printf("RC 2\n");
				continue;
			}
			ser_node(tu);
			printf("RC 0\n");
			continue;
		}
		/* E/F/M rows: the era expression face rides the SAME
		 * parser. T5e adds F (fold_truthy of the parsed
		 * expression, the FULL era python-int print) and M
		 * (the memfold law through the stub host pinned by
		 * tests/test_c_rewrite_fold.py). */
		{
			BlccNode *node = blcc_expr_comma(&sp.expr);
			Tok *trail;

			if (node == 0) {
				printf("RC 2\n");
				continue;
			}
			trail = blcc_ts_peek(&sp.expr.s, 0);
			if (trail->kind != BLCC_TOK_EOF) {
				blcc_diag(&sc, "parse", "e.c", trail->line,
				    trail->col, trail->text,
				    "expected end of expression");
				printf("RC 2\n");
				continue;
			}
			if (line[0] == 'F') {
				__uint128_t bits;
				int sgn;

				if (blcc_fold_truthy128(&sp, node, &bits,
				    &sgn) == 0) {
					printf("FOLD -\n");
				} else {
					printf("FOLD ");
					print_i128(bits, sgn);
					printf("\n");
				}
				printf("RC 0\n");
				continue;
			}
			if (line[0] == 'M') {
				int defined;
				const char *name;
				BlccMemHost mh;
				int fr;

				defined = src[0] == '1' ? 1 : 0;
				if (node->kind != BLCC_AST_CALL
				    || node->n_kids < 1
				    || node->kids[0]->kind
				    != BLCC_AST_IDENT) {
					printf("CALL ?\n");
					printf("RC 0\n");
					continue;
				}
				name = node->kids[0]->text != 0
				    ? node->kids[0]->text : "";
				if (!blcc_mem_visible(name, defined)) {
					printf("CALL %s\n", name);
					printf("RC 0\n");
					continue;
				}
				memset(&mh, 0, sizeof(mh));
				mh.c = &sc;
				mh.p = &sp;
				mh.path = "e.c";
				fr = blcc_mem_fold(&mh, 0, lit_door, node);
				if (fr < 0) {
					blcc_diag(&sc, "sema", "e.c",
					    mh.err_line, mh.err_col,
					    mh.err_found, "%s",
					    mh.err_msg);
					printf("RC 2\n");
					continue;
				}
				if (fr == 0) {
					printf("CALL %s\n", name);
					printf("RC 0\n");
					continue;
				}
				printf("MEM %s\n", name);
				{
					int k;

					for (k = 0; k < mh.n_lines; k++) {
						printf("%s\n",
						    mh.lines[k]);
					}
				}
				printf("RC 0\n");
				continue;
			}
			ser_node(node);
			printf("RC 0\n");
		}
	}
	fflush(stderr);
	dup2(saved_err, 2);
	close(saved_err);
	rd = fopen(epath, "r");
	if (rd != 0) {
		while (fgets(ebuf, sizeof(ebuf), rd) != 0) {
			fprintf(stderr, "!! DiagError: %s", ebuf);
		}
		fclose(rd);
	}
	fflush(stderr);
}

