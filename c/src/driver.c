/* c/src/driver.c — the blcc driver (DESIGN-v2 §4.5, T8): argv via
 * blcc_argv_parse (§4.1 arity), pp -> depfile write (gcc-measured
 * point) -> -E / lex -> parse -> codegen -> as/ld HERE (deleted T11).
 * Failure laws (era driver.py): -c diagnostics leave no -o file;
 * link failures rc 3 with scratch .s kept; -E needs no -o. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "blcc/argv.h"
#include "blcc/ast.h"
#include "blcc/codegen.h"
#include "blcc/depfile.h"
#include "blcc/driver.h"
#include "blcc/parser.h"
#include "blcc/preprocessor.h"
#include "blcc/runtime.h"
#include "blcc/token.h"

static char *join_lines(char **lines, int n)
{
	size_t total = 0;
	int i;
	char *buf, *p;

	for (i = 0; i < n; i++)
		total += strlen(lines[i]) + 1;
	buf = malloc(total + 1);
	p = buf;
	for (i = 0; i < n; i++) {
		size_t l = strlen(lines[i]);
		memcpy(p, lines[i], l);
		p += l;
		*p++ = '\n';
	}
	*p = 0;
	return buf;
}

static void collect_pp_opts(char **argv, int argc, BlccPpOpts *o)
{
	int i;

	memset(o, 0, sizeof(*o));
	o->inc = malloc(sizeof(char *) * (argc + 1));
	o->isystem = malloc(sizeof(char *) * (argc + 1));
	o->preincl = malloc(sizeof(char *) * (argc + 1));
	o->du_op = malloc(sizeof(char *) * (argc + 1));
	o->du_arg = malloc(sizeof(char *) * (argc + 1));
	for (i = 0; i < argc; i++) {
		const char *a = argv[i];
		if (strcmp(a, "-I") == 0 && i + 1 < argc)
			o->inc[o->n_inc++] = argv[++i];
		else if (strncmp(a, "-I", 2) == 0 && a[2])
			o->inc[o->n_inc++] = a + 2;
		else if (strcmp(a, "-isystem") == 0 && i + 1 < argc)
			o->isystem[o->n_isystem++] = argv[++i];
		else if (strncmp(a, "-isystem", 8) == 0 && a[8])
			o->isystem[o->n_isystem++] = a + 8;
		else if (strcmp(a, "-include") == 0 && i + 1 < argc)
			o->preincl[o->n_preincl++] = argv[++i];
		else if (strncmp(a, "-include", 8) == 0 && a[8])
			o->preincl[o->n_preincl++] = a + 8;
		else if (strcmp(a, "-std") == 0 && i + 1 < argc)
			o->std = argv[++i];
		else if (strncmp(a, "-std=", 5) == 0)
			o->std = a + 5;
		else if (strcmp(a, "-nostdinc") == 0)
			o->nostdinc = 1;
		else if (a[0] == '-' && (a[1] == 'D' || a[1] == 'U')) {
			const char *arg = a[2];
			char *op = malloc(2);
			op[0] = a[1];
			op[1] = 0;
			if (!arg[0] && i + 1 < argc)
				arg = argv[++i];
			o->du_op[o->n_du] = op;
			o->du_arg[o->n_du] = arg;
			o->n_du++;
		}
	}
}

static int run_tool(char **cmd, int verbose)
{
	int status;

	if (verbose) {
		int i;
		for (i = 0; cmd[i]; i++)
			printf("%s%s", i ? " " : "", cmd[i]);
		printf("\n");
		fflush(stdout);
	}
	if (fork() == 0) {
		execvp(cmd[0], cmd);
		_exit(127);
	}
	if (wait(&status) < 0)
		return 3;
	if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
		return 3;
	return 0;
}

static int write_file(const char *path, const char *text)
{
	FILE *fh = fopen(path, "w");
	if (!fh)
		return 2;
	fputs(text, fh);
	return fclose(fh) == 0 ? 0 : 2;
}

static char *scratch_path(const char *out, const char *ext)
{
	const char *base = strrchr(out, '/');
	char *stem = base ? strdup(base + 1) : strdup(out);
	char *buf = malloc(strlen(".tmp/") + strlen(stem) + 32);
	sprintf(buf, ".tmp/%s.%d%s", stem, (int)getpid(), ext);
	free(stem);
	return buf;
}

int blcc_assemble_to_object(BlccCtx *c, const char *asm_text,
			    const char *out_path)
{
	char *scratch = scratch_path(out_path, ".s");
	char *cmd[5];

	(void)c;
	mkdir(".tmp", 0777);
	if (write_file(scratch, asm_text) != 0)
		return 2;
	cmd[0] = "as";
	cmd[1] = "--64";
	cmd[2] = "-o";
	cmd[3] = (char *)out_path;
	cmd[4] = scratch;
	{
		int rc = run_tool(cmd, 0);
		unlink(scratch);
		return rc;
	}
}

int blcc_link_one(BlccCtx *c, const char *asm_text, const char *out_path)
{
	char *scratch_s, *scratch_o;
	char *ascmd[6], *ldcmd[6];
	int rc;

	(void)c;
	mkdir(".tmp", 0777);
	scratch_s = scratch_path(out_path, ".s");
	scratch_o = scratch_path(out_path, ".o");
	if (write_file(scratch_s, asm_text) != 0)
		return 2;
	ascmd[0] = "as"; ascmd[1] = "--64"; ascmd[2] = "-o";
	ascmd[3] = scratch_o; ascmd[4] = scratch_s; ascmd[5] = 0;
	rc = run_tool(ascmd, 0);
	if (rc != 0) {
		unlink(scratch_s);
		return rc;
	}
	ldcmd[0] = "ld"; ldcmd[1] = "-static"; ldcmd[2] = "-o";
	ldcmd[3] = (char *)out_path; ldcmd[4] = scratch_o; ldcmd[5] = 0;
	rc = run_tool(ldcmd, 0);
	unlink(scratch_s);
	unlink(scratch_o);
	return rc;
}

int blcc_link_static(BlccCtx *c, const char **ins, int n_ins,
		     const char *out_path)
{
	char *scratch_s, *scratch_o;
	char *ascmd[6];
	char **ldcmd;
	int i, rc;

	/* Blob assembled ONCE and prepended (DESIGN §4.5). */
	mkdir(".tmp", 0777);
	scratch_s = scratch_path(out_path, ".blob.s");
	scratch_o = scratch_path(out_path, ".blob.o");
	if (write_file(scratch_s, BLCC_RUNTIME_ASM) != 0)
		return 2;
	ascmd[0] = "as"; ascmd[1] = "--64"; ascmd[2] = "-o";
	ascmd[3] = scratch_o; ascmd[4] = scratch_s; ascmd[5] = 0;
	rc = run_tool(ascmd, 0);
	unlink(scratch_s);
	if (rc != 0)
		return rc;
	ldcmd = malloc(sizeof(char *) * (size_t)(n_ins + 5));
	ldcmd[0] = "ld"; ldcmd[1] = "-static"; ldcmd[2] = "-o";
	ldcmd[3] = (char *)out_path;
	ldcmd[4] = scratch_o;
	for (i = 0; i < n_ins; i++)
		ldcmd[5 + i] = (char *)ins[i];
	ldcmd[5 + n_ins] = 0;
	rc = run_tool(ldcmd, 0);
	unlink(scratch_o);
	free(ldcmd);
	return rc;
}

