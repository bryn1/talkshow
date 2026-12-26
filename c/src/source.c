/*
 * c/src/source.c — blcc_source_read (DESIGN-v2 §4.1: "via sh_* only
 * (§4.8)"; M8 T2, MC 13792). Reads the whole file into the caller's
 * arena, NUL-terminates past the content, and hands back the §4.1
 * BlccSrc: text arena-owned, len the exact byte count, path an
 * arena-copy (ownership: nothing returned points outside the caller's
 * arena). Failures are the rc 2 tier of the rc law 0/2/3, surfaced as
 * §8 diagnostics (the era driver's pp-open posture: a file the compiler
 * cannot read is a diagnostic, never a crash, never a silent empty
 * source).
 *
 * sh_* (§4.8): prototypes declared locally — c/selfhost/shim.h is the
 * T12 row; definitions until then are the dev-host test link seam in
 * c/src/test_main.c. whence 2 = seek-end as the NUMERIC syscall constant
 * (no libc header exists in this tree); sh_open carries the real mode
 * (§4.8/§1.1: 0444, read-only flags 0).
 */
#include "blcc/source.h"

extern long sh_open(const char *path, long flags, long mode);
extern long sh_read(long fd, void *buf, long n);
extern long sh_lseek(long fd, long off, long whence);
extern long sh_close(long fd);
extern size_t strlen(const char *s); /* §4.9(b) usable library */

int blcc_source_read(BlccCtx *c, const char *path, BlccSrc *out)
{
	long fd = sh_open(path, 0, 0444);
	long sz;
	long got = 0;
	char *text;

	if (fd < 0) {
		blcc_diag(c, "source", path, 0, 0, "sh_open",
		          "cannot open input file");
		c->rc = 2;
		return 2;
	}
	sz = sh_lseek(fd, 0, 2); /* 2 = SEEK_END (§4.8 numeric law) */
	if (sz < 0) {
		sh_close(fd);
		blcc_diag(c, "source", path, 0, 0, "sh_lseek",
		          "cannot size input file");
		c->rc = 2;
		return 2;
	}
	sh_lseek(fd, 0, 0); /* 0 = SEEK_SET: back to the start to read */
	text = blcc_arena_alloc(&c->arena, (size_t)(sz + 1));
	while (got < sz) {
		long r = sh_read(fd, text + got, sz - got);
		if (r <= 0) {
			break;
		}
		got += r;
	}
	sh_close(fd);
	if (got != sz) {
		blcc_diag(c, "source", path, 0, 0, "sh_read",
		          "short read on input file");
		c->rc = 2;
		return 2;
	}
	text[sz] = 0; /* convenience byte; the offset law is out->len */
	out->text = text;
	out->len = (size_t)sz;
	out->path = blcc_arena_strdup(&c->arena, path, strlen(path));
	return 0;
}
