/*
 * c/src/main.c — blcc C engine, M8 T1 skeleton (DESIGN-v2 §3 C-SKELETON).
 * Version/usage entry ONLY: NO compiler stage exists here yet. The argv
 * is stubbed coherently with the DESIGN-v2 §4.1 BlccArgv grammar: every
 * mode (-E, -c, -o, --emit-asm, --link-static) is named in the usage and
 * LOUD-rejected rc 2 until T2 (arena/argv/diagnostic) and T8 (driver)
 * fill the grammar in — the rc law 0/2/3, ported from blcc/driver.py
 * §8, holds from the first line. The --version face is the NAMED NEW
 * C-ENGINE-ONLY product face (PLAN-v2 §T1 C2/F6); the Python engine's
 * loud-reject face is UNCHANGED.
 */
#include <stdio.h>
#include <string.h>

/* Pinned version-string literal: tests/test_c_rewrite_baseline.py
 * (test_version_face_pinned) asserts this byte-for-byte. */
#define BLCC_VERSION "blcc 0.8.0-c-skeleton"

static const char usage_text[] =
	"usage: blcc --version\n"
	"blcc: the compile modes (-E, -c, -o, --emit-asm, --link-static) "
	"ride the DESIGN-v2 §4.1 argv grammar and arrive with M8 T2/T8; "
	"the skeleton implements no compiler stage\n";

static int blcc_usage(void)
{
	fputs(usage_text, stderr);
	return 2;
}

const char *blcc_version(void)
{
	return BLCC_VERSION;
}

int main(int argc, char **argv)
{
	if (argc == 2 && strcmp(argv[1], "--version") == 0) {
		printf("%s\n", blcc_version());
		return 0;
	}
	return blcc_usage(); /* everything else: LOUD usage, rc 2 */
}
