#ifndef BLCC_DEPFILE_H
#define BLCC_DEPFILE_H

#include "blcc.h"
#include "preprocessor.h"

/* Ported from blcc/depfile.py (M4 W4): the ONE -Wp,-MD/-MMD writer.
 * parse_wp answers 0 or 2 (bad token named on stderr); render/write
 * carry the measured 73-col wrap, escape, and stem+.o default-target
 * laws. deps[0] is the source (driver adds it; pp deps follow). */
typedef struct BlccDeps {
	const char *mode; /* "MD" | "MMD" | 0 */
	const char *file; /* -MD/-MMD operand */
	const char *mf;   /* -MF redirect */
	const char **targets;
	int n_targets;
} BlccDeps;

int blcc_depfile_parse_wp(char **argv, int argc, BlccDeps *d);
int blcc_deps_active(const BlccDeps *d);
int blcc_deps_wants_system(const BlccDeps *d);
const char *blcc_deps_path(const BlccDeps *d);
int blcc_depfile_is_forwardable(const char *token);
char *blcc_depfile_render(BlccCtx *c, const BlccDeps *d,
			  const char *src, const char **deps, int n_deps);
int blcc_depfile_write(BlccCtx *c, BlccDeps *d, const char *src,
		      const char **deps, int n_deps);

#endif /* BLCC_DEPFILE_H */
