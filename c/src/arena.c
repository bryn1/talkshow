/*
 * c/src/arena.c — the bump allocator (DESIGN-v2 §4.1; §4.9(b): the
 * arena is the fleet's only allocation mechanism in C; blocks are never
 * released, the whole arena resets per invocation). M8 T2, MC 13792.
 *
 * Exhaustion contract (§4.1: "ICE-diag+halt"): the §4.1 signatures pin
 * no BlccCtx in the arena, so the ICE line is emitted HERE in the §8
 * shape ported from the blcc/driver.py:288 belt —
 *   `path:0:0: phase: internal compiler error, found 'Type: msg'`
 * — with the engine sentinel "blcc" in the path field (the arena knows
 * no in_path; reading pinned in T2-evidence) and phase "arena". The
 * halt crosses sh_exit (the §4.8 shim law; rc 2 = the ICE tier of the
 * rc law 0/2/3, driver.py). sh_exit NEVER returns in a product build;
 * the return-0 below only exists for the dev-host test stub and can
 * never hand out memory.
 *
 * I/O surface: sh_write/sh_exit (§4.8; prototypes declared locally —
 * c/selfhost/shim.h is the T12 row, the definitions until then are the
 * dev-host test link seam in c/src/test_main.c). Alignment walks
 * pointers (pointer-minus-pointer, the §4.9 ACCEPT row): no
 * int<->pointer casts anywhere (§4.9 integer/pointer law).
 */
#include "blcc/arena.h"

extern long sh_write(long fd, const void *buf, long n);
extern void sh_exit(long code);

static const char arena_ice_line[] =
	"blcc:0:0: arena: internal compiler error, found "
	"'BlccArena: arena exhausted'\n";

#define ARENA_ICE_BYTES (sizeof(arena_ice_line) - 1)

void blcc_arena_init(BlccArena *a, void *mem, size_t cap)
{
	a->base = (char *)mem; /* void* -> object pointer: implicit, no cast */
	a->cur = a->base;
	a->end = a->base + cap;
}

static void arena_ice_halt(void)
{
	sh_write(2, arena_ice_line, (long)ARENA_ICE_BYTES); /* §8 shape, stderr */
	sh_exit(2); /* rc law 0/2/3: ICE = 2 (driver.py belt) */
}

void *blcc_arena_alloc(BlccArena *a, size_t n)
{
	char *p = a->cur;
	long avail;

	/* 16-align by walk: §4.9 ACCEPTs the 16-byte builtin typedefs
	 * (__int128_t/__uint128_t, sizeof 16) and since T3g the BlccNode
	 * literal-value slot IS one (era-exact carriage), so every block
	 * must satisfy C's alignment for 16-wide members; pointers and
	 * the <=8-wide payload types align inside it. */
	while (((p - a->base) & 15) != 0) {
		p++;
	}
	avail = a->end - p;
	if (avail < 0 || avail < (long)n) {
		arena_ice_halt();
		return 0; /* dev-host stub return only; product halts above */
	}
	a->cur = p + (long)n;
	return p;
}

char *blcc_arena_strdup(BlccArena *a, const char *s, size_t n)
{
	char *p = blcc_arena_alloc(a, (size_t)((long)n + 1)); /* +1: NUL */
	long i = 0;

	if (p == 0) {
		return 0; /* ICE already emitted + halted; unreachable live */
	}
	while (i < (long)n) {
		p[i] = s[i];
		i++;
	}
	p[n] = 0;
	return p;
}
