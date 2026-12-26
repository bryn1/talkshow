/*
 * c/include/blcc/source.h — source text + offsets (DESIGN-v2 §4.1).
 * BlccSrc is (text, len, path): text is arena-owned and NUL-terminated
 * at [len] (a convenience byte; the OFFSET LAW is len), path is
 * arena-copied so the struct outlives the caller's argv strings —
 * ownership rule: nothing a module hands back points outside the
 * caller's arena (§4.1/§4.9). (M8 T2, MC 13792.)
 */
#ifndef BLCC_SOURCE_H
#define BLCC_SOURCE_H

#include "blcc.h"

typedef struct BlccSrc {
	const char *text;
	size_t len;
	const char *path;
} BlccSrc;

/* Via sh_* only (§4.8 — the sole I/O mechanism). rc 0 on success; a
 * read failure answers rc 2 + a `source:` §8 diagnostic (rc law
 * 0/2/3). */
int blcc_source_read(BlccCtx *c, const char *path, BlccSrc *out);

#endif /* BLCC_SOURCE_H */
