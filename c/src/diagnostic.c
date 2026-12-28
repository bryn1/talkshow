/*
 * c/src/diagnostic.c — the §8 diagnostic emitter (DESIGN-v2 §4.1;
 * M8 T2, MC 13792). Byte law, ported from the era oracle VERBATIM:
 *   blcc/lex_model.py:45  "{}:{}:{}: {}: {}, found '{}'".format(
 *                             file, line, col, phase, message, found)
 *   blcc/driver.py        sys.stderr.write(str(exc) + "\n")
 * so one emitted line is exactly:
 *   path ':' line ':' col ': ' phase ': ' message ', found \'' found '\' \n'
 * The message is fmt with %s expanded (one vararg per spec); any other
 * byte of fmt is copied verbatim (refuse-don't-guess). Output crosses
 * the §4.8 sh_write (fd 2); c->diag_seen is marked (rc 2 tier). Buffer
 * comes from the caller's arena (§4.9: all growth storage is the arena)
 * with the exact size — an ICE there would be the arena's own §4.1
 * contract, never a silent truncation.
 *
 * Variadic: the §4.1 signature pins `...`; the implementation rides the
 * M2 stdarg builtins (§4.9(a) row: ACCEPT-but-AVOID — this one
 * contract-pinned call site is the whole AVOID surface).
 */
#include "blcc/diagnostic.h"

extern long sh_write(long fd, const void *buf, long n);
/* §4.9(b) usable library: strlen/strcmp are the blob's ONE-source
 * functions (RUNTIME_ASM face); prototypes declared, no include. */
extern size_t strlen(const char *s);

static long diag_put(char *dst, const char *s)
{
	long n = 0;

	while (*s != 0) {
		dst[n] = *s;
		n++;
		s++;
	}
	return n;
}

/* Decimal int (the era renders line/col as Python ints; '-' when
 * negative — the ported str() shape). */
static long diag_put_int(char *dst, int v)
{
	char tmp[12];
	long t = 0;
	long n = 0;
	long u;
	long w = v;

	if (w < 0) {
		dst[0] = '-';
		n = 1;
		u = -w;
	} else {
		u = w;
	}
	do {
		tmp[t] = (char)('0' + (int)(u % 10));
		u /= 10;
		t++;
	} while (u != 0);
	while (t > 0) {
		dst[n] = tmp[t - 1];
		n++;
		t--;
	}
	return n;
}

void blcc_diag(BlccCtx *c, const char *phase, const char *path, int line,
               int col, const char *found, const char *fmt, ...)
{
	/* separators: ':' + ':' + ": " + ": " + ", found '" + "'\n" = 16;
	 * two ints reserve at most 11+11; then the parts + fmt (%s args
	 * counted, their "%s" spelling removed). */
	/* T11-pre2: a pending fold error may carry no found name. */
	if (found == 0) {
		found = "";
	}
	if (path == 0) {
		path = "";
	}
	if (phase == 0) {
		phase = "";
	}
	if (fmt == 0) {
		fmt = "";
	}
	long size = (long)strlen(path) + (long)strlen(phase)
		+ (long)strlen(found) + (long)strlen(fmt) + 16 + 22;
	const char *s = fmt;
	char *buf;
	char *p;
	__builtin_va_list ap;

	c->diag_seen = 1; /* rc 2 tier marker (§4.1) */

	__builtin_va_start(ap, fmt);
	while (*s != 0) {
		if (s[0] == '%' && s[1] == 's') {
			const char *va = __builtin_va_arg(ap, const char *);

			size += (long)strlen(va != 0 ? va : "") - 2;
			s += 2;
		} else {
			s++;
		}
	}
	__builtin_va_end(ap);

	buf = blcc_arena_alloc(&c->arena, (size_t)(size + 1));
	p = buf;
	p += diag_put(p, path);
	*p++ = ':';
	p += diag_put_int(p, line);
	*p++ = ':';
	p += diag_put_int(p, col);
	*p++ = ':';
	*p++ = ' ';
	p += diag_put(p, phase);
	*p++ = ':';
	*p++ = ' ';
	__builtin_va_start(ap, fmt);
	while (*fmt != 0) {
		if (fmt[0] == '%' && fmt[1] == 's') {
			p += diag_put(p, __builtin_va_arg(ap, const char *));
			fmt += 2;
		} else {
			*p++ = *fmt;
			fmt++;
		}
	}
	__builtin_va_end(ap);
	p += diag_put(p, ", found '");
	p += diag_put(p, found);
	*p++ = '\'';
	*p++ = '\n';

	sh_write(2, buf, (long)(p - buf));
}
