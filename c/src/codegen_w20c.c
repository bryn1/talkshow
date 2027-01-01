/* LINES reason (T6b): the D-A2 door and its effect-free walk are ONE
 * era seam (codegen_core 2071-2368, one home by the era's own law);
 * splitting the walk from its door duplicates the frame state.
 * codegen_w20c.c — the DISCARDED-EVALUATION DOOR (M4 W20c D-A2, era
 * blcc/codegen/codegen_core.py 2071-2368; MC 12404.2.232 / card 13272,
 * ported MC 13792 T6b / card 13857). The oracle -Os never materializes
 * an evaluation whose value is DROPPED and whose body TOUCHES NOTHING:
 * the era `_ex_call` checks the door BEFORE anything else, and a cleared
 * call emits ZERO bytes (the standalone copy then dies by itself at the
 * dead-static fixpoint, which already ships). The door opens ONLY where
 * the shipped W-V discard context says the value is dropped — in the
 * T6b reachable universe that is the EXPR-STATEMENT tail (comma-left,
 * void cast and discarded-conditional-arm contexts are T7 value faces);
 * ONLY for a call to a TU-DEFINED body (static OR strong global — the
 * march face widened the door to every definition, era 2330-2338); ONLY
 * over scalar/pointer params and effect-free arguments; ONLY when the
 * effect-free walk `_w20c_ef` clears the body. Doubt of any kind answers
 * FALSE: the shipped emission rides (over-keep, never under).
 *
 * The effect-free walk's question — "does evaluating this touch anything
 * the world can observe?" — is NOT the fold's "is this a constant?", so
 * it is its own walk, one home (era 2073-2098 verbatim law): an effect
 * is any asm or label address; any write that is not to a bare (or
 * indexed) local of THIS frame; a call that is not into a TU-defined
 * body this same walk clears (cycles and depth > 12 refuse); a
 * volatile-qualified object named (or typed) anywhere in the subtree; a
 * return/goto that ESCAPES a statement expression (the `se` depth). A
 * VOID-typed call met by the VALUE-side walk closes the door (the §2.4c
 * use-home law, era 2208-2227): the door may never delete the path TO
 * such a use-home. TypeOf operands are NEVER evaluated (§1 row 6c) —
 * the arm answers effect-free BY THE PREDICATE'S OWN LAW.
 *
 * Port notes (census rows in .tmp/T6b-evidence.md): the era walk carries
 * `asm_ok`/`cap` parameters — the GUARD-walk use of the same seam
 * (W20d D-E2) is the value/asm universe (T7), so this file ports the
 * DOOR posture only (asm_ok=false, cap=12 — era defaults at the single
 * T6b-reachable call site). The era IDENT arm answers volatile by
 * looking the name up in the frame and falling back to the GLOBALS dict;
 * the T6b universe has no file-scope objects (T6c data face), so an
 * out-of-frame name answers non-volatile, matching the era empty-globals
 * posture byte-for-byte. The era node-type volatile check (era 2255-
 * 2257) reads the converted `.type` payload the C AST nodes do not
 * carry; the frame/AST walks above cover every driven shape (any volatile
 * local or param IS in the frame) — the gap is the T7 value-subtree
 * census, in the safe over-keep direction never exercised. */

#include "blcc/codegen.h"
#include "blcc/codegen_int.h"

extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, unsigned long n);

#define W20_FRAME_MAX 256
#define W20_SEEN_MAX  32
#define W20_CAP       12            /* era depth budget (W20d D-E3) */

typedef struct {
	const char *nm[W20_FRAME_MAX];
	const BlccNode *ty[W20_FRAME_MAX];
	int n;
	int over;                     /* frame overflow: the DOOR refuses */
} W20Frame;

typedef struct {
	const char *nm[W20_SEEN_MAX];
	int n;
	int over;
} W20Seen;

/* ---- the volatile question (era _w20_qualified, w20_qualified.py) ---
 * "Does a declared type carry `qual` ANYWHERE" — the era walks the WHOLE
 * type dataclass graph (conservative on purpose: a `volatile` read must
 * never be answered from a map no matter where the qualifier sits).
 * The AST restatement walks every type-node descendant for a QUALIFIED
 * whose keyword text is "volatile". node_visit is the era `v is not cur`
 * self-edge guard; the budget cap answers volatile (era-safe over-keep).
 */
