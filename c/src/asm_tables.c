/*
 * c/src/asm_tables.c — inline-asm tables + constraint model (M8 T7b,
 * card 13866; era blcc/asmstmt + asmsub.py ported): constraint
 * parsing, §3.5 reg_name, §3.2-N clobbers, implicit-reg scan.
 */
/*
 * c/src/asm_subst.c — inline-asm substitution + folding (M8 T7b,
 * MC 13792 phase 2 / card 13866; era blcc/asmsub.py + blcc/asmstmt
 * ported, the §3.5 template half).
 *
 * Faces: constraint parsing (cls/fixed/alt/match/cc), §3.5 reg_name,
 * §3.2-N clobber normalization, implicit-reg scan, the imm fold
 * closure {int, symbol, symbol+off}, the static memory fold
 * (locals -N(%rbp), globals sym+off(%rip)), and _asm_sub template
 * substitution (%%, %=, %N, %[name], %b/%w/%q/%h/%k, %c/%P/%s, %l).
 */

#include "blcc/codegen.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include "blcc/codegen_int.h"
#include "blcc/asm_int.h"

static int is_cc_cond(const char *s)
{
	static const char *const CC[] = {
		"o", "no", "b", "nae", "ae", "nb", "nc", "c", "e", "z",
		"ne", "nz", "be", "na", "a", "nbe", "s", "ns", "p", "np",
		"l", "nge", "le", "ge", "nl", "ng", "nle", "g"
	};
	int i;

	for (i = 0; i < 28; i++) {
		if (strcmp(CC[i], s) == 0) {
			return 1;
		}
	}
	return 0;
}

void asm_bad(BlccCodegen *g, BlccNode *at, const char *found,
    const char *msg)
{
	cg_err(g, at, "asm", found, msg);
}

