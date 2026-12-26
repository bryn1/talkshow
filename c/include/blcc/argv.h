/*
 * c/include/blcc/argv.h — the classified operands of ONE blcc
 * invocation (DESIGN-v2 §4.1). The v2 link_ins field is REMOVED (F2.1 —
 * the era grammar has no -l; driver.py shows zero -l handling). The pp
 * operands (-D/-U/-I/-isystem/-include/-std/-nostdinc/-Wp,) are
 * GRAMMAR-checked here in both joined and separate spellings (the
 * driver.py operand law) but ride §4.3's BlccPpOpts surface, which the
 * T8 driver wires; nothing is silently swallowed — a missing operand is
 * the era LOUD "needs an argument", an unknown flag the era LOUD
 * "unknown flag". (M8 T2, MC 13792.)
 */
#ifndef BLCC_ARGV_H
#define BLCC_ARGV_H

#include "blcc.h"

typedef struct BlccArgv {
	const char **ins; /* ORDERED input list, argv order (F2.1) */
	int n_ins;
	const char *out_path;
	int emit_asm, verbose, pp_only, compile_only, link_static;
} BlccArgv;

/* Mode arity law (§4.1, F2.1 — now signature-backed, no prose):
 *   -E / -c / link-one: n_ins == 1 (0 or >=2 inputs -> rc 2 usage);
 *   --link-static: n_ins >= 1, EVERY entry ends ".o" — a .c/.o mix or
 *     any non-.o input is LOUD rc 2 naming the offending operand;
 *   out_path required by -c and --link-static (link-one keeps the era
 *     shape: -o needed, driver.py:136).
 * Usage errors ride the era channel ("blcc: <problem>\n" + usage on
 * stderr — NOT a §8 diagnostic, diag_seen untouched). rc law 0/2/3:
 * this function answers 0 or 2 only. argv/argc are the OPERANDS (the
 * program name is the driver edge's, T8). */
int blcc_argv_parse(BlccCtx *c, int argc, char **argv, BlccArgv *out);

#endif /* BLCC_ARGV_H */
