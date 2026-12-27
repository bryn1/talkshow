/*
 * reason: C unit harness dispatcher (test-file class, 600-line hygiene
 * cap; ONE C test binary per c/Makefile is the T1 pinned seam — §3
 * C-SKELETON row). HY3 sweep (MC 13792 phase 2 / card 13843) executed the harness
 * split this file's T5-era reason line SCHEDULED: the mode faces moved
 * to test_foundation/test_lexer/test_pp/test_types/test_ser/test_expr/
 * test_decl/test_stmt/test_fold.c, the CHECK law and cross-face externs
 * to c/include/blcc/harness_int.h; the type_layout.c registry split
 * landed in the same sweep (see its row note). THIS file keeps the T1
 * face: the main.o link seam, the pinned version/usage CHECKs, the
 * mode dispatch and the verdict print.
 * Linked against main.o rebuilt with -Dmain=blcc_skel_main (see
 * c/Makefile), so the pinned version face and the usage rc law are
 * checked IN-PROCESS. Its exit code IS the verdict: 0 green, 1 with
 * the FAIL lines printed. `diag` mode emits the §8 pair (pinned
 * byte-exact by tests/test_c_rewrite_foundation.py against the era
 * DiagError oracle) and exits 0; `ice` mode allocates past the arena
 * cap and must HALT: rc 2 with the §4.1 ICE line (never reaches the
 * FAIL print below). The whole harness family is DEV-HOST TEST
 * FURNITURE (T1 law): the family is the only c/ source carrying the
 * libc face (the §4.8 sh_* dev-host definitions live in
 * test_foundation.c now, the T2 link seam unchanged — the product
 * never sees them); none of it links into c/build/blcc and none joins
 * the files.lst self-host manifest, so the product c/ sources stay
 * inside the §4.9 subset because of them.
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

/* The main.o seam (link law: c/Makefile test_main rule). */
const char *blcc_version(void);
int blcc_skel_main(int argc, char **argv);

int fails;

int main(int argc, char **argv)
{
	char *no_args[] = {NULL};
	char *version[] = {"blcc", "--version", NULL};
	char *compile[] = {"blcc", "-c", "x.c", "-o", "x.o", NULL};
	char *dup_version[] = {"blcc", "--version", "--version", NULL};

	if (argc > 1 && strcmp(argv[1], "types") == 0) {
		mode_types();
		return 0; /* the rows on stdout + §8 lines on stderr are it */
	}
	if (argc > 1 && strcmp(argv[1], "expr") == 0) {
		mode_expr();
		return 0; /* the T5b differential rows + §8 lines are it */
	}
	if (argc > 1 && strcmp(argv[1], "decl") == 0) {
		mode_decl();
		return 0; /* the T5c differential rows + §8 lines are it */
	}
	if (argc > 1 && strcmp(argv[1], "stmt") == 0) {
		mode_stmt();
		return 0; /* the T5d differential rows + §8 lines are it */
	}
	if (argc > 1 && strcmp(argv[1], "cg") == 0) {
		mode_cg();
		return 0; /* the T6a differential rows + §8 lines are it */
	}
	if (argc > 1 && strcmp(argv[1], "diag") == 0) {
		static long dslab[64];
		BlccCtx c;
		blcc_ctx_init(&c, dslab, sizeof(dslab));
		emit_diag_pair(&c);
		return 0; /* the pair on stderr is the whole face */
	}
	if (argc > 1 && strcmp(argv[1], "ice") == 0) {
		static long isl[2];
		BlccCtx c;
		halt_mode = 1;
		blcc_ctx_init(&c, isl, sizeof(isl));
		(void)blcc_arena_alloc(&c.arena, 64);
		/* §4.1 halt contract: sh_exit never returns; reaching here
		 * means the halt is broken — fail LOUD, never a false green. */
		printf("FAIL arena did not halt\n");
		return 1;
	}
	if (argc > 2 && strcmp(argv[1], "lex") == 0) { return mode_lex(argv[2]); }
	if (argc > 1 && strcmp(argv[1], "astkinds") == 0) {
		int k;
		for (k = 0; k < BLCC_AST_N; k++) { printf("%s\n", blcc_ast_kind_name(k)); }
		printf("END\n");
		return 0;
	}
	if (argc > 1 && strcmp(argv[1], "astwalk") == 0) {
		static long aslab[8192];
		BlccCtx c;
		blcc_ctx_init(&c, aslab, sizeof(aslab));
		return blcc_ast_walk(build_mirror(&c), walk_print, 0);
	}
	if (argc > 2 && strcmp(argv[1], "pp") == 0)
		return mode_pp(argc, argv, 0);
	if (argc > 2 && strcmp(argv[1], "ppdeps") == 0)
		return mode_pp(argc, argv, 1);
	if (argc > 1 && strcmp(argv[1], "ppdefs") == 0) {
		static char pdsl[1 << 20];
		BlccCtx c;
		blcc_ctx_init(&c, pdsl, sizeof(pdsl));
		return blcc_pp_dump_defs(&c, argc > 2 ? argv[2] : "");
	}

	/* The pinned face — same literal the Python-side baseline test
	 * asserts (tests/test_c_rewrite_baseline.py VERSION_STRING). */
	CHECK(strcmp(blcc_version(), "blcc 0.8.0-c-skeleton") == 0);
	CHECK(strncmp(blcc_version(), "blcc ", 5) == 0);
	/* rc law 0/2/3: --version rc 0; NO compiler stage exists, so
	 * every other invocation is LOUD usage rc 2. */
	CHECK(blcc_skel_main(2, version) == 0);
	CHECK(blcc_skel_main(1, no_args) == 2);
	CHECK(blcc_skel_main(5, compile) == 2);
	CHECK(blcc_skel_main(3, dup_version) == 2);

	/* T2 FOUNDATION (arena ownership, §8 bytes, source offsets, argv). */
	foundation_checks();

	lexer_checks(); /* T3 LEXER-AST in-process legs */
	ast_checks();
	pp_checks(); /* T4 PREPROC in-process legs (the pinned face) */

	if (fails == 0)
		printf("TEST_MAIN-OK\n");
	return fails ? 1 : 0;
}
