/* c/src/cc_wrapper.c — blcc-cc kbuild wrapper, ported from
 * blcc/cc_wrapper.py (DESIGN §3.2 ladder L1-L6, §3.4 ledger law).
 * Single O_APPEND write per ledger line; delegation/probe ledgers
 * separate. gcc delegation kept (VM350 furniture, DESIGN §4.5). */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "blcc/depfile.h"

static const char *ISA[] = { "-m16", "-m32", "-mregparm", "-march=i386",
    "-march=i16", "-fpic", "-fPIC", "-fPIE", "-fpie", "-Wa,", 0 };

static void ledger(const char *path, const char *line)
{
	int fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0644);
	if (fd < 0)
		return;
	dprintf(fd, "%s\n", line);
	close(fd);
}

static int run_gcc(char **argv, int argc)
{
	pid_t pid = fork();
	int status;
	char **cmd = malloc(sizeof(char *) * (size_t)(argc + 2));

	if (pid == 0) {
		int i;
		cmd[0] = "gcc";
		for (i = 0; i < argc; i++)
			cmd[i + 1] = argv[i];
		cmd[argc + 1] = 0;
		execvp("gcc", cmd);
		_exit(127);
	}
	wait(&status);
	free(cmd);
	return WIFEXITED(status) ? WEXITSTATUS(status) : 3;
}

static int loud2(const char *probel, const char *reason,
		 const char *detail, int code)
{
	char buf[8192];
	fprintf(stderr, "blcc-cc: %s: %s\n", reason, detail);
	snprintf(buf, sizeof(buf), "LOUD-EXIT2 %s %s rc%d", reason, detail, code);
	ledger(probel, buf);
	return code;
}

static int has_prefix(const char *s, const char *p)
{
	return strncmp(s, p, strlen(p)) == 0;
}

