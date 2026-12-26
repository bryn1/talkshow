/*
 * c/src/context.c — the invocation context lifecycle (DESIGN-v2 §4.1
 * FOUNDATION row; M8 T2, MC 13792). One BlccCtx per blcc invocation:
 * the arena resets per invocation (§4.1), rc/diag_seen start at the rc
 * law's success tier. No storage is minted here — the caller owns the
 * memory it passes in (§4.9: growth storage is the caller's arena or
 * file-static, never a hidden heap).
 */
#include "blcc/blcc.h"

void blcc_ctx_init(BlccCtx *c, void *mem, size_t cap)
{
	/* Member-by-member init (the §4.9 struct-assignment law). */
	blcc_arena_init(&c->arena, mem, cap);
	c->rc = 0;
	c->diag_seen = 0;
}