static int w20_qual_walk(const BlccNode *ty, int *budget);

static int
w20_qual_graph(const BlccNode *n, int *budget)
{
	int i;

	if (n == 0) {
		return 0;
	}
	if (--*budget <= 0) {
		return 1;
	}
	if (n->kind == BLCC_AST_QUALIFIED) {
		if (n->text != 0 && strcmp(n->text, "volatile") == 0) {
			return 1;
		}
	}
	for (i = 0; i < n->n_kids; i++) {
		if (n->kids[i] != n && w20_qual_graph(n->kids[i], budget)) {
			return 1;
		}
	}
	return 0;
}

static int
w20_qual_walk(const BlccNode *ty, int *budget)
{
	return w20_qual_graph(ty, budget);
}

/* ---- the frames (era _w20c_frame, codegen_core 2039-2069) -----------
 * Caller frame: the live slots of the function being emitted (the
 * emitter's own locals; era ent[2] — the C twin is the RAW AST ty the
 * bind stores since the converted QUAL drops the keyword).
 * Callee frame: params + every nested VarDecl of the body. */
static void
w20_frame_caller(BlccCodegen *g, W20Frame *fr)
{
	int i;

	fr->n = 0;
	fr->over = 0;
	for (i = 0; i < g->n_loc; i++) {
		if (g->loc[i].name == 0) {
			continue;
		}
		if (fr->n >= W20_FRAME_MAX) {
			fr->over = 1;
			return;
		}
		fr->nm[fr->n] = g->loc[i].name;
		fr->ty[fr->n] = g->loc[i].aty;
		fr->n++;
	}
	/* Inside a splice, a callee param lives under its renamed
	 * binding (`p__blccinl1`); the body still writes `p`. Map the
	 * active rename table back to the original name so the
	 * volatile check sees the param's declared type (era frame
	 * lookup is by callee name; without this the door reads a
	 * renamed volatile param as a non-volatile out-of-frame name
	 * and discards a call the oracle keeps). */
	for (i = 0; i < g->inl_n; i++) {
		int j;

		if (g->inl_from == 0 || g->inl_from[i] == 0
		    || g->inl_to == 0 || g->inl_to[i] == 0) {
			continue;
		}
		for (j = 0; j < g->n_loc; j++) {
			if (g->loc[j].name != 0
			    && strcmp(g->loc[j].name, g->inl_to[i]) == 0) {
				if (fr->n >= W20_FRAME_MAX) {
					fr->over = 1;
					return;
				}
				fr->nm[fr->n] = g->inl_from[i];
				fr->ty[fr->n] = g->loc[j].aty;
				fr->n++;
				break;
			}
		}
	}
}

static void
w20_frame_fd(BlccNode *fd, W20Frame *fr)
{
	int np;
	int i;

	fr->n = 0;
	fr->over = 0;
	if (!(fd->imm & (1L << 4))) {
		return;                           /* no body: nothing nests */
	}
	np = (int)fd->n_kids - 2;
	for (i = 0; i < np; i++) {
		BlccNode *wrap = fd->kids[1 + i];

		if (wrap->text == 0) {
			continue;
		}
		if (fr->n >= W20_FRAME_MAX) {
			fr->over = 1;
			return;
		}
		fr->nm[fr->n] = wrap->text;
		fr->ty[fr->n] = wrap->n_kids > 0 ? wrap->kids[0] : 0;
		fr->n++;
	}
}

static void
w20_frame_add(W20Frame *fr, const BlccNode *vd)
{
	if (vd->text == 0) {
		return;
	}
	if (fr->n >= W20_FRAME_MAX) {
		fr->over = 1;
		return;
	}
	fr->nm[fr->n] = vd->text;
	fr->ty[fr->n] = vd->n_kids > 0 ? vd->kids[0] : 0;
	fr->n++;
}

static void
w20_frame_collect(const BlccNode *n, W20Frame *fr, int depth)
{
	int i;

	if (n == 0 || depth > 64 || fr->over) {
		return;
	}
	if (n->kind == BLCC_AST_VAR_DECL) {
		w20_frame_add(fr, n);
	}
	for (i = 0; i < n->n_kids; i++) {
		w20_frame_collect(n->kids[i], fr, depth + 1);
	}
}

