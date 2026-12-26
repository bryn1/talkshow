/*
 * c/src/test_main.c — the C-side unit harness of the blcc C engine
 * (M8 T1 skeleton). Linked against main.o rebuilt with
 * -Dmain=blcc_skel_main (see c/Makefile), so the pinned version face
 * and the usage rc law are checked IN-PROCESS. Its exit code IS the
 * verdict: 0 green, 1 with the FAIL lines printed. Every later T-wave
 * extends this harness for its own module.
 */
#include <stdio.h>
#include <string.h>

/* The main.o seam (link law: c/Makefile test_main rule). */
const char *blcc_version(void);
int blcc_skel_main(int argc, char **argv);

static int fails;

#define CHECK(cond)                                                      \
	do {                                                           \
		if (!(cond)) {                                         \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, \
			       #cond);                               \
			fails++;                                       \
		}                                                      \
	} while (0)

int main(void)
{
	char *no_args[] = {NULL};
	char *version[] = {"blcc", "--version", NULL};
	char *compile[] = {"blcc", "-c", "x.c", "-o", "x.o", NULL};
	char *dup_version[] = {"blcc", "--version", "--version", NULL};

	/* The pinned face — same literal the Python-side baseline test
	 * asserts (tests/test_c_rewrite_baseline.py VERSION_STRING). */
	CHECK(strcmp(blcc_version(), "blcc 0.8.0-c-skeleton") == 0);
	CHECK(strncmp(blcc_version(), "blcc ", 5) == 0);
	/* rc law 0/2/3: --version rc 0; NO compiler stage exists, so
	 * every other invocation is LOUD usage rc 2. */
	CHECK(blcc_skel_main(2, version) == 0);
	CHECK(blcc_skel_main(1, no_args) == 2);
	CHECK(blcc_skel_main(5, compile) == 2);
	CHECK(blcc_skel_main(3, dup_version) == 2);
	if (fails == 0)
		printf("TEST_MAIN-OK\n");
	return fails ? 1 : 0;
}
