/* blcc-as: stdin asm text -> stdout ELF64 object (T9 harness face). */
#include <stdio.h>
#include <stdlib.h>
#include "blcc/asm.h"

int main(void) {
    size_t cap = 1 << 16, len = 0;
    char *buf = malloc(cap);
    if (!buf) return 2;
    size_t r;
    while ((r = fread(buf + len, 1, cap - len, stdin)) > 0) {
        len += r;
        if (len == cap) { cap *= 2; buf = realloc(buf, cap); if (!buf) return 2; }
    }
    unsigned char *out; size_t out_len; char err[256];
    if (blcc_asm_assemble(buf, len, &out, &out_len, err, sizeof err) < 0) {
        fprintf(stderr, "%s\n", err);
        return 3;
    }
    fwrite(out, 1, out_len, stdout);
    return 0;
}
