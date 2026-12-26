/*
 * c/src/pp_eval_num.c — the literal-number model + char-constant law
 * for the `#if` evaluator (the era pp_eval.py _number/_charc: radix
 * chains, ULL/UL/L/U typing with the signed-64 pattern law, the
 * multichar pack; M8 T4, MC 13792; split byte-faithful from pp_eval.c
 * by the MC 13792 phase-2 hygiene sweep / card 13840, DESIGN-v2 §3
 * PREPROC row). Pure: tokens in, (bits, u) out — the walk lives in
 * pp_eval.c; EV/EVP live in preprocessor.h (the row's shared surface).
 */
#include "blcc/blcc.h"
#include "blcc/preprocessor.h"
extern size_t strlen(const char *s);

static int is_hexe(int b)
{
	return (b >= '0' && b <= '9') || (b >= 'a' && b <= 'f')
		|| (b >= 'A' && b <= 'F');
}

static long hexe(int b)
{
	if (b <= '9')
		return b - '0';
	return (b & 0xF) + 9;
}

/* era _number: suffix walk, base by prefix, 64-bit wrap with the
 * decimal too-loud row (hex/oct/bin wrap silently — gcc cpp probe). */
EV pp_ev_number(EVP *p, const char *raw)
{
	EV r = pp_ev_zero();
	long j = (long)strlen(raw);
	long lcount = 0, k, base = 10;
	int u = 0, bad = 0, overflow = 0;
	unsigned long v = 0;
	const char *body;
	while (j > 0) {
		char c = raw[j - 1];
		if (c != 'u' && c != 'U' && c != 'l' && c != 'L')
			break;
		if (c == 'u' || c == 'U') {
			if (u) {
				pp_ev_err(p, "bad integer suffix", raw);
				return r;
			}
			u = 1;
		} else {
			lcount++;
			if (lcount > 2) {
				pp_ev_err(p, "bad integer suffix", raw);
				return r;
			}
		}
		j--;
	}
	body = blcc_arena_strdup(&p->c->arena, raw, (size_t)j);
	if (j == 0)
		bad = 1;
	else if (j >= 2 && body[0] == '0' && (body[1] == 'x' || body[1] == 'X'))
		base = 16;
	else if (j >= 2 && body[0] == '0' && (body[1] == 'b' || body[1] == 'B'))
		base = 2;
	else if (j > 1 && body[0] == '0')
		base = 8;
	else
		base = 10;
	{
		long start = base == 10 ? 0 : (base == 8 ? 1 : 2);
		if (base != 10 && j <= 2)
			bad = 1;                 /* "0x"/"0b": no payload */
		for (k = start; !bad && k < j; k++) {
			char c = body[k];
			int d;
			if (c >= '0' && c <= '9')
				d = c - '0';
			else if (c >= 'a' && c <= 'f')
				d = c - 'a' + 10;
			else if (c >= 'A' && c <= 'F')
				d = c - 'A' + 10;
			else
				d = 99;
			if (d >= base)
				bad = 1;
			else if (base != 10)
				v = v * (unsigned long)base
				    + (unsigned long)d;
			else {
				if (v > (~0UL - (unsigned long)d) / 10UL)
					overflow = 1;
				v = v * 10UL + (unsigned long)d;
			}
		}
	}
	if (bad) {
		pp_ev_err(p, "invalid pp-number", raw);
		return r;
	}
	if (overflow) {
		pp_ev_err(p, "integer constant is too large for its type", raw);
		return r;
	}
	if (!u && v > 0x7FFFFFFFFFFFFFFFUL)
		u = 1;                         /* too big for signed 64 */
	r.v = (long)v;
	r.u = u;
	return r;
}

/* era _char: bytes_ law; a single byte >= 0x80 signs (gcc '\xff'==-1);
 * multi packs v = v<<8|b (pack streaming — era's exact loop reduced to
 * its low-64 effect). */
EV pp_ev_charc(EVP *p, const char *raw)
{
	EV r = pp_ev_zero();
	BlccCtx *c = p->c;
	size_t l = strlen(raw);
	const char *body;
	size_t bl, i = 0;
	long nb = 0;
	unsigned long pack = 0, first = 0;
	body = blcc_arena_strdup(&c->arena, raw + 1,
	    (l >= 2 && raw[l - 1] == '\'') ? l - 2 : l - 1);
	bl = strlen(body);
	if (bl == 0) {
		pp_ev_err(p, "empty character constant", raw);
		return r;
	}
	while (i < bl) {
		unsigned long byte;
		if (body[i] != '\\') {
			byte = (unsigned char)body[i];
			i++;
			if (nb == 0)
				first = byte;
			pack = (pack << 8) | (byte & 0xFFUL);
			nb++;
			continue;
		}
		i++;
		if (i >= bl) {
			pp_ev_err(p, "unterminated escape in character constant",
			    raw);
			return r;
		}
		{
			char e = body[i];
			int esc = -1;
			if (e == 'n') esc = 10;
			else if (e == 't') esc = 9;
			else if (e == 'r') esc = 13;
			else if (e == 'a') esc = 7;
			else if (e == 'b') esc = 8;
			else if (e == 'f') esc = 12;
			else if (e == 'v') esc = 11;
			else if (e == '\\') esc = 92;
			else if (e == '\'') esc = 39;
			else if (e == '"') esc = 34;
			else if (e == '?') esc = 63;
			if (esc >= 0) {
				i++;
				byte = (unsigned long)esc;
			} else if (e == 'x') {
				size_t q = i + 1;
				unsigned long val = 0;
				while (q < bl && is_hexe((unsigned char)body[q])) {
					val = val * 16UL
					    + (unsigned long)hexe(body[q]);
					q++;
				}
				if (q == i + 1) {
					pp_ev_err(p, "\\x needs a hex digit", raw);
					return r;
				}
				i = q;
				byte = val & 0xFFUL;
			} else if (e >= '0' && e <= '7') {
				size_t q = i;
				unsigned long val = 0;
				while (q < bl && q - i < 3 && body[q] >= '0'
				    && body[q] <= '7') {
					val = val * 8UL
					    + (unsigned long)(body[q] - '0');
					q++;
				}
				i = q;
				byte = val & 0xFFUL;
			} else {
				char fnd[3];
				fnd[0] = '\\';
				fnd[1] = e;
				fnd[2] = '\0';
				pp_ev_err(p, "unknown escape",
				    blcc_arena_strdup(&c->arena, fnd, 2));
				return r;
			}
			if (nb == 0)
				first = byte;
			pack = (pack << 8) | (byte & 0xFFUL);
			nb++;
		}
	}
	if (nb == 1) {
		r.v = first < 0x80UL ? (long)first : (long)first - 0x100;
		return r;
	}
	r.v = (long)pack;
	return r;
}