int asm_parse_constraint(BlccCodegen *g, const char *cstr, BlccNode *at,
    AsmCI *ci)
{
	int i, j;
	char letters[16];
	int nl = 0;
	int fixed_hit = 0;
	const char *fixed_reg = 0;

	memset(ci, 0, sizeof(*ci));
	ci->match = -1;
	ci->alt = 0;
	if (cstr[0] == '[' && cstr[strlen(cstr) - 1] == ']') {
		ci->cls = 'x'; /* match */
		ci->sym = asm_fmt(g, "%s", cstr + 1);
		/* strip trailing ']' */
		ci->sym[strlen(ci->sym) - 1] = '\0';
		return 1;
	}
	if (strncmp(cstr, "=@cc", 4) == 0) {
		if (!is_cc_cond(cstr + 4)) {
			asm_bad(g, at, "@cc", "unknown 'asm' flag output");
			return 0;
		}
		ci->cls = 'c'; /* cc */
		strncpy(ci->cc, cstr + 4, 3);
		return 1;
	}
	if (strchr(cstr, '@') != 0) {
		asm_bad(g, at, "@", "invalid punctuation '@' in constraint");
		return 0;
	}
	for (i = 0; cstr[i] != '\0'; i++) {
		char ch = cstr[i];

		if (ch == '=') {
			ci->readwrite = 0;
		} else if (ch == '+') {
			ci->readwrite = 1;
		} else if (ch == '&') {
			ci->early = 1;
		} else if (ch == '!') {
			asm_bad(g, at, "!", "constraint modifier '!' unsupported");
			return 0;
		} else if (ch >= '0' && ch <= '9') {
			ci->cls = 'x'; /* numeric match */
			ci->match = ch - '0';
			return 1;
		} else if (nl < 15) {
			letters[nl++] = ch;
		}
	}
	letters[nl] = '\0';
	/* fixed letters */
	static const struct { char l; const char *r; } FIX[] = {
		{ 'a', "rax" }, { 'c', "rcx" }, { 'd', "rdx" },
		{ 'S', "rsi" }, { 'D', "rdi" }, { 'b', "rbx" }
	};
	for (i = 0; i < 6; i++) {
		for (j = 0; j < nl; j++) {
			if (letters[j] == FIX[i].l) {
				fixed_hit++;
				fixed_reg = FIX[i].r;
			}
		}
	}
	if ((nl == 2 && ((letters[0] == 'N' && letters[1] == 'd')
	    || (letters[0] == 'd' && letters[1] == 'N')))
	    || (nl == 2 && ((letters[0] == 'n' && letters[1] == 'd')
	    || (letters[0] == 'd' && letters[1] == 'n')))) {
		ci->cls = 'f';
		strncpy(ci->fixed, "rdx", 3);
		ci->alt = 'i';
		return 1;
	}
	if (fixed_hit) {
		if (fixed_hit > 1 || nl != 1) {
			asm_bad(g, at, cstr,
			    "constraint mixes a fixed-register letter");
			return 0;
		}
		ci->cls = 'f'; /* fixed */
		strncpy(ci->fixed, fixed_reg, 3);
		return 1;
	}
	/* set-based class resolution (era parse_constraint) */
	{
		int has_r = strchr(letters, 'r') != 0;
		int has_q = strchr(letters, 'q') != 0;
		int has_m = strchr(letters, 'm') != 0;
		int has_i = strchr(letters, 'i') != 0;
		int has_I = strchr(letters, 'I') != 0;
		int has_N = strchr(letters, 'N') != 0;
		int has_n = strchr(letters, 'n') != 0;
		int has_p = strchr(letters, 'p') != 0;
		int has_g = strchr(letters, 'g') != 0;
		int has_e = strchr(letters, 'e') != 0;
		int nset = has_r + has_q + has_m + has_i + has_I + has_N
		    + has_n + has_p + has_g + has_e;

		if (nl == 0 || nset == 0) {
			asm_bad(g, at, cstr, "constraint names no operand class");
			return 0;
		}
		if (nset == 1 && has_N && strchr(letters, 'd') != 0) {
			ci->cls = 'f';
			strncpy(ci->fixed, "rdx", 3);
			ci->alt = 'i';
			return 1;
		}
		if (has_m && nset == 1) {
			ci->cls = 'm';
		} else if (has_p && nset == 1) {
			ci->cls = 'p';
		} else if (has_g && nset == 1) {
			ci->cls = 'g';
		} else if ((has_r && has_m) || (has_q && has_m)) {
			/* rm/qm: memory-preferred (Python parse_constraint
			 * order — must precede the r/e branch, else 'rm'
			 * is misread as a pure register and every +rm
			 * operand gets a spurious load/store RMW). */
			ci->cls = 'm';
			ci->alt = has_r ? 'r' : 'q';
		} else if ((has_r || has_e) && nset <= 2) {
			ci->cls = 'r';
		} else if (has_q && nset == 1) {
			ci->cls = 'q';
		} else if (has_i && nset == 1) {
			ci->cls = 'i';
		} else if (has_I && nset == 1) {
			ci->cls = 'I';
		} else if (has_N && nset == 1) {
			ci->cls = 'N';
		} else if (has_n && nset == 1) {
			ci->cls = 'n';
		} else if (has_i && has_q) {
			ci->cls = 'i';
			ci->alt = 'q';
		} else if (has_I && has_r) {
			ci->cls = 'I';
			ci->alt = 'r';
		} else if (has_i && has_r) {
			ci->cls = 'i';
			ci->alt = 'r';
		} else {
			asm_bad(g, at, cstr,
			    "constraint letter(s) not in the support set");
			return 0;
		}
	}
	return 1;
}

