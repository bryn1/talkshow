/*
 * c/src/test_types.c — the harness's TYPES face: the `types`
 * differential mode and its prefix-grammar reader (T5a; HY3 split of
 * c/src/test_main.c, MC 13792 phase 2 / card 13843).
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "blcc/blcc.h"
#include "blcc/token.h"
#include "blcc/ast.h"
#include "blcc/preprocessor.h"
#include "blcc/types.h"
#include "blcc/parser.h"
#include "blcc/harness_int.h"

/* ---- T5a TYPES face (MC 13792 / card 13831) ------------------------------ *
 * `test_main types`: reads a case SCRIPT on stdin, answers the row face
 * the python differential (_oracle in tests/test_c_rewrite_types.py)
 * generates from the era TypeMap — byte-for-byte on stdout, §8 lines on
 * stderr. Grammar (prefix tokens; builtin names spell spaces as "+", the
 * anonymous member name is "@"):
 *   S <s|u> <tag> | V <s|u> <tag> / M <name|@> <t> [W <w>] / X
 *   Q <label> <t...> | Y <label> <t...> (decay first)
 *   L <label> <s|u> <tag> | T <label> <name> | P <label> <name>
 * Dev-host furniture: the row printer rides snprintf (the product never
 * formats — the §8 face does, through sh_write).
 */
static BlccCtx ty_c;
static BlccTyMap *ty_tm;
static char ty_slab[4 << 20];

/* The face's line buffer is REUSED by fgets: every string that outlives
 * the reading of its line (registry tags, member names) is arena-copied
 * here at the face boundary — the product API never aliases argv. */
static const char *face_dup(const char *s)
{
	size_t n = strlen(s) + 1, i = 0;
	char *d = blcc_arena_alloc(&ty_c.arena, n);

	if (d == 0) {
		return s; /* 4 MiB slab: unreachable at corpus scale */
	}
	while (i < n) {
		d[i] = s[i];
		i++;
	}
	return d;
}
static char *ty_tk[64];
static BlccTyMember ty_ms[512];
static int ty_nms, ty_pend, ty_pend_u;
static const char *ty_ptag;

static void ty_row(const char *fmt, ...)
{
	char out[512];
	va_list ap;

	va_start(ap, fmt);
	vsnprintf(out, sizeof(out), fmt, ap);
	va_end(ap);
	fputs(out, stdout);
}

static const char *ty_name(const char *tok)
{
	static char nm[64];
	size_t i = 0;

	while (tok[i] != '\0' && i < sizeof(nm) - 1) {
		nm[i] = (tok[i] == '+') ? ' ' : tok[i];
		i++;
	}
	nm[i] = '\0';
	return nm;
}

/* Recursive descent over the prefix tokens (*ip advances); 0 = bad
 * token — the script is a harness bug then, loud through the marker. */
static BlccTy *ty_parse(int *ip, int ln)
{
	const char *t = ty_tk[*ip];

	if (strcmp(t, "b") == 0) {
		int bid = blcc_ty_builtin_id(ty_name(ty_tk[*ip + 1]));

		*ip += 2;
		return blcc_ty_builtin(&ty_c, bid, "t.c", ln, 1);
	}
	if (strcmp(t, "p") == 0) {
		BlccTy *inner;

		*ip += 1;
		inner = ty_parse(ip, ln);
		return blcc_ty_ptr(&ty_c, inner, "t.c", ln, 1);
	}
	if (strcmp(t, "arr") == 0) {
		BlccTy *inner;

		if (strcmp(ty_tk[*ip + 1], "ok") == 0) {
			long n = atol(ty_tk[*ip + 2]);

			*ip += 3;
			inner = ty_parse(ip, ln);
			return blcc_ty_array(&ty_c, inner, n, BLCC_ARR_OK,
			                      "t.c", ln, 1);
		}
		if (strcmp(ty_tk[*ip + 1], "fam") == 0) {
			*ip += 2;
			inner = ty_parse(ip, ln);
			return blcc_ty_array(&ty_c, inner, 0, BLCC_ARR_FAM,
			                      "t.c", ln, 1);
		}
		*ip += 2;
		inner = ty_parse(ip, ln);
		return blcc_ty_array(&ty_c, inner, 0, BLCC_ARR_INCOMPLETE,
		                      "t.c", ln, 1);
	}
	if (strcmp(t, "f") == 0) {
		BlccTy *ret;

		*ip += 1;
		ret = ty_parse(ip, ln);
		return blcc_ty_func(&ty_c, ret, "t.c", ln, 1);
	}
	if (strcmp(t, "q") == 0) {
		BlccTy *inner;

		*ip += 1;
		inner = ty_parse(ip, ln);
		return blcc_ty_qual(&ty_c, inner, "t.c", ln, 1);
	}
	if (strcmp(t, "s") == 0 || strcmp(t, "u") == 0) {
		const char *tag = face_dup(ty_tk[*ip + 1]);

		*ip += 2;
		return blcc_ty_view(&ty_c, tag, t[0] == 'u', "t.c", ln, 1);
	}
	ty_row("FAIL types-token %s\n", t);
	return 0;
}

