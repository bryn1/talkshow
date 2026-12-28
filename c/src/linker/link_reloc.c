/* link_reloc.c — apply the §4.7 relocation subset (DESIGN-v2 §4.7):
 * PC32, PLT32, 64, 32, 32S. Anything else is LOUD rc 3 naming the type.
 * Formulas: R = S + A (- P for PC32/PLT32). S from blcc_resolve_global. */
#include <stdio.h>
#include <string.h>

#include "blcc/linker.h"

static const char *type_name(int t) {
	switch (t) {
	case 1: return "R_X86_64_64"; case 2: return "R_X86_64_PC32"; case 4: return "R_X86_64_PLT32";
	case 3: return "R_X86_64_GOT32";
	case 10: return "R_X86_64_32";
	case 11: return "R_X86_64_32S";
	case 24: return "R_X86_64_PC64";
	default: return "unknown";
	}
}

int blcc_apply_relocs(BlccCtx *c, BlccObj *const *objs, int n) {
	int i, j;
	for (i = 0; i < n; i++) {
		BlccObj *o = objs[i];
		for (j = 0; j < o->n_rels; j++) {
			BlccLinkRel *r = &o->rels[j];
			BlccLinkSec *tgt;
			unsigned char *place;
			unsigned long long s, p, val;
			int err = 0;
			if (r->sec < 0 || r->sec >= o->n_secs) {
				fprintf(stderr, "ld: %s: relocation against bad section\n",
					o->path);
				c->rc = 3;
				return 3;
			}
			tgt = &o->secs[r->sec];
			if (tgt->type == 8) { /* NOBITS: nothing to patch */
				continue;
			}
			if (!tgt->data || r->offset + (r->type == 1 ? 8 : 4) > tgt->size) {
				fprintf(stderr, "ld: %s: relocation out of bounds\n",
					o->path);
				c->rc = 3;
				return 3;
			}
			switch (r->type) {
			case 1: case 2: case 4: case 10: case 11: break;
			default:
				fprintf(stderr,
					"ld: %s: unsupported relocation type %s (%d)\n",
					o->path, type_name(r->type), r->type);
				c->rc = 3;
				return 3;
			}
			s = blcc_resolve_global(c, objs, n, o, r->sym, &err);
			if (err) {
				fprintf(stderr, "ld: %s: bad relocation symbol\n", o->path);
				c->rc = 3;
				return 3;
			}
			p = tgt->placed + r->offset;
			if (r->type == 2 || r->type == 4)
				val = s + (unsigned long long)r->addend - p;
			else
				val = s + (unsigned long long)r->addend;
			place = tgt->data + r->offset;
			if (r->type == 24) {
				int k;
				for (k = 0; k < 8; k++)
					place[k] = (unsigned char)(val >> (8 * k));
			} else {
				int k;
				for (k = 0; k < 4; k++)
					place[k] = (unsigned char)(val >> (8 * k));
			}
		}
	}
	return 0;
}

void blcc_link_err(BlccCtx *c, const char *fmt, const char *arg) {
	(void)c; (void)fmt; (void)arg;
}
