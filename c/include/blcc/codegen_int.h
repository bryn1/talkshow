/*
 * c/include/blcc/codegen_int.h — the INTERNAL faces shared across the
 * T6a codegen files (card 13844). codegen.h carries the public face;
 * these are the emitted-text scanners the TU face and the prologue
 * emitter share (the split's seams). Arena-owned, single-threaded.
 */
#ifndef BLCC_CODEGEN_INT_H
#define BLCC_CODEGEN_INT_H

#include "blcc/codegen.h"

/* The internal ICE trip (era assert posture): §8 asm-phase line,
 * then the harness sh_exit(2) (the TEST face may return; the product
 * face never does). */
void cg_panic(const char *what);

/* The frame highwater over EMITTED bytes (era _emitted_rbp_highwater):
 * max magnitude of the -N(%rbp) displacements the body emitted. */
long rbp_highwater(char **lines, int n);

/* Whole-word membership (era's \\b law: `_` is a word character, so a
 * minted .Lep_<fn>_1 stem never answers for <fn>). */
int word_in(const char *text, const char *name);

/* Section FIRST-mention memory (flags at first, plain after). */
int sec_seen_p(BlccCodegen *g, const char *s);

/* The weak-decl drain's ref law: a name survives the drain only with a
 * boundary OUTSIDE the quote regions (strip_quotes feeds this). */
int weak_ref_in(const char *text, const char *name);
char *strip_quotes(BlccCodegen *g, char **lines, int n);

/* Section FIRST-mention memory (flags at first, plain after). */
int sec_seen_p(BlccCodegen *g, const char *s);

/* The weak-decl drain: appends `.weak name` lines for extern weak
 * decls with no definition and a live-text reference. */
void cg_weak_drain(BlccCodegen *g, char **defname, int n_def);

/* The io_delay flag upgrade over g->blk (survivors in declaration
 * order; mutates each survivor's first line in place). */
void cg_flag_upgrade(BlccCodegen *g);

/* Join a line vector with '\n' (trail adds the era trailing newline). */
char *join_lines(BlccCodegen *g, char **lines, int n, int trail);

#endif /* BLCC_CODEGEN_INT_H */
