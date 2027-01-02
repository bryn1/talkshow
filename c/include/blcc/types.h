/*
 * c/include/blcc/types.h — the C TYPE SYSTEM (DESIGN-v2 §3 PARSER-SEMA
 * row, §4.4; M8 T5a, MC 13792). Ported law-surface: blcc/types/type_map.py
 * size/align/layout + blcc/types/sizes.py in full + the
 * parser_core.py:52-54 builtin __int128_t/__uint128_t typedefs. One
 * concern: type IDENTITY and LAYOUT — no parsing (declarators build these
 * nodes at T5c), no expression typing (T5b+).
 * §4.4 sketch `blcc_ty_size(BlccTy *t)` is the prose ellipsis the T-wave
 * refines: every entry carries (BlccTyMap*, ty, at) so the §8 channel has
 * a ctx and the struct registry has an owner — the same BlccCtx-first
 * shape every other §4 signature pins. `at` is the era error-attribute
 * node; with no BlccTu until T5c, a NULL `at` attributes to the queried
 * node (the era `at or self.tu` arm restated; the differential always
 * passes at = the queried node, which IS the oracle path).
 * DEFERRED with the layout-attr machinery (DESIGN-v2 §4.9: `c/` uses NO
 * aligned/packed rails; the rails are listed in .tmp/T5a-evidence.md):
 * Member carries no attrs, BlccTy carries no TypeOf arm — _untype is the
 * Qualified/Ptr/Array WALK only (node identity is never observed here).
 */
#ifndef BLCC_TYPES_H
#define BLCC_TYPES_H

#include "blcc.h"

typedef struct BlccTy BlccTy;

/* The layout table (preprocessor.h pattern: the header carries the
 * records; the face never touches these fields directly). */
typedef struct BlccTyDef {
	const char *tag;             /* arena copy (never aliases argv) */
	const struct BlccTyMember_s *ms; /* 0 with n >= 0: the DEFINED
	    * EMPTY W-S shape; n < 0: the era `None` — fwd only */
	int n;
	int is_union;
	int packed;                  /* T11-pre83: tag carries __attribute__((packed)) */
	struct BlccTyDef *next;
} BlccTyDef;

typedef struct BlccGuard {
	const char *tag;
	int is_union;                /* the era key: (tag, is_union) */
	struct BlccGuard *next;
} BlccGuard;

typedef struct BlccTyMap {
	BlccCtx *c;
	BlccTyDef *defs;
	BlccGuard *guard;
} BlccTyMap;

enum { BLCC_TY_BUILTIN = 0, BLCC_TY_PTR, BLCC_TY_ARRAY, BLCC_TY_FUNC,
       BLCC_TY_QUAL, BLCC_TY_STRUCT };

/* ARRAY arms: a COMPLETED array carries the FOLDED length in ty->len
 * (the T5a posture: sizes are expressions only after T5e folds them;
 * every consumer reaches here post-fold, law-pinned by the differential
 * cap/negative arms of type_map.py:924-932). */
enum { BLCC_ARR_OK = 0, BLCC_ARR_INCOMPLETE, BLCC_ARR_FAM };

/* The scalar family, TYPE_SIZE order (blcc/types/sizes.py:7-21). The
 * two 128-bit rows are the sizes.py M4 W-B family (measured 16/16). */
enum { BLCC_B_CHAR = 0, BLCC_B_SIGNED_CHAR, BLCC_B_UNSIGNED_CHAR,
       BLCC_B_SHORT, BLCC_B_UNSIGNED_SHORT, BLCC_B_INT, BLCC_B_UNSIGNED_INT,
       BLCC_B_LONG, BLCC_B_UNSIGNED_LONG, BLCC_B_LONG_LONG,
       BLCC_B_UNSIGNED_LONG_LONG, BLCC_B_I128, BLCC_B_U128,
       BLCC_B_FLOAT, BLCC_B_DOUBLE, BLCC_B_BOOL, BLCC_B_VOID };
#define BLCC_BUILTIN_N 17

struct BlccTy {
	int kind;              /* BLCC_TY_* */
	const char *file;      /* §8 position triple, pinned at construction */
	int line;
	int col;
	int bid;               /* BLCC_TY_BUILTIN: the scalar-table id */
	const BlccTy *inner;   /* PTR/QUAL: pointee · ARRAY: element · FUNC: ret */
	long len;              /* BLCC_ARR_OK: the folded element count */
	int arrkind;           /* BLCC_ARR_* (ARRAY payload) */
	const char *tag;       /* BLCC_TY_STRUCT: the registry key */
	int is_union;          /* BLCC_TY_STRUCT view flag (§2.8) */
};

/* A layout-table member (the era ast.Member record, attrs deferred):
 * name NULL = the anonymous nested aggregate of §1 T+7 (§2.8 for unions);
 * width >= 0 is the §1 row 12 bitfield width, -1 an ordinary byte arm. */
typedef struct BlccTyMember_s {
	const char *name;
	const BlccTy *ty;
	long width;
} BlccTyMember;

/* The layout answer, the era _struct_layout triple restated as vectors
 * (insertion order is law: the differential pins the row ORDER):
 * offs  = the flat name->offset map INCLUDING the promoted anonymous
 *         nested names (era offs dict);
 * bits  = the named bitfield descriptors (era bits map / _bf_cache);
 * slots = the declaration-order slots, bitfields and FAM markers and
 *         anonymous rows included. */
typedef struct BlccTyOff { const char *name; long off; } BlccTyOff;

