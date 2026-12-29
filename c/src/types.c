/*
 * c/src/types.c — type identity: the scalar table, constructors, the
 * scalar-class predicates, _decay and the size/align walks (DESIGN-v2
 * §4.4; M8 T5a, MC 13792). Ported surface: blcc/types/sizes.py (the
 * TYPE_SIZE family, UNSIGNED_NAMES, _RANK, _UNSIGNED_OF, I128_NAMES),
 * type_map.py:152-194 (_size, arm order pinned: element size LOUDs
 * BEFORE the length walls and the FAM arm — the oracle's own line
 * order 174-185) and :1243-1303 (_align_impl; the struct arm delegates
 * to type_layout.c), :1305-1312 (_decay), the parser_core.py:52-54
 * predefined typedef pair. §4.9: no libc beyond the §4.9(b) pair
 * (declared below); no node rewriting (the era untype REWRAPS
 * Ptr/Array; identity is never observed through size/align — disclosed
 * in the header + evidence); the what()-named _size fallback exists
 * for exhaustiveness, every BLCC_TY_* kind has its own arm above it.
 */
#include "blcc/types.h"

/* §4.9(b) usable library: the blob-provided pair, declared locally like
 * every other c/ consumer (argv.c:35-36 idiom). */
extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);

/* blcc/types/sizes.py TYPE_SIZE, order-pinned (sizes.py:7-21). The two
 * 128-bit rows ride the M4 W-B measurement (sizeof/alignof 16/16). */
static const char *const BUILTIN_NAME[BLCC_BUILTIN_N] = {
	"char", "signed char", "unsigned char", "short", "unsigned short",
	"int", "unsigned int", "long", "unsigned long", "long long",
	"unsigned long long", "__int128", "unsigned __int128",
	"float", "double", "_Bool", "void"
};
static const unsigned char BUILTIN_SIZE[BLCC_BUILTIN_N] = {
	1, 1, 1, 2, 2, 4, 4, 8, 8, 8, 8, 16, 16, 4, 8, 1, 0
};
/* _RANK (sizes.py:27-28): the arithmetic-conversion ladder, 128-bit
 * ABOVE long long; -1 spells the era _RANK.get(name) == None. */
static const signed char BUILTIN_RANK[BLCC_BUILTIN_N] = {
	-1, -1, -1, -1, -1, 1, 1, 2, 2, 3, 3, 4, 4, -1, -1, -1, -1
};
/* UNSIGNED_NAMES (sizes.py:23-25) and _UNSIGNED_OF (sizes.py:29-31);
 * -1 / 0 = the era .get() miss (unsigned types have no successor). */
static const unsigned char BUILTIN_UNSIGN[BLCC_BUILTIN_N] = {
	0, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 0, 0, 0
};
static const signed char BUILTIN_UOF[BLCC_BUILTIN_N] = {
	-1, -1, -1, -1, -1, 6, -1, 8, -1, 10, -1, 12, -1, -1, -1, -1, -1
};
/* I128_NAMES (sizes.py:33): the 128-bit class, one membership test. */
static const unsigned char BUILTIN_I128[BLCC_BUILTIN_N] = {
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0
};

int blcc_ty_builtin_id(const char *name)
{
	int i;

	for (i = 0; i < BLCC_BUILTIN_N; i++) {
		if (strcmp(name, BUILTIN_NAME[i]) == 0) {
			return i;
		}
	}
	return -1;
}

const char *blcc_ty_builtin_name(int bid)
{
	if (bid < 0 || bid >= BLCC_BUILTIN_N) {
		return 0;
	}
	return BUILTIN_NAME[bid];
}

long blcc_ty_builtin_size(int bid)
{
	return (long)BUILTIN_SIZE[bid];
}

/* ---- construction ------------------------------------------------------- */

static BlccTy *ty_new(BlccCtx *c, int kind, const char *file, int line,
                      int col)
{
	BlccTy *t = blcc_arena_alloc(&c->arena, sizeof(BlccTy));

	if (t == 0) {
		return 0; /* the §4.1 ICE already emitted + halted */
	}
	t->kind = kind;
	t->file = file;
	t->line = line;
	t->col = col;
	t->bid = -1;
	t->inner = 0;
	t->len = 0;
	t->arrkind = BLCC_ARR_OK;
	t->tag = 0;
	t->is_union = 0;
	return t;
}

BlccTy *blcc_ty_builtin(BlccCtx *c, int bid, const char *file, int line,
                        int col)
{
	BlccTy *t = ty_new(c, BLCC_TY_BUILTIN, file, line, col);

	if (t != 0) {
		t->bid = bid;
	}
	return t;
}

BlccTy *blcc_ty_ptr(BlccCtx *c, const BlccTy *inner, const char *file,
                    int line, int col)
{
	BlccTy *t = ty_new(c, BLCC_TY_PTR, file, line, col);

	if (t != 0) {
		t->inner = inner;
	}
	return t;
}

