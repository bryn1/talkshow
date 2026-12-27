/*
 * c/include/blcc/harness_int.h — the harness row's INTERNAL shared face
 * (DESIGN-v2 §3 C-SKELETON row; HY3 sweep, MC 13792 phase 2 / card 13843): the
 * parser_int.h idiom for the C unit harness split. The CHECK law moved
 * byte-faithful out of c/src/test_main.c; the externs are exactly the
 * names that cross a mode-face file. Test furniture ONLY — no product
 * c/ source includes it, never in the files.lst self-host manifest.
 */
#ifndef BLCC_HARNESS_INT_H
#define BLCC_HARNESS_INT_H

#define CHECK(cond)                                                      \
	do {                                                           \
		if (!(cond)) {                                         \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, \
			       #cond);                               \
			fails++;                                       \
		}                                                      \
	} while (0)

/* Cross-face state (definitions: c/src/test_main.c, c/src/test_foundation.c). */
extern int fails;
extern int halt_mode;
extern char diagcap[];
extern size_t diagcap_n;

/* The mode faces + in-process check legs (definitions named in §3). */
void emit_diag_pair(BlccCtx *c);
void foundation_checks(void);
void lexer_checks(void);
void ast_checks(void);
void pp_checks(void);
int mode_lex(const char *path);
BlccNode *build_mirror(BlccCtx *c);
int walk_print(BlccNode *n, void *ud);
int mode_pp(int argc, char **argv, int deps_mode);
void mode_types(void);
void mode_expr(void);
void mode_decl(void);
void mode_stmt(void);
void mode_cg(void);
void ser_node(BlccNode *n);
void print_i128(__uint128_t bits, int sgn);
long lit_door(void *ud, const BlccNode *n, int *ok);

#endif