static int
w20_frame_has(const W20Frame *fr, const char *name, const BlccNode **ty)
{
	int i;

	if (name == 0) {
		return 0;
	}

	for (i = fr->n - 1; i >= 0; i--) {
		if (fr->nm[i] != 0 && strcmp(fr->nm[i], name) == 0) {
			*ty = fr->ty[i];
			return 1;
		}
	}
	return 0;
}

/* ---- the walk (era _w20c_ef, codegen_core 2071-2268) ---------------- */
static int w20_ef(BlccCodegen *g, const BlccNode *n, const W20Frame *fr,
                  const W20Seen *seen, int depth, int se);

static int
w20_escape(const BlccNode *n)
{
	int i;

	if (n == 0) {
		return 0;
	}
	if (n->kind == BLCC_AST_RETURN || n->kind == BLCC_AST_GOTO
	    || n->kind == BLCC_AST_COMPUTED_GOTO) {
		return 1;
	}
	for (i = 0; i < n->n_kids; i++) {
		if (w20_escape(n->kids[i])) {
			return 1;
		}
	}
	return 0;
}

static void
w20_seen_add(const W20Seen *in, const char *name, W20Seen *out)
{
	out->n = 0;
	out->over = 0;
	if (in == 0) {
		out->nm[out->n++] = name;
		return;
	}
	if (in->over) {
		out->over = 1;
		return;
	}
	{
		int k;

		for (k = 0; k < in->n && out->n < W20_SEEN_MAX - 1; k++) {
			out->nm[out->n++] = in->nm[k];
		}
	}
	out->nm[out->n++] = name;
}

static int
w20_seen_has(const W20Seen *s, const char *name)
{
	int i;

	if (s == 0) {
		return 0;
	}

	for (i = 0; i < s->n; i++) {
		if (strcmp(s->nm[i], name) == 0) {
			return 1;
		}
	}
	return s->over;                 /* lost entry: doubt -> refuse */
}

static BlccNode *
w20_sig_find(BlccCodegen *g, const char *name)
{
	int i;

	for (i = 0; i < g->n_sig; i++) {
		if (strcmp(g->sig_name[i], name) == 0) {
			return g->sig_fd[i];
		}
	}
	return 0;
}

/* era funcs.get(name): a TU DEFINITION (a FuncDecl with a body). */
static BlccNode *
w20_def_find(BlccCodegen *g, const char *name)
{
	BlccNode *fd = w20_sig_find(g, name);

	if (fd == 0 || !(fd->imm & (1L << 4))) {
		return 0;
	}
	return fd;
}

/* A write is invisible to the world ONLY when it lands in this frame's
 * own slot: `x`, `x[i]` over a LOCAL ARRAY (era _w20c_local_write,
 * 2270-2305: `p->f`, `*p`, `p[i]`, a row past the first — caller mem). */
static int
w20_local_write(BlccCodegen *g, const BlccNode *tgt, const W20Frame *fr)
{
	const BlccNode *root = tgt;
	const BlccNode *ty = 0;
	int indexed = 0;
	int hops = 0;

	while (root != 0 && root->kind == BLCC_AST_INDEX) {
		if (!w20_ef(g, root->kids[1], fr, 0, 6, 0)) {
			return 0;
		}
		if (indexed && root->kids[0]->kind != BLCC_AST_IDENT) {
			return 0;               /* past the row: caller mem */
		}
		indexed = 1;
		root = root->kids[0];
	}
	if (root == 0) {
		return 0;
	}
	if (root->kind == BLCC_AST_SELECT) {
		return 0;
	}
	if (root->kind == BLCC_AST_UNARY && root->text != 0
	    && strcmp(root->text, "*") == 0) {
		return 0;                         /* the deref: *p */
	}
	if (root->kind != BLCC_AST_IDENT
	    || !w20_frame_has(fr, root->text, &ty)) {
		return 0;
	}
	if (!indexed) {
		return 1;
	}
	/* walk the declared type to the first byte-ish answer: an ARRAY
	 * keeps the write local, a POINTER escapes (era 2293-2304). */
	while (ty != 0 && hops < 4
	    && ty->kind != BLCC_AST_ARRAY_TYPE && ty->kind != BLCC_AST_PTR_TYPE
	    && ty->kind != BLCC_AST_BUILTIN_TYPE) {
		const BlccNode *inner = ty->n_kids > 0 ? ty->kids[0] : 0;

		if (inner == 0 || inner == ty) {
			break;
		}
		ty = inner;
		hops++;
	}
	return ty != 0 && ty->kind == BLCC_AST_ARRAY_TYPE;
}