static int has_main(BlccNode *tu)
{
	int i;
	for (i = 0; i < tu->n_kids; i++) {
		BlccNode *d = tu->kids[i];
		if (d->kind == BLCC_AST_FUNC_DECL && d->text
		    && strcmp(d->text, "main") == 0 && d->n_kids >= 2)
			return 1;
	}
	return 0;
}

int blcc_driver_main(BlccCtx *c, int argc, char **argv)
{
	BlccArgv av;
	BlccDeps deps;
	BlccPpOpts opts;
	char **lines = 0;
	BlccPpDep *ppdeps = 0;
	int n_lines = 0, n_deps = 0, rc;

	/* Anchor CWD-relative tables (c/data/predefines.inc, .tmp
	 * scratch) to the repo root: exe_dir/../../ (c/build/blcc). */
	{
		char exe[4096];
		ssize_t el = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
		if (el > 0) {
			char *last = strrchr(exe, '/');
			if (last) {
				*last = 0; /* exe_dir; repo root is ../.. */
				strcat(exe, "/../..");
			}
			chdir(exe);
		}
	}

	if (blcc_argv_parse(c, argc, argv, &av) != 0)
		return 2;
	if (blcc_depfile_parse_wp(argv, argc, &deps) != 0)
		return 2;
	if (av.link_static)
		return blcc_link_static(c, av.ins, av.n_ins, av.out_path);

	collect_pp_opts(argv, argc, &opts);
	opts.emit_pragmas = av.pp_only;
	rc = blcc_pp_run(c, &opts, av.ins[0], &lines, &n_lines, &ppdeps,
			 &n_deps);
	if (rc != 0)
		return 2; /* pp failure: no depfile (gcc-measured) */

	if (blcc_deps_active(&deps)) {
		const char **all = malloc(sizeof(char *) * (size_t)(n_deps + 1));
		int k = 0, j;
		all[k++] = av.ins[0];
		for (j = 0; j < n_deps; j++)
			if (blcc_deps_wants_system(&deps) || !ppdeps[j].is_system)
				all[k++] = ppdeps[j].path;
		rc = blcc_depfile_write(c, &deps, av.ins[0], all, k);
		free(all);
		if (rc != 0)
			return rc;
	}

	if (av.pp_only) {
		FILE *out = stdout;
		int i;
		if (av.out_path) {
			out = fopen(av.out_path, "w");
			if (!out) {
				fprintf(stderr, "blcc: cannot open '%s'\n",
					av.out_path);
				return 2;
			}
		}
		for (i = 0; i < n_lines; i++)
			fprintf(out, "%s\n", lines[i]);
		if (out != stdout)
			fclose(out);
		return 0;
	}

	{
		char *text = join_lines(lines, n_lines);
		BlccSrc src;
		Tok *toks = 0;
		int n_toks = 0;
		BlccParser parser;
		BlccNode *tu = 0;
		char *asm_text;

		src.text = text;
		src.len = strlen(text);
		src.path = av.ins[0];
		if (blcc_lex(c, &src, &toks, &n_toks) != 0)
			goto fail;
		blcc_parser_init(&parser, c, toks, n_toks, av.ins[0]);
		if (blcc_parse_tu(&parser, &tu) != 0 || !tu)
			goto fail;
		if (!av.compile_only && !has_main(tu)) {
			fprintf(stderr, "%s:0:0: sema: no 'main' function "
				"defined (§8), found '<eof>'\n", av.ins[0]);
			goto fail;
		}
		asm_text = blcc_compile_tu(c, av.ins[0], tu);
		if (!asm_text)
			goto fail;
		if (!av.compile_only) {
			size_t bl = strlen(BLCC_RUNTIME_ASM);
			char *full = malloc(bl + strlen(asm_text) + 1);
			memcpy(full, BLCC_RUNTIME_ASM, bl);
			strcpy(full + bl, asm_text);
			asm_text = full;
		}
		if (av.emit_asm) {
			printf("%s", asm_text);
			if (write_file(strcat(strdup(av.out_path), ".s"),
				       asm_text) != 0)
				goto fail;
		}
		if (av.compile_only) {
			/* verbose echo via run path: assemble verbatim -o */
			char *scratch = scratch_path(av.out_path, ".s");
			char *cmd[6];
			int trc;
			mkdir(".tmp", 0777);
			if (write_file(scratch, asm_text) != 0)
				return 2;
			cmd[0] = "as"; cmd[1] = "--64"; cmd[2] = "-o";
			cmd[3] = (char *)av.out_path; cmd[4] = scratch; cmd[5] = 0;
			trc = run_tool(cmd, av.verbose);
			unlink(scratch);
			return trc;
		}
		{
			char *scratch_s, *scratch_o;
			char *ascmd[6], *ldcmd[6];
			int trc;
			mkdir(".tmp", 0777);
			scratch_s = scratch_path(av.out_path, ".s");
			scratch_o = scratch_path(av.out_path, ".o");
			if (write_file(scratch_s, asm_text) != 0)
				return 2;
			ascmd[0] = "as"; ascmd[1] = "--64"; ascmd[2] = "-o";
			ascmd[3] = scratch_o; ascmd[4] = scratch_s; ascmd[5] = 0;
			trc = run_tool(ascmd, av.verbose);
			if (trc != 0)
				return trc; /* scratch kept on failure */
			ldcmd[0] = "ld"; ldcmd[1] = "-static"; ldcmd[2] = "-o";
			ldcmd[3] = (char *)av.out_path; ldcmd[4] = scratch_o;
			ldcmd[5] = 0;
			trc = run_tool(ldcmd, av.verbose);
			if (trc != 0)
				return trc; /* scratch kept on failure */
			unlink(scratch_s);
			unlink(scratch_o);
			return 0;
		}
	}
fail:
	if (av.compile_only && av.out_path)
		unlink(av.out_path);
	return 2;
}
