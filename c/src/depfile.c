/* c/src/depfile.c — the -Wp,-MD/-MMD writer, ported verbatim from
 * blcc/depfile.py (M4 W4, MC 12581): parse_wp comma law, 73-col wrap,
 * space/# escape, -MT/-MQ accumulate, stem+.o default target. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "blcc/depfile.h"

static int has_prefix(const char *s, const char *p)
{
	return strncmp(s, p, strlen(p)) == 0;
}

static const char *FORWARD[] = { "-MD", "-MMD", "-MF", "-MT", "-MQ", 0 };

int blcc_depfile_is_forwardable(const char *token)
{
	char *dup, *p, *comma;
	const char **f;
	int parts = 1;

	if (!has_prefix(token, "-Wp,"))
		return 0;
	dup = strdup(token + 4);
	for (p = dup; *p; p++)
		if (*p == ',')
			parts++;
	if (parts != 2)
		goto bad;
	comma = strchr(dup, ',');
	*comma = 0;
	if (comma[1] == 0)
		goto bad;
	for (f = FORWARD; *f; f++)
		if (strcmp(dup, *f) == 0) {
			free(dup);
			return 1;
		}
bad:
	free(dup);
	return 0;
}

int blcc_depfile_parse_wp(char **argv, int argc, BlccDeps *d)
{
	int i;

	memset(d, 0, sizeof(*d));
	for (i = 0; i < argc; i++) {
		char *dup, *comma, *flag;

		if (!has_prefix(argv[i], "-Wp,"))
			continue;
		dup = strdup(argv[i] + 4);
		if (strchr(dup, ',') == 0 || strchr(dup, ',') != strrchr(dup, ',')
		    || strchr(dup, ',')[1] == 0) {
			fprintf(stderr, "blcc: unknown -Wp subflag '%s'\n", argv[i]);
			free(dup);
			return 2;
		}
		comma = strchr(dup, ',');
		flag = dup;
		*comma = 0;
		if (strcmp(flag, "-MF") == 0)
			d->mf = strdup(comma + 1);
		else if (strcmp(flag, "-MT") == 0 || strcmp(flag, "-MQ") == 0) {
			d->targets = realloc(d->targets,
			    sizeof(char *) * (size_t)(d->n_targets + 1));
			d->targets[d->n_targets++] = strdup(comma + 1);
		} else if (strcmp(flag, "-MD") == 0 || strcmp(flag, "-MMD") == 0) {
			d->mode = strdup(flag + 1);
			d->file = strdup(comma + 1);
		} else {
			fprintf(stderr, "blcc: unknown -Wp subflag '%s'\n", argv[i]);
			free(dup);
			return 2;
		}
		free(dup);
	}
	return 0;
}

int blcc_deps_active(const BlccDeps *d) { return d->mode != 0; }
int blcc_deps_wants_system(const BlccDeps *d)
{
	return d->mode && strcmp(d->mode, "MD") == 0;
}
const char *blcc_deps_path(const BlccDeps *d) { return d->mf ? d->mf : d->file; }

static char *esc_dup(BlccCtx *c, const char *s)
{
	(void)c;
	return strdup(s); /* escape applied inline in render below */
}

static const char *default_target(BlccCtx *c, const char *src)
{
	const char *base = strrchr(src, '/');
	char *stem;
	const char *dot;

	(void)c;
	base = base ? base + 1 : src;
	dot = strrchr(base, '.');
	if (dot) {
		stem = strndup(base, (size_t)(dot - base));
	} else {
		stem = strdup(base);
	}
	{
		char *out = malloc(strlen(stem) + 3);
		strcpy(out, stem);
		strcat(out, ".o");
		free(stem);
		return out;
	}
}

char *blcc_depfile_render(BlccCtx *c, const BlccDeps *d, const char *src,
			  const char **deps, int n_deps)
{
	const char *target;
	char *buf;
	size_t cap = 1024, len = 0;
	int i, pos;

	(void)c;
	if (d->n_targets) {
		/* space-joined, raw */
		char *joined = malloc(1);
		joined[0] = 0;
		for (i = 0; i < d->n_targets; i++) {
			char *n = malloc(strlen(joined) + strlen(d->targets[i]) + 2);
			strcpy(n, joined);
			if (i)
				strcat(n, " ");
			strcat(n, d->targets[i]);
			free(joined);
			joined = n;
		}
		target = joined;
	} else {
		target = default_target(c, src);
	}
	buf = malloc(cap);
	len = snprintf(buf, cap, "%s:", target);
	pos = (int)len;
	for (i = 0; i < n_deps; i++) {
		const char *dep = deps[i];
		size_t dl = strlen(dep);
		/* escaped length: +1 per space/# */
		const char *q;
		size_t elen = dl;
		for (q = dep; *q; q++)
			if (*q == ' ' || *q == '#')
				elen++;
		if (pos + 1 + (int)elen > 73) {
			if (len + 4 > cap) {
				cap *= 2;
				buf = realloc(buf, cap);
			}
			memcpy(buf + len, " \\\n ", 4);
			len += 4;
			pos = 0;
		}
		if (len + elen + 2 > cap) {
			cap = (len + elen + 2) * 2;
			buf = realloc(buf, cap);
		}
		buf[len++] = ' ';
		for (q = dep; *q; q++) {
			if (*q == ' ' || *q == '#')
				buf[len++] = '\\';
			buf[len++] = *q;
		}
		pos += 1 + (int)elen;
	}
	if (len + 2 > cap) {
		cap *= 2;
		buf = realloc(buf, cap);
	}
	buf[len++] = '\n';
	buf[len] = 0;
	(void)esc_dup;
	return buf;
}

int blcc_depfile_write(BlccCtx *c, BlccDeps *d, const char *src,
		       const char **deps, int n_deps)
{
	FILE *fh;
	char *text;

	(void)c;
	fh = fopen(blcc_deps_path(d), "w");
	if (!fh) {
		fprintf(stderr, "blcc: cannot open depfile '%s'\n",
			blcc_deps_path(d));
		return 2;
	}
	text = blcc_depfile_render(c, d, src, deps, n_deps);
	fputs(text, fh);
	fclose(fh);
	free(text);
	return 0;
}
