/* link_input.c — parse one ELF64 relocatable object (DESIGN-v2 §4.7).
 * Rejects anything that is not an ELF64-LE x86-64 relocatable with a
 * loud rc 3 naming the file. Sections/symbols/relocs are copied out;
 * the source file is closed before returning. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "blcc/linker.h"

#define SHSTR(s) (s->type == 3)
#define SHT_SYMTAB 2
#define SHT_STRTAB 3
#define SHT_RELA 4
#define SHT_NOBITS 8

static int rd_le16(const unsigned char *p) { return p[0] | (p[1] << 8); }
static unsigned rd_le32(const unsigned char *p) {
	return (unsigned)p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16) |
	       ((unsigned)p[3] << 24);
}
static unsigned long long rd_le64(const unsigned char *p) {
	unsigned long long v = 0;
	int i;
	for (i = 0; i < 8; i++) v |= (unsigned long long)p[i] << (8 * i);
	return v;
}

static char *dupstr(const unsigned char *base, unsigned off) {
	const char *s = (const char *)(base + off);
	char *d = malloc(strlen(s) + 1);
	if (d) strcpy(d, s);
	return d;
}

static int grow_secs(BlccObj *o) {
	if (o->n_secs < o->cap_secs) return 1;
	o->cap_secs = o->cap_secs ? o->cap_secs * 2 : 16;
	o->secs = realloc(o->secs, sizeof(BlccLinkSec) * (size_t)o->cap_secs);
	return o->secs != NULL;
}
static int grow_syms(BlccObj *o) {
	if (o->n_syms < o->cap_syms) return 1;
	o->cap_syms = o->cap_syms ? o->cap_syms * 2 : 32;
	o->syms = realloc(o->syms, sizeof(BlccLinkSym) * (size_t)o->cap_syms);
	return o->syms != NULL;
}
static int grow_rels(BlccObj *o) {
	if (o->n_rels < o->cap_rels) return 1;
	o->cap_rels = o->cap_rels ? o->cap_rels * 2 : 32;
	o->rels = realloc(o->rels, sizeof(BlccLinkRel) * (size_t)o->cap_rels);
	return o->rels != NULL;
}

static int class_of(unsigned flags, unsigned type, BlccObj *o) {
	/* §4.7 flag classes: AX text, A-not-W rodata, WA PROGBITS data,
	 * WA NOBITS bss. Anything else alloc = outside the sealed subset. */
	if (!(flags & 0x2)) return -1; /* not SHF_ALLOC: caller skips */
	if (flags & 0x4) return 0;     /* SHF_EXECINSTR */
	if (flags & 0x1) {             /* SHF_WRITE */
		(void)o;
		return type == SHT_NOBITS ? 3 : 2;
	}
	return 1;                      /* SHF_ALLOC only: rodata */
}