typedef struct BlccTyBit {
	const char *name;
	long unit_byte;        /* descriptor: (unit byte, bit-in-unit, width, */
	int bit;               /*  unit type name) — §1 row 12, the era tuple */
	int width;
	const char *unit_name;
} BlccTyBit;

typedef struct BlccTySlot {
	const char *name;      /* NULL = anonymous (era slot name None) */
	long off;
	long bytes;            /* 0 for bitfields and the FAM arm */
	int is_bit;
	int is_fam;            /* §1 row 13: the "fam" slot marker */
	BlccTyBit bit;         /* valid when is_bit */
} BlccTySlot;

typedef struct BlccTyLayout {
	long total;            /* the era layout size: bytes rounded to align */
	BlccTySlot *slots; int n_slots;
	BlccTyOff *offs; int n_offs;
	BlccTyBit *bits; int n_bits;
} BlccTyLayout;

/* ---- the scalar table (blcc/types/sizes.py, the ONE §4 answer-table) ---- */

int blcc_ty_builtin_id(const char *name);   /* -1: not a scalar spelling */
const char *blcc_ty_builtin_name(int bid);  /* 0: out of range */
long blcc_ty_builtin_size(int bid);         /* TYPE_SIZE[name] */

/* ---- construction: arena-owned, field-wise (§4.1/§4.9) ------------------ */

BlccTy *blcc_ty_builtin(BlccCtx *c, int bid, const char *file, int line,
                        int col);
BlccTy *blcc_ty_ptr(BlccCtx *c, const BlccTy *inner, const char *file,
                    int line, int col);
BlccTy *blcc_ty_array(BlccCtx *c, const BlccTy *inner, long len, int arrkind,
                      const char *file, int line, int col);
BlccTy *blcc_ty_func(BlccCtx *c, const BlccTy *ret, const char *file,
                     int line, int col);
BlccTy *blcc_ty_qual(BlccCtx *c, const BlccTy *inner, const char *file,
                     int line, int col);
BlccTy *blcc_ty_view(BlccCtx *c, const char *tag, int is_union,
                     const char *file, int line, int col);
/* The §2.7 compiler-supplied typedef pair (parser_core.py:52-54):
 * answers a fresh 128-bit SIGNED node, its unsigned twin, or 0 (NOT a
 * predefined typedef — the CALLER's loud-undeclared arm owns that). */
BlccTy *blcc_ty_predef_typedef(BlccCtx *c, const char *name,
                               const char *file, int line, int col);
/* C 6.7.6.3p7 / the fn-pointer law (type_map.py:1305-1312): arrays and
 * FUNCTION types decay to pointers (the fn-ptr is the PtrType(FuncType)
 * the fn-pointer differential pins); every other type answers itself. */
const BlccTy *blcc_ty_decay(BlccCtx *c, const BlccTy *ty);

/* ---- scalar-class predicates (sizes.py rails; type_map is_unsigned/
 * is_i128: NON-builtin types answer 0 / -1 / 0, never LOUD) ------------- */

int blcc_ty_is_unsigned(const BlccTy *ty);  /* UNSIGNED_NAMES membership */
int blcc_ty_is_i128(const BlccTy *ty);      /* I128_NAMES membership */
int blcc_ty_rank(const BlccTy *ty);         /* _RANK; -1 = no entry */
const char *blcc_ty_unsigned_of(const BlccTy *ty); /* _UNSIGNED_OF; 0 none */

/* ---- the map: registry + queries (type_map.py methods, ported) --------- */

/* The map object lives ON the ctx arena (the BlccTyMap shape is the
 * layout side's — the header keeps it OPAQUE, the §4.9 face law). */
BlccTyMap *blcc_tm_init(BlccCtx *c);
/* The layout table (the codegen's `self.structs`): fwd = the INCOMPLETE
 * entry (era None); def COMPLETES — or REPLACES — the tag's members (the
 * defined-EMPTY entry is n == 0, distinct from fwd: size 0 / align 1,
 * the measured W-S law). Tags are arena-copied, last definition wins. */
int blcc_tm_fwd(BlccTyMap *tm, const char *tag);
int blcc_tm_def(BlccTyMap *tm, const char *tag, int is_union,
                const BlccTyMember *ms, int n);
void blcc_tm_packed(BlccTyMap *tm, const char *tag, int packed);

/* size/align: the ported _size/_align laws; answers >= 0 or -1 with the
 * §8 line ALREADY emitted (the rc 2 tier rides c->rc via blcc_diag).
 * The era untype-walk arm of _size is a WALK here (no node rewriting —
 * only the Qualified strip is observable through these entries). */
long blcc_ty_size(BlccTyMap *tm, const BlccTy *ty, const BlccTy *at);
long blcc_ty_align(BlccTyMap *tm, const BlccTy *ty, const BlccTy *at);
/* The struct alignof (the _align_impl struct arm, the §2.13 cycle guard
 * INCLUDED — implemented on the layout side, type_layout.c). */
long blcc_ty_struct_align(BlccTyMap *tm, const BlccTy *ty, const BlccTy *at);
/* The natural-C layout walk (P2-2: never a flat 8), the cycle guard
 * INCLUDED; 0 / -1 (LOUD emitted). out vectors are arena-owned; the
 * caller reads them, nothing else re-enters. */
int blcc_ty_layout(BlccTyMap *tm, const BlccTy *ty, const BlccTy *at,
                   BlccTyLayout *out);

#endif /* BLCC_TYPES_H */
