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
	/* T11-pre gap 5: the 64 MiB DESIGN-v2 §4.8 slab exhausts on
	 * the corpus (measured ~470 MB on kernel_sysctl.c.i before
	 * the typeof wall); 1 GiB covers the full parse with headroom. */
	static char slab[1 << 30];
	BlccCtx c;

	if (argc == 2 && strcmp(argv[1], "--version") == 0) {
		printf("%s\n", blcc_version());
		return 0;
	}
	blcc_ctx_init(&c, slab, sizeof(slab));
	return blcc_driver_main(&c, argc - 1, argv + 1);
}
