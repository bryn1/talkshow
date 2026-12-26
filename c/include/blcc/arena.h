/*
 * c/include/blcc/arena.h — the fleet's ONE allocation mechanism in C
 * (DESIGN-v2 §4.1; §4.9(b): no heap calls, no dealloc calls — a block
 * lives in its arena until process exit; the arena resets per
 * invocation).
 * §4.1 signatures verbatim; the struct layout is the FOUNDATION row's
 * own concern.
 */
#ifndef BLCC_ARENA_H
#define BLCC_ARENA_H

/* Leaf header (no include of blcc.h — the umbrella needs THIS file
 * first). The §4.9 no-libc law means the LP64 size_t is spelled once,
 * under a shared guard macro, identically everywhere (C11 identical
 * typedef redefinition). */
#ifndef BLCC_SIZE_T
#define BLCC_SIZE_T
typedef unsigned long size_t;
#endif

typedef struct BlccArena {
	char *base; /* caller-owned slab; the caller passes 16-aligned
	           * (T3g law: the §4.9 16-byte typedefs reach the arena
	           * through BlccNode.imm; static slabs are 16-aligned by
	           * the x86-64 psABI for objects >= 16 bytes) */
	char *cur;  /* bump pointer */
	char *end;
} BlccArena;

/* §4.1: exhaustion is an ICE-diag+halt (rc 2 tier), NEVER a null the
 * caller might ignore — see c/src/arena.c for the ported ICE shape. */
void blcc_arena_init(BlccArena *a, void *mem, size_t cap);
void *blcc_arena_alloc(BlccArena *a, size_t n);
char *blcc_arena_strdup(BlccArena *a, const char *s, size_t n);

#endif /* BLCC_ARENA_H */
