/*
 * c/src/parse_fold_ops.c — memfold.py (§2.17): the mem-fold arms (memcpy/memset/memcmp/memmove) + the blcc_mem_fold dispatch face (MC 13792 phase 2 / card 13841 — the post-T5 hygiene sweep HY2: the §3 PARSER-SEMA row's scheduled concern split; the moves are byte-faithful, zero behavior change).
 * §3 law: files not named never exist — DESIGN-v2 §3 PARSER-SEMA row
 * names this TU and its concern; the row's internal shared surface rides
 * c/include/blcc/parser_int.h (the token.h/preprocessor.h idiom).
 */

#include "blcc/parser.h"
#include "blcc/ast.h"
#include "blcc/diagnostic.h"
#include "blcc/parser_int.h"


/* cross-TU faces of the HY2 row split (declared where used; the
 * definitions live in the §3-named sibling TUs). */
const char *blcc_msg(BlccParser *p, const char *a, const char *b,
                     const char *c);
const char *pf_cat2(BlccParser *p, const char *a, const char *b);
const char *pf_dec_str(BlccMemHost *h, long long v);
const char *pf_hex_str(BlccMemHost *h, unsigned long long v);
void pf_mem_e(BlccMemHost *h, const char *pre, const char *mid,
                  const char *post);
void pf_mem_lab(BlccMemHost *h, const char *lab);
const char *pf_mem_t(BlccMemHost *h);
const char *pf_mem_label(BlccMemHost *h, const char *what);
void pf_mem_err(BlccMemHost *h, const BlccNode *at, const char *found,
                    const char *msg);
int blcc_mem_fold(BlccMemHost *h, void *door_ud, BlccMemDoor door,
                  const BlccNode *call);

extern size_t strlen(const char *s);
extern int strcmp(const char *a, const char *b);
extern void *memcpy(void *d, const void *s, size_t n);
extern int memcmp(const void *a, const void *b, size_t n);
extern void *memset(void *d, int c, size_t n);

/* _chunks(n): width decomposition 8→4→2→1 as (offset, width) pairs. */
static int chunks(int n, int offs[20], int ws[20])
{
	int cnt = 0, off = 0, wi;
	static const int W[4] = { 8, 4, 2, 1 };

	for (wi = 0; wi < 4; wi++) {
		while (n - off >= W[wi]) {
			offs[cnt] = off;
			ws[cnt] = W[wi];
			cnt++;
			off += W[wi];
		}
	}
	return cnt;
}

/* _copy_pairs: GP pairs; `down` = descending offsets (the memmove
 * backward-safe straight class). */
static void copy_pairs(BlccMemHost *h, int cn, int down)
{
	int offs[20], ws[20], cnt = chunks(cn, offs, ws);
	int i;

	for (i = 0; i < cnt; i++) {
		int k = down ? cnt - 1 - i : i;
		const char *o = pf_dec_str(h, offs[k]);

		switch (ws[k]) {
		case 8:
			pf_mem_e(h, "movq ", o, "(%rsi), %rax");
			pf_mem_e(h, "movq %rax, ", o, "(%rdi)");
			break;
		case 4:
			pf_mem_e(h, "movl ", o, "(%rsi), %edx");
			pf_mem_e(h, "movl %edx, ", o, "(%rdi)");
			break;
		case 2:
			pf_mem_e(h, "movzwl ", o, "(%rsi), %edx");
			pf_mem_e(h, "movw %dx, ", o, "(%rdi)");
			break;
		default:
			pf_mem_e(h, "movzbl ", o, "(%rsi), %edx");
			pf_mem_e(h, "movb %dl, ", o, "(%rdi)");
			break;
		}
	}
}

/* the "load the count" arm: `movl $imm, %ecx` for a const, else the
 * size-slot load. */
static void load_count(BlccMemHost *h, long cn, int cn_ok,
                       const char *tn)
{
	if (cn_ok) {
		pf_mem_e(h, "movl $", pf_dec_str(h, cn), ", %ecx");
	} else {
		pf_mem_e(h, "movq ", tn, ", %rcx");
	}
}

static void fold_memcpy(BlccMemHost *h, const char *td, const char *ts,
                        const char *tn, long cn, int cn_ok)
{
	pf_mem_e(h, "movq ", td, ", %rdi");
	pf_mem_e(h, "movq ", ts, ", %rsi");
	if (cn_ok && cn <= 16) {
		copy_pairs(h, (int)cn, 0);
		return;
	}
	load_count(h, cn, cn_ok, tn);
	pf_mem_e(h, "rep movsb", "", "");
}