BlccObj *blcc_obj_read(BlccCtx *c, const char *path)
{
	FILE *fh = fopen(path, "rb");
	unsigned char eh[64];
	long fsz;
	unsigned char *buf;
	unsigned e_shoff, e_shentsize, e_shnum, e_shstrndx, i;
	BlccObj *o;
	BlccLinkSec *shstr = NULL;

	if (!fh) {
		fprintf(stderr, "ld: cannot open input file '%s'\n", path);
		c->rc = 3;
		return NULL;
	}
	if (fread(eh, 1, sizeof(eh), fh) != sizeof(eh) ||
	    eh[0] != 0x7f || eh[1] != 'E' || eh[2] != 'L' || eh[3] != 'F' ||
	    eh[4] != 2 || eh[5] != 1 || rd_le16(eh + 18) != 62 ||
	    rd_le16(eh + 16) != 1) {
		fprintf(stderr, "ld: '%s': not an ELF64 x86-64 relocatable object\n",
			path);
		fclose(fh);
		c->rc = 3;
		return NULL;
	}
	fseek(fh, 0, SEEK_END);
	fsz = ftell(fh);
	fseek(fh, 0, SEEK_SET);
	buf = malloc((size_t)fsz ? (size_t)fsz : 1);
	if (!buf || fread(buf, 1, (size_t)fsz, fh) != (size_t)fsz) {
		fclose(fh);
		c->rc = 3;
		return NULL;
	}
	fclose(fh);
	e_shoff = (unsigned)rd_le64(eh + 40);
	e_shentsize = rd_le16(eh + 58);
	e_shnum = rd_le16(eh + 60);
	e_shstrndx = rd_le16(eh + 62);
	if (e_shoff == 0 || e_shentsize < 64 || e_shnum == 0 ||
	    e_shstrndx >= e_shnum) {
		fprintf(stderr, "ld: '%s': malformed section header table\n", path);
		free(buf);
		c->rc = 3;
		return NULL;
	}
	o = calloc(1, sizeof(*o));
	if (!o) { free(buf); return NULL; }
	o->path = malloc(strlen(path) + 1);
	if (o->path) strcpy(o->path, path);
	for (i = 0; i < e_shnum; i++) {
		const unsigned char *s = buf + e_shoff + i * e_shentsize;
		BlccLinkSec *sec;
		if (!grow_secs(o)) break;
		sec = &o->secs[o->n_secs++];
		memset(sec, 0, sizeof(*sec));
		sec->type = rd_le32(s + 4);
		sec->flags = rd_le64(s + 8);
		sec->addr = rd_le64(s + 16);
		sec->offset = rd_le64(s + 24);
		sec->size = rd_le64(s + 32);
		sec->link = rd_le32(s + 40);
		sec->info = rd_le32(s + 44);
		sec->addralign = rd_le64(s + 48);
		sec->is_class = class_of(sec->flags, sec->type, o);
		sec->present = 1;
		if (sec->type != SHT_NOBITS && sec->size > 0) {
			sec->data = malloc(sec->size ? sec->size : 1);
			if (sec->data)
				memcpy(sec->data, buf + sec->offset, sec->size);
		}
		if ((int)i == (int)e_shstrndx) shstr = sec;
	}
	if (o->n_secs != e_shnum) { free(buf); c->rc = 3; return o; }
	/* Section names from the shstrtab. */
	if (shstr && shstr->data) {
		for (i = 0; i < e_shnum; i++) {
			unsigned no = rd_le32(buf + e_shoff + i * e_shentsize);
			if (no < shstr->size)
				o->secs[i].name = dupstr(shstr->data, no);
		}
	}
	/* Symbols + relocs. */
	for (i = 0; i < e_shnum; i++) {
		BlccLinkSec *sec = &o->secs[i];
		if (sec->type == SHT_SYMTAB && sec->link < e_shnum) {
			unsigned long long n = sec->size / 24, k;
			BlccLinkSec *str = &o->secs[sec->link];
			for (k = 0; k < n; k++) {
				const unsigned char *s = buf + sec->offset + k * 24;
				BlccLinkSym *sy;
				if (!grow_syms(o)) break;
				sy = &o->syms[o->n_syms++];
				memset(sy, 0, sizeof(*sy));
				if (str->data)
					sy->name = dupstr(str->data, rd_le32(s));
				sy->info = s[4];
				sy->shndx = rd_le16(s + 6);
				sy->value = rd_le64(s + 8);
				sy->size = rd_le64(s + 16);
			}
		} else if (sec->type == SHT_RELA && sec->link < e_shnum) {
			unsigned long long n = sec->size / 24, k;
			/* SHT_RELA entries: offset, info(sym<<32|type), addend. */
			(void)sec->info;
			for (k = 0; k < n; k++) {
				const unsigned char *r = buf + sec->offset + k * 24;
				BlccLinkRel *rel;
				if (!grow_rels(o)) break;
				rel = &o->rels[o->n_rels++];
				memset(rel, 0, sizeof(*rel));
				rel->sec = (int)sec->info; /* target section */
				rel->offset = rd_le64(r);
				rel->sym = (int)(rd_le64(r + 8) >> 32);
				rel->type = (int)(rd_le64(r + 8) & 0xffffffffULL);
				rel->addend = (long long)rd_le64(r + 16);
			}
		}
	}
	free(buf);
	return o;
}