const char *asm_reg_name(BlccCodegen *g, const char *reg, long w,
    const char *mod, BlccNode *at)
{
	static const struct { const char *r; const char *n[4]; } NAMES[] = {
		{ "rax", { "%rax", "%eax", "%ax", "%al" } },
		{ "rbx", { "%rbx", "%ebx", "%bx", "%bl" } },
		{ "rcx", { "%rcx", "%ecx", "%cx", "%cl" } },
		{ "rdx", { "%rdx", "%edx", "%dx", "%dl" } },
		{ "rsi", { "%rsi", "%esi", "%si", "%sil" } },
		{ "rdi", { "%rdi", "%edi", "%di", "%dil" } },
		{ "rbp", { "%rbp", "%ebp", "%bp", "%bpl" } },
		{ "rsp", { "%rsp", "%esp", "%sp", "%spl" } },
		{ "r8", { "%r8", "%r8d", "%r8w", "%r8b" } },
		{ "r9", { "%r9", "%r9d", "%r9w", "%r9b" } },
		{ "r10", { "%r10", "%r10d", "%r10w", "%r10b" } },
		{ "r11", { "%r11", "%r11d", "%r11w", "%r11b" } },
		{ "r12", { "%r12", "%r12d", "%r12w", "%r12b" } },
		{ "r13", { "%r13", "%r13d", "%r13w", "%r13b" } },
		{ "r14", { "%r14", "%r14d", "%r14w", "%r14b" } },
		{ "r15", { "%r15", "%r15d", "%r15w", "%r15b" } },
	};
	int i;
	long idx;

	if (reg == 0) {
		asm_bad(g, at, "(null reg)", "operand has no register");
		return 0;
	}
	if (mod != 0 && strcmp(mod, "h") == 0) {
		static const struct { const char *r; const char *n; } H[] = {
			{ "rax", "%ah" }, { "rcx", "%ch" },
			{ "rdx", "%dh" }, { "rbx", "%bh" }
		};

		for (i = 0; i < 4; i++) {
			if (strcmp(H[i].r, reg) == 0) {
				return H[i].n;
			}
		}
		asm_bad(g, at, "%h", "'%h' exists only for ah/ch/dh/bh");
		return 0;
	}
	if (mod != 0 && strcmp(mod, "b") == 0) {
		w = 1;
	} else if (mod != 0 && strcmp(mod, "k") == 0) {
		w = 4;
	} else if (mod != 0 && strcmp(mod, "w") == 0) {
		w = 2;
	} else if (mod != 0 && strcmp(mod, "q") == 0) {
		w = 8;
	}
	idx = w == 8 ? 0 : w == 4 ? 1 : w == 2 ? 2 : w == 1 ? 3 : -1;
	if (idx < 0) {
		asm_bad(g, at, reg, "no register name at width");
		return 0;
	}
	for (i = 0; i < 16; i++) {
		if (strcmp(NAMES[i].r, reg) == 0) {
			return NAMES[i].n[idx];
		}
	}
	asm_bad(g, at, reg, "no register name");
	return 0;
}

int asm_norm_clobber(BlccCodegen *g, BlccNode *at, const char *raw, char *out, size_t cap)
{
	static const struct { const char *alias; const char *phys; } AL[] = {
		{ "ax", "rax" }, { "eax", "rax" }, { "rax", "rax" },
		{ "bx", "rbx" }, { "ebx", "rbx" }, { "rbx", "rbx" },
		{ "cx", "rcx" }, { "ecx", "rcx" }, { "rcx", "rcx" },
		{ "dx", "rdx" }, { "edx", "rdx" }, { "rdx", "rdx" },
		{ "si", "rsi" }, { "esi", "rsi" }, { "rsi", "rsi" },
		{ "di", "rdi" }, { "edi", "rdi" }, { "rdi", "rdi" },
		{ "sp", "rsp" }, { "esp", "rsp" }, { "rsp", "rsp" },
		{ "bp", "rbp" }, { "ebp", "rbp" }, { "rbp", "rbp" },
		{ "r8", "r8" }, { "r8d", "r8" }, { "r8b", "r8" },
		{ "r9", "r9" }, { "r9d", "r9" }, { "r9b", "r9" },
		{ "r10", "r10" }, { "r10d", "r10" }, { "r10b", "r10" },
		{ "r11", "r11" }, { "r11d", "r11" }, { "r11b", "r11" },
		{ "r12", "r12" }, { "r12d", "r12" }, { "r12b", "r12" },
		{ "r13", "r13" }, { "r13d", "r13" }, { "r13b", "r13" },
		{ "r14", "r14" }, { "r14d", "r14" }, { "r14b", "r14" },
		{ "r15", "r15" }, { "r15d", "r15" }, { "r15b", "r15" },
	};
	const char *s = raw;
	int i;

	if (s[0] == '%') {
		s++;
	}
	if (strcmp(s, "memory") == 0) {
		snprintf(out, cap, "memory");
		return 1;
	}
	if (strcmp(s, "cc") == 0 || strcmp(s, "flags") == 0) {
		snprintf(out, cap, "cc");
		return 1;
	}
	for (i = 0; i < 44; i++) {
		if (strcmp(s, AL[i].alias) == 0) {
			snprintf(out, cap, "%s", AL[i].phys);
			return 1;
		}
	}
	asm_bad(g, at, raw, "unknown clobber name");
	return 0;
}