static void fold_memset(BlccMemHost *h, const char *td, const char *tf,
                        const char *tn, long cn, int cn_ok, long cf,
                        int cf_ok)
{
	static const char *const SIZE_STORE[9] = { "", "movb", "movw", "",
	    "movl", "", "", "", "movq" };

	pf_mem_e(h, "movq ", td, ", %rdi");
	if (cn_ok && cn <= 16 && cf_ok) {
		int b = (int)(cf & 0xFF);
		int offs[20], ws[20], cnt = chunks((int)cn, offs, ws);
		int i;

		for (i = 0; i < cnt; i++) {
			const char *o = pf_dec_str(h, offs[i]);
			char dst[32], dst2[34];
			size_t on = strlen(o);

			memcpy(dst, o, on);
			memcpy(dst + on, "(%rdi)", 7);
			dst2[0] = ',';
			dst2[1] = ' ';
			memcpy(dst2 + 2, dst, on + 7);
			dst2[on + 9] = '\0';
			if (b == 0) {
				pf_mem_e(h, SIZE_STORE[ws[i]], " $0, ", dst);
				continue;
			}
			if (ws[i] == 8) {
				/* era fill class: %rax relay (movabsq then
				 * the store) — TWO rows, era-pinned. */
				pf_mem_e(h, "movabsq $0x", pf_hex_str(h,
				    (unsigned long long)b
				        * 0x0101010101010101ULL),
				    ", %rax");
				pf_mem_e(h, "movq %rax, ", dst, "");
				continue;
			}
			if (ws[i] == 4) {
				long long v = (long long)b * 0x01010101;

				if (v >= (1LL << 31)) {
					v -= 1LL << 32;
				}
				pf_mem_e(h, "movl $", pf_dec_str(h, v), dst2);
				continue;
			}
			if (ws[i] == 2) {
				long long v = (long long)b * 0x0101;

				if (v >= (1LL << 15)) {
					v -= 1LL << 16;
				}
				pf_mem_e(h, "movw $", pf_dec_str(h, v), dst2);
				continue;
			}
			{
				long long v = b < 128 ? b : b - 256;

				pf_mem_e(h, "movb $", pf_dec_str(h, v), dst2);
			}
		}
		return;
	}
	if (cf_ok) {
		pf_mem_e(h, "movabsq $0x", pf_hex_str(h, (unsigned long long)
		    (cf & 0xFF) * 0x0101010101010101ULL), ", %rax");
	} else {
		pf_mem_e(h, "movq ", tf, ", %rax");   /* only %al matters */
	}
	load_count(h, cn, cn_ok, tn);
	pf_mem_e(h, "rep stosb", "", "");
}

static void fold_memcmp(BlccMemHost *h, const char *td, const char *ts,
                        const char *tn, long cn, int cn_ok)
{
	const char *lab = pf_mem_label(h, "mc");

	pf_mem_e(h, "movq ", td, ", %rdi");
	pf_mem_e(h, "movq ", ts, ", %rsi");
	load_count(h, cn, cn_ok, tn);
	/* early-exit byte loop; result = UNSIGNED byte difference
	 * (glibc AND lib/string.c measured — FINDING c2-F2: the contract
	 * says "signed", the oracle-measured answer wins). */
	pf_mem_lab(h, pf_cat2(h->p, lab, "l:"));
		pf_mem_e(h, "testq %rcx, %rcx", "", "");
		pf_mem_e(h, "je ", lab, "e");
		pf_mem_e(h, "movzbl (%rdi), %eax", "", "");
		pf_mem_e(h, "movzbl (%rsi), %edx", "", "");
		pf_mem_e(h, "cmpl %edx, %eax", "", "");
		pf_mem_e(h, "jne ", lab, "n");
		pf_mem_e(h, "incq %rdi", "", "");
		pf_mem_e(h, "incq %rsi", "", "");
		pf_mem_e(h, "decq %rcx", "", "");
		pf_mem_e(h, "jmp ", lab, "l");
		pf_mem_lab(h, pf_cat2(h->p, lab, "n:"));
		pf_mem_e(h, "subl %edx, %eax", "", "");
		pf_mem_e(h, "movslq %eax, %rax", "", "");  /* sign-kept int */
		pf_mem_e(h, "jmp ", lab, "d");
		pf_mem_lab(h, pf_cat2(h->p, lab, "e:"));
		pf_mem_e(h, "xorl %eax, %eax", "", "");
	pf_mem_lab(h, pf_cat2(h->p, lab, "d:"));
}

