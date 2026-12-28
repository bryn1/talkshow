#ifndef BLCC_DRIVER_H
#define BLCC_DRIVER_H

#include "blcc.h"

/* DESIGN-v2 §4.5 driver face: rc 0/2/3. Modes -E, -c, link-one,
 * --link-static; arity via blcc_argv_parse (§4.1). T11: the -c/link
 * paths use the internal assembler/linker; no external as/ld is exec'd. */
int blcc_driver_main(BlccCtx *c, int argc, char **argv);
int blcc_assemble_to_object(BlccCtx *c, const char *asm_text,
			    const char *out_path);
int blcc_link_one(BlccCtx *c, const char *asm_text, const char *out_path);
int blcc_link_static(BlccCtx *c, const char **ins, int n_ins,
		     const char *out_path);
int blcc_cc_wrapper_main(const char *prog, int argc, char **argv);

#endif /* BLCC_DRIVER_H */