/* the scalar/pointer parameter law (era 2228-2246, the W-BA1 b16
 * NEGATIVE): a by-value aggregate param is a COPY the oracle may keep;
 * anything the walk cannot name as scalar or pointer closes the door. */
static int
w20_params_ok(BlccNode *fd)
{
	BlccNode *p;
	int np;
	int i;
	int hops;

	np = (fd->imm & (1L << 4)) ? (int)fd->n_kids - 2 : (int)fd->n_kids - 1;
	for (i = 0; i < np; i++) {
		p = fd->kids[1 + i];
		p = p->n_kids > 0 ? p->kids[0] : 0;
		hops = 0;
		for (;;) {
			if (p == 0) {
				return 0;         /* unknown arg shape */
			}
			if (p->kind == BLCC_AST_ARRAY_TYPE
			    || p->kind == BLCC_AST_STRUCT_TYPE) {
				return 0;
			}
			if (p->kind == BLCC_AST_BUILTIN_TYPE
			    || p->kind == BLCC_AST_PTR_TYPE) {
				break;
			}
			if (p->kind == BLCC_AST_QUALIFIED && p->n_kids > 0
			    && hops < 4) {
				p = p->kids[0];
				hops++;
				continue;
			}
			return 0;               /* unknown arg shape */
		}
	}
	return 1;
}

