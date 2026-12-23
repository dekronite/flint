#include "flint.h"

enum { OP_SPLICE, OP_INSROW, OP_DELROW };

struct undoOp {
	int type, y, pos;
	char *old, *new;
	int oldlen, newlen;
};

struct undoStep {
	struct undoOp *ops;
	int nops, cap;
	int cx0, cy0, cx1, cy1;
	int kind;
};

#define MAX_STEPS 10000
#define MAX_BYTES (32 * 1024 * 1024)

static struct undoStep *steps;
static int nsteps, capsteps, cur, saved;
static int applying, group, nomerge, stepopen;
static long bytes;

static char *memdupn(const char *s, int len) {
	if (len <= 0) return NULL;
	char *p = malloc(len);
	if (p) memcpy(p, s, len);
	return p;
}

static void freeStep(struct undoStep *st) {
	for (int i = 0; i < st->nops; i++) {
		bytes -= st->ops[i].oldlen + st->ops[i].newlen;
		free(st->ops[i].old);
		free(st->ops[i].new);
	}
	free(st->ops);
}

static void dropRedo(void) {
	for (int i = cur; i < nsteps; i++) freeStep(&steps[i]);
	nsteps = cur;
	if (saved > cur) saved = -1;
}

void undoReset(void) {
	for (int i = 0; i < nsteps; i++) freeStep(&steps[i]);
	nsteps = cur = 0;
	saved = 0;
	stepopen = group = nomerge = 0;
	bytes = 0;
}

void undoMarkSaved(void) {
	saved = cur;
	nomerge = 1;
}

static void trim(void) {
	while (cur > 1 && (nsteps > MAX_STEPS || bytes > MAX_BYTES)) {
		freeStep(&steps[0]);
		memmove(&steps[0], &steps[1], sizeof(*steps) * (nsteps - 1));
		nsteps--;
		cur--;
		if (saved >= 0) saved--;
	}
}

static void beginStep(int kind) {
	if (applying) return;
	if (kind != UNDO_OTHER && !nomerge && cur > 0 && cur == nsteps) {
		struct undoStep *top = &steps[cur - 1];
		if (top->kind == kind && top->cx1 == E.cx && top->cy1 == E.cy) {
			stepopen = 1;
			return;
		}
	}
	dropRedo();
	if (nsteps == capsteps) {
		int ncap = capsteps ? capsteps * 2 : 64;
		struct undoStep *p = realloc(steps, sizeof(*steps) * ncap);
		if (!p) {
			stepopen = 0;
			return;
		}
		steps = p;
		capsteps = ncap;
	}
	struct undoStep *st = &steps[nsteps++];
	memset(st, 0, sizeof *st);
	st->cx0 = st->cx1 = E.cx;
	st->cy0 = st->cy1 = E.cy;
	st->kind = kind;
	cur = nsteps;
	stepopen = 1;
	nomerge = 0;
	trim();
}

static void endStep(void) {
	if (applying || !stepopen) return;
	stepopen = 0;
	struct undoStep *st = &steps[cur - 1];
	if (st->nops == 0) {
		freeStep(st);
		cur = --nsteps;
		return;
	}
	st->cx1 = E.cx;
	st->cy1 = E.cy;
}

void undoBegin(int kind) {
	if (group) return;
	beginStep(kind);
}

void undoEnd(void) {
	if (group) return;
	endStep();
}

void undoGroupBegin(void) {
	if (group++ == 0) beginStep(UNDO_OTHER);
}

void undoGroupEnd(void) {
	if (group > 0 && --group == 0) endStep();
}

static struct undoOp *addOp(void) {
	if (applying || !stepopen) return NULL;
	struct undoStep *st = &steps[cur - 1];
	if (st->nops == st->cap) {
		int ncap = st->cap ? st->cap * 2 : 4;
		struct undoOp *p = realloc(st->ops, sizeof(*p) * ncap);
		if (!p) return NULL;
		st->ops = p;
		st->cap = ncap;
	}
	struct undoOp *op = &st->ops[st->nops++];
	memset(op, 0, sizeof *op);
	return op;
}

void undoRecordSplice(int y, int pos, const char *old, int oldlen,
					  const char *new, int newlen) {
	struct undoOp *op = addOp();
	if (!op) return;
	op->type = OP_SPLICE;
	op->y = y;
	op->pos = pos;
	op->old = memdupn(old, oldlen);
	op->new = memdupn(new, newlen);
	op->oldlen = op->old ? oldlen : 0;
	op->newlen = op->new ? newlen : 0;
	bytes += op->oldlen + op->newlen;
}

void undoRecordInsRow(int y, const char *s, int len) {
	struct undoOp *op = addOp();
	if (!op) return;
	op->type = OP_INSROW;
	op->y = y;
	op->new = memdupn(s, len);
	op->newlen = op->new ? len : 0;
	bytes += op->newlen;
}

void undoRecordDelRow(int y, const char *s, int len) {
	struct undoOp *op = addOp();
	if (!op) return;
	op->type = OP_DELROW;
	op->y = y;
	op->old = memdupn(s, len);
	op->oldlen = op->old ? len : 0;
	bytes += op->oldlen;
}

static void applyOp(struct undoOp *op, int forward) {
	const char *empty = "";
	switch (op->type) {
		case OP_SPLICE:
			if (op->y < 0 || op->y >= E.numrows) return;
			if (forward)
				editorRowSplice(&E.row[op->y], op->pos, op->oldlen,
								op->new ? op->new : empty, op->newlen);
			else
				editorRowSplice(&E.row[op->y], op->pos, op->newlen,
								op->old ? op->old : empty, op->oldlen);
			break;
		case OP_INSROW:
			if (forward)
				editorInsertRow(op->y, op->new ? op->new : (char *)empty,
								op->newlen);
			else
				editorDelRow(op->y);
			break;
		case OP_DELROW:
			if (forward)
				editorDelRow(op->y);
			else
				editorInsertRow(op->y, op->old ? op->old : (char *)empty,
								op->oldlen);
			break;
	}
}

static void finishApply(int cx, int cy) {
	applying = 0;
	E.cx = cx;
	E.cy = cy;
	editorClampCursor();
	E.dirty = (cur == saved) ? 0 : 1;
}

void editorUndo(void) {
	if (cur == 0) {
		editorSetStatusMessage("Nothing to undo");
		return;
	}
	struct undoStep *st = &steps[--cur];
	applying = 1;
	for (int i = st->nops - 1; i >= 0; i--) applyOp(&st->ops[i], 0);
	finishApply(st->cx0, st->cy0);
	nomerge = 1;
	editorSetStatusMessage("Undone");
}

void editorRedo(void) {
	if (cur == nsteps) {
		editorSetStatusMessage("Nothing to redo");
		return;
	}
	struct undoStep *st = &steps[cur++];
	applying = 1;
	for (int i = 0; i < st->nops; i++) applyOp(&st->ops[i], 1);
	finishApply(st->cx1, st->cy1);
	nomerge = 1;
	editorSetStatusMessage("Redone");
}