BlccTy *blcc_ty_array(BlccCtx *c, const BlccTy *inner, long len, int arrkind,
                      const char *file, int line, int col)
{
	BlccTy *t = ty_new(c, BLCC_TY_ARRAY, file, line, col);

	if (t != 0) {
		t->inner = inner;
		t->len = len;
		t->arrkind = arrkind;
	}
	return t;
}

BlccTy *blcc_ty_func(BlccCtx *c, const BlccTy *ret, const char *file,
                     int line, int col)
{
	BlccTy *t = ty_new(c, BLCC_TY_FUNC, file, line, col);

	if (t != 0) {
		t->inner = ret;
	}
	return t;
}

BlccTy *blcc_ty_qual(BlccCtx *c, const BlccTy *inner, const char *file,
                     int line, int col)
{
	BlccTy *t = ty_new(c, BLCC_TY_QUAL, file, line, col);

	if (t != 0) {
		t->inner = inner;
	}
	return t;
}

BlccTy *blcc_ty_view(BlccCtx *c, const char *tag, int is_union,
                     const char *file, int line, int col)
{
	BlccTy *t = ty_new(c, BLCC_TY_STRUCT, file, line, col);

	if (t != 0) {
		t->tag = tag;
		t->is_union = is_union;
	}
	return t;
}

/* parser_core.py:52-54 (M4 W-B): gcc's x86-64 BUILTIN TYPEDEFS, the same
 * §2.7 mechanism as __builtin_va_list (which is NOT here: the va_list
 * record is the predef module's, arriving with the parser surface). */
BlccTy *blcc_ty_predef_typedef(BlccCtx *c, const char *name,
                               const char *file, int line, int col)
{
	if (strcmp(name, "__int128_t") == 0) {
		return blcc_ty_builtin(c, BLCC_B_I128, file, line, col);
	}
	if (strcmp(name, "__uint128_t") == 0) {
		return blcc_ty_builtin(c, BLCC_B_U128, file, line, col);
	}
	return 0;
}

const BlccTy *blcc_ty_decay(BlccCtx *c, const BlccTy *ty)
{
	if (ty->kind == BLCC_TY_ARRAY) {
		/* era _decay: ArrayType -> Ptr(inner) (element), NOT
		 * ptr(array) — the element law every decayed read rides. */
		return blcc_ty_ptr(c, ty->inner, ty->file, ty->line, ty->col);
	}
	if (ty->kind == BLCC_TY_FUNC) {
		return blcc_ty_ptr(c, ty, ty->file, ty->line, ty->col);
	}
	return ty; /* the era `return ty` — the node itself, identity kept */
}

/* ---- scalar-class predicates ---------------------------------------------- */

int blcc_ty_is_unsigned(const BlccTy *ty)
{
	if (ty->kind != BLCC_TY_BUILTIN) {
		return 0; /* is_unsigned.py: isinstance(BuiltinType) AND table */
	}
	return (int)BUILTIN_UNSIGN[ty->bid];
}

int blcc_ty_is_i128(const BlccTy *ty)
{
	if (ty->kind != BLCC_TY_BUILTIN) {
		return 0;
	}
	return (int)BUILTIN_I128[ty->bid];
}

int blcc_ty_rank(const BlccTy *ty)
{
	if (ty->kind != BLCC_TY_BUILTIN) {
		return -1; /* _RANK.get() misses every non-builtin */
	}
	return (int)BUILTIN_RANK[ty->bid];
}

const char *blcc_ty_unsigned_of(const BlccTy *ty)
{
	if (ty->kind != BLCC_TY_BUILTIN || BUILTIN_UOF[ty->bid] < 0) {
		return 0;
	}
	return BUILTIN_NAME[BUILTIN_UOF[ty->bid]];
}

/* ---- the size walk (type_map.py:152-194) --------------------------------- */

/* str(n) for the _arrlen found-strings: walks into the caller's buffer. */
static const char *dec(long v, char *buf, size_t cap)
{
	char tmp[24];
	int i = 0, j = 0;
	unsigned long u = (unsigned long)v;

	if (v < 0) {
		u = (unsigned long)(-(v + 1)) + 1UL;
		buf[j++] = '-';
	}
	do {
		tmp[i++] = (char)('0' + (int)(u % 10UL));
		u /= 10UL;
	} while (u != 0);
	while (i > 0 && (size_t)j < cap - 1) {
		buf[j++] = tmp[--i];
	}
	buf[j] = '\0';
	return buf;
}

/* what()-style construct naming (blcc/types/what.py TYPE arms) for the
 * exhaustiveness fallback; the per-kind arms above make it unreachable. */