static int
w20_ef(BlccCodegen *g, const BlccNode *n, const W20Frame *fr,
       const W20Seen *seen, int depth, int se)
{
	W20Seen next;
	const BlccNode *ty = 0;
	BlccNode *fd;
	int budget = 4096;
	int i;

	if (depth > W20_CAP) {
		return 0;
	}
	if (n == 0) {
		return 1;
	}
	switch (n->kind) {
	case BLCC_AST_LABEL_ADDR:
	case BLCC_AST_COMPUTED_GOTO:
		return 0;
	case BLCC_AST_ASM_STMT:
		return 0; /* any asm is an effect (header law) — never
			    * discard a call whose body carries one */
	case BLCC_AST_RETURN:
	case BLCC_AST_GOTO:
		/* a return/goto INSIDE a statement expression jumps out of
		 * the enclosing evaluation (era 2133-2145); at function
		 * level (se == 0) the callee's own returns and
		 * self-contained gotos ride — the skipped call simply
		 * does not happen. */
		if (se) {
			return 0;
		}
		if (n->kind == BLCC_AST_RETURN) {
			return w20_ef(g, n->n_kids > 0 ? n->kids[0] : 0, fr,
			    seen, depth + 1, se);
		}
		return 1;
	case BLCC_AST_STMT_EXPR:
		if (w20_escape(n)) {
			return 0;
		}
		for (i = 0; i < n->n_kids; i++) {
			if (!w20_ef(g, n->kids[i], fr, seen, depth + 1,
			        se + 1)) {
				return 0;
			}
		}
		return 1;
	case BLCC_AST_TYPE_OF:
		return 1;                       /* operand NOT evaluated */
	case BLCC_AST_IDENT:
		if (w20_frame_has(fr, n->text, &ty)) {
			if (ty != 0 && w20_qual_walk(ty, &budget)) {
				return 0;
			}
		}
		return 1;                       /* era globals-empty posture */
	case BLCC_AST_ASSIGN:
	case BLCC_AST_ASSIGN_OP:
		if (!w20_local_write(g, n->kids[0], fr)) {
			return 0;
		}
		return w20_ef(g, n->n_kids > 1 ? n->kids[1] : 0, fr, seen,
		    depth + 1, se);
	case BLCC_AST_INCDEC:
		return w20_local_write(g, n->kids[0], fr);
	case BLCC_AST_CALL: {
		const BlccNode *callee = n->kids[0];
		BlccNode *sig;
		BlccNode *ret;
		W20Frame fr2;

		if (callee->kind != BLCC_AST_IDENT) {
			return 0;               /* indirect: unknown */
		}
		if (strcmp(callee->text, "__builtin_constant_p") == 0) {
			return 1;               /* operand typed, never run */
		}
		if (callee->text != 0
		    && strncmp(callee->text, "__builtin_", 10) == 0) {
			return 0;               /* the PURE-BUILTIN set is the
			                               * W20d D-E3 universe (T7
			                               * value faces); over-keep */
		}
		fd = w20_def_find(g, callee->text);
		if (fd == 0 || cg_attr_has(fd, "asm_bind")
		    || cg_attr_has(fd, "asm")) {
			return 0;
		}
		if (cg_attr_has(fd, "weak") || cg_attr_has(fd, "used")) {
			return 0;
		}
		/* the t06 NEGATIVE (§2.4c use-home, era 2208-2227): a
		 * void-typed call met by this VALUE-side walk closes the
		 * door — the door may never delete the path TO that
		 * use-home. (The DOOR's own top call is a statement-tail
		 * call and never passes through here.) */
		sig = w20_sig_find(g, callee->text);
		ret = sig != 0 && sig->n_kids > 0 ? sig->kids[0] : 0;
		{
			int hops = 0;

			while (ret != 0 && ret->kind == BLCC_AST_QUALIFIED
			    && hops < 4 && ret->n_kids > 0) {
				ret = ret->kids[0];
				hops++;
			}
		}
		if (ret != 0 && ret->kind == BLCC_AST_BUILTIN_TYPE
		    && ret->text != 0 && strcmp(ret->text, "void") == 0) {
			return 0;
		}
		if (!w20_params_ok(fd)) {
			return 0;
		}
		if (w20_seen_has(seen, callee->text)) {
			return 0;               /* cycle: the shipped law */
		}
		w20_seen_add(seen, callee->text, &next);
		for (i = 1; i < n->n_kids; i++) {
			if (!w20_ef(g, n->kids[i], fr, &next, depth + 1,
			        se + 1)) {
				return 0;
			}
		}
		w20_frame_fd(fd, &fr2);
		w20_frame_collect(fd->kids[fd->n_kids - 1], &fr2, 0);
		if (fr2.over) {
			return 0;
		}
		return w20_ef(g, fd->kids[fd->n_kids - 1], &fr2, &next,
		    depth + 1, 0);
	}
	default:
		break;
	}
	for (i = 0; i < n->n_kids; i++) {
		if (!w20_ef(g, n->kids[i], fr, seen, depth + 1, se)) {
			return 0;
		}
	}
	return 1;
}

/* ---- the door (era _w20c_discard_call, codegen_core 2307-2368) ------ */
int
cg_w20c_discard(BlccCodegen *g, BlccNode *call)
{
	const BlccNode *callee = call->kids[0];
	BlccNode *fd;
	W20Frame cfr, bfr;
	W20Seen seen;
	int i;

	if (callee->kind != BLCC_AST_IDENT || callee->text == 0) {
		return 0;
	}
	fd = w20_def_find(g, callee->text);
	if (fd == 0) {
		return 0;
	}
	if (cg_attr_has(fd, "asm_bind") || cg_attr_has(fd, "asm")) {
		return 0;
	}
	if (cg_attr_has(fd, "weak") || cg_attr_has(fd, "used")) {
		return 0;
	}
	if (!w20_params_ok(fd)) {
		return 0;
	}
	w20_frame_caller(g, &cfr);
	if (cfr.over) {
		return 0;
	}
	for (i = 1; i < call->n_kids; i++) {
		if (!w20_ef(g, call->kids[i], &cfr, 0, 0, 1)) {
			return 0;
		}
	}
	w20_frame_fd(fd, &bfr);
	w20_frame_collect(fd->kids[fd->n_kids - 1], &bfr, 0);
	if (bfr.over) {
		return 0;
	}
	seen.n = 0;
	seen.over = 0;
	seen.nm[seen.n++] = fd->text;           /* era frozenset({name}) */
	return w20_ef(g, fd->kids[fd->n_kids - 1], &bfr, &seen, 0, 0);
}