/* Implicit uses/defs from template words (era _IMPLICIT stem table). */
void asm_implicit(const char *tmpl, const char **uses, int *n_use,
    const char **defs, int *n_def)
{
	static const struct { const char *stem; const char *u[3]; int nu;
	    const char *d[4]; int nd; } T[] = {
		{ "cmpxchg16b", { "rax", "rdx" }, 2, { "rax" }, 1 },
		{ "cmpxchg8b", { "rax", "edx" }, 2, { "rax" }, 1 },
		{ "cmpxchg", { "rax" }, 1, { "rax" }, 1 },
		{ "idiv", { "rdx", "rax" }, 2, { "rax", "rdx" }, 2 },
		{ "div", { "rdx", "rax" }, 2, { "rax", "rdx" }, 2 },
		{ "imul", { "rax" }, 1, { "rdx", "rax" }, 2 },
		{ "mul", { "rax" }, 1, { "rdx", "rax" }, 2 },
		{ "rdtscp", { 0 }, 0, { "rax", "rdx", "rcx" }, 3 },
		{ "rdtsc", { 0 }, 0, { "rax", "rdx" }, 2 },
		{ "rdpmc", { "rcx" }, 1, { "rax", "rdx" }, 2 },
		{ "rdmsr", { "rcx" }, 1, { "rax", "rdx" }, 2 },
		{ "wrmsr", { "rcx", "rax", "rdx" }, 3, { 0 }, 0 },
		{ "cpuid", { "rax", "rcx" }, 2, { "rax", "rbx", "rcx", "rdx" }, 4 },
		{ "xgetbv", { "rcx" }, 1, { "rax", "rdx" }, 2 },
		{ "xsetbv", { "rcx", "rax", "rdx" }, 3, { "rax" }, 1 },
		{ "mulx", { "rdx" }, 1, { 0 }, 0 },
		{ "lahf", { "rax" }, 1, { 0 }, 0 },
		{ "sahf", { "rax" }, 1, { 0 }, 0 },
		{ "syscall", { "rcx", "r11", "rax" }, 3, { "rcx", "r11", "rax" }, 3 },
		{ "sysret", { "rcx", "r11", "rax" }, 3, { "rcx", "r11", "rax" }, 3 },
		{ "rep", { "rcx", "rsi", "rdi" }, 3, { "rcx", "rsi", "rdi" }, 3 },
	};
	char word[64];
	int wi = 0, i, j, k;
	*n_use = 0;
	*n_def = 0;
	for (i = 0; tmpl[i] != '\0'; i++) {
		char c = tmpl[i];

		if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
		    || (c >= '0' && c <= '9') || c == '_') {
			if (wi < 63) {
				word[wi++] = c >= 'A' && c <= 'Z' ? c + 32 : c;
			}
		} else if (wi > 0) {
			word[wi] = '\0';
			for (k = 0; k < 21; k++) {
				if (strncmp(word, T[k].stem, strlen(T[k].stem))
				    == 0) {
					for (j = 0; j < T[k].nu; j++) {
						if (*n_use < 16) {
							uses[*n_use] = T[k].u[j];
							(*n_use)++;
						}
					}
					for (j = 0; j < T[k].nd; j++) {
						if (*n_def < 16) {
							defs[*n_def] = T[k].d[j];
							(*n_def)++;
						}
					}
					break;
				}
			}
			wi = 0;
		}
	}
	if (strstr(tmpl, "%cl") != 0 || strstr(tmpl, "%ecx") != 0) {
		uses[*n_use] = "rcx";
		(*n_use)++;
	}
}
char *asm_fmt(BlccCodegen *g, const char *fmt, ...)
{
	char buf[4096];
	va_list ap;
	int n;
	char *out;

	va_start(ap, fmt);
	n = vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	if (n < 0) {
		return 0;
	}
	out = blcc_arena_alloc(&g->c->arena, (size_t)n + 1);
	if (out == 0) {
		return 0;
	}
	memcpy(out, buf, (size_t)n + 1);
	return out;
}

long cg_slot_long(BlccCodegen *g, BlccNode *at)
{
	BlccNode *ln = blcc_ast_new(g->c, BLCC_AST_BUILTIN_TYPE, 0,
	    at->line, at->col);

	ln->text = "long";
	return cg_slot(g, cg_conv_ty(g, ln), at);
}

/* Imm fold: returns 1 and sets *is_sym/*val/*sym_name/*sym_off. */
