/*
 * c/src/main.c — blcc C engine entry (M8 T8): the skeleton face is
 * retired; main() hands argv to blcc_driver_main (DESIGN-v2 §4.5).
 * The --version face (C2/F6, pinned literal) stays here.
 */
#include <stdio.h>
#include <string.h>

#include "blcc/driver.h"

/* Pinned version-string literal: tests/test_c_rewrite_baseline.py
 * (test_version_face_pinned) asserts this byte-for-byte. */
#define BLCC_VERSION "blcc 0.8.0-c-skeleton"

const char *blcc_version(void)
{
	return BLCC_VERSION;
}

int main(int argc, char **argv)
{
	static char slab[64 << 20];
	BlccCtx c;

	if (argc == 2 && strcmp(argv[1], "--version") == 0) {
		printf("%s\n", blcc_version());
		return 0;
	}
	blcc_ctx_init(&c, slab, sizeof(slab));
	return blcc_driver_main(&c, argc - 1, argv + 1);
}