int blcc_cc_wrapper_main(const char *prog, int argc, char **argv)
{
	const char *deleg = getenv("BLCC_DELEGATE_LOG");
	const char *probel = getenv("BLCC_PROBE_LOG");
	const char *blcc_log = getenv("BLCC_BLCC_LOG");
	const char *missing[2];
	int nmiss = 0, i;
	const char *target = 0;
	int o_idx = -1, sflag = 0, kernel = 0, printtok = 0, vflag = 0,
	    werr = 0, waver = 0, wacount = 0, src_c = 0, src_S = 0;
	const char *cin = 0;
	const char *atfile = 0;
	const char **isa_hits = malloc(sizeof(char *) * (argc + 1));
	int n_isa = 0, j, k;

	if (!deleg || deleg[0] != '/')
		missing[nmiss++] = "BLCC_DELEGATE_LOG";
	if (!probel || probel[0] != '/')
		missing[nmiss++] = "BLCC_PROBE_LOG";
	if (nmiss) {
		fprintf(stderr,
			"blcc-cc: %s must be set to an ABSOLUTE ledger path "
			"— an uncaptured wrapper run is not a W0 posture "
			"(§3.4)\n", missing[0]);
		if (nmiss > 1)
			fprintf(stderr, "blcc-cc: %s\n", missing[1]);
		return 2;
	}
	for (i = 0; i < argc; i++) {
		if (strcmp(argv[i], "-o") == 0 && i + 1 < argc && o_idx < 0) {
			o_idx = i + 1;
			target = argv[i + 1];
			continue;
		}
		if (strcmp(argv[i], "-S") == 0)
			sflag = 1;
		else if (strcmp(argv[i], "-D__KERNEL__") == 0)
			kernel = 1;
		else if (has_prefix(argv[i], "-print-"))
			printtok = 1;
		else if (strcmp(argv[i], "--version") == 0)
			vflag = 1;
		else if (strcmp(argv[i], "/dev/null") == 0)
			cin = "null";
		else if (strcmp(argv[i], "-") == 0)
			cin = "stdin";
		else if (has_prefix(argv[i], "-Werror"))
			werr = 1;
		else if (has_prefix(argv[i], "-Wa,")) {
			wacount++;
			if (has_prefix(argv[i], "-Wa,--version"))
				waver = 1;
			isa_hits[n_isa++] = argv[i];
		} else {
			for (j = 0; ISA[j]; j++)
				if (has_prefix(argv[i], ISA[j])) {
					isa_hits[n_isa++] = argv[i];
					break;
				}
		}
		if (argv[i][0] == '@')
			atfile = argv[i];
		if (argv[i][0] != '-' && i != o_idx) {
			if (has_prefix(argv[i] + strlen(argv[i]) - 2, ".S"))
				src_S = 1;
			else if (has_prefix(argv[i] + strlen(argv[i]) - 2, ".c")
			    || has_prefix(argv[i] + strlen(argv[i]) - 2, ".i"))
				src_c = 1;
		}
	}
	if (printtok || vflag || cin) {
		const char *fam = "try-run-bit";
		char buf[8192];
		int rc;
		if (printtok)
			fam = "print";
		if (vflag)
			fam = "version";
		if (strcmp(fam, "try-run-bit") == 0 && cin && strcmp(cin, "stdin") == 0)
			fam = "version-stdin";
		if (waver)
			fam = "as-version";
		if (strcmp(fam, "try-run-bit") == 0 && wacount > 0)
			fam = "as-instr";
		if (strcmp(fam, "try-run-bit") == 0 && werr)
			fam = "try-run-cc";
		rc = run_gcc(argv, argc);
		snprintf(buf, sizeof(buf), "probe %s", fam);
		for (i = 0; i < argc; i++) {
			strcat(buf, " ");
			strcat(buf, argv[i]);
		}
		{
			char tail[16];
			snprintf(tail, sizeof(tail), " rc%d", rc);
			strcat(buf, tail);
		}
		ledger(probel, buf);
		return rc;
	}
	if (atfile) {
		char det[512];
		snprintf(det, sizeof(det), "%s (response files are not parsed, ever)",
			 atfile);
		return loud2(probel, "@file invocation", det, 2);
	}
	/* L4 class tables */
	{
		const char *cls = 0, *law = 0;
		if (src_S) {
			cls = "asm"; law = "§3.4-asm";
		} else if (sflag && target && has_prefix(target + strlen(target) - 2, ".s")) {
			cls = "sprod"; law = "§3.3-sprod";
		} else if (!kernel) {
			cls = "host"; law = "§3.1-tier";
		} else if (n_isa) {
			/* sorted join */
			static char joined[4096];
			joined[0] = 0;
			for (i = 0; i < n_isa; i++) {
				/* simple insertion sort by strcmp */
				for (j = i + 1; j < n_isa; j++)
					if (strcmp(isa_hits[j], isa_hits[i]) < 0) {
						const char *t = isa_hits[i];
						isa_hits[i] = isa_hits[j];
						isa_hits[j] = t;
					}
				if (i)
					strcat(joined, ",");
				strcat(joined, isa_hits[i]);
			}
			{
				static char clsbuf[4200];
				snprintf(clsbuf, sizeof(clsbuf), "isa:%s", joined);
				cls = clsbuf;
			}
			law = "§3.3-isa";
		}
		if (cls) {
			if (!target) {
				char buf[8192];
				snprintf(buf, sizeof(buf), "delegate  %s %s rc2", cls, law);
				ledger(deleg, buf);
				{
					char det[512];
					snprintf(det, sizeof(det),
						"%s-class invocation carries no -o operand", cls);
					return loud2(probel, "MISSING-TARGET", det, 2);
				}
			}
			{
				int rc = run_gcc(argv, argc);
				char buf[8192];
				snprintf(buf, sizeof(buf), "delegate %s %s %s rc%d",
					 target, cls, law, rc);
				ledger(deleg, buf);
				return rc;
			}
		}
	}
	if (!src_c) {
		char det[8192];
		det[0] = 0;
		for (i = 0; i < argc; i++) {
			if (i)
				strcat(det, " ");
			strcat(det, argv[i]);
		}
		{
			static char full[9000];
			snprintf(full, sizeof(full),
				"no .c input on a kernel-tier invocation: %s", det);
			return loud2(probel, "unknown shape", full, 2);
		}
	}
	for (i = 0; i < argc; i++)
		if (has_prefix(argv[i], "-Wp,")
		    && !blcc_depfile_is_forwardable(argv[i]))
			return loud2(probel,
				"-Wp subflag not implemented (W4 forwards -MD/-MMD/-MF/-MT/-MQ only)",
				argv[i], 2);
	for (i = 0; i < argc; i++)
		if (has_prefix(argv[i], "-g"))
			return loud2(probel, "-g on the blcc path", argv[i], 2);

	/* L6 filter */
	{
		char **accepted = malloc(sizeof(char *) * (argc + 1));
		char **ignored = malloc(sizeof(char *) * (argc + 1));
		int na = 0, ni = 0, has_v = 0;
		char *blcc_path;
		pid_t pid;
		int status, rc;

		i = 0;
		while (i < argc) {
			const char *a = argv[i];
			if (strcmp(a, "-o") == 0) {
				accepted[na++] = argv[i];
				if (i + 1 < argc)
					accepted[na++] = argv[i + 1];
				i += 2;
				continue;
			}
			if (strcmp(a, "-c") == 0 || strcmp(a, "-v") == 0
			    || strcmp(a, "-nostdinc") == 0
			    || has_prefix(a, "-D") || has_prefix(a, "-U")
			    || has_prefix(a, "-I") || has_prefix(a, "-isystem")
			    || has_prefix(a, "-include") || has_prefix(a, "-std=")
			    || a[0] != '-') {
				accepted[na++] = argv[i];
				if (strcmp(a, "-v") == 0)
					has_v = 1;
			} else if (has_prefix(a, "-Wp,")) {
				accepted[na++] = argv[i];
			} else if (has_prefix(a, "-W") || has_prefix(a, "-O")
			    || has_prefix(a, "-f") || has_prefix(a, "-m")) {
				ignored[ni++] = argv[i];
			} else {
				return loud2(probel, "unknown flag", a, 2);
			}
			i++;
		}
		accepted[na] = 0;
		if (has_v) {
			printf("blcc-cc: blcc argv:");
			for (k = 0; k < na; k++)
				printf(" %s", accepted[k]);
			printf("\n");
			if (ni) {
				fprintf(stderr, "blcc-cc: IGNORE-LOUD x%d:", ni);
				for (k = 0; k < ni; k++)
					fprintf(stderr, " %s", ignored[k]);
				fprintf(stderr, "\n");
			}
			fflush(stdout);
		}
		/* blcc = sibling of argv[0] */
		{
			const char *slash = strrchr(prog, '/');
			if (slash) {
				blcc_path = malloc((size_t)(slash - prog) + 8);
				memcpy(blcc_path, prog, (size_t)(slash - prog));
				strcpy(blcc_path + (slash - prog), "/blcc");
			} else {
				blcc_path = strdup("blcc");
			}
		}
		pid = fork();
		if (pid == 0) {
			execv(blcc_path, accepted);
			_exit(127);
		}
		wait(&status);
		rc = WIFEXITED(status) ? WEXITSTATUS(status) : 3;
		if (blcc_log) {
			char buf[1024];
			snprintf(buf, sizeof(buf), "blcc %s §3.5-c rc%d",
				 target ? target : "-", rc);
			ledger(blcc_log, buf);
		}
		return rc;
	}
}

int main(int argc, char **argv)
{
	return blcc_cc_wrapper_main(argv[0], argc - 1, argv + 1);
}
