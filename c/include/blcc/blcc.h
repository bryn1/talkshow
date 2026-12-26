/*
 * c/include/blcc/blcc.h — FOUNDATION umbrella (DESIGN-v2 §3 FOUNDATION
 * row, §4.1; M8 T2, MC 13792). blcc's own C (§4.9): NO libc include
 * anywhere in this tree, so the LP64 size_t is provided here — an
 * identical typedef redefinition is legal C11, which is what the
 * dev-host gcc build also sees when its furniture includes stddef.
 * Subsystems included in §4.1's order; every .c includes only this
 * umbrella.
 */
#ifndef BLCC_BLCC_H
#define BLCC_BLCC_H

/* The LP64 size_t, spelled once with the arena leaf under one guard
 * macro (the §4.9 no-libc law; identical typedef redefinition is legal
 * C11 where the dev-host furniture also sees stddef). */
#ifndef BLCC_SIZE_T
#define BLCC_SIZE_T
typedef unsigned long size_t;
#endif

#include "arena.h"

/* One context per blcc invocation (the §4.1 struct, members as pinned):
 * the arena is reset-per-invocation, rc + diag_seen are the rc-law
 * 0/2/3 accumulators ported from blcc/driver.py. */
typedef struct BlccCtx {
	BlccArena arena;
	int rc;        /* rc law 0/2/3 (driver.py §8 contract) */
	int diag_seen; /* set by every §8 diagnostic (rc 2 tier marker) */
} BlccCtx;

/* context.c — the lifecycle pinned by the FOUNDATION row: caller owns
 * the memory passed in (§4.9: all storage is the caller's arena or
 * file-static; the compiler never grows the heap). */
void blcc_ctx_init(BlccCtx *c, void *mem, size_t cap);

#include "diagnostic.h"
#include "source.h"
#include "argv.h"

#endif /* BLCC_BLCC_H */
