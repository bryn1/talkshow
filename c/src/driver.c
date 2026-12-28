/* c/src/driver.c — the blcc driver (DESIGN-v2 §4.5, T8/T11): argv via
 * blcc_argv_parse (§4.1 arity), pp -> depfile write (gcc-measured
 * point) -> -E / lex -> parse -> codegen -> internal assembler/linker
 * (T11: the as/ld shell-outs are DELETED; no external tool is exec'd).
 * Failure laws (era driver.py): -c diagnostics leave no -o file;
 * link failures rc 3; -E needs no -o. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "blcc/argv.h"
#include "blcc/asm.h"
#include "blcc/ast.h"
#include "blcc/codegen.h"
#include "blcc/depfile.h"
#include "blcc/driver.h"
#include "blcc/linker.h"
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

static int write_file(const char *path, const char *text)
{
	FILE *fh = fopen(path, "w");
	if (!fh)
		return 2;
	fputs(text, fh);
	return fclose(fh) == 0 ? 0 : 2;
}

static int write_bytes(const char *path, const unsigned char *data, size_t len)
{
	FILE *fh = fopen(path, "wb");
	if (!fh)
		return 2;
	if (len && fwrite(data, 1, len, fh) != len) {
		fclose(fh);
		return 2;
	}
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
	unsigned char *obj = 0;
	size_t obj_len = 0;
	char err[512];

	(void)c;
	if (blcc_asm_assemble(asm_text, strlen(asm_text), &obj, &obj_len,
			      err, sizeof(err)) < 0) {
		fprintf(stderr, "%s\n", err);
		return 3;
	}
	if (write_bytes(out_path, obj, obj_len) != 0) {
		free(obj);
		return 2;
	}
	free(obj);
	return 0;
}

int blcc_link_one(BlccCtx *c, const char *asm_text, const char *out_path)
{
	unsigned char *obj = 0;
	size_t obj_len = 0;
	char err[512];
	char *scratch_o;
	BlccObj *objs[1];
	int rc;

	mkdir(".tmp", 0777);
	if (blcc_asm_assemble(asm_text, strlen(asm_text), &obj, &obj_len,
			      err, sizeof(err)) < 0) {
		fprintf(stderr, "%s\n", err);
		return 3;
	}
	scratch_o = scratch_path(out_path, ".o");
	if (write_bytes(scratch_o, obj, obj_len) != 0) {
		free(obj);
		return 2;
	}
	free(obj);
	objs[0] = blcc_obj_read(c, scratch_o);
	if (!objs[0]) {
		unlink(scratch_o);
		return 3;
	}
	rc = blcc_link(c, objs, 1, objs[0], out_path);
	unlink(scratch_o);
	return rc;
}

int blcc_link_static(BlccCtx *c, const char **ins, int n_ins,
		     const char *out_path)
{
	char *scratch_o;
	BlccObj **objs;
	int i, rc = 0;

	/* Blob assembled ONCE and prepended, then ins[] in argv order
	 * (DESIGN §4.5); the internal linker does the merge (§4.7). */
	mkdir(".tmp", 0777);
	scratch_o = scratch_path(out_path, ".blob.o");
	if (blcc_assemble_to_object(c, BLCC_RUNTIME_ASM, scratch_o) != 0)
		return 3;
	objs = malloc(sizeof(char *) * (size_t)(n_ins + 1));
	objs[0] = blcc_obj_read(c, scratch_o);
	if (!objs[0]) { unlink(scratch_o); return 3; }
	for (i = 0; i < n_ins; i++) {
		objs[i + 1] = blcc_obj_read(c, ins[i]);
		if (!objs[i + 1]) { rc = 3; break; }
	}
	if (rc == 0)
		rc = blcc_link(c, objs, n_ins + 1, objs[0], out_path);
	unlink(scratch_o);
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
			/* T11: internal assembler, object lands at -o verbatim */
			rc = blcc_assemble_to_object(c, asm_text, av.out_path);
			if (rc != 0) {
				unlink(av.out_path);
				return rc;
			}
			return 0;
		}
		return blcc_link_one(c, asm_text, av.out_path);
	}
fail:
	if (av.compile_only && av.out_path)
		unlink(av.out_path);
	return 2;
}
