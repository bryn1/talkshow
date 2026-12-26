/*
 * c/include/blcc/diagnostic.h — the §8 diagnostic format, byte law
 * ported VERBATIM from the era oracle: blcc/lex_model.py DiagError
 * renders "{}:{}:{}: {}: {}, found '{}'" and blcc/driver.py's stderr
 * channel writes str(exc) + "\n". rc law 0/2/3 (driver.py §2/§8): every
 * §8 diagnostic is the rc 2 tier; 3 is the external-tool tier and is
 * never minted here. (M8 T2, MC 13792.)
 */
#ifndef BLCC_DIAGNOSTIC_H
#define BLCC_DIAGNOSTIC_H

#include "blcc.h"

/* Emits `path:line:col: phase: fmt, found 'found'` + "\n" on stderr
 * (fd 2) through the §4.8 sh_write, and marks c->diag_seen. fmt expands
 * %s (one vararg per spec); every other fmt byte is copied verbatim —
 * refuse, don't guess (the era DiagError messages carry no other
 * conversions). */
void blcc_diag(BlccCtx *c, const char *phase, const char *path, int line,
               int col, const char *found, const char *fmt, ...);

#endif /* BLCC_DIAGNOSTIC_H */
