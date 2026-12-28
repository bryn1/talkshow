#ifndef BLCC_ASM_H
#define BLCC_ASM_H

#include <stddef.h>

/* Internal assembler (DESIGN-v2 §5, T9): AT&T subset -> ELF64 relocatable
 * object, byte-faithful to GNU as 2.38 on the sealed BC-2 corpus.
 * Self-contained: no BlccCtx, no host `as`. On error returns -1 and
 * fills err (when non-NULL) with an `asm:` diagnostic. */
int blcc_asm_assemble(const char *text, size_t len,
		      unsigned char **out, size_t *out_len,
		      char *err, size_t err_cap);

#endif /* BLCC_ASM_H */
