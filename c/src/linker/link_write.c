/* link_write.c — emit the static ET_EXEC (DESIGN-v2 §5.3):
 * ehdr + 4 LOAD phdrs (R headers, RX .text, R .rodata, RW .data+.bss),
 * then .text .rodata .data .bss .symtab .strtab .shstrtab.
 * Pages: 0x400000 headers, 0x401000 text, 0x402000 rodata, 0x403000 data.
 * No PT_DYNAMIC, no PT_GNU_STACK. Entry = resolved _start. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "blcc/linker.h"

#define PAGE 0x1000ULL
#define BASE 0x400000ULL

static void put16(unsigned char *p, unsigned v) { p[0] = v; p[1] = v >> 8; }
static void put32(unsigned char *p, unsigned v) {
	int i; for (i = 0; i < 4; i++) p[i] = (unsigned char)(v >> (8 * i));
}
static void put64(unsigned char *p, unsigned long long v) {
	int i; for (i = 0; i < 8; i++) p[i] = (unsigned char)(v >> (8 * i));
}
static unsigned long long align_up(unsigned long long v, unsigned long long a) {
	return a > 1 ? (v + a - 1) & ~(a - 1) : v;
}

typedef struct {
	const char *name;
	unsigned long long addr, off, size, memsz, align;
	unsigned type, flags;
} OutSec;

int blcc_write_exe(BlccCtx *c, BlccObj *const *objs, int n,
		   const char *out_path) {
	OutSec out[4];
	int i, j, ci;
	unsigned long long ends[4] = {0, 0, 0, 0};
	unsigned long long entry = 0;
	FILE *fh;
	/* Compute class extents from placed sections. */
	for (ci = 0; ci < 4; ci++) {
		unsigned long long m = 0;
		for (i = 0; i < n; i++)
			for (j = 0; j < objs[i]->n_secs; j++) {
				BlccLinkSec *s = &objs[i]->secs[j];
				if (s->is_class == ci && s->placed + s->size > m)
					m = s->placed + s->size;
			}
		ends[ci] = m;
	}
	out[0].name = ".text";  out[0].type = 1; out[0].flags = 0x6;
	out[0].addr = BASE + PAGE; out[0].off = PAGE;
	out[0].size = ends[0] ? ends[0] - (BASE + PAGE) : 0;
	out[0].align = 1;
	out[1].name = ".rodata"; out[1].type = 1; out[1].flags = 0x2;
	out[1].addr = BASE + 2 * PAGE; out[1].off = 2 * PAGE;
	out[1].size = ends[1] ? ends[1] - (BASE + 2 * PAGE) : 0;
	out[1].align = 1;
	out[2].name = ".data"; out[2].type = 1; out[2].flags = 0x3;
	out[2].addr = BASE + 3 * PAGE; out[2].off = 3 * PAGE;
	out[2].size = ends[2] ? ends[2] - (BASE + 3 * PAGE) : 0;
	out[2].align = 1;
	out[3].name = ".bss"; out[3].type = 8; out[3].flags = 0x3;
	out[3].addr = BASE + 3 * PAGE; out[3].off = 3 * PAGE;
	out[3].size = 0; out[3].align = 1;
	for (ci = 0; ci < 4; ci++) {
		unsigned long long a = 1;
		for (i = 0; i < n; i++)
			for (j = 0; j < objs[i]->n_secs; j++)
				if (objs[i]->secs[j].is_class == ci &&
				    objs[i]->secs[j].addralign > a)
					a = objs[i]->secs[j].addralign;
		out[ci].align = a;
	}
	/* .bss extent: highest placed NOBITS end, relative to data base. */
	{
		unsigned long long b = 0;
		for (i = 0; i < n; i++)
			for (j = 0; j < objs[i]->n_secs; j++) {
				BlccLinkSec *s = &objs[i]->secs[j];
				if (s->is_class == 3 && s->placed + s->size > b)
					b = s->placed + s->size;
			}
		out[3].size = b ? b - (BASE + 3 * PAGE) : 0;
		out[3].memsz = out[3].size;
	}
	/* Entry = _start (first strong/weak definition wins via resolve). */
	for (i = 0; i < n; i++)
		for (j = 0; j < objs[i]->n_syms; j++) {
			if (objs[i]->syms[j].name &&
			    strcmp(objs[i]->syms[j].name, "_start") == 0 &&
			    objs[i]->syms[j].shndx != 0 &&
			    (objs[i]->syms[j].info >> 4) != 0) {
				entry = blcc_sym_addr(objs[i], &objs[i]->syms[j]);
				goto have_entry;
			}
		}
	fprintf(stderr, "ld: undefined reference to `_start'\n");
	c->rc = 3;
	return 3;