static void fold_memmove(BlccMemHost *h, const char *td, const char *ts,
                         const char *tn, long cn, int cn_ok)
{
	const char *lab = pf_mem_label(h, "mm");

	pf_mem_e(h, "movq ", td, ", %rdi");
	pf_mem_e(h, "movq ", ts, ", %rsi");
	pf_mem_e(h, "cmpq %rsi, %rdi", "", "");
	pf_mem_e(h, "jb ", lab, "f");              /* dst below src: forward */
	/* ---- backward path (dst >= src: copy from the tail) ---- */
	if (cn_ok && cn <= 16) {
		copy_pairs(h, (int)cn, 1);
		pf_mem_e(h, "jmp ", lab, "d");
	} else {
		load_count(h, cn, cn_ok, tn);
		/* DONE jumps to END, NOT to `f`: the fwd block RELOADS
		 * %rcx and a rcx==0 fall-through would rep movsb the
		 * FULL count (T+8b: the found-and-fixed mv leg). */
		pf_mem_lab(h, pf_cat2(h->p, lab, "b:"));
		pf_mem_e(h, "testq %rcx, %rcx", "", "");
		pf_mem_e(h, "je ", lab, "d");
		pf_mem_e(h, "decq %rcx", "", "");
		pf_mem_e(h, "movzbl (%rsi,%rcx), %eax", "", "");
		pf_mem_e(h, "movb %al, (%rdi,%rcx)", "", "");
		pf_mem_e(h, "jmp ", lab, "b");
	}
	/* ---- forward path ---- */
	pf_mem_lab(h, pf_cat2(h->p, lab, "f:"));
	if (cn_ok && cn <= 16) {
		copy_pairs(h, (int)cn, 0);
	} else {
		load_count(h, cn, cn_ok, tn);
		pf_mem_e(h, "rep movsb", "", "");
	}
	pf_mem_lab(h, pf_cat2(h->p, lab, "d:"));
}

int blcc_mem_fold(BlccMemHost *h, void *door_ud, BlccMemDoor door,
                  const BlccNode *call)
{
	const BlccNode *callee = call->kids[0];
	const char *name;
	const char *plain;
	int is_cmp, is_set, is_mv;
	long cn = 0, cf = 0;
	int cn_ok, cf_ok = 0;
	const char *td, *tm, *tn;

	if (callee->kind != BLCC_AST_IDENT || callee->text == 0) {
		return 0;
	}
	name = callee->text;
	if (call->n_kids - 1 != 3) {
		pf_mem_err(h, call, name, blcc_msg(h->p, "'", name,
		    "' takes exactly 3 arguments (\xc2\xa7" "2.17)"));
		return -1;
	}
	/* the op is decided on the PLAIN tail: builtin and plain spell
	 * the SAME size classes (§2.17 fold law). */
	plain = name;
	if (strlen(name) > 10 && memcmp(name, "__builtin_", 10) == 0) {
		plain = name + 10;
	}
	is_cmp = strcmp(plain, "memcmp") == 0;
	is_set = strcmp(plain, "memset") == 0;
	is_mv = strcmp(plain, "memmove") == 0;
	{
		const BlccNode *a_d = call->kids[1], *a_m = call->kids[2];
		const BlccNode *a_n = call->kids[3];

		/* left-to-right arg emission (§2.12): each arg evaluates
		 * into %rax and parks in its slot. */
		pf_mem_e(h, "EMIT ", blcc_ast_kind_name(a_d->kind), "");
		td = pf_mem_t(h);
		pf_mem_e(h, "movq %rax, ", td, "");
		pf_mem_e(h, "EMIT ", blcc_ast_kind_name(a_m->kind), "");
		tm = pf_mem_t(h);
		pf_mem_e(h, "movq %rax, ", tm, "");
		pf_mem_e(h, "EMIT ", blcc_ast_kind_name(a_n->kind), "");
		tn = pf_mem_t(h);
		pf_mem_e(h, "movq %rax, ", tn, "");
		cn = door(door_ud, a_n, &cn_ok);
		if (cn_ok && (cn < 0 || cn > 2147483648LL)) {
			pf_mem_err(h, call, name,
			    blcc_msg(h->p, "mem* size constant ",
			        pf_dec_str(h, cn),
			        " exceeds the implementation limit "
			        "(\xc2\xa7" "2.17)"));
			return -1;
		}
		if (is_set && cn_ok) {
			cf = door(door_ud, a_m, &cf_ok);
		} else {
			cf_ok = 0;
		}
		if (is_cmp) {
			fold_memcmp(h, td, tm, tn, cn, cn_ok);
		} else if (is_mv) {
			fold_memmove(h, td, tm, tn, cn, cn_ok);
		} else if (is_set) {
			fold_memset(h, td, tm, tn, cn, cn_ok, cf, cf_ok);
		} else {
			fold_memcpy(h, td, tm, tn, cn, cn_ok);
		}
		if (!is_cmp) {
			pf_mem_e(h, "movq ", td, ", %rax");  /* the dst value */
		}
	}
	h->temp_top -= 3;
	return 1;
}