void mode_types(void)
{
	char line[2048];
	int ln = 0;

	blcc_ctx_init(&ty_c, ty_slab, sizeof(ty_slab));
	ty_tm = blcc_tm_init(&ty_c);
	while (fgets(line, (int)sizeof(line), stdin) != 0) {
		int n = 0, ip, has_w;
		char *s;
		const char *cmd, *label;
		BlccTy *ty;
		long v;

		ln++;
		s = line;
		while (n < 64) {
			while (*s == ' ' || *s == '\t' || *s == '\n'
			    || *s == '\r') {
				s++;
			}
			if (*s == '\0') {
				break;
			}
			ty_tk[n++] = s;
			while (*s != '\0' && *s != ' ' && *s != '\t'
			    && *s != '\n' && *s != '\r') {
				s++;
			}
			*s++ = '\0';
		}
		if (n == 0) {
			continue;
		}
		cmd = ty_tk[0];
		label = (n > 1) ? ty_tk[1] : "";
		if (strcmp(cmd, "S") == 0) {
			blcc_tm_fwd(ty_tm, ty_tk[2]);
		} else if (strcmp(cmd, "V") == 0) {
			ty_pend = 1;
			ty_pend_u = ty_tk[1][0] == 'u';
			ty_ptag = face_dup(ty_tk[2]);
			ty_nms = 0;
		} else if (strcmp(cmd, "M") == 0) {
			int end = n;

			has_w = (n >= 4 && strcmp(ty_tk[n - 2], "W") == 0);
			if (has_w) {
				end = n - 2;
			}
			ip = 2;
			ty = ty_parse(&ip, ln);
			if (ip != end || ty == 0) {
				ty_row("FAIL types-M %d\n", ln);
				continue;
			}
			ty_ms[ty_nms].name = (strcmp(ty_tk[1], "@") == 0)
			    ? 0 : face_dup(ty_tk[1]);
			ty_ms[ty_nms].ty = ty;
			ty_ms[ty_nms].width = has_w ? atol(ty_tk[n - 1]) : -1;
			ty_nms++;
		} else if (strcmp(cmd, "X") == 0) {
			blcc_tm_def(ty_tm, ty_ptag, ty_pend_u, ty_ms, ty_nms);
			ty_pend = 0;
		} else if (strcmp(cmd, "Q") == 0 || strcmp(cmd, "Y") == 0) {
			const BlccTy *d;

			ip = 2;
			ty = ty_parse(&ip, ln);
			if (ty == 0) {
				continue;
			}
			d = (strcmp(cmd, "Y") == 0)
			    ? blcc_ty_decay(&ty_c, ty) : ty;
			v = blcc_ty_size(ty_tm, d, ty);
			if (v < 0) {
				ty_row("S %s ERR\n", label);
			} else {
				ty_row("S %s %ld\n", label, v);
			}
			v = blcc_ty_align(ty_tm, d, ty);
			if (v < 0) {
				ty_row("N %s ERR\n", label);
			} else {
				ty_row("N %s %ld\n", label, v);
			}
		} else if (strcmp(cmd, "L") == 0) {
			BlccTyLayout lay;
			BlccTy *view = blcc_ty_view(&ty_c, ty_tk[3],
			                             ty_tk[2][0] == 'u',
			                             "t.c", ln, 1);
			int i;

			if (blcc_ty_layout(ty_tm, view, view, &lay) != 0) {
				ty_row("L %s ERR\n", label);
				continue;
			}
			ty_row("L %s OK\n", label);
			for (i = 0; i < lay.n_offs; i++) {
				ty_row("LO %s %s %ld\n", label,
				       lay.offs[i].name, lay.offs[i].off);
			}
			for (i = 0; i < lay.n_bits; i++) {
				ty_row("LB %s %s %ld %d %d %s\n", label,
				       lay.bits[i].name, lay.bits[i].unit_byte,
				       lay.bits[i].bit, lay.bits[i].width,
				       lay.bits[i].unit_name);
			}
			for (i = 0; i < lay.n_slots; i++) {
				ty_row("LS %s %s %ld %ld", label,
				       lay.slots[i].name ? lay.slots[i].name : "@",
				       lay.slots[i].off, lay.slots[i].bytes);
				if (lay.slots[i].is_bit) {
					ty_row(" BIT %ld %d %d %s",
					       lay.slots[i].bit.unit_byte,
					       lay.slots[i].bit.bit,
					       lay.slots[i].bit.width,
					       lay.slots[i].bit.unit_name);
				}
				if (lay.slots[i].is_fam) {
					ty_row(" FAM");
				}
				ty_row("\n");
			}
			ty_row("LT %s %ld\n", label, lay.total);
			v = blcc_ty_align(ty_tm, view, view);
			if (v < 0) {
				ty_row("N %s ERR\n", label);
			} else {
				ty_row("N %s %ld\n", label, v);
			}
		} else if (strcmp(cmd, "T") == 0) {
			ty = blcc_ty_predef_typedef(&ty_c, ty_tk[2], "t.c",
			                                ln, 1);
			if (ty == 0) {
				ty_row("TD %s MISS\n", label);
			} else {
				ty_row("TD %s OK %ld %ld\n", label,
				       blcc_ty_size(ty_tm, ty, ty),
				       blcc_ty_align(ty_tm, ty, ty));
			}
		} else if (strcmp(cmd, "P") == 0) {
			int bid = blcc_ty_builtin_id(ty_name(ty_tk[2]));
			int rk = blcc_ty_rank(ty = blcc_ty_builtin(&ty_c, bid,
			    "t.c", ln, 1));
			const char *uof = blcc_ty_unsigned_of(ty);
			char rkbuf[16];

			if (rk < 0) {
				rkbuf[0] = '-';
				rkbuf[1] = '\0';
			} else {
				snprintf(rkbuf, sizeof(rkbuf), "%d", rk);
			}
			ty_row("PR %s %d %s %d %s\n", label,
			       blcc_ty_is_unsigned(ty), rkbuf,
			       blcc_ty_is_i128(ty),
			       (uof != 0) ? uof : "-");
		} else {
			ty_row("FAIL types-cmd %s %d\n", cmd, ln);
		}
	}
	fflush(stdout);
}

