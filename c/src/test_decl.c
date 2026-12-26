/*
 * c/src/test_decl.c — the harness's DECL face: the `decl`
 * differential mode (T5c; HY3 split of c/src/test_main.c, MC 13792 phase 2 / card 13843).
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

/* ---- mode_decl: the declaration-face differential harness (T5c) --------
 * ONE BlccParser lives across the WHOLE script (the era oracle keeps one
 * Parser: typedefs, tags, the fn ledger and enum constants persist);
 * every D/E line feeds a FRESH token stream into BOTH the parser stream
 * and the expression stream (era `p.expr.s = p.s`: ONE stream). */
void mode_decl(void)
{
	static long slab[1 << 20];
	static BlccCtx dc;
	static BlccParser dp;
	char line[4096];
	char ebuf[4096];
	char epath[] = "/tmp/.blcc_decl_err.tmp";
	int saved_err = dup(2);
	int depth = 0;
	int inited = 0;
	FILE *rd;

	/* The T5c oracle contract restates every §8 raise as the era
	 * exception row "!! DiagError: <line>": the §8 bytes route to a
	 * temp file and get the pinned prefix on the way out. */
	freopen(epath, "w", stderr);

	while (fgets(line, sizeof(line), stdin)) {
		char *id, *src, *sp;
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
			blcc_ctx_init(&dc, slab, sizeof(slab));
			blcc_parser_init(&dp, &dc, 0, 0, "e.c");
			inited = 1;
		}
		if (line[0] == 'S' && line[1] == ' ') {
			if (line[2] == '+') {
				blcc_block_push(&dp);
				depth++;
			} else {
				blcc_block_pop(&dp);
				depth--;
			}
			continue;
		}
		if (line[0] != 'D' && line[0] != 'E') {
			continue;
		}
		id = line + 2;
		sp = id;
		while (*sp != '\0' && *sp != ' ') {
			sp++;
		}
		src = "";
		if (*sp != '\0') {
			*sp++ = '\0';
			src = sp;
		}
		printf("%c %s\n", line[0], id);
		l = strlen(src);
		toks_txt = blcc_arena_alloc(&dc.arena, l + 1);
		if (toks_txt == 0) {
			printf("RC 2\n");
			continue;
		}
		memcpy(toks_txt, src, l);
		toks_txt[l] = '\0';
		s.text = toks_txt;
		s.len = l;
		s.path = "e.c";
		if (blcc_lex(&dc, &s, &toks, &n) != 0) {
			printf("RC 2\n");   /* the lex §8 line is out */
			continue;
		}
		dp.s.toks = toks;
		dp.s.n = n;
		dp.s.i = 0;
		dp.expr.s.toks = toks;
		dp.expr.s.n = n;
		dp.expr.s.i = 0;
		if (line[0] == 'D') {
			/* the statement-walker role: loop parse_decl
			 * until the stream sits at eof (mirrors the era
			 * walk). */
			int rc_line = 0;

			for (;;) {
				BlccNode **arr = 0;
				int na = 0;
				int rc, j;
				int before = dp.s.i;

				if (blcc_ts_peek(&dp.s, 0)->kind
				    == BLCC_TOK_EOF) {
					break;
				}
				rc = blcc_parse_decl(&dp, depth == 0, &arr,
				    &na);
				if (rc != 0) {
					printf("RC 2\n");
					rc_line = 1;
					break;
				}
				for (j = 0; j < na; j++) {
					ser_node(arr[j]);
				}
				if (dp.s.i == before) {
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
		/* E row: the era expression face rides the SAME parser */
		{
			BlccNode *node = blcc_expr_comma(&dp.expr);
			Tok *trail;

			if (node == 0) {
				printf("RC 2\n");
				continue;
			}
			trail = blcc_ts_peek(&dp.expr.s, 0);
			if (trail->kind != BLCC_TOK_EOF) {
				blcc_diag(&dc, "parse", "e.c", trail->line,
				    trail->col, trail->text,
				    "expected end of expression");
				printf("RC 2\n");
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