have_entry:
	/* Build strtab + symtab in memory. */
	{
		unsigned char *strtab = malloc(1024);
		unsigned char *symtab = NULL;
		unsigned long long str_off = 1, sym_size = 24;
		OutSec meta[3];
		unsigned char *shstr;
		unsigned long long shstr_off[8];
		unsigned long long hdr_off, off;
		size_t total = 0;
		int nsh = 8;
		*strtab = 0;
		symtab = malloc(65536);
		memset(symtab, 0, 24); /* null symbol */
		for (i = 0; i < n; i++) {
			for (j = 0; j < objs[i]->n_syms; j++) {
				BlccLinkSym *s = &objs[i]->syms[j];
				unsigned long long noff;
				if (!s->name || s->name[0] == 0) continue;
				noff = str_off;
				memcpy(strtab + str_off, s->name, strlen(s->name) + 1);
				str_off += strlen(s->name) + 1;
				{
					unsigned char *e = symtab + sym_size;
					put32(e, (unsigned)noff);
					e[4] = s->info;
					put16(e + 6, s->shndx ? (unsigned short)(s->shndx < objs[i]->n_secs
						&& objs[i]->secs[s->shndx].is_class >= 0
						? objs[i]->secs[s->shndx].is_class + 1 : 0)
						: 0);
					put64(e + 8, blcc_resolve_global(c, objs, n,
						objs[i], j, NULL));
					put64(e + 16, s->size);
				}
				sym_size += 24;
			}
		}
		(void)total;
		hdr_off = align_up(3 * PAGE + out[2].size + out[3].size, 8);
		meta[0].name = ".symtab"; meta[0].type = 2; meta[0].flags = 0;
		meta[0].addr = 0; meta[0].off = hdr_off; meta[0].size = sym_size;
		meta[0].align = 8;
		meta[1].name = ".strtab"; meta[1].type = 3; meta[1].flags = 0;
		meta[1].addr = 0; meta[1].off = hdr_off + sym_size;
		meta[1].size = str_off; meta[1].align = 1;
		meta[2].name = ".shstrtab"; meta[2].type = 3; meta[2].flags = 0;
		meta[2].addr = 0; meta[2].off = hdr_off + sym_size + str_off;
		meta[2].size = 0; meta[2].align = 1;
		shstr = malloc(256);
		*shstr = 0;
		shstr_off[0] = 0;
		{
			const char *names[8] = {".text", ".rodata", ".data", ".bss",
				".symtab", ".strtab", ".shstrtab"};
			unsigned long long p = 1;
			for (i = 0; i < 7; i++) {
				shstr_off[i] = p;
				memcpy(shstr + p, names[i], strlen(names[i]) + 1);
				p += strlen(names[i]) + 1;
			}
			meta[2].size = p;
		}
		(void)off;
		fh = fopen(out_path, "wb");
		if (!fh) {
			fprintf(stderr, "ld: cannot open output '%s'\n", out_path);
			c->rc = 3;
			return 3;
		}
		/* ehdr */
		{
			unsigned char eh[64];
			memset(eh, 0, sizeof(eh));
			eh[0] = 0x7f; eh[1] = 'E'; eh[2] = 'L'; eh[3] = 'F';
			eh[4] = 2; eh[5] = 1; eh[6] = 1;
			put16(eh + 16, 2); put16(eh + 18, 62); put32(eh + 20, 1);
			put64(eh + 24, entry); put64(eh + 32, 64);
			put64(eh + 40, 0); put32(eh + 48, 0);
			put16(eh + 52, 64); put16(eh + 54, 56); put16(eh + 56, 4);
			put16(eh + 58, 64); put16(eh + 60, (unsigned)nsh);
			put16(eh + 62, 7);
			fwrite(eh, 1, 64, fh);
		}
		/* phdrs: R headers, RX text, R rodata, RW data(+bss mem). */
		{
			unsigned char ph[4][56];
			unsigned long long rw_mem = out[2].size + out[3].size;
			memset(ph, 0, sizeof(ph));
			put32(ph[0], 1); put32(ph[0] + 4, 4);
			put64(ph[0] + 8, 0); put64(ph[0] + 16, BASE);
			put64(ph[0] + 24, BASE); put64(ph[0] + 32, 64 + 4 * 56);
			put64(ph[0] + 40, 64 + 4 * 56); put64(ph[0] + 48, 0x1000);
			put32(ph[1], 1); put32(ph[1] + 4, 5);
			put64(ph[1] + 8, out[0].off); put64(ph[1] + 16, out[0].addr);
			put64(ph[1] + 24, out[0].addr); put64(ph[1] + 32, out[0].size);
			put64(ph[1] + 40, out[0].size); put64(ph[1] + 48, 0x1000);
			put32(ph[2], 1); put32(ph[2] + 4, 4);
			put64(ph[2] + 8, out[1].off); put64(ph[2] + 16, out[1].addr);
			put64(ph[2] + 24, out[1].addr); put64(ph[2] + 32, out[1].size);
			put64(ph[2] + 40, out[1].size); put64(ph[2] + 48, 0x1000);
			put32(ph[3], 1); put32(ph[3] + 4, 6);
			put64(ph[3] + 8, out[2].off); put64(ph[3] + 16, out[2].addr);
			put64(ph[3] + 24, out[2].addr); put64(ph[3] + 32, out[2].size);
			put64(ph[3] + 40, rw_mem); put64(ph[3] + 48, 0x1000);
			for (i = 0; i < 4; i++) fwrite(ph[i], 1, 56, fh);
		}
		/* Pad to first page, then write class bytes in order. */
		{
			unsigned char zero[PAGE];
			memset(zero, 0, sizeof(zero));
			fwrite(zero, 1, PAGE - 64 - 4 * 56, fh);
		}
		for (ci = 0; ci < 3; ci++) {
			if (out[ci].off > (unsigned long long)ftell(fh)) {
				unsigned char zero[PAGE];
				memset(zero, 0, sizeof(zero));
				fwrite(zero, 1, out[ci].off - (unsigned long long)ftell(fh), fh);
			}
			for (i = 0; i < n; i++)
				for (j = 0; j < objs[i]->n_secs; j++) {
					BlccLinkSec *s = &objs[i]->secs[j];
					if (s->is_class != ci || s->size == 0) continue;
					if ((unsigned long long)ftell(fh) < s->foff) {
						unsigned char z[256];
						memset(z, 0, sizeof(z));
						while ((unsigned long long)ftell(fh) < s->foff)
							fwrite(z, 1, 1, fh);
					}
					if (s->data)
						fwrite(s->data, 1, s->size, fh);
				}
		}
		/* .symtab, .strtab, .shstrtab, then section headers. */
		while ((unsigned long long)ftell(fh) < meta[0].off) fputc(0, fh);
		fwrite(symtab, 1, sym_size, fh);
		fwrite(strtab, 1, str_off, fh);
		fwrite(shstr, 1, meta[2].size, fh);
		{
			unsigned long long shoff = align_up((unsigned long long)ftell(fh), 8);
			while ((unsigned long long)ftell(fh) < shoff) fputc(0, fh);
			/* null section */
			{ unsigned char z[64]; memset(z, 0, sizeof(z)); fwrite(z, 1, 64, fh); }
			for (i = 0; i < 8; i++) {
				unsigned char sh[64];
				OutSec *os = i < 4 ? &out[i] : &meta[i - 4];
				memset(sh, 0, sizeof(sh));
				put32(sh, (unsigned)shstr_off[i]);
				put32(sh + 4, (unsigned)os->type);
				put64(sh + 8, os->flags);
				put64(sh + 16, os->addr);
				put64(sh + 24, os->off);
				put64(sh + 32, os->size);
				put32(sh + 40, i == 4 ? 5 : 0); /* symtab sh_link = strtab */
				put32(sh + 44, 0); /* sh_info: first non-local */
				put64(sh + 48, os->align);
				put64(sh + 56, i == 4 ? 24 : 0); /* sh_entsize */
				fwrite(sh, 1, 64, fh);
			}
			/* Patch ehdr e_shoff. */
			{
				unsigned char shoff_b[8];
				put64(shoff_b, shoff);
				fseek(fh, 40, SEEK_SET);
				fwrite(shoff_b, 1, 8, fh);
			}
		}
		if (fclose(fh) == 0) chmod(out_path, 0755);
		free(strtab); free(symtab); free(shstr);
		return 0;
	}
}
