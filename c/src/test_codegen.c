/*
 * c/src/test_codegen.c — the harness's CODEGEN face: the `cg`
 * differential mode (DESIGN-v2 §3 CODEGEN-TEXT row; MC 13792 phase 2 /
 * card 13844, T6a). One stdin row per translation unit
 *   "C <id> <src>"
 * runs the FULL pipeline (lex → parse_tu → blcc_compile_tu) and prints
 * the asm text verbatim + the `RC <n>` line; §8 lines ride the same
 * stderr re-emit law as the sibling faces (own temp file, mode rows
 * never race). The §8 file face is the era "<input>" (blcc/parse_text
 * default) on every diagnostic tier.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "blcc/blcc.h"
#include "blcc/token.h"
#include "blcc/ast.h"
#include "blcc/parser.h"
#include "blcc/codegen.h"
#include "blcc/harness_int.h"
#include "blcc/parser_int.h"

void mode_cg(void)
{
	static long slab[1 << 21];
	static BlccCtx sc;
	char line[8192];
	char ebuf[4096];
	char epath[] = "/tmp/.blcc_cg_err.tmp";
	int saved_err = dup(2);
	FILE *rd;

	freopen(epath, "w", stderr);

	while (fgets(line, sizeof(line), stdin) != 0) {
		char *id, *src, *sp2;
		char *txt;
		BlccSrc s;
		BlccParser sp;
		BlccNode *tu = 0;
		Tok *toks = 0;
		int n = 0;
		size_t l;

		l = strlen(line);
		while (l > 0 && line[l - 1] == '\n') {
			line[--l] = '\0';
		}
		if (line[0] == '\0' || line[0] == '#' || line[1] != ' ') {
			continue;
		}
		if (line[0] != 'C') {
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
		printf("C %s\n", id);
		fflush(stdout);
		blcc_ctx_init(&sc, slab, sizeof(slab));
		l = strlen(src);
		txt = blcc_arena_alloc(&sc.arena, l + 1);
		if (txt == 0) {
			printf("RC 2\n");
			continue;
		}
		{
			size_t i;

			for (i = 0; i < l; i++) {
				txt[i] = src[i];
			}
			txt[l] = '\0';
		}
		s.text = txt;
		s.len = l;
		s.path = "<input>";
		if (blcc_lex(&sc, &s, &toks, &n) != 0) {
			printf("RC 2\n"); /* the lex §8 line is out */
			continue;
		}
		/* Multi-row face law: the file-scope parse-output vector
		 * pd_g_out (parser_decl_typedef.c) is NOT reset by
		 * blcc_parser_init (which memsets only the parser struct).
		 * A carried pd_g_out_cap re-points it at the PREVIOUS row's
		 * arena memory — stale pointers land in this row's AST. The
		 * single-shot era face never hits it; the differential face
		 * must zero the vector per row. */
		pd_g_out = 0;
		pd_g_out_n = 0;
		pd_g_out_cap = 0;
		blcc_parser_init(&sp, &sc, toks, n, "<input>");
		if (blcc_parse_tu(&sp, &tu) != 0 || tu == 0) {
			printf("RC 2\n");
			continue;
		}
		{
			char *asm_text = blcc_compile_tu(&sc, "<input>", tu);

			if (asm_text == 0) {
				printf("RC 2\n");
				continue;
			}
			printf("%s", asm_text);
		}
		printf("RC 0\n");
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