static const char *ty_what(BlccCtx *c, const BlccTy *ty)
{
	switch (ty->kind) {
	case BLCC_TY_PTR:
		return "pointer";
	case BLCC_TY_ARRAY:
		return "array";
	case BLCC_TY_FUNC:
		return "function";
	case BLCC_TY_BUILTIN:
		return BUILTIN_NAME[ty->bid];
	case BLCC_TY_STRUCT: {
		static const char pre[] = "struct ";
		const char *p = ty->tag; /* the node pointer is never moved */
		size_t lp = strlen(pre), lt = strlen(p), i;
		char *s = blcc_arena_alloc(&c->arena, lp + lt + 1);

		if (s == 0) {
			return "construct"; /* §4.1 ICE already halted */
		}
		for (i = 0; i < lp; i++) {
			*s++ = pre[i];
		}
		while (*p != '\0') {
			*s++ = *p++;
		}
		*s = '\0';
		return s;
	}
	default:
		return "construct";
	}
}

long blcc_ty_size(BlccTyMap *tm, const BlccTy *ty, const BlccTy *at)
{
	BlccCtx *c = tm->c;
	const BlccTy *q = at ? at : ty; /* era `at or self.tu`: with no
	    * BlccTu until T5c, the queried node carries the §8 position */
	long esz;
	char nbuf[24];

	switch (ty->kind) {
	case BLCC_TY_QUAL: /* the untype walk: layout ignores qualifiers */
		return blcc_ty_size(tm, ty->inner, q);
	case BLCC_TY_BUILTIN:
		/* M4 W-K (MC 12663): GNU sizeof(void) is 1 (the void-arithmetic
		 * scale) — the §4 wall is DEAD in the era law. */
		if (ty->bid == BLCC_B_VOID) {
			return 1;
		}
		return (long)BUILTIN_SIZE[ty->bid];
	case BLCC_TY_PTR:
		return 8;
	case BLCC_TY_ARRAY:
		esz = blcc_ty_size(tm, ty->inner, q); /* element FIRST: the
		    * oracle's arm order (type_map.py:174-185) — the inner LOUD
		    * wins over the length walls and the FAM wall */
		if (esz < 0) {
			return -1;
		}
		if (ty->arrkind == BLCC_ARR_FAM) {
			blcc_diag(c, "sema", q->file, q->line, q->col, "sizeof",
			  "cannot apply 'sizeof' to a flexible array member "
			  "(gcc ERROR: incomplete type, \u00a71 row 13)");
			return -1;
		}
		if (ty->arrkind == BLCC_ARR_INCOMPLETE) {
			return 8; /* a parameter array: decays to the pointer (§4) */
		}
		/* the _arrlen walls on the FOLDED length (924-932): */
		if (ty->len < 0) {
			blcc_diag(c, "sema", q->file, q->line, q->col,
			          dec(ty->len, nbuf, sizeof(nbuf)),
			          "array size must be positive (\u00a74)");
			return -1;
		}
		if (ty->len > (1L << 28) || esz * ty->len > (1L << 31)) {
			blcc_diag(c, "sema", q->file, q->line, q->col,
			          dec(ty->len, nbuf, sizeof(nbuf)),
			          "array size exceeds the implementation limit "
			          "of 2^28 elements / 2^31 bytes (\u00a74)");
			return -1;
		}
		return esz * ty->len;
	case BLCC_TY_FUNC:
		/* M4 W1: a function is not an object; the fn-PTR rides the
		 * PtrType arm above and never reaches here. */
		blcc_diag(c, "sema", q->file, q->line, q->col, "function",
		          "'sizeof' of a 'function' type is a gcc ERROR "
		          "(\u00a74 \u2014 a function is not an object)");
		return -1;
	case BLCC_TY_STRUCT: {
		BlccTyLayout lay;

		if (blcc_ty_layout(tm, ty, q, &lay) != 0) {
			return -1;
		}
		return lay.total;
	}
	default: /* exhaustiveness mirror of the era what()-named fallback */
		blcc_diag(c, "sema", q->file, q->line, q->col,
		          ty_what(c, ty), "cannot size this type");
		return -1;
	}
}

/* ---- the align walk (type_map.py:1243-1303, natural arms) -------------- */

long blcc_ty_align(BlccTyMap *tm, const BlccTy *ty, const BlccTy *at)
{
	const BlccTy *q = at ? at : ty;
	long a;

	switch (ty->kind) {
	case BLCC_TY_BUILTIN:
		/* scalars by size (§1: the M6b NAME rail is attr machinery,
		 * deferred with the rest of it); alignof(void) = max(0,1) = 1. */
		a = (long)BUILTIN_SIZE[ty->bid];
		return a > 1 ? a : 1;
	case BLCC_TY_PTR:
		return 8;
	case BLCC_TY_ARRAY:
		return blcc_ty_align(tm, ty->inner, q); /* arrays by element */
	case BLCC_TY_STRUCT:
		return blcc_ty_struct_align(tm, ty, q); /* the guarded walk */
	default:
		return 8; /* FUNC/QUAL: the era fall-through answer (an alignof
		    * of a non-object type answers 8 on this walk; nothing in
		    * the shipped front end relies on it — the differential
		    * pins the shape, Q f0 / Q q0) */
	}
}
